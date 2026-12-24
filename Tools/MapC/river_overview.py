"""Draw the matched Boathouse review plan from R7 and its opt-in landscape.

Use QGIS Python from the project root. East/north metres throughout drawing.
Symbols and sampled ground colours explain access and planting, not traction.
"""
import argparse
from functools import lru_cache
import json
from pathlib import Path
import struct

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import gaussian_filter
from scipy.spatial import cKDTree
import shapely as sh

import access
import landscape as land


PAPER, INK, GREEN = '#fffdf3', '#153938', '#306449'
ROAD, ROUTE, PRIVATE, WATER = '#445352', '#bc401c', '#743548', '#357c9a'
WIDTH = 1036
FULL = (-7200, -6000, .7, 1344)
HOMES = (-6250, -6780, 2.8, 532)


@lru_cache(None)
def font(face, size):
    return ImageFont.truetype(face + '.ttf', size)


def text(pen, point, label, size, color=INK, anchor='lm', face='segoeuib', halo=0):
    pen.text(point, label, font=font(face, size), fill=color, anchor=anchor,
             stroke_width=halo, stroke_fill=PAPER)


def dot(pen, pt, r, color):
    x, y = pt
    pen.ellipse((x-r, y-r, x+r, y+r), fill=color)


class Survey:
    def __init__(self, package, control, review):
        self.fields, self.links, _, self.sites, self.water, *_ = land.inputs(package, 'revision')
        manifest = json.loads((control/'Surface.json').read_text())
        if manifest['case'] != 'revision' or (control/'Living.bin').exists():
            raise ValueError('Expected the original R7 control')
        for folder in (control, review):
            fingerprints = json.loads((folder/'Surface.json').read_text())['sha256']
            names = ('Woods.bin',) if folder == control else ('Woods.bin', 'Living.bin', 'RiverDetails.txt')
            for name in names:
                if land.digest((folder/name).read_bytes()) != fingerprints[name]:
                    raise ValueError('Stale landscape data in '+str(folder/name))
        for name in ('Surface.bin', 'Roads.txt', 'Access.json', 'FieldRows.txt', 'FarmSites.txt',
                     'River.txt', 'Pads.txt', 'Closures.txt', 'Cover.bin'):
            if any(land.digest((folder/name).read_bytes()) != manifest['sha256'][name]
                   for folder in (control, review)):
                raise ValueError('Expected a matched pair for '+name)
        report = json.loads((control/'Access.json').read_text())
        identities = access.object_index(access.read(package, 'revision'))
        if any(report['objects'].get(k) != value for k, value in identities.items()):
            raise ValueError('Package and exported access disagree')
        self.boathouse = report['lineage']['segment:boathouse.east']['local_slot']
        self.farm = report['lineage']['segment:fork']['local_slot']
        with (control/'Surface.bin').open('rb') as f:
            magic, n, nv, _ = struct.unpack('<8sIII', f.read(20))
            if magic != b'SADDLE01':
                raise ValueError('Unknown surface')
            axis = np.fromfile(f, '<f8', n*6).reshape(n, 6)
            xyz = np.fromfile(f, '<f8', nv*3).reshape(nv, 3)
        self.terrain = cKDTree(xyz[:, :2]*[1, -1])
        self.height = xyz[:, 2]
        self.roads = {}
        for line in (control/'Roads.txt').read_text().splitlines():
            code, start, count = map(int, line.split()[:3])
            self.roads[code] = axis[start:start+count, 1:3]*[1, -1]
        self.turn = self.links['A4'].interpolate(-18.)
        self.river = np.loadtxt(control/'River.txt')
        self.pads = np.loadtxt(control/'Pads.txt')
        self.closures = np.loadtxt(control/'Closures.txt')
        self.crops = np.loadtxt(control/'FieldRows.txt')
        self.details = np.loadtxt(review/'RiverDetails.txt', ndmin=2)
        self.plants = [land.read_rows(path/'Woods.bin') for path in (control, review)]
        data = (review/'Living.bin').read_bytes()
        magic, count, cues = struct.unpack_from('<8sII', data)
        if magic != b'LLCOVER2' or count != nv or len(data) != 16+4*count+8*cues:
            raise ValueError('Expected a matching ground layer')
        self.cover = np.frombuffer(data, 'u1', 4*nv, offset=16).reshape(nv, 4)

    def ground(self, frame):
        """Approximate relief and the B ground tint at the same pixel centres."""
        left, top, scale, h = frame
        z = np.empty((h, WIDTH), 'f4')
        tint = np.empty((h, WIDTH, 3), 'f4')
        # Desaturate the linear vertex colours for legibility over the survey.
        colors = (np.sqrt(self.cover[:, :3]/255.)-[.42, .45, .25])*155
        colors[self.cover[:, 3] == 0] = 0
        for i in range(0, h, 64):
            j = min(i+64, h)
            y, x = np.mgrid[i:j, :WIDTH]
            q = np.stack((left+x/scale, top-y/scale), axis=-1)
            distance, idx = self.terrain.query(q, k=4)
            weight = 1/(.01+distance**2)
            weight /= weight.sum(axis=2, keepdims=True)
            z[i:j] = np.sum(weight*self.height[idx], axis=2)
            tint[i:j] = np.sum(weight[..., None]*colors[idx], axis=2)
        z = gaussian_filter(z, 1.5)
        dy, dx = np.gradient(z*scale)
        shade = np.clip(.5*dx+.9*dy, -.15, .15)*82 - 8*np.cos(z*np.pi/5)**24
        return shade[:, :, None], tint


