"""Private Ranch 01 fit bake. Run with Map C's NumPy/SciPy/Shapely environment.

Site keys and adjustments in metres in the existing property frame, never
absolute transforms. All world coordinates are east/south/elevation in metres.
"""
import argparse
import json
from pathlib import Path
import zlib

import numpy as np
import shapely as sh

from living_power import World, crc, lc, left, unit
from test_living_power import decode, require


PILOT = (
    ('parish:-4520.0000:11347.0000', 'FC-HO-005', 'r01', (0., 3.7)),
    ('r2:OP2-1', 'FC-HO-007', 'r03', (.6, -6.7)),
    ('r2:OP2-2', 'FC-HO-002', 'r01', (0., -2.5)),
)


def reflected(a):
    """FBX import contract: -X faces road, Y reverses, Z up."""
    xyz = np.array(a, float) * [1., -1., 1.]
    return np.sort(xyz, axis=0) if xyz.ndim == 2 else xyz


def porch_depth(a):
    return 1.98 if a['porch'] > 5 else 1.28


def shapes(a):
    """Solid masses, posts and steps from Ranch15 plan rules, never a bay hull."""
    d, l, bay, s = a['d']/2, a['w']/2, a['pw'], a['sign']
    boxes = [[0., 0., 1.45, 2*d, 2*l, 2.9]]
    for room in a['rooms']:
        ext = room['ext']
        if ext:
            boxes.append([room['side']*(d+ext/2), s*room['x'], 1.45, ext, room['w'], 2.9])
    pc, e, width = a['pc'], a['entry'], a['porch']
    depth = porch_depth(a)
    f = -d-depth
    boxes.append([f+depth/2, s*pc, .19, depth, width, .38])
    for j in range(2):
        boxes.append([f-.346+.17*j, s*e, .095+.19*j, .7-.34*j, 1.94, .19])
        step = .13 if bay else .19
        boxes.append([0., s*(l+.494-.165*j), .38-step*(1.5-j), 1.51, .991-.33*j, step])
        boxes.append([f-.28, s*(e+(2*j-1)*.908), .67, .68, .074, .94])
    posts = [pc-width/2+.119, pc+width/2-.119]
    if width > 5:
        for y in (e-1.17, e+1.17):
            if min(abs(y-v) for v in posts) > 1.3:
                posts.append(y)
        posts.sort()
        for lo, hi in zip(posts, posts[1:]):
            if not lo < e < hi:
                boxes.append([f+.116, s*(lo+hi)/2, .87, .079, hi-lo, .71])
    for y in posts:
        boxes.append([f+.116, s*y, 1.565, .145, .145, 2.38])
        if a['index'] % 3:
            boxes.append([f+.116, s*y, .695, .318, .316, .63])
    if a['parking'] == 'Open bay':
        for x in (-d+.175, 0., d-.175):
            boxes.append([x, s*(l+bay-.145), 1.47, .078, .311, 2.7])
    elif bay:
        boxes.append([0., s*(l+bay/2), 1.51, 2*d, bay, 2.78])
    return np.asarray(boxes)


def patch(w, path, center, basis, a, drive, old, boxes):
    """Flare existing approach to slab and provide a walk to the bottom step."""
    local = (np.asarray(path)[:, :2]-center) @ basis.T
    x, y = drive[:2]
    court = local[-1]
    start = local[-16]
    parking = sh.LineString([start, court, (x-2.6, y), (x, y)]).buffer(1.75, cap_style='flat')
    flare = sh.Polygon([(x-3.6, y-1.75), (x, y-a['pw']/2), (x, y+a['pw']/2), (x-3.6, y+1.75)])
    end = (x-porch_depth(a)-.696, a['sign']*a['entry'])
    walk = sh.LineString([court, (min(court[0], end[0]-1.5), end[1]), end]).buffer(.63, cap_style='flat')
    occupied = sh.union_all(sh.box(*(boxes[:, :2]-boxes[:, 3:5]/2).T, *(boxes[:, :2]+boxes[:, 3:5]/2).T))
    apron = sh.union_all([parking, flare, walk]).difference(occupied)
    apron = sh.transform(apron, lambda v: v @ basis+center)
    old = old[np.linalg.norm(old.mean(1)-center, axis=1)<30]
    existing = sh.union_all(sh.polygons(old))
    require(apron.intersection(existing).area > 1., 'disconnected drive')
    apron = apron.difference(existing)
    # Same TIN clipping as living_county.py. No new grading or overlapping discs.
    faces, _ = w.near(apron.bounds)
    fragments = sh.intersection(sh.polygons(w.v[faces, :2]), apron)
    fill = sh.get_parts(sh.constrained_delaunay_triangles(fragments))
    pts = sh.get_coordinates(fill).reshape(-1, 4, 2)[:, :3]
    edge = pts[:, 1:] - pts[:, :1]
    area = edge[:, 0, 0]*edge[:, 1, 1] - edge[:, 0, 1]*edge[:, 1, 0]
    pts[area < 0] = pts[area < 0, ::-1]
    q = pts[abs(area) > 2.e-7]
    union = sh.union_all(sh.polygons(q))
    require(abs(union.area-apron.area)<.001 and abs(abs(area).sum()/2-union.area)<.001
            and union.intersection(existing).area<.001, 'missing or overlapping gravel')
    xy = q.reshape(-1, 2)
    triangles = np.column_stack([xy, w.height(xy)]).reshape(-1, 3, 3)
    mid = triangles.mean(1)
    err = abs(mid[:, 2]-w.height(mid[:, :2])).max()
    require(err < .025 and np.linalg.norm(xy-center, axis=1).max() < 29., 'off ground or too far')
    return triangles.reshape(-1, 9), {'patch_m2': union.area, 'z_error_m': err}


