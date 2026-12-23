"""Boathouse vegetation overlay. Apply only to a fresh isolated copy of the C1 bake.

Plan geometry stays in east/north metres. Woods.bin stores east/south. This
pass changes placement inputs to both the renderer and its trunk colliders.
"""
from contextlib import closing
import hashlib
import json
from pathlib import Path
import sqlite3
import struct
import sys

import numpy as np
import shapely as sh

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from SaddleGap.woods import ROW, UNDER


LEGACY = ('F1079', 'F1085', 'F1097')
BUILDINGS = {'WEST_HOUSE': (14, 17), 'EAST_HOUSE': (12, 21), 'HAY_BARN': (15, 22)}
# Existing C1 turning apron. This vegetation reservation is never a road.
CARRY = sh.LineString([(-6870., -7425.), (-7025., -7425.)])
CONTROL = '7e3c3ec9aaddaaa2b737e5bfc6f45222d17a7e0da3b3ec60e7d5126eaa230877'


def digest(data):
    return hashlib.sha256(data).hexdigest()


def features(db, table, key, where=''):
    """Caller supplies only internal constant identifiers. Preserve geometry holes."""
    shapes = {}
    for name, blob in db.execute(f'SELECT {key},geom FROM {table} {where} ORDER BY {key}'):
        if name in shapes or not name or blob[:2] != b'GP':
            raise ValueError(f'Invalid or duplicate {table}/{name}')
        start = 8 + (0, 32, 48, 48, 64)[blob[3] >> 1 & 7]
        shape = sh.from_wkb(blob[start:])
        if shape.is_empty or not shape.is_valid:
            raise ValueError(f'Invalid shape {table}/{name}')
        shapes[name] = shape
    return shapes


def inputs(package, case):
    if case not in ('proposal', 'revision'):
        raise ValueError('Select one pilot snapshot')
    def source(name):
        return closing(sqlite3.connect((package / name).resolve().as_uri()+'?mode=ro', uri=True))

    with source('pilot/Boathouse.gpkg') as db:
        land = features(db, case+'_patches', 'patch_id')
        paths = features(db, case+'_links', 'link_id')
        nodes = features(db, case+'_nodes', 'node_id')
        sites = features(db, 'buildings', 'site_id')
        water = features(db, 'context_channels', 'water_id')
        roads = features(db, 'context_roads', 'part_id')
    with source('reference/Study-and-legacy.gpkg') as db:
        selection = f'WHERE plot_id IN {LEGACY}'
        fields, edges, gaps = (features(db, table, 'plot_id', selection)
                               for table in ('ref_fields', 'ref_field_edges', 'ref_field_gaps'))
        if set(fields) != set(LEGACY) or set(edges) != set(gaps) or len(edges) != 2:
            raise ValueError('Legacy replacement inventory changed')
    return land, paths, nodes, sites, water, roads, fields, edges, gaps


def pack(rows):
    return struct.pack('<8sI', b'SGWOODS1', len(rows)) + rows.tobytes()


def read_rows(path):
    data = path.read_bytes()
    magic, count = struct.unpack_from('<8sI', data)
    if magic != b'SGWOODS1' or 12 + count*ROW.itemsize != len(data):
        raise ValueError('Malformed vegetation cache')
    return np.frombuffer(data, dtype=ROW, offset=12)


def positions(rows):
    return sh.points(rows['x'].astype('f8'), -rows['y'].astype('f8'))


def reserves(paths, nodes, sites):
    area = [CARRY.buffer(2.)]
    for key, path in paths.items():
        # Reserve beyond the wearing surface for mirrors, forks and drainage.
        area.append(path.buffer(4.6 if key in ('A1','A2','A3','A4') else 3.5))
    area.extend([nodes['T'].buffer(12.), paths['A4'].interpolate(-18.).buffer(14.)])
    for key, node in nodes.items():
        if key.startswith(('STOP_', 'HAY_STOP', 'FARM_IN', 'GATE_', 'PASTURE_', 'FORK')):
            area.append(node.buffer(12.))
    for key, (width, depth) in BUILDINGS.items():
        x, y = sites[key].coords[0]
        area.append(sh.box(x-width/2, y-depth/2, x+width/2, y+depth/2).buffer(4))
    return sh.union_all(area)


