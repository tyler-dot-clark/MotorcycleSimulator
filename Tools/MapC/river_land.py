"""Regenerate the R7 working landscape in a fresh opt-in directory.

Plan in east/north metres. Draw once per world cell, resolve art last. The
source rights, actual road mesh and openings always outrank planting.
"""
import argparse
import json
from pathlib import Path
import shutil
import struct

import numpy as np
from scipy.spatial import cKDTree
import shapely as sh

import landscape as land
from living_landscape import mosaic, scatter, smooth, roots
from test_pilot import read


def details(paths, nodes, plots):
    """Short returns and isolated stacks. No ornamental ring round a parcel."""
    result = []

    def item(key, kind, point, angle, height):
        radius = .73*height if kind == 'bale' else .45 if kind == 'brick' else 1.41
        result.append(dict(id=key, kind=kind, x=float(point[0]), y=float(point[1]),
                           radius=radius, yaw=float(angle), height=height))

    def mouth(key, distance):
        axis = paths[key]
        a = np.array(axis.interpolate(distance).coords[0])
        d = np.array(axis.interpolate(distance+.1).coords[0])-a
        d /= np.linalg.norm(d)
        return a, d, np.array([-d[1], d[0]]), np.degrees(np.arctan2(d[1], d[0]))

    # Set back far enough to pull off the road and open a gate. The paired
    # returns continue into the lawn, tracing the bend towards the garage.
    for side in [-1, 1]:
        a, d, n, yaw = mouth('IN_E', 12.)
        item(f'ranch/pier/{side}', 'brick', a+side*n*4.35, yaw, 1.43)
        for j in range(3):
            item(f'ranch/rail/{side}/{j}', 'painted',
                 a+side*n*4.35+d*(1.62+j*2.75), yaw, 1.16)

    a, d, n, yaw = mouth('IN_Y', 17.)
    for side, length in [(-1, 7), (1, 4)]:
        for j in range(length):
            item(f'yard/rails/{side}/{j}', 'timber', a+n*side*(6.+j*2.75), yaw+90, 1.25)
    # Between cut hay and shed, and in the laydown beside the equipment court.
    for key, anchor, offsets in [
        ('field', plots['AGP'].centroid, [(-10, 28), (1, 16), (-6, -8), (10, 4)]),
        ('shed', nodes['STOP_Y'], [(0, 17), (2, 17), (4, 17), (6, 17), (2, 19)]),
    ]:
        for j, offset in enumerate(offsets):
            item(f'hay/{key}/{j}', 'bale', np.array(anchor.coords[0])+offset,
                 20*j if key == 'field' else 4., 1.57)
    return result


# History sketches, in EN metres. Widths are envelopes of succession, not
# cadastral boundaries. Never add access or encode operations in a camera pose.
REMNANTS = {
    'wash': (29, [(-5767,-7432),(-5807,-7376),(-5815,-7310),(-5781,-7210),(-5788,-7150)]),
    'old_cut': (23, [(-6060,-7320),(-5940,-7285),(-5864,-7240),(-5835,-7210)]),
    'back_forty': (37, [(-6149,-7227),(-6082,-7142),(-6088,-7051),(-6172,-6990)]),
    'porch': (21, [(-6241,-6982),(-6163,-6957),(-6148,-6945),(-6130,-6937)]),
    'orchard': (19, [(-5974,-6921),(-6000,-6920),(-6048,-6944),(-6100,-6960)]),
    'idle': (32, [(-6201,-6786),(-6147,-6799),(-6114,-6788),(-6097,-6736),(-6051,-6691)]),
    'back_lot': (38, [(-5860,-6839),(-5903,-6765),(-5952,-6718),(-6012,-6694),(-6032,-6642)]),
    'windbreak': (16, [(-6093,-6567),(-6132,-6552),(-6177,-6528),(-6229,-6534)]),
    'creek_side': (44, [(-5855,-6507),(-6023,-6524),(-6055,-6494),(-6082,-6402),(-6072,-6320)]),
    'bottom': (32, [(-6887,-7322),(-6834,-7386),(-6710,-7369),(-6682,-7386)]),
    'slough': (22, [(-6832,-7498),(-6814,-7447),(-6768,-7434)]),
}