def fit(w, home, a, offset, old, power):
    uid = home['id']
    require(home['status']=='open' and len(home['path'])>=16, uid+' lacks an open approach')
    seed = lc.key(uid)
    p, = w.parts[(w.parts[:, 0] == 0) & (w.parts[:, 1] == seed)]
    t = unit(-p[4:6])
    basis = np.array([t, left(t)])
    center = p[2:4]+offset @ basis
    anchors = {k: reflected(v) for k, v in a['anchors_m'].items()}
    drive = anchors['drive']
    boxes = shapes(a)
    bounds = reflected(a['bounds'])
    bay = np.stack(np.meshgrid(np.linspace(drive[0], -drive[0], 25),
                               np.linspace(-a['pw']/2, a['pw']/2, 19)+drive[1]), -1).reshape(-1, 2)
    floor = w.height(bay @ basis+center)
    z = floor.max()+.005-drive[2]
    def world(v):
        return np.r_[v[:2] @ basis+center, z+v[2]]
    mast = world(anchors['service'])
    gravel, stats = patch(w, home['path'], center, basis, a, drive, old, boxes)
    node, edges = power
    pole = node['T'+str(seed)]
    sag, = [s for start, end, kind, s in edges if end == 'M'+str(seed) and kind == 1]
    require(pole[0]==1 and node['M'+str(seed)][0]==3, 'service endpoints')
    u = np.linspace(0., 1., 251)
    wire = pole[2:5]+[0., 0., 8.30]
    xyz = wire+(mast-wire)*u[:, None]
    xyz[:, 2] -= 4*sag*u*(1-u)
    trees = w.canopy[w.trees.query_ball_point(center, 80.)]
    xy = (trees[:, :2]-center) @ basis.T
    dist = np.linalg.norm(xy-np.clip(xy, bounds[0,:2], bounds[1,:2]), axis=1)
    g = np.stack(np.meshgrid(*[np.linspace(lo, hi, 32) for lo, hi in zip(*bounds[:, :2])]), -1)
    ground = w.height(g.reshape(-1, 2) @ basis+center)
    stats.update(bay_lip_max_m=z+drive[2]-floor.min(), buried_min_m=ground.min()-z,
                 buried_max_m=ground.max()-z, nearest_trunk_m=dist.min(),
                 nearest_crown_m=(dist-trees[:,3]).min(), wire_ground_m=(xyz[:,2]-w.height(xyz[:,:2])).min())
    require(stats['bay_lip_max_m']<.03 and 0.<stats['buried_min_m'] and stats['buried_max_m']<.19,
            uid+' terrain changed under step or parking slab')
    require(stats['nearest_crown_m']>0 and stats['wire_ground_m']>4.2, uid+' vegetation or drop conflict')
    name = a['id'].replace('-', '_')
    return dict(id=uid, seed=seed, asset=a['id'], revision=a['revision'],
                mesh=f"/Game/Ranch01/{name}_{a['revision']}/SM_{name}.SM_{name}",
                origin=p[2:4], center=np.r_[center,z], bounds=bounds, drive=world(drive),
                entry=world(anchors['front_threshold']), service=mast,
                slots=a['slots'], triangles=a['triangles'], boxes=boxes, skirt=[], gravel=gravel,
                stats=stats, station=home['station'], road=home['road'], forward=t)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ['roads', 'county', 'power', 'staged', 'out']:
        parser.add_argument(key, type=Path)
    args = parser.parse_args()
    approved = {Path(path).resolve() for path in json.loads(
        (args.out/'approved.json').read_text(encoding='utf-8-sig'))}
    w = World(args.roads, args.county)
    homes = {h['id']:h for h in json.loads((args.county/'Coverage.json').read_text())['homes']}
    power = decode(args.power.read_bytes(), crc(args.county/'County.txt'))
    old = np.fromfile(args.county/'Drive.bin','<f8').reshape(-1,3,3)[:,:,:2]
    sites = []
    for uid, asset, revision, offset in PILOT:
        folder = (args.staged/f'{asset}-{revision}').resolve()
        require(folder in approved, asset+' not in verified intake')
        a = json.loads((folder/'asset.json').read_text())
        require((a['id'],a['revision'],a['slots']) == (asset,revision,12), 'wrong delivery')
        site = fit(w, homes[uid], a, offset, old, power)
        print(uid,asset,site['center'],site['drive'],site['stats'],flush=True)
        sites.append(site)
    raw = json.dumps({'sites':sites},allow_nan=False,default=lambda x:x.tolist()).encode('ascii')
    (args.out/'Pilot.json').write_bytes(raw)
    (args.out/'Pilot.crc').write_bytes(str(zlib.crc32(raw)).encode('ascii'))


if __name__=='__main__':
    main()