def blocked(rows, reserve):
    # Half of the trunk and ground clutter, with additional room for the
    # renderer's stem tufts. High overhanging crowns do not block a carry.
    reach = np.where(rows['code'] < UNDER, 1.65, np.maximum(1.3*rows['radius'], 1.3))
    return sh.dwithin(positions(rows), reserve, reach)


def plant(land, paths, nodes, sites, roads, reserve, surviving):
    """Independent seeds keep later clearings from reseeding the surviving oaks."""
    approach = sh.union_all([paths[f'A{i}'] for i in range(1, 5)])
    trunk = surviving[surviving['code'] < UNDER]
    kept = sh.STRtree(positions(trunk))
    street = sh.union_all(list(roads.values()))
    candidates = []
    for key in ('H1W', 'GROVE'):
        grove = land[key].buffer(-1.5)
        a, b, c, d = grove.bounds
        rng = np.random.default_rng(821 if key == 'H1W' else 824)
        # Don't lay a tree line along a parcel edge. Thin irregular groups
        # around established stems and let small openings interrupt the break.
        stems = []
        for x, y in rng.uniform((a,b), (c,d), (600,2)):
            if not grove.contains(sh.Point(x,y)) or len(kept.query(sh.Point(x,y), 'dwithin', distance=6.)):
                continue
            if any((x-u)**2 + (y-v)**2 < 8.5**2 for u,v in stems):
                continue
            stems.append((x,y))
            candidates.append((x, -y, rng.uniform(12,23), rng.uniform(4.9,7.7),
                               rng.uniform(0,360), 0., rng.choice([1,1,2,5]), 4, rng.integers(256), 0))
            for _ in range(rng.integers(1,5)):
                u,v = rng.normal((x,y), 2.4)
                if grove.contains(sh.Point(u,v)):
                    candidates.append((u,-v,rng.uniform(.6,1.8),rng.uniform(.7,1.5),
                                       rng.uniform(0,360),0.,UNDER+6,4,rng.integers(256),0))
    # Younger stock behind the infill house. An incomplete cluster by the
    # weather side of the barn leaves the tractor entrance and return view open.
    for x, y, h in [(-5923,-6851,9),(-5919,-6861,7),(-5945,-6820,12),
                    (-6174,-6574,18),(-6163,-6569,15),(-6166,-6578,11)]:
        candidates.append((x,-y,h,.38*h,abs(x)%360,0.,3,4,h,0))
    # Keep the verge low. Leave the junction, gateways and turnaround bare.
    # Per-link seeds isolate the bend edit from the view beyond the hay barn.
    for i in range(1,5):
        lane = paths[f'A{i}']
        rng = np.random.default_rng(120+i)
        n = int(lane.length*2.2)
        stations = rng.uniform(0,lane.length,n)
        roots = sh.get_coordinates(sh.line_interpolate_point(lane, stations))
        delta = sh.get_coordinates(sh.line_interpolate_point(lane, stations+.2)) - roots
        normal = delta[:,::-1]*[1,-1]/np.linalg.norm(delta,axis=1)[:,None]
        roots += normal * (rng.choice([-1,1], n)*rng.uniform(5.7,9.7,n))[:,None]
        mown = sh.union_all([land[k] for k in ('H1Y','H2Y','AGY','AGP')])
        for x,y in roots:
            if mown.contains(sh.Point(x,y)):
                continue
            r = rng.uniform(.3,.74)
            candidates.append((x,-y,r*rng.uniform(.25,.55),r,rng.uniform(0,360),
                               0.,UNDER+18,5,rng.integers(256),0))
    new = np.array(candidates, dtype=ROW)
    points = positions(new)
    # The constructor switches to distant crowns above 45 m. Recompute
    # distance only inside that band, otherwise keep the stable C1 reference.
    d = sh.distance(points, approach)
    existing = sh.distance(points, street)
    new['distance'] = np.where(d <= 45., np.minimum(d, existing), existing)
    new['patch'] = ((new['x'] % 1000)//125 + 8*((new['y'] % 1000)//125)).astype('u1')
    return new[~blocked(new, reserve) & ~sh.dwithin(points, street, 7.)]


def transform(package, case, source):
    land, paths, nodes, sites, water, roads, fields, edges, gaps = inputs(package, case)
    reserve = reserves(paths,nodes,sites)
    previous = sh.union_all(list(fields.values()))
    # Include halo beyond the field footprints. Legacy lines, gaps and polygons
    # are read only as removal masks, never copied into the experimental layer.
    retired = sh.union_all([previous, *[e.buffer(6.) for e in edges.values()],
                            *[g.buffer(5.) for g in gaps.values()]])
    active = sh.union_all([land[k] for k in ('BEND','POINT','AGP','AGY','H1Y','H2Y')])
    sh.prepare(reserve)
    sh.prepare(retired)
    sh.prepare(active)
    old = positions(source)
    residue = sh.intersects(retired, old)
    remove = residue | sh.intersects(active, old) | blocked(source, reserve)
    keep = source[~remove].copy()
    axis = sh.union_all([paths[f'A{i}'] for i in range(1,5)])
    # Near a new road, detailed stems need physical trunk obstacles. Preserve
    # distant source cohorts and their density compensation outside this band.
    xy = positions(keep)
    near = sh.dwithin(xy, axis, 45.)
    distances = sh.distance(xy[near],axis)
    old_range = keep['distance'][near]
    promote = near & (keep['distance'] > 100.) & (keep['code'] < UNDER)
    keep['radius'][promote] *= np.sqrt(np.interp(keep['distance'][promote],
                                               [100.,230.,500.,1150.],[1.,.42,.14,.067]))
    keep['distance'][near] = np.minimum(old_range, distances)
    new = plant(land, paths, nodes, sites, roads, reserve, keep)
    rows = np.concatenate([keep,new])
    if blocked(rows,reserve).any() or sh.intersects(retired,positions(keep)).any():
        raise ValueError('Residual field or blocked route')
    if sh.intersects(sh.union_all([land['POINT'],land['BEND']]),positions(new)).any():
        raise ValueError('Crop working space obstructed')
    retired_edge = {k:round(float(v.length),2) for k,v in edges.items()}
    audit = dict(snapshot=case, trees=int(np.count_nonzero(rows['code']<UNDER)), placements=len(rows),
                 woods_sha256=digest(pack(rows)), removed=int(remove.sum()), added=len(new),
                 legacy={k:dict(area_m2=round(f.area,2), old_edge_m=retired_edge.get(k,0),
                                gap=k in gaps, retired_outside_new_parcels_m2=None)
                         for k,f in fields.items()},
                 old_stems_and_understory_removed=int(residue.sum()), old_retained_in_mask=0,
                 upgraded_range=int(np.count_nonzero(keep['distance'][near] < old_range)), carry_width_m=4, carry_length_m=CARRY.length,
                 tributary_11_intersection_EN=list(CARRY.intersection(water['11']).coords[0]),
                 removed_carry=int(blocked(source,CARRY.buffer(2.)).sum()), access_conflicts=0)
    with closing(sqlite3.connect((package/'pilot/Boathouse.gpkg').resolve().as_uri()+'?mode=ro',uri=True)) as db:
        parcels = sh.union_all(list(features(db, case+'_parcels','parcel_id').values()))
    for key, f in fields.items():
        audit['legacy'][key]['retired_outside_new_parcels_m2'] = round(f.difference(parcels).area,2)
    audit['protected'] = {}
    for name, area in [('river',water['1'].buffer(45.)), ('workshop',sh.Point(-5925,-7750).buffer(85.)),
                       ('GROVE',land['GROVE']), ('H1W',land['H1W'])]:
        region = rows[sh.intersects(area, positions(rows))]
        audit['protected'][name] = dict(count=len(region),sha256=digest(pack(region)))
    return rows,audit


def apply(package: Path, case: str, out: Path):
    """Only modify the pilot cache. Never consume a previously modified mask."""
    path = out/'Woods.bin'
    if (out.resolve() == (Path(__file__).resolve().parents[2]/'Saved/SaddleGap01/C1').resolve()
            or path.is_symlink() or path.stat().st_nlink != 1 or digest(path.read_bytes()) != CONTROL):
        raise ValueError('Expected an independent fresh copy of the accepted C1 Woods.bin')
    rows,audit = transform(package, case, read_rows(path))
    path.write_bytes(pack(rows))
    (out/'LandAudit.json').write_text(json.dumps(audit, indent=2, sort_keys=True)+'\n',encoding='utf-8')
    return audit