def corridor(coords, width):
    line = sh.LineString(coords)
    s = np.linspace(0.,line.length,int(line.length/5.)+2)
    xy = sh.get_coordinates(sh.line_interpolate_point(line,s))
    # A wet core with lobes of colonisation tapering into the open.
    spread = (.33+1.16*mosaic(xy,17.)+.36*mosaic(xy,6.))
    end = .42+.58*smooth(np.minimum(s,line.length-s)/(width*1.35))
    return sh.union_all(sh.buffer(sh.points(xy),width*spread*end)).simplify(.8)


def inside(area, q):
    sh.prepare(area)
    return sh.contains_xy(area, *q.T)


def sample(area, pitch, key):
    q, draw = scatter(area.bounds, pitch, key)
    mask = inside(area, q)
    return q[mask], draw[:,mask]


def community(plots, water):
    depth = [corridor(points, radius) for radius, points in REMNANTS.values()]
    channel = sh.union_all([water[k] for k in ('1','11')]).intersection(sh.box(-7050,-7540,-6790,-7310))
    wet = channel.buffer(27.).difference(channel.buffer(9.))
    return sh.union_all(depth+[wet, plots['GROVE'].buffer(8.), plots['H1W'].buffer(7.)]), wet


def union(table, keys):
    return sh.union_all([table[k] for k in keys.split()])


def clearance(plots, paths, nodes, sites, roads, fixtures, markers):
    beds = sh.union_all([sh.Point(d['x'],d['y']).buffer(d['radius']) for d in fixtures])
    extra = [sh.Point(roads[key][-1,1:3]*[1,-1]).buffer(19) for key in (19,63)]
    extra.append(land.CARRY.buffer(3.))
    for kind, x, south, _, tx, ty in markers:
        if kind in (4,5,6,7):
            extra.append(sh.Point(x,-south).buffer(2. if kind<=5 else .6))
        if kind in (8,9):
            # A gate has a post and wing, and the first leaf folds back.
            side = 1 if kind==8 else -1
            wing = np.array([x,-south])+np.array([-ty,-tx])*side*2.76
            leaf = np.array([x,-south])+np.array([tx,-ty])*(3. if kind==8 else 0.)
            extra.append(sh.LineString([wing,[x,-south],leaf]).buffer(.3))
    # The turnaround and all swept/stopping areas, including the pedestrian carry.
    extra.extend([land.reserves(paths,nodes,sites), beds, union(plots,'BEND POINT').buffer(.5)])
    for code, axis in roads.items():
        if code != 202:
            extra.append(sh.LineString(axis[:,1:3]*[1,-1]).buffer(7.5))
    no_root = sh.union_all(extra)
    # Protect views into both drives, across the farm work court and through
    # the paved junction. Short stems and grass need no crown setback.
    lane = sh.LineString(roads[202][:,1:3]*[1,-1])
    open_ground = [union(plots,'AGY AGP'), nodes['T'].buffer(42), nodes['FORK'].buffer(36)]
    for key, site in [('W','WEST_HOUSE'),('E','EAST_HOUSE'),('Y','HAY_BARN')]:
        s = lane.project(nodes[key])
        open_ground.append(sh.union_all([lane.interpolate(s-35),lane.interpolate(s+35),
                                          sites[site]]).convex_hull.buffer(6.))
    return no_root, sh.union_all(open_ground)


