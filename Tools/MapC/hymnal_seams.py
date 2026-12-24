"""Audit a saved TR-07 bake in QGIS Python. All maps and probes are local.

Use east/north metres. Each plot looks ahead from the lane toward the pad.
Sample the actual face and the design equations independently at pixel centers.
The dust overlay uses neutral texture grit, before camera filtering and shading.
"""
import argparse
import csv
from pathlib import Path
import struct
import zlib

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import distance_transform_edt
import shapely as sh

import hymnal as h
from region import check
from test_hymnal import read

W, H = 800, 960
SOUTH = np.array([1., -1.])
FIRM = [1, 4, 5]
INK, TEAL, PAPER = '#153135', '#197164', '#f5f5f0'
PALETTE = ['#789572', '#405365', '#bb7856', '#94634b', '#405365', '#bab4a6']


def asphalt_uv(points, faces, tags, offsets, widths):
    # SaddleScene::Surface reuses the first UV per tile, finish and source
    # vertex. A junction triangle sharing that vertex may have no road ID.
    uv = np.zeros((*faces.shape, 2))
    ids = np.flatnonzero(np.isin(tags[:, 2], [1, 4]))
    tile = np.floor(points[faces[ids, 0]] * SOUTH / 160.).astype(int)
    index = np.column_stack([np.repeat(tile, 3, axis=0), faces[ids].ravel()])
    _, first, key = np.unique(index, axis=0, return_index=True, return_inverse=True)
    road = tags[ids[first//3], 0]
    values = np.column_stack([offsets[index[first, 2]], widths[road]])
    values[road == 0] = 0.
    uv[ids] = values[key.ravel()].reshape(-1, 3, 2)
    return uv


def sample(points, faces, tags, uv, grid):
    # Match FireTowerMesh::Query seam priority and barycentric tolerance.
    select = ((points[:, 0] >= -10) & (points[:, 0] < W+10) &
              (points[:, 1] >= -10) & (points[:, 1] < H+10))
    ids = np.flatnonzero(select[faces].any(1))
    rank = np.array([0, 2, 1, 1, 2, 2])[tags[ids, 2]]
    hit = np.full((H, W), -1)
    lane = np.zeros((H, W, 2))
    for i in ids[np.argsort(-rank, kind='stable')]:
        triangle = points[faces[i]]
        lo = np.maximum(0, np.ceil(triangle.min(0)).astype(int))
        hi = np.minimum([W, H], np.floor(triangle.max(0)).astype(int)+1)
        if (lo >= hi).any():
            continue
        window = np.s_[lo[1]:hi[1], lo[0]:hi[0]]
        a, b, c = triangle
        bary = (grid[window]-a) @ np.linalg.inv([b-a, c-a])
        inside = (bary.min(2) >= -1.e-9) & (bary.sum(2) <= 1.+1.e-9) & (hit[window] < 0)
        hit[window][inside] = i
        u, v, w = uv[i]
        lane[window][inside] = u + bary[inside] @ [v-u, w-u]
    check(hit.min() >= 0, 'Missing ground in probe window')
    return hit, lane, points[faces[ids]]


def rendered(skin, data, points, faces, tags, uv):
    # Independent decode of the render stream. Distances drive asphalt UV1.
    buf = skin.read_bytes()
    magic, deck, info, count, crc = struct.unpack_from('<8s4I', buf)
    check(magic == b'ROADCUT1' and crc == zlib.crc32(buf[24:]), 'Cut stream mismatch')
    for name, expected in [('Surface.bin', deck), ('FaceInfo.bin', info)]:
        check(zlib.crc32((data/name).read_bytes()) == expected, 'Wrong deck')
    cuts = np.frombuffer(buf, [('face','<u4'), ('finish','<u4'), ('corners','<f4',(3,3))], offset=24)
    check(len(cuts) == count and np.isin(cuts['finish'], [0, 2, 4]).all(), 'Invalid material cuts')
    source = cuts['face']
    xy = points[faces[source]]
    weight = cuts['corners'].astype(float)
    stitched = xy[:, :1] + weight[:, :, :2] @ (xy[:, 1:]-xy[:, :1])
    new_tags = tags[source].copy()
    new_tags[:, 2] = cuts['finish']
    extra = np.arange(3*count).reshape(count, 3) + len(points)
    seal = cuts['finish'] == 4
    values = np.zeros_like(uv[source])
    values[seal, :, 0] = 8.14 - np.minimum(1., weight[seal, :, 2])
    values[seal, :, 1] = 8.
    keep = np.ones(len(faces), bool)
    keep[source] = False
    return (np.vstack([points, stitched.reshape(-1, 2)]), np.vstack([faces[keep], extra]),
            np.vstack([tags[keep], new_tags]), np.vstack([uv[keep], values]))


def design(lane, host, throat, tie, width):
    # Hymnal.fit widens relative to the host normal. The turn is a union
    # of the seal, the offset disk and an inset private boundary.
    forward = tie[4:][::-1] * SOUTH
    near = np.linspace(2.95, 10., 706)
    edge = width[3] + 3.35*h.fade((10.-near)/7.)
    center = tie[1:3] + near[:, None]*forward

    def side(sign):
        # Solve the widening in host coordinates for a skew junction.
        lo, hi = np.zeros_like(near), np.full_like(near, 10.)
        for _ in range(24):
            x = (lo+hi)/2
            xy = center + sign*x[:, None]*tie[4:]
            inside = abs(h.r.address(lane, xy)[:, 1]) < edge
            lo, hi = np.where(inside, x, lo), np.where(inside, hi, x)
        check(abs(abs(h.r.address(lane, xy)[:, 1])-edge).max() < .00001, 'Unsolved flare')
        return xy

    flare = sh.Polygon(np.vstack([side(1), side(-1)[::-1]]))
    # A concrete host lip takes the same tire material as the seal.
    return sh.union_all([sh.LineString(lane[:, 1:3]).buffer(width[3], join_style='mitre'),
                         sh.LineString(host[:, 1:3]).buffer(width[2]+.22, join_style='mitre'),
                         flare, throat, sh.Point(h.TURN).buffer(h.RADIUS, quad_segs=256)])


def diagram(folder, name, heading, pitch, material, triangles, lane, xy, target, hits, physical):
    trial = target is None
    visible = np.isin(material, FIRM)
    design_mask = visible if trial else sh.contains_xy(target, xy[..., 0], xy[..., 1])
    x, half = lane.transpose(2, 0, 1)
    p, q = xy.transpose(2, 0, 1) * SOUTH[:, None, None]
    jitter = .039*np.sin(p*2.83+q*1.55)+.011*np.cos(p*12.2+q*8.3)
    dust = h.fade((abs(x)-half-.115+jitter+.046)/.173)*(half >= .5)
    firm = np.isin(physical, FIRM)
    issues = []
    with (folder/(name+'.csv')).open('w', newline='') as output:
        table = csv.writer(output)
        table.writerow(['issue', 'east_m', 'north_m', 'source_face', 'tire_id', 'render_id', 'offset_m', 'width_m', 'depth_m'])
        if trial:
            # Distances to the nearest opposite pixel give a sampled estimate.
            depth_grid = (distance_transform_edt(visible)+distance_transform_edt(~visible))*pitch
        else:
            local = target.boundary.intersection(sh.box(*(xy.min((0, 1))-15), *(xy.max((0, 1))+15)))
        masks = [
                ('Inside, loose or grass', design_mask & ~firm),
                ('Outside, firm', firm & ~design_mask),
                ('Interior dust > 50%', (dust > .5) & design_mask)]
        if trial:
            masks.extend([('Gravel on soil', (material == 2) & (physical == 0)),
                          ('Soil over gravel', (material == 0) & (physical == 2))])
        for label, mask in masks:
            if not mask.any():
                continue
            depth = depth_grid[mask] if trial else sh.distance(sh.points(xy[mask]), local)
            row, col = np.where(mask)
            worst = np.argmax(depth)
            a, b = row[worst], col[worst]
            issues.append((label, len(row)*pitch**2, depth[worst], *xy[a, b]))
            for i, j, distance in zip(row, col, depth):
                table.writerow([label, *xy[i, j], hits[i, j], physical[i, j], material[i, j], *lane[i, j], distance])
    print(name, 'estimated areas, peak sampled depths, east/north', issues)

    def rgb(colors):
        return np.array([bytes.fromhex(c[1:]) for c in colors], dtype='S3').view('u1').reshape(-1, 3)
    left = Image.fromarray(rgb(PALETTE)[material])
    draw = ImageDraw.Draw(left, 'RGBA')
    for tri in triangles:
        draw.polygon([tuple(pt) for pt in tri], outline=(16, 32, 38, 70))
    # Signed address in metres. Highlight the dust factor separately.
    cold, neutral, warm, hot = rgb(['#227f9c', '#163040', '#9c744d', '#ffcf5c']).astype(float)
    signed = abs(x)-half if trial else x/3.
    mix = np.minimum(1., abs(signed))[..., None]
    color = neutral + mix*(np.where(signed[..., None] < 0, cold, warm)-neutral)
    color = np.where(visible[..., None], color, [38, 66, 58])
    right = Image.fromarray((color+((hot-color)*dust[..., None])).astype('u1'))
    edge = firm if trial else design_mask
    contour = edge & (~np.roll(edge, 1, 0) | ~np.roll(edge, -1, 0) |
                      ~np.roll(edge, 1, 1) | ~np.roll(edge, -1, 1))
    contour[[0, -1], :] = contour[:, [0, -1]] = False
    for img in (left, right):
        img.paste('#eafef3', mask=Image.fromarray(contour))
        pen = ImageDraw.Draw(img)
        pen.line((24, H-28, 24+5/pitch, H-28), fill=PAPER, width=4)
        pen.text((24, H-57), '5 m', fill=PAPER, font=ImageFont.truetype('segoeuib.ttf', 18))
    sheet = Image.new('RGB', (1720, 1300+len(issues)*40), PAPER)
    draw = ImageDraw.Draw(sheet)

    def text(x, y, msg, size=22, color=INK, bold=False):
        font = ImageFont.truetype('segoeuib.ttf' if bold else 'segoeui.ttf', size)
        draw.text((x, y), msg, font=font, fill=color)

    text(44, 22, 'FLINT COUNTY    /    TR-07    /    '+('E    VISUAL CUTS' if trial else 'D    DOGWOOD CONTROL'), 19, TEAL, True)
    text(42, 49, heading, 44, INK, True)
    text(46, 118, '01    Material ID and triangle edges', 26, INK, True)
    text(874, 118, '02    '+('UV1 absolute offset minus width' if trial else 'Signed UV1 offset')+' and predicted dust', 26, INK, True)
    sheet.paste(left, (46, 166))
    sheet.paste(right, (874, 166))
    unit = '1 m' if trial else '3 m'
    for start, labels in [(46, zip([PALETTE[k] for k in (4, 5, 2, 0)], ['4   Seal', '5   Curb', '2   Gravel', '0   Grass'])),
                          (874, zip(['#227f9c', '#163040', '#9c744d', '#ffcf5c'], ['−'+unit, '0 m', '+'+unit, 'Dust']))]:
        for k, (color, label) in enumerate(labels):
            px = start + k*192
            draw.rectangle((px, 1150, px+21, 1171), fill=color)
            text(px+33, 1144, label)
    cue = 'actual firm tire contact' if trial else 'intended firm ground'
    text(46, 1197, f'White line marks {cue} including the host curb. Outbound runs up. Sample pitch {pitch*100:g} cm. Grit held at 0.5.', 21, TEAL)
    reference = 'the opposite side of the visible pavement edge' if trial else 'the design line'
    text(46, 1224, f'Depth measures distance to {reference}. Coordinates identify the peak sample.', 19)
    for i, (label, area, depth, east, north) in enumerate(issues):
        text(46, 1264+i*40, label, bold=True)
        text(425, 1264+i*40, f'{area:.3f} m²        Peak sampled depth ≈ {depth:.3f} m        East {east:.4f} m        North {north:.4f} m')
    sheet.save(folder/(name+'.png'))


def audit(data, r2, folder, skin=None):
    axis, xyz, faces, tags = read(data)
    axis[:, [2, 5]] *= -1.
    roads = np.loadtxt(data/'Roads.txt', usecols=(0, 1, 2, 6))
    check(list(roads[:, 0]) == [1, 2, 3], 'Requires active Hymnal')
    width = np.r_[0., roads[:, 3]]
    lane = axis[int(roads[2, 1]):]
    tie = axis[int(roads[1, 1])]
    host = np.vstack((axis[:int(roads[1, 1])-1], axis[int(roads[1, 1]):int(roads[2, 1])]))
    throat = h.polygons(h.plan(r2, False), 'turning')[0].buffer(-.55)
    target = design(lane, host, throat, tie, width)
    points = xyz[:, :2] * SOUTH
    offsets = np.fromfile(data/'Address.bin', '<f8').reshape(-1, 2)[:, 1]
    uv = asphalt_uv(points, faces, tags, offsets, width)
    if skin:
        verts, indices, finishes, paint = rendered(skin, data, points, faces, tags, uv)
    grid = np.stack(np.meshgrid(np.arange(W), np.arange(H)), 2)
    folder.mkdir(parents=True, exist_ok=True)
    for name, title, center, tangent, pitch, station in [
            ('Bellflower', 'Bellflower Road   /   Flared entrance', lane[0, 1:3], lane[0, 4:], .025, 6.),
            ('Turn', 'Hymnal Lane   /   Offset turnaround', h.TURN, lane[-1, 4:], .04, -7.)]:
        basis = np.array([tangent[::-1]*SOUTH, -tangent])
        origin = center + tangent*station
        pixels = (points-origin) @ basis.T / pitch + [W/2, H/2]
        hits, values, triangles = sample(pixels, faces, tags, uv, grid)
        xy = (grid-[W/2, H/2]) @ basis * pitch + origin
        physical = tags[hits, 2]
        diagram(folder, name, title, pitch, physical, triangles, values, xy, target, hits, physical)
        if skin:
            pixels = (verts-origin) @ basis.T / pitch + [W/2, H/2]
            image, values, triangles = sample(pixels, indices, finishes, paint, grid)
            diagram(folder, name+'E', title, pitch, finishes[image, 2], triangles, values, xy, None, hits, physical)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, default=Path('Saved/Land05/Woodland'))
    parser.add_argument('--r2', type=Path, default=Path('Saved/Land02/Flint-County-Working-Land-R2/Hymnal'))
    parser.add_argument('--out', type=Path, default=Path('Saved/Land07/Seams'))
    parser.add_argument('--skin', type=Path, help='Also compare the visual cuts to the physical tags')
    args = parser.parse_args()
    audit(args.data, args.r2, args.out, args.skin)