class Map:
    def __init__(self, survey, frame, ground, variant):
        self.left, self.top, self.scale, height = frame
        self.detail = frame == HOMES
        self.image = Image.new('RGB', (WIDTH, height), '#ebe5ca')
        self.pen = ImageDraw.Draw(self.image)
        for key, color in dict(H1Y='#bed28c', H2Y='#bed28c', AGY='#d1b590', AGP='#a4c975',
                               H1W='#88a572', GROVE='#88a572', BEND='#e2b07c', POINT='#efcb67').items():
            self.pen.polygon(self.path(survey.fields[key].exterior.coords), fill=color)
        if not self.detail:
            for row in np.split(survey.crops, np.flatnonzero(np.diff(survey.crops[:, 0]))+1):
                self.pen.line(self.path(row[:, 1:3]*[1, -1]),
                              fill='#d59c68' if row[0, 4] == 1 else '#e6b641')
        shade, tint = ground
        rgb = np.asarray(self.image)+shade+variant*tint
        self.image = Image.fromarray(np.clip(rgb, 0, 255).astype('u1'))
        self.pen = ImageDraw.Draw(self.image)
        self.plant(survey.plants[variant])
        self.access(survey)
        if variant:
            self.farm_details(survey.details)
        self.annotate(survey, variant)

    def xy(self, x, y):
        return round((x-self.left)*self.scale), round((self.top-y)*self.scale)

    def path(self, coords):
        pixels = np.asarray(coords)
        points = np.rint((pixels-[self.left, self.top])*[self.scale, -self.scale]).astype(int)
        return [tuple(p) for p in points[np.r_[True, np.any(np.diff(points, axis=0), axis=1)]]]

    def plant(self, rows):
        x, y = rows['x'], -rows['y']
        shown = (rows['code'] < land.UNDER) | (rows['height'] >= (.15 if self.detail else .6))
        inside = (shown & (x > self.left-40) & (x < self.left+WIDTH/self.scale+40) &
                  (y < self.top+40) & (y > self.top-self.image.height/self.scale-40))
        rows = rows[inside]
        order = np.argsort(rows['height'], kind='stable')
        for row in rows[order]:
            tree = row['code'] < land.UNDER
            cx, cy = self.xy(float(row['x']), -float(row['y']))
            r = max(.7, self.scale*float(row['radius']))
            if tree:
                color = ('#386749', '#497957', '#5e8459', '#487456')[row['variant'] % 4]
                dot(self.pen, (cx+.16*r, cy+.22*r), r, '#355d45')
            else:
                color = ('#88a06a', '#98a86b', '#a7b578')[row['variant'] % 3]
            dot(self.pen, (cx, cy), r, color)
            if tree and r > 4:
                highlight = ('#477752', '#548662', '#6a905e', '#56815c')[row['variant'] % 4]
                dot(self.pen, (cx-.17*r, cy-.14*r), .72*r, highlight)

    def access(self, s):
        pen = self.pen
        if not self.detail:
            for key, geom in s.water.items():
                if key != '1':
                    pen.line(self.path(geom.coords), '#70a9b1', 2)
            river = self.path(s.river[:, :2]*[1, -1])
            pen.line(river, '#78afbe', round(2*self.scale*s.river[0, 3]), joint='curve')
            for x in np.arange(0, land.CARRY.length, 10):
                p = land.CARRY.interpolate(x)
                dot(pen, self.xy(p.x, p.y), 4, PAPER)
                dot(pen, self.xy(p.x, p.y), 2, WATER)
        # Draw the actual regional axes. The review line stops at the public
        # turnaround. The last 18 m of gravel up to the fork remains visible.
        for color, width in ((PAPER, 9), (ROAD, 5)):
            for path in s.roads.values():
                pen.line(self.path(path), color, width, joint='curve')
        for key in (19, s.boathouse, s.farm):
            path = s.roads[key]
            if key == s.farm:
                path = path[:np.argmin(np.linalg.norm(path-[s.turn.x, s.turn.y], axis=1))+1]
            route_width = 14 if self.detail else 8
            for color, width in ((PAPER, route_width+5), (ROUTE, route_width)):
                pen.line(self.path(path), color, width, joint='curve')
        for key, path in s.links.items():
            if access.ACCESS[key] == 'public':
                continue
            width = 9 if self.detail else 4
            pen.line(self.path(path.coords), PAPER, width+3, joint='curve')
            samples = sh.line_interpolate_point(path, np.arange(0, path.length, 1./self.scale))
            points = self.path(sh.get_coordinates(samples))
            for i in range(0, len(points), width*4):
                pen.line(points[i:i+width*3], PRIVATE, width, joint='curve')
        for key, kind in zip(('WEST_HOUSE', 'EAST_HOUSE', 'HAY_BARN'), ('older_home', 'infill_home', 'barn')):
            x, y = self.xy(s.sites[key].x, s.sites[key].y)
            a, b = np.maximum(np.array(access.FOOTPRINT[kind])*self.scale/2, 5)
            pen.rectangle((x-a, y-b, x+a, y+b), INK, PAPER, width=2)
        if not self.detail:
            for x, y, _, dx, dy, _ in s.closures:
                pen.line(self.path([(x-dy*11, -y-dx*11), (x+dy*11, -y+dx*11)]), INK, 5)
            for code, x, y, *_ in s.pads:
                dot(pen, self.xy(x, -y), 12, PAPER)
                dot(pen, self.xy(x, -y), 9, ROUTE if code == 19 else ROAD)
            for radius, color in ((15, PAPER), (12, ROUTE), (6, PAPER)):
                dot(pen, self.xy(s.turn.x, s.turn.y), radius, color)

    def farm_details(self, items):
        # Match RiverPlaces.inl. Symbols are enlarged for the driveway inset.
        for kind, x, south, yaw, _ in items:
            point = self.xy(x, -south)
            if kind == 1:
                dot(self.pen, point, 5, PAPER)
                dot(self.pen, point, 4, '#95472f')
            elif kind in (2, 3):
                angle = np.deg2rad(yaw)
                delta = 1.32*np.array([np.cos(angle), -np.sin(angle)])
                end = np.array([x, -south])
                self.pen.line(self.path([end-delta, end+delta]), '#6f5337', 3 if self.detail else 1)
            elif kind == 4:
                dot(self.pen, point, 2, '#a75e26')

    def annotate(self, s, variant):
        def label(x, y, name, size=23, color=INK, anchor='mm', face='segoeuib'):
            text(self.pen, self.xy(x, y), name, size, color, anchor, face, halo=3)
        if self.detail:
            label(-6164, -6927, 'Older home', 27)
            label(-5940, -6834, 'Newer home', 27)
            label(-6207, -6865, 'Oak belt', 23, GREEN)
            length = s.links['IN_E'].length+s.links['DRIVE_E'].length
            label(-6025, -6872, f'{length:.0f} m drive', 23, PRIVATE)
            label(-6083, -6802, 'Farm Lane', 22, ROUTE, 'rm')
            if variant:
                bricks = s.details[s.details[:, 0] == 1]
                if len(bricks):
                    x, south = bricks[np.argmin(bricks[:, 2]), 1:3]
                    self.pen.line(self.path([(x, -south+3), (x+4, -south+12)]), '#95472f', 2)
                    label(x+3, -south+18, 'Brick piers', 22, '#873624', 'lm')
        else:
            label(-6510, -6368, 'Cotton', 32, INK, 'mm', 'georgiab')
            label(-6106, -6160, 'Corn', 30, INK, 'mm', 'georgiab')
            label(-6243, -6240, 'Grove', 21, GREEN)
            label(-6262, -6610, 'Hay', 23, INK, 'rm')
            self.pen.line(self.path([(-6256, -6610), (-6215, -6610)]), INK, 2)
            dot(self.pen, self.xy(-6215, -6610), 4, INK)
            label(-6146, -6558, 'Barn', 23)
            label(-6092, -6447, 'Public turn', 26, ROUTE, 'lm')
            label(-6113, -6350, 'Private', 21, PRIVATE, 'lm')
            label(-6350, -6504, 'Private', 21, PRIVATE)
            label(-6018, -6720, 'Farm Lane', 25, ROUTE, 'lm')
            if variant:
                label(-6147, -6788, 'Regrowth', 21, GREEN)
                label(-6834, -7310, 'Low woods', 21, GREEN)
            label(-6154, -6958, 'Older home', 20, INK, 'rm')
            label(-5940, -6809, 'Newer home', 20)
            label(-5856, -7175, 'Boathouse Lane', 24, ROUTE, 'rm')
            label(-6100, -7504, 'Landing Road', 23)
            label(-6870, -7370, 'Canoe Landing', 25)
            label(-6980, -7470, 'Carry reserve', 20, WATER)
            label(-5925, -7802, 'Motor Works', 27, ROUTE)
            label(-7040, -6832, 'Flint River', 27, WATER, 'mm', 'georgiai')
        length = 50 if self.detail else 200
        y = self.image.height-36
        self.pen.rectangle((23, y-21, 23+round(length*self.scale)+99, y+21), PAPER)
        self.pen.line((38, y, 38+round(length*self.scale), y), INK, 5)
        text(self.pen, (50+round(length*self.scale), y), f'{length} m', 19)