def plant(q, draw, kind, axis, stand=64):
    u, v, angle, habit, tone, species = draw
    # The resolver is deliberately small. A substitution changes only the art
    # code, not clearance, the trunk decision, random streams or identity.
    if kind in ('fringe','sapling'):
        h = (.74+1.35*habit) if kind=='fringe' else (2.4+2.25*habit)
        r = h*(.42+.22*tone)
        code = np.where(species < .49, 58, np.where(species < .82, 59, 60))
        stand = 65
    elif kind in ('seed','stubble'):
        r = .43+.78*tone
        h = (.25+.32*habit) if kind=='seed' else (.12+.18*habit)
        code = np.where(species<.74, 56, 57)
    else:
        h = (14.+9.*habit) if kind=='mature' else (7.+6.5*habit)
        r = h*(.30+.12*tone)
        code = np.where(species<.19,7,np.where(species<.59,1,3)) if kind=='mature' else 3
    rows = np.zeros(len(q),dtype=land.ROW)
    rows['x'], rows['y'] = (q*[1,-1]).T
    rows['code'], rows['stand'], rows['variant'] = code, stand, u*255
    rows['yaw'], rows['height'], rows['radius'] = angle*360, h, r
    rows['distance'] = axis.query(q)[0]
    rows['patch'] = (rows['x']%1000//125+8*(rows['y']%1000//125)).astype('u1')
    return rows

def grow(plots, paths, nodes, sites, roads, fixtures, wood, wet, old, markers):
    no_root, views = clearance(plots, paths, nodes, sites, roads, fixtures, markers)
    axis = cKDTree(np.vstack(list(roads.values()))[:,1:3]*[1,-1])
    houses = union(plots,'H1Y H2Y')
    route = sh.union_all([sh.LineString(roads[k][:,1:3]*[1,-1]) for k in (201,202,62,63)])
    working = union(paths,'C D IN_Y YARD_EXIT HAY_GATE')
    lawns = union(paths,'IN_W IN_E DRIVE_E DRIVE_W')
    field = union(plots,'BEND POINT AGP')
    strip = sh.union_all([route.buffer(26.), working.buffer(10.), lawns.buffer(15.),
                          field.boundary.buffer(6.),
                          land.CARRY.buffer(13.)])
    over = sh.union_all([wood.buffer(10.), strip])
    additions = {}
    # Author broad shade trees by use, retain every accepted trunk. Leave
    # crescents of open grass between these and the screen behind each home.
    shade = np.array([[-6144,-6927],[-6154,-6877],[-6128,-6880],[-6118,-6924],
                      [-6021,-6823],[-6011,-6884],[-5978,-6846],[-6078,-6559],
                      [-6104,-6645],[-6137,-6656]],float)
    cues = plant(shade,np.random.default_rng(74).random((6,len(shade))),'mature',axis)
    cues['code'] = 1
    cues['radius'] *= 1.13
    cues = cues[~land.blocked(cues,no_root) & ~inside(views,roots(cues))]
    additions['yard'] = cues
    # Small retained planting beds at porch corners, and a younger
    # ornamental grouping opposite the garage. Keep the central lawn clear.
    beds = []
    for name, offsets in [
            ('WEST_HOUSE',[(8.,14.),(14.,13.),(7.,-14.),(4.,-16.)]),
            ('EAST_HOUSE',[(-14.,-15.),(-9.,-16.),(-15.,17.)])]:
        for dx,dy in offsets:
            center = np.array(sites[name].coords[0])+[dx,dy]
            beds.append(sh.Point(center).buffer(3.1))
    q, draw = sample(sh.union_all(beds),1.38,'porch')
    garden = plant(q,draw,'fringe',axis)
    garden['height'] *= .71
    garden['radius'] *= 1.14
    additions['garden'] = garden[~land.blocked(garden,no_root)]
    stems = cKDTree(np.vstack([roots(old[old['code']<32]), roots(cues)]))
    for kind, pitch in [('mature',9.),('pioneer',6.),('sapling',4.8),('fringe',3.1),
                        ('seed',1.13),('stubble',1.09)]:
        blocks = []
        area = (wood if kind=='mature' else over) if kind not in ('seed','stubble') else strip
        # Independent envelope draws per island avoid a fine grid over the
        # county. Keep the draws stable even if connected components merge.
        for patch in sh.get_parts(area):
            q, draw = sample(patch, pitch, kind)
            u, v = draw[:2]
            broad = mosaic(q,14.,5.)
            fine = mosaic(q,4.,1.)
            d = axis.query(q)[0]
            deep = inside(wood, q)
            tangle = inside(wood.buffer(10.),q) & ~deep
            hay = inside(houses,q)
            part = inside(views,q)
            near = stems.query(q)[0]
            if kind in ('mature','pioneer'):
                mask = (deep | tangle) & ~part & ~hay & (d>10.)
                mask &= (near>5.) & (u < (.22+.87*broad if kind=='mature' else .025+.46*fine))
                ids = np.flatnonzero(mask)
                i,j = cKDTree(q[ids]).query_pairs(4.85,output_type='ndarray').T
                mask[ids[np.where(u[ids[i]]<u[ids[j]],i,j)]] = False
            elif kind in ('fringe','sapling'):
                band = deep*.84 + tangle*.48 + ((near<6.) & ~deep)*.18 + inside(wet,q)*.22
                # Where maintenance stopped at a driveway allow a few stools
                # to spread outside the copse, avoiding all property sightlines.
                band += ((d>10.) & (broad>.69))*.34
                if kind=='fringe':
                    band += inside(lawns.buffer(12.),q)*.48
                mask = ~part & ~hay & (near>1.35) & (d>7.)
                mask &= u < band*(.23+fine*.74+broad*.39)*(1.-.86*smooth((d-52.)/82.))
            else:
                mow = inside(lawns.buffer(7.8),q) | inside(working.buffer(5.2),q)
                seed = kind=='seed'
                mask = (near>1.2) & (u < (.1+.69*fine+.21*broad)*(1. if seed else .78))
                mask &= ~inside(plots['AGY'].buffer(-2.),q)
                mask &= ((broad+.64*fine>.59) & ~hay & ~mow & ~part if seed else
                         ((d<13.) | mow | inside(field.boundary.buffer(3.),q)) & (~hay | mow))
            rows = plant(q[mask],draw[:,mask],kind,axis)
            blocks.append(rows[~land.blocked(rows,no_root)])
        block = np.concatenate(blocks)
        additions[kind] = block
        if kind in ('mature','pioneer'):
            stems = cKDTree(np.vstack([stems.data,roots(block)]))
    return additions


def cover(plots, paths, roads, xyz, faces, tags, wood, wet, cues):
    xy = xyz[:,:2]*[1,-1]
    route = sh.union_all([sh.LineString(roads[k][:,1:3]*[1,-1]) for k in (201,202,62,63)])
    active = inside(sh.union_all([route.buffer(118),wood.buffer(18),*plots.values(),land.CARRY.buffer(35)]),xy)
    q = xy[active]
    fine, broad = mosaic(q,5.), mosaic(q,32.,5.)
    tone = np.tile([.097,.16,.036,.11],(len(q),1))

    def blend(alpha, target):
        tone[:] += alpha[:,None]*(target-tone)

    def fade(area, width, drift=0.):
        return smooth(1.-(sh.distance(sh.points(q),area)+drift)/width)

    blend(broad,[.268,.218,.056,.15])
    blend(fade(wood,11.,4.*fine),[.076,.097,.036,.57])
    blend(fade(wet,5.),[.059,.104,.045,.65])
    blend(fade(union(plots,'AGP'),4.),[.352,.253,.087,.16])
    blend(fade(plots['AGY'],5.),[.254,.175,.093,.68])
    for key, color in [('BEND',[.146,.167,.047,.15]),('POINT',[.091,.144,.041,.19])]:
        blend(fade(plots[key],4.),color)
    for key, yard, color in [('W','H1Y',[.043,.113,.026,.083]),('E','H2Y',[.048,.153,.027,.064])]:
        drive = union(paths,'IN_'+key+' DRIVE_'+key)
        mow = np.maximum(fade(plots[yard].buffer(-2.),8.,fine*2.),fade(drive.buffer(6.),4.))
        blend(mow,color)
        tone[:,:3] *= (1.+mow*.056*np.sin(q[:,1]*1.21+q[:,0]*.19))[:,None]
    if len(cues):
        blend(.58*smooth(1.-cKDTree(roots(cues)).query(q)[0]/8.),[.085,.064,.026,.64])
    blend(fade(union(paths,'C D HAY_GATE YARD_EXIT IN_Y DRIVE_Y'),4.4),[.325,.202,.092,.82])
    blend(fade(union(paths,'IN_E DRIVE_E IN_W DRIVE_W'),3.5),[.32,.245,.172,.87])
    blend(fade(land.CARRY,3.6),[.30,.21,.114,.84])
    tone[:,:3] *= (.67+.32*fine+.23*broad)[:,None]
    # R7's pad and private tracks have different roles but share the same
    # loose material. Deck offset is undefined on the tracks. Derive wear
    # from the true outside edge so the turn has no internal colour seam.
    loose = (tags[:,2]==2) & np.isin(tags[:,0],[202,0])
    gravel = np.unique(faces[loose])
    rim = np.intersect1d(gravel,faces[~loose])
    depth = cKDTree(xy[rim]).query(q)[0]
    blend(smooth(1.-depth/(.83+.86*fine)),[.166,.116,.062,.69])
    pixels = np.zeros((len(xy),4),'u1')
    pixels[active] = np.rint(np.clip(tone,0.,1.)*255)
    g = xy[gravel]
    wear = smooth(cKDTree(xy[rim]).query(g)[0]/1.4)
    bed = [.156,.102,.061]+wear[:,None]*np.array([.103,.084,.060])
    bed *= (.75+.31*mosaic(g,2.)+.20*mosaic(g,12.))[:,None]
    pixels[gravel,:3] = np.rint(bed*255)
    pixels[gravel,3] = 186
    stems = np.column_stack([cues['x'],cues['y']]).astype('<f4')
    return struct.pack('<8sII',b'LLCOVER2',len(xy),len(cues))+pixels.tobytes()+stems.tobytes()


def build(package, world, r7, out):
    manifest = json.loads((r7/'Surface.json').read_text())
    if manifest['case']!='revision' or not world.is_dir():
        raise ValueError('Expected R7 revision and Groundwork')
    for key, digest in manifest['sha256'].items():
        if land.digest((r7/key).read_bytes())!=digest:
            raise ValueError('Source drift '+key)
    roads, xyz, faces, tags = read(r7)
    plots, paths, nodes, sites, water, *_ = land.inputs(package,'revision')
    fixtures = details(paths,nodes,plots)
    wood, wet = community(plots,water)
    old = land.read_rows(r7/'Woods.bin')
    markers = np.loadtxt(r7/'FarmSites.txt')
    additions = grow(plots,paths,nodes,sites,roads,fixtures,wood,wet,old,markers)
    rows = np.concatenate([old,*additions.values()])
    report = dict(source=land.digest((r7/'Surface.json').read_bytes()), retained=len(old),
                  additions={k:len(v) for k,v in additions.items()}, details=len(fixtures))
    print(report,flush=True)
    kinds = {'brick':1,'painted':2,'timber':3,'bale':4}
    text = ''.join(f"{kinds[d['kind']]} {d['x']:.6f} {-d['y']:.6f} {-d['yaw']:.6f} {d['height']:.6f}\n"
                   for d in fixtures)
    def encode(obj):
        return (json.dumps(obj,sort_keys=True,indent=2,allow_nan=False)+'\n').encode()
    outputs = {'Woods.bin':land.pack(rows), 'Woodland.bin':struct.pack('<8sI',b'LLWOODS1',len(rows)),
               'Living.bin':cover(plots,paths,roads,xyz,faces,tags,wood,wet,additions['yard']),
               'RiverDetails.txt':text.encode(), 'RiverDetails.json':encode(fixtures),
               'RiverAudit.json':encode(report)}
    out.mkdir(parents=True,exist_ok=False)
    for key in manifest['sha256']:
        if key not in outputs:
            shutil.copyfile(r7/key,out/key)
    for key, data in outputs.items():
        (out/key).write_bytes(data)
        manifest['sha256'][key] = land.digest(data)
    manifest.update(trees=int((rows['code']<32).sum()), placements=len(rows))
    (out/'Surface.json').write_bytes(encode(manifest))


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('package','world','r7','out'):
        parser.add_argument(name,type=Path)
    build(**vars(parser.parse_args()))
