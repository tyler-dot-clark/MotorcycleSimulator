"""Bake a Map C gravel corridor. Requires QGIS Python (GDAL, NumPy, SciPy, Shapely).

The trial ends are complete existing cross sections. This tool intentionally rejects
junctions, deck openings and non-earth shoulders instead of flattening those cases.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import sys

import numpy as np
from scipy.spatial import cKDTree, Delaunay
import shapely as sh


def check(ok, detail):
    if not ok:
        raise ValueError(detail)


def read_axis(c, road):
    check(re.fullmatch(r'FC-\d+', road), 'Expected FC road ID')
    ds = c.ogr.Open(str(c.WORLD/'Roads.gpkg'))
    layer = ds.GetLayerByName('graded_lines')
    layer.SetAttributeFilter(f"road_id='{road}'")
    check(layer.GetFeatureCount() == 1, 'Unknown or duplicated road')
    f = layer.GetNextFeature()
    check(f['surface'] == 'Gravel' and f['shoulder'] == 'Earth', 'Expected gravel with earth margins')
    xyz = np.array(f.GetGeometryRef().GetPoints())
    tangent = np.gradient(xyz[:, :2], axis=0)
    tangent /= np.linalg.norm(tangent, axis=1)[:, None]
    return f['name'], np.column_stack((np.linspace(0., f['length_m'], len(xyz)), xyz, tangent))


def open_edges(tris):
    e = np.vstack((tris[:, :2], tris[:, 1:3], tris[:, [2, 0]]))

    def packed(edges):
        return (edges[:, 0].astype(np.int64) << 32) + edges[:, 1]

    keys = packed(e)
    check(len(np.unique(keys)) == len(keys), 'Repeated oriented edge')
    return e[~np.isin(packed(e[:, ::-1]), keys)]


def ring_order(edges):
    table = dict(edges.tolist())
    chain = [edges.min()]
    check(len(table) == len(edges), 'Branching outer breakline')
    for _ in range(len(edges)):
        chain.append(table.pop(chain[-1]))
    check(chain[0] == chain[-1] and not table, 'Expected one closed breakline')
    return np.array(chain[:-1])


def corridor(c, road, axis, first, last):
    # Reuse the global part indices. Cut only on complete existing stations.
    part = c.parts[road]
    offset = int(part['first_triangle'])
    faces = c.F[offset:offset+int(part['triangle_count'])]
    ids = np.unique(faces)
    station = cKDTree(axis[:, 1:3]).query(c.V[ids, :2])[1]
    mask = (station >= first) & (station <= last)
    selected, station_ids = ids[mask], station[mask]
    keep = np.isin(faces, selected).all(axis=1)
    lane = faces[keep]
    check(len(lane) == 4*(last-first) and np.all(np.bincount(station_ids-first, minlength=last-first+1) == 3),
          'Slice must start and end on regular three-vertex road sections')
    lane_ids = np.searchsorted(selected, lane)
    check(np.all(np.ptp(station_ids[lane_ids], axis=1) == 1), 'Skipped station or junction')

    # Each source verge segment has two rows. P shares its global ID with
    # the road. L and all four apron columns share (row, section) indices.
    idx, rows, nxt, water, materials = c.apron()
    owner = np.isin(idx, selected)
    links = np.flatnonzero(owner & owner[nxt])
    check(len(links) == 2*(last-first) and not water[links].any(), 'Unsupported shoulder gap or bridge')
    check(np.all(materials[links] == 1), 'Unexpected verge material')
    rings = np.flatnonzero(owner)
    check(len(rings) == 2*(last-first+1), 'Missing verge row')
    points = np.vstack((c.V[selected], rows[rings, 1:].reshape(-1, 3)))
    local = np.column_stack((np.searchsorted(selected, idx[rings]),
                             len(selected) + np.arange(len(rings)*5).reshape(-1, 5)))
    src = local[np.searchsorted(rings, links)]
    dst = local[np.searchsorted(rings, nxt[links])]
    check(np.array_equal(idx[links], selected[src[:, 0]]), 'Unwelded shoulder lip')
    strip = [np.column_stack((lane_ids, np.ones(len(lane), dtype=int)))]
    for j in range(5):
        for a, b, d in [(src[:, j], src[:, j+1], dst[:, j+1]), (src[:, j], dst[:, j+1], dst[:, j])]:
            strip.append(np.column_stack((a, b, d, np.full(len(a), 2 if j == 0 else 3))))
    tri = np.vstack(strip)
    boundary = ring_order(open_edges(tri[:, :3]))
    check(len(boundary) == 2*(last-first)+24, 'Unexpected perimeter')
    return points, tri, boundary, np.r_[station_ids, np.repeat(station_ids[local[:, 0]], 5)]


def ground_posts(axis, boundary, limits, horizon):
    # Nested local grids use the source's 1 m height posts right at the
    # apron, coarsening to 40 m silhouettes in the outer ring. Delaunay
    # connects different spacings with shared edges, never hanging vertices.
    tree = cKDTree(axis)
    lo = np.maximum(limits[0], np.floor((axis.min(axis=0)-horizon)/40)*40)
    hi = np.minimum(limits[1], np.ceil((axis.max(axis=0)+horizon)/40)*40)
    x, y = np.mgrid[lo[0]:hi[0]:40., lo[1]:hi[1]:40.]
    tiles = np.column_stack((x.ravel(), y.ravel()))
    result = []
    for step, distance, ratio in ((40, 650, 2), (20, 280, 2), (10, 105, 2), (5, 12, 5), (1, 0, 1)):
        near = tree.query(tiles+step/2, distance_upper_bound=distance + step*.71)[0]
        refine = np.isfinite(near) & (step > 1)
        for corner in ((0, 0), (0, 1), (1, 0), (1, 1)):
            result.append(tiles[~refine]+np.array(corner)*step)
        tiles = np.vstack([tiles[refine]+np.array([i, j])*(step//ratio)
                           for i in range(ratio) for j in range(ratio)])
    xy = np.unique(np.vstack(result), axis=0)
    footprint = sh.Polygon(boundary[:, :2])
    check(footprint.is_valid, 'Non-simple breakline')
    sh.prepare(footprint)
    xy = xy[~sh.contains_xy(footprint, xy[:, 0], xy[:, 1])]
    # Leave empty diametral discs at each boundary segment, so every B
    # edge is Delaunay. Test the complete edge set again after insertion.
    a = boundary[:, :2]
    b = np.roll(a, -1, axis=0)
    gap = cKDTree(a).query(xy, distance_upper_bound=.55)[0]
    close = cKDTree(xy).query_ball_point((a+b)/2, np.linalg.norm(b-a, axis=1)*.5001)
    gap[np.array([i for ids in close for i in ids], dtype=int)] = 0.
    return xy[gap >= .55], footprint, lo, hi


def elevations(ground, xy, limits):
    # Ground.cell includes each shared row. Only keep one cell at a time.
    offset = np.column_stack((xy[:, 0]-limits[0, 0], limits[1, 1]-xy[:, 1]))
    keys = np.minimum((limits[1]-limits[0])/1000-1, offset//1000).astype(int)
    heights = np.empty(len(xy))
    for r, col in np.unique(keys[:, ::-1], axis=0):
        mask = (keys[:, 0] == col) & (keys[:, 1] == r)
        local = offset[mask]-np.array([col, r])*1000
        h = ground.cell(f'{r:02}_{col:02}')
        i, j = np.minimum(local, 999).astype(int).T
        u, v = local.T-[i, j]
        heights[mask] = ((1-v)*((1-u)*h[j, i]+u*h[j, i+1]) + v*((1-u)*h[j+1, i]+u*h[j+1, i+1]))
    return heights


def stitch(c, axis, strip, faces, boundary, horizon, limits):
    ground = c.Ground()
    rim = strip[boundary]
    check(np.all((rim[:, :2] > limits[0]) & (rim[:, :2] < limits[1])), 'County exits require a separate cap')
    xy, polygon, lo, hi = ground_posts(axis, rim, limits, horizon)
    h = elevations(ground, np.vstack((xy, rim[:, :2])), limits)
    # Respect even submillimetre departures from bilinear ground at B.
    # Taper that residual across the next two metres, with neighboring
    # constraints sharing influence where the shoulders come close.
    delta = rim[:, 2]-h[len(xy):]
    proximity, ids = cKDTree(rim[:, :2]).query(xy, k=4, distance_upper_bound=2.)
    w = np.maximum(0., 1-proximity/2)
    correction = np.sum(w*np.r_[delta, 0.][ids], axis=1)/np.maximum(1.e-8, w.sum(axis=1))
    z = h[:len(xy)] + correction*w[:, 0]
    points = np.vstack((strip, np.column_stack((xy, z))))
    remap = np.r_[boundary, np.arange(len(strip), len(points))]
    cells = Delaunay(points[remap, :2]-lo).simplices
    tri = remap[cells]
    x, y = points[tri, :2].mean(axis=1).T
    tri = tri[~sh.contains_xy(polygon, x, y)]
    vectors = points[tri[:, 1:]] - points[tri[:, 0, None]]
    normals = np.cross(vectors[:, 0], vectors[:, 1])
    slope = np.linalg.norm(normals[:, :2], axis=1)/normals[:, 2]
    ground_faces = np.column_stack((tri, np.where(slope > .75, 4, 0)))
    merged = np.vstack((faces, ground_faces))
    outside = open_edges(merged[:, :3])
    outer = points[outside, :2]
    on_side = (outer == lo).all(axis=1) | (outer == hi).all(axis=1)
    check(on_side.any(axis=1).all(), 'Open interior edge')
    check(not np.isin(outside, boundary).any(), 'Unstitched bank')
    check(len(points)-len(merged)/2-len(outside)/2 == 1, 'Non-disk surface')
    return points, merged, lo, hi


def visits(route, limits):
    # Keep separate visits even if a hairpin crosses one boundary repeatedly.
    west, north = limits[0, 0], limits[1, 1]
    spans = []
    for a, b in zip(route[:-1], route[1:]):
        fractions = [0., 1.]
        for i, origin in ((1, west), (2, north)):
            line = ((max(a[i], b[i])-origin)//1000)*1000 + origin
            if min(a[i], b[i]) < line:
                fractions.append((line-a[i])/(b[i]-a[i]))
        cuts = sorted(set(fractions))
        for u, v in zip(cuts[:-1], cuts[1:]):
            x, y = a[1:3] + (b[1:3]-a[1:3])*(u+v)/2
            key = f'{int((north-y)//1000):02}_{int((x-west)//1000):02}'
            if not spans or spans[-1][0] != key:
                spans.append([key, a[0]+(b[0]-a[0])*u, 0.])
            spans[-1][2] = a[0]+(b[0]-a[0])*v
    return spans


def runs(c, road, start, end, kind):
    result = []
    for row in c.rows(c.REPORT/f'{kind}_runs.csv'):
        a, b = max(float(row['from_m']), start), min(float(row['to_m']), end)
        if row['road_id'] != road or a >= b:
            continue
        out = [row['side'], a, b, float(row['offset_m'])]
        if kind == 'bank':
            kinds = ['fill slope', 'retained fill', 'cut bank', 'rock face']
            out.extend([row['peak_delta_m'], kinds.index(row['treatment'])])
        else:
            check(row['treatment'] == 'timber rail', 'Unexpected rail type')
        result.append(out)
    return result


def grid(c):
    # county.Ground.cell returns a fixed 1001 x 1001 post lattice. Derive
    # the extent and dimensions from the package and verify its spacing.
    posts = np.array([[int(row['west_m']), int(row['north_m'])] for row in c.cells.values()])
    east, north = (np.unique(v) for v in posts.T)
    check(np.all(np.diff(east) == 1000) and np.all(np.diff(north) == 1000) and
          len(east)*len(north) == len(posts), 'Expected full kilometre grid')
    limits = np.array([[east[0], north[0]-1000], [east[-1]+1000, north[-1]]])
    return limits, [east[0], north[-1], len(east), len(north), 1000]


def ride_bounds(start, end, ride_start, ride_end):
    check(ride_start < ride_end and end-start > 6, 'Invalid ride window')
    lo, hi = start+3., end-3.
    a, b = max(ride_start, lo), min(ride_end, hi)
    if a >= b:  # Named defaults outside a different corridor
        a, b = lo, hi
    return [start, end, a, b]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--road', default='FC-0079')
    parser.add_argument('--start', type=float, default=2050.)
    parser.add_argument('--end', type=float, default=5450.)
    parser.add_argument('--ride-start', type=float, default=2400.)
    parser.add_argument('--ride-end', type=float, default=5000.)
    parser.add_argument('--horizon', type=float, default=2000.)
    args = parser.parse_args()
    sys.path.insert(0, str(args.source/'Build'))
    import county as c

    name, axis = read_axis(c, args.road)
    check(0 < args.start < args.end < axis[-1, 0] and args.horizon >= 50, 'Bad corridor bounds')
    first, last = (np.argmin(np.abs(axis[:, 0]-s)) for s in (args.start, args.end))
    check(first < last, 'Empty selection')
    start, end = axis[[first, last], 0]
    route = axis[first:last+1]
    limits, dimensions = grid(c)
    ride = ride_bounds(start, end, args.ride_start, args.ride_end)
    metadata = {'Limits': [ride], 'Grid': [dimensions], 'Route': [[args.road], [name]], 'Visits': visits(route, limits),
                'Rails': runs(c, args.road, start, end, 'rail'), 'Banks': runs(c, args.road, start, end, 'bank')}

    strip, faces, boundary, ids = corridor(c, args.road, axis, first, last)
    points, merged, lo, hi = stitch(c, route[:, 1:3], strip, faces, boundary, args.horizon, limits)
    check(np.isfinite(points).all(), 'Nonfinite vertex')
    vectors = points[merged[:, 1:3]] - points[merged[:, 0, None]]
    area = np.cross(vectors[:, 0], vectors[:, 1])[:, 2] * .5
    check(area.min() > 0 and abs(area.sum()-np.prod(hi-lo)) < 1.e-5, 'Bad coverage or winding')
    addresses = np.zeros((len(points), 2))
    addresses[:len(ids), 0] = axis[ids, 0]
    right = axis[ids][:, [5, 4]]*[1, -1]
    addresses[:len(ids), 1] = np.sum((strip[:, :2]-axis[ids, 1:3])*right, axis=1)

    # Map ENU metres to Unreal XY handedness. Keep positive mathematical
    # winding after Y reflection. The renderer chooses its own front face.
    axis[:, [2, 5]] *= -1
    points[:, 1] *= -1
    merged[:, [1, 2]] = merged[:, [2, 1]]
    out = args.output
    out.mkdir(exist_ok=True, parents=True)
    with (out/'Surface.bin').open('wb') as dest:
        dest.write(struct.pack('<8sIII', b'SADDLE01', len(axis), len(points), len(merged)))
        axis.astype('<f8').tofile(dest)
        points.astype('<f8').tofile(dest)
        merged.astype('<u4').tofile(dest)
    addresses.astype('<f8').tofile(out/'Address.bin')
    for key, rows in metadata.items():
        (out/(key+'.txt')).write_text(''.join(' '.join(map(str, row))+'\n' for row in rows), encoding='utf-8')
    summary = dict(road=args.road, stations=[int(first), int(last)], limits=[start, end],
                   vertices=len(points), triangles=len(merged), by_kind=np.bincount(merged[:, 3]).tolist(),
                   welded_edges=len(boundary), area_m2=area.sum(), minimum_area_m2=area.min(),
                   sha256=hashlib.sha256((out/'Surface.bin').read_bytes()).hexdigest())
    (out/'Surface.json').write_text(json.dumps(summary, indent=2)+'\n', encoding='ascii')
    print(json.dumps(summary))


if __name__ == '__main__':
    main()