def draw(survey, output):
    sheet = Image.new('RGB', (2200, 2360), PAPER)
    pen = ImageDraw.Draw(sheet)
    text(pen, (48, 48), 'FLINT COUNTY     /     HIDDEN BASIN                                   LIVING LANDSCAPE   03', 24, GREEN)
    text(pen, (45, 123), 'Boathouse Lane', 78, INK, face='georgiab')
    text(pen, (2152, 54), 'LAND USE    /    ACCESS', 24, GREEN, 'rm')
    text(pen, (2152, 127), 'Turn back before the private tracks to the cotton and corn fields.', 30, INK, 'rm', 'segoeui')
    pen.line((48, 195, 2152, 195), INK, 3)
    for frame, top in ((FULL, 300), (HOMES, 1730)):
        ground = survey.ground(frame)
        for i, left in enumerate((48, 1116)):
            if frame == FULL:
                title = ('A     Original  ·  R7', 'B     Living Landscape')[i]
                text(pen, (left, 246), title, 40)
                text(pen, (left+WIDTH-40, 249), 'N', 26, GREEN, 'rm')
                x = left+WIDTH-17
                pen.polygon([(x, 226), (x+12, 269), (x, 259), (x-12, 269)], GREEN)
            else:
                text(pen, (left, 1687), 'AB'[i]+'     /     THE TWO DRIVEWAYS', 24, GREEN)
                text(pen, (left+WIDTH-3, 1687), '4× detail', 24, INK, 'rm', 'segoeui')
            sheet.paste(Map(survey, frame, ground, i).image, (left, top))
    for x, color, label in [(48, ROUTE, 'Review ride'), (340, ROAD, 'Other road'),
                            (610, PRIVATE, 'Private access'), (970, WATER, 'Carry reserve')]:
        for i in range(0, 60, 15):
            if color == WATER:
                dot(pen, (x+i+5, 2310), 4, color)
            else:
                pen.line((x+i, 2310, x+i+(10 if color == PRIVATE else 15), 2310), color, 7)
        text(pen, (x+74, 2310), label, 25)
    text(pen, (2152, 2310), 'Sampled ground cover and tree crowns  ·  Roads enlarged', 25, INK, 'rm', 'segoeui')
    output.mkdir(parents=True, exist_ok=True)
    sheet.save(output/'Boathouse.png')
    sheet.resize((1100, 1180), Image.Resampling.LANCZOS).save(output/'Preview.png')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('package', 'control', 'review', 'output'):
        parser.add_argument(key, type=Path)
    args = parser.parse_args()
    draw(Survey(args.package, args.control, args.review), args.output)
