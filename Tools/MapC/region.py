"""Bake a connected Map C neighborhood from Groundwork, without any itinerary.

Run with the QGIS Python runtime. All distances are metres. Road tops and
verges are indexed by the original shared global vertices until the regional
selection is complete. Cell ownership is a runtime concern.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys

import numpy as np
from scipy.spatial import cKDTree, Delaunay
import shapely as sh

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from SaddleGap import bake, woods
from SaddleGap.bake import check


# Material codes used by the regional loader. Raw/narrow strips have a dirt finish.
SURFACE = {'Asphalt': 1, 'Gravel': 2, 'Dirt': 3, 'Chip seal': 4}
VERGE = np.array([3, 3, 3, 5, 2, 1])
LANE, SHOULDER, APRON, BANK, PATCH, YARD = range(1, 7)


def source_lines(c):
    roads = {}
    db = c.ogr.Open(str(c.WORLD / 'Roads.gpkg'))
    for f in db.GetLayerByName('graded_lines'):
        road = int(f['road_id'][3:])
        xyz = np.array(f.geometry().GetPoints())
        tangents = np.gradient(xyz[:, :2], axis=0)
        tangents /= np.linalg.norm(tangents, axis=1)[:, None]
        roads[road] = dict(name=f['name'], width=f['width_m'], margin=f['margin_m'],
                           material=SURFACE[f['surface']], key=f['road_id'],
                           axis=np.column_stack([np.linspace(0., f['length_m'], len(xyz)), xyz, tangents]),
                           nodes=(int(f['from_node'][1:]), int(f['to_node'][1:])))
    return roads


def select_network(c, spec):
    """Discover all intersections and complete mouths at once, even on parallel roads."""
    roads = source_lines(c)
    adjacency = {}
    for k, r in roads.items():
        for n in r['nodes']:
            adjacency.setdefault(n, []).append(k)
    wanted = spec['roads']
    check(wanted and len(set(wanted)) == len(wanted), 'Select unique complete roads')
    check(spec['stubs_m'] >= 30, 'Closures require a complete section at least 30 m from a node')
    check(spec['horizon_m'] >= 160., 'Insufficient terrain margin')
    nodes = {n for k in wanted for n in roads[k]['nodes']}
    patches, details = {}, []
    for node in sorted(nodes):
        if len(adjacency[node]) < 2:
            continue
        # Equal sets of road IDs can meet twice. Compare the actual mouth positions.
        candidates = []
        for p, part in c.parts.items():
            if p.startswith('J') and set(map(lambda s: int(s[3:]), part['road_ids'].split())) == set(adjacency[node]):
                candidates.append(p)
        any_road = roads[adjacency[node][0]]
        pos = any_road['axis'][-any_road['nodes'].index(node), 1:4]
        check(candidates, f'No patch for node {node}')
        match = min(candidates, key=lambda p: np.min(np.linalg.norm(c.part_geometry(p)[0]-pos, axis=1)))
        check(match not in patches.values(), f'Patch reused at node {node}')
        patches[node] = match
        details.append([int(match[1:]), pos[0], -pos[1], pos[2]])
    extras = sorted({k for n in nodes for k in adjacency[n]} - set(wanted))
    meta = dict(Roads=[], Ends=[], Closures=[], Junctions=details, Pads=[], Rails=[], Banks=[])
    begin = 0.
    offset = 0
    region = {}
    for k in wanted+extras:
        r = roads[k]
        full = axis = r['axis']
        n1, n2 = r['nodes']
        check(n1 in nodes or n2 in nodes, 'Orphan road')
        # Stubs end on a complete source section, not on a terrain-cell cut.
        if n1 not in nodes or n2 not in nodes:
            count = max(2, round(spec['stubs_m']/axis[1, 0]))
            check(count + 50 < len(axis), f"Extend the region through short road {r['key']}")
            axis = (axis[:count+1] if n1 in nodes else axis[-count-1:]).copy()
            sign = 1 if n1 in nodes else -1
            s, x, y, z, tx, ty = axis[-10 if sign > 0 else 9]
            meta['Closures'].append([x, -y, z, tx*sign, -ty*sign, r['width']+2*r['margin']])
        lo, hi = axis[[0, -1], 0]
        end = begin+hi-lo
        axis[:, 0] += begin-lo
        r.update(full=full, axis=axis, lo=lo, hi=hi, begin=begin, end=end)
        region[k] = r
        meta['Roads'].append([k, offset, len(axis), begin, end, hi-lo, r['width']/2, r['name']])
        meta['Ends'].append([k, n1, n2, *[int(patches.get(n, 'J0')[1:]) for n in (n1, n2)]])
        offset += len(axis)
        begin = end + 10.
    for pad in spec['pads']:
        n = pad['node']
        check(10. <= pad['radius_m'] <= 20., 'Yard radius outside tested design interval')
        check(n in nodes and len(adjacency[n]) == 1, 'Yard pad requires an open end')
        k, = adjacency[n]
        r = region[k]
        i = r['nodes'].index(n)
        _, x, y, z, tx, ty = r['axis'][-i]
        sign = 2*i-1
        meta['Pads'].append([k, x, -y, z, tx*sign, -ty*sign, pad['radius_m']])
    spawn = region[spec['spawn']['road']]
    entry = spawn['end']-spec['spawn']['before_end_m']
    check(spawn['begin']+5. < entry < spawn['end']-15., 'Unsafe spawn interval')
    meta['Route'] = [['MapC01'], [spawn['name']]]
    meta['Limits'] = [[0., end, entry, entry+10.]]
    return region, patches, meta


def part(c, name):
    info = c.parts[name]
    k = int(info['first_triangle'])
    return c.F[k:k+int(info['triangle_count'])]


def address(axis, xyz):
    """Prefer the nearest finite chord. Shared lane ends retain the road's exact address."""
    t = cKDTree(axis[:, 1:3]).query(xyz[:, :2])[1]
    best = np.full(len(t), np.inf)
    result = np.empty((len(t), 2))
    for j in np.clip([t-1, t], 0, len(axis)-2):
        delta = axis[j+1, :3]-axis[j, :3]
        rel = xyz[:, :2]-axis[j, 1:3]
        frac = np.clip((rel*delta[:, 1:]).sum(1)/np.square(delta[:, 1:]).sum(1), 0., 1.)
        dist = np.linalg.norm(rel-frac[:, None]*delta[:, 1:], axis=1)
        tangent = axis[j, 4:]+frac[:, None]*(axis[j+1, 4:]-axis[j, 4:])
        side = np.sign(rel[:, 0]*tangent[:, 1]-rel[:, 1]*tangent[:, 0])
        update = dist < best
        result[update, 0] = (axis[j, 0]+frac*delta[:, 0])[update]
        result[update, 1] = (dist*side)[update]
        best[update] = dist[update]
    return result


def corridor(c, roads, patches):
    faces, tags = [], []
    addr = np.full((len(c.V), 2), np.nan)
    for k, road in roads.items():
        tri = part(c, road['key'])
        ids = np.unique(tri)
        # Clip on a full station, only after reading all referenced junction vertices.
        a = road['axis']
        if len(road['full']) != len(a):
            full = road['full']
            station = full[cKDTree(full[:, 1:3]).query(c.V[ids, :2])[1], 0]
            keep = (station >= road['lo']) & (station <= road['hi'])
            tri = tri[np.isin(tri, ids[keep]).all(axis=1)]
            ids = np.unique(tri)
        check(len(tri), f"Empty road {k}")
        addr[ids] = address(a, c.V[ids])
        faces.append(tri)
        tags.append(np.tile([k, 0, road['material'], LANE], (len(tri), 1)))
    for patch in patches.values():
        tri = part(c, patch)
        ids = np.unique(tri)
        approaches = [roads[int(key[3:])] for key in c.parts[patch]['road_ids'].split()]
        axis = np.vstack([r['axis'] for r in approaches])
        tags_for_axis = np.concatenate([np.full(len(r['axis']), r['material']) for r in approaches])
        centers = c.V[tri, :2].mean(axis=1)
        mats = tags_for_axis[cKDTree(axis[:, 1:3]).query(centers)[1]]
        faces.append(tri)
        tags.append(np.column_stack((np.zeros(len(tri), int), np.full(len(tri), int(patch[1:])),
                                     mats, np.full(len(tri), PATCH))))
        # Junction-only vertices carry a fallback address. Runtime keeps the last road.
        free = ids[np.isnan(addr[ids, 0])]
        for v in free:
            nearest = min(approaches, key=lambda r: np.min(np.linalg.norm(r['axis'][:, 1:3]-c.V[v, :2], axis=1)))
            addr[v] = address(nearest['axis'], c.V[v:v+1])[0]
    travel = np.vstack(faces)
    ids = np.unique(travel)
    lip, points, nxt, water, material = c.apron()
    # Only extrude authored verge edges still attached to a selected triangle.
    owner = np.isin(lip, ids)
    links = np.flatnonzero(owner & owner[nxt])
    check(not np.any(water[links]), 'Bridge opening requires deck treatment before inclusion')
    rings = np.unique(np.r_[links, nxt[links]])
    strip = np.vstack([c.V[ids], points[rings, 1:].reshape(-1, 3)])
    local = np.column_stack([np.searchsorted(ids, lip[rings]),
                             len(ids)+np.arange(len(rings)*5).reshape(-1, 5)])
    src = local[np.searchsorted(rings, links)]
    dst = local[np.searchsorted(rings, nxt[links])]
    faces = [np.searchsorted(ids, travel)]
    check(all(0 < k <= 255 for k in roads), 'Legacy verge requires byte-sized source IDs')
    verge = np.fromfile(c.ROAD/'verge.bin', dtype='u1').reshape(-1, 44)
    road = verge[links, 10]
    parts = verge[:, 8:10].copy().view('<u2').ravel()[links]
    junction = np.array([int(n[1:]) if n.startswith('J') else 0 for n in c.parts])[parts]
    for j in range(5):
        for a, b, z in [(src[:, j], src[:, j+1], dst[:, j+1]), (src[:, j], dst[:, j+1], dst[:, j])]:
            faces.append(np.column_stack((a, b, z)))
            tags.append(np.column_stack([road, junction, VERGE[material[links]] if j==0 else np.zeros(len(a), int),
                                         np.full(len(a), SHOULDER if j==0 else APRON)]))
    width = np.linalg.norm(points[rings, 1:, :2]-points[rings, :1, :2], axis=2)
    extra = np.repeat(addr[lip[rings]], 5, axis=0)
    extra[:, 1] += np.sign(extra[:, 1])*width.ravel()
    return strip, np.vstack(faces), np.vstack(tags), np.vstack([addr[ids], extra])


def footprint(vertices, faces):
    """One connected block with as many enclosed ground islands as necessary."""
    edges = bake.open_edges(faces)
    nxt = dict(edges.tolist())
    check(len(nxt) == len(edges), 'Branching perimeter')
    rings = []
    while nxt:
        start = next(iter(nxt))
        ring = [start]
        while True:
            v = nxt.pop(ring[-1])
            if v == start:
                break
            ring.append(v)
        rings.append(sh.LinearRing(vertices[ring, :2]))
    outer = [r for r in rings if r.is_ccw]
    check(len(outer) == 1, 'A selection must be connected')
    polygon = sh.Polygon(outer[0], [r for r in rings if not r.is_ccw])
    check(polygon.is_valid, sh.is_valid_reason(polygon))
    return polygon, edges


def ground_points(xy, polygon, edges, strip):
    """Adaptive terrain posts down to 1 m. Protect diametral discs along breaklines."""
    sh.prepare(polygon)
    xy = xy[~sh.contains_xy(polygon, xy[:, 0], xy[:, 1])]
    a, b = strip[edges, :2].transpose(1, 0, 2)
    close = cKDTree(xy).query_ball_point((a+b)/2, np.linalg.norm(a-b, axis=1)*.5001)
    keep = cKDTree(a).query(xy, distance_upper_bound=.55)[0] >= .55
    keep[np.array([i for ids in close for i in ids], dtype=int)] = False
    return xy[keep]


def adaptive_grid(axis, limits, horizon):
    tree = cKDTree(axis)
    lo = np.maximum(limits[0], np.floor((axis.min(axis=0)-horizon)/40)*40)
    hi = np.minimum(limits[1], np.ceil((axis.max(axis=0)+horizon)/40)*40)
    x, y = np.mgrid[lo[0]:hi[0]:40., lo[1]:hi[1]:40.]
    tiles = np.column_stack((x.ravel(), y.ravel()))
    result = []
    for step, distance, ratio in ((40, 650, 2), (20, 280, 2), (10, 105, 2), (5, 18, 5), (1, 0, 1)):
        near = tree.query(tiles+step/2, distance_upper_bound=distance + step*.71)[0]
        refine = np.isfinite(near) & (step > 1)
        for corner in ((0, 0), (0, 1), (1, 0), (1, 1)):
            result.append(tiles[~refine]+np.array(corner)*step)
        tiles = np.vstack([tiles[refine]+np.array([i, j])*(step//ratio)
                           for i in range(ratio) for j in range(ratio)])
    return np.unique(np.vstack(result), axis=0), lo, hi


def recover_constraints(points, tri, polygon, edges, lo, hi):
    """Resolve non-Delaunay corner samples by retriangulating tiny cavities.

    Closely spaced inner edges at the tip of a junction can violate the
    empty-circle rule even after filtering terrain samples. Do not move a
    breakline or split an imported edge. Remove crossing triangles locally,
    polygonize the newly exposed segments and constrain each remaining gap.
    """
    a, b = np.sort(edges, axis=1).T
    all_pairs = np.sort(np.vstack([tri[:, :2], tri[:, 1:], tri[:, [2, 0]]]), axis=1)
    missing = ~np.isin((a.astype('i8')<<32)+b, (all_pairs[:, 0].astype('i8')<<32)+all_pairs[:, 1])
    if np.any(missing):
        # The selected grids have maximum step 40 m. Check nearby triangles exactly.
        m = edges[missing]
        seg = sh.linestrings(points[m, :2])
        bounds = sh.STRtree(seg)
        centers = points[tri, :2].mean(axis=1)
        near = cKDTree(points[m.ravel(), :2]).query(centers, distance_upper_bound=80.)[0]
        candidates = np.flatnonzero(np.isfinite(near))
        shapes = sh.polygons(points[tri[candidates], :2])
        bad, _ = bounds.query(shapes, predicate='intersects')
        tri = np.delete(tri, np.unique(candidates[bad]), axis=0)
        open_tri = bake.open_edges(tri)
        open_keys = np.sort(open_tri, axis=1)
        keys, counts = np.unique(np.vstack([open_keys, np.column_stack((a,b))]), axis=0, return_counts=True)
        boundary = keys[counts == 1]
        coords = points[boundary, :2]
        border = ((coords == lo).all(1) | (coords == hi).all(1)).any(1)
        gaps = sh.get_parts(sh.polygonize(sh.linestrings(coords[~border])))
        lookup = {tuple(points[i,:2]): i for i in np.unique(boundary)}
        extra = []
        for gap in gaps:
            if polygon.contains(gap.representative_point()):
                continue
            for face in sh.get_parts(sh.constrained_delaunay_triangles(gap)):
                extra.append([lookup[tuple(pt)] for pt in sh.orient_polygons(face).exterior.coords[:-1]])
        check(len(extra), 'Unresolved local cavity')
        tri = np.vstack([tri, extra])
    return tri


def local_refinement(xy, reference, prior=None):
    """Keep the reference diagonal on unchanged squares, including site pads.

    Qhull can flip distant coplanar cells after even one post is added.
    Mark old/new common edges as barriers. Replace only the connected
    cavities containing new vertices, bounded by the same directed rim.
    """
    from scipy.sparse import csr_matrix
    from scipy.sparse.csgraph import connected_components
    distance,ids=cKDTree(xy).query(reference)
    removed=distance!=0.
    if prior is None:
        check(not removed.any(), 'Refinement removed a base sample')
        prior=Delaunay(reference).simplices
    # Breakline posts can replace nearby terrain samples inside a cavity.
    # Give displaced vertices temporary, disjoint keys for the rim test.
    ids[removed]=len(xy)+np.arange(removed.sum())
    base=ids[prior]
    full=Delaunay(xy).simplices
    inserted=np.ones(len(xy),bool)
    inserted[ids[~removed]]=False

    def sides(f):
        a=f.astype('int64')
        b=np.roll(a,-1,axis=1)
        return ((a<<32)+b).ravel(), ((b<<32)+a).ravel()

    def components(side,reverse,common):
        # Traverse only edges interior to the changed triangulation.
        keep=np.flatnonzero(~common)
        ordered=keep[np.argsort(side[keep])]
        paired=ordered[np.searchsorted(side[ordered],reverse[keep])]
        check(np.array_equal(side[paired],reverse[keep]),'Mismatched triangulation limits')
        n=len(side)//3
        matrix=csr_matrix((np.ones(len(keep),bool),(keep//3,paired//3)),shape=(n,n))
        return connected_components(matrix,directed=False)[1]

    before,back=sides(base)
    after,rev=sides(full)
    shared=np.intersect1d(before,after,assume_unique=True,return_indices=True)
    old_mask=np.zeros(len(before),bool)
    new_mask=np.zeros(len(after),bool)
    old_mask[shared[1]]=True
    new_mask[shared[2]]=True
    new_group=components(after,rev,new_mask)
    old_group=components(before,back,old_mask)
    take=np.isin(new_group,new_group[inserted[full].any(1)])
    cut=old_group[shared[1][take[shared[2]//3]]//3]
    remove=np.isin(old_group,cut)
    check(np.array_equal(remove[shared[1]//3],take[shared[2]//3]),'Cavity rim mismatch')
    check(np.all(base[~remove]<len(xy)), 'Displaced vertex outside refinement cavity')
    return np.vstack([base[~remove],full[take]])


def stitch(c, axis, strip, faces, tags, horizon, limits, pads, extra_posts=None, breaklines=()):
    polygon, edges = footprint(strip, faces)
    check(np.all((strip[:, :2] > limits[0]) & (strip[:, :2] < limits[1])), 'Uncapped county exit')
    grid, lo, hi = adaptive_grid(axis, limits, horizon)
    if extra_posts is not None:
        initial=ground_points(grid,polygon,edges,strip)
        check(((extra_posts > lo) & (extra_posts < hi)).all(), 'Detail outside regional horizon')
        grid = np.unique(np.vstack([grid, extra_posts]), axis=0)
    xy = ground_points(grid, polygon, edges, strip)
    rim = strip[edges[:, 0]]
    if breaklines:
        check(extra_posts is not None, 'Breakline requires detail grid')
        reference=np.vstack([rim[:, :2],xy])-lo
        prior=local_refinement(reference,np.vstack([rim[:, :2],initial])-lo)
        # Keep each diametral disc clear to force the new edges in Delaunay.
        # Also leave space at endpoints to avoid slivers beside the line.
        for line in breaklines:
            spacing=np.linalg.norm(np.diff(line,axis=0),axis=1)
            check(spacing.min()>0., 'Duplicate breakline vertex')
            keep=cKDTree(line).query(xy)[0] > .8*spacing.max()
            xy=xy[keep]
        xy=np.vstack([xy,*breaklines])
    h = bake.elevations(c.Ground(), np.vstack((xy, rim[:, :2])), limits)
    delta = rim[:, 2]-h[len(xy):]
    proximity, ids = cKDTree(rim[:, :2]).query(xy, k=4, distance_upper_bound=2.)
    w = np.maximum(0., 1-proximity/2)
    correction = np.sum(w*np.r_[delta, 0.][ids], axis=1)/np.maximum(1.e-8, w.sum(axis=1))
    z = h[:len(xy)] + correction*w[:, 0]
    points = np.vstack([strip, np.column_stack((xy, z))])
    remap = np.r_[edges[:, 0], np.arange(len(strip), len(points))]
    samples = points[remap, :2]-lo
    if breaklines:
        tri = remap[local_refinement(samples,reference,prior)]
    elif extra_posts is None:
        tri = remap[Delaunay(samples).simplices]
    else:
        tri = remap[local_refinement(samples,np.vstack([rim[:, :2],initial])-lo)]
    x, y = points[tri, :2].mean(axis=1).T
    tri = tri[~sh.contains_xy(polygon, x, y)]
    tri = recover_constraints(points, tri, polygon, edges, lo, hi)
    joined = np.vstack([faces, tri])
    outside = bake.open_edges(joined)
    border = points[outside, :2]
    check(((border == lo).all(1) | (border == hi).all(1)).any(1).all(), 'Open interior edge')
    check(len(points)-len(joined)/2-len(outside)/2 == 1, 'Unexpected surface topology')
    protected = np.unique(faces[tags[:,3] != APRON])
    for k, x, y, z, tx, ty, radius in pads:
        # Local gravel turning space replaces the old embankment past L.
        # Extrapolate the final driveway grade, draining gently outwards.
        # Never disturb source road tops, P-L strips or junctions.
        relative = points[:, :2]-[x,-y]
        distance = np.linalg.norm(relative, axis=1)
        along = relative @ [tx, -ty]
        approach = (distance < radius) & (along < -.75*radius)
        sample = strip[np.unique(faces[(tags[:,0]==k) & (tags[:,3]==LANE)])]
        q = sample[:, :2]-[x,-y]
        i = np.argmin(np.linalg.norm(q+np.array([tx,-ty])*radius, axis=1))
        grade = (sample[i,2]-z)/(q[i] @ [tx,-ty])
        check(np.any(approach) and abs(grade)<.08, 'Unsuitable yard approach')
        taper = np.clip((radius+12.-distance)/10., 0., 1.)
        taper[protected] = 0.
        lateral = np.maximum(0., np.abs(relative @ [ty,tx])-2.)
        target = z+along*grade-.008-.008*np.hypot(lateral, np.maximum(along,0.))
        points[:,2] += (target-points[:,2])*taper*taper*(3.-2.*taper)
    vectors = points[joined[:, 1:]] - points[joined[:, 0, None]]
    normals = np.cross(vectors[:, 0], vectors[:, 1])
    area = normals[:, 2]*.5
    check(area.min() > 0 and abs(area.sum()-np.prod(hi-lo)) < 1.e-5, 'Bad coverage or winding')
    slope = np.linalg.norm(normals[:, :2], axis=1)/normals[:, 2]
    result = np.vstack([tags, np.zeros((len(tri), 4), int)])
    result[len(tags):, 3] = np.where(slope[len(tags):] > .75, BANK, 0)
    for k, x, y, _, _, _, radius in pads:
        inside = np.linalg.norm(points[joined, :2].mean(axis=1) - [x,-y], axis=1) < radius
        yard = inside & np.isin(result[:, 3], [0, APRON, BANK])
        result[yard] = [k, 0, 2, YARD]
        print('Turning pad', k, 'triangles', yard.sum(), 'slope p95, max', np.percentile(slope[yard],[95,100]))
    summary = dict(vertices=len(points), triangles=len(joined), rim=len(edges), rings=1+len(polygon.interiors),
                   area_m2=float(area.sum()), minimum_area_m2=float(area.min()), max_slope=float(slope.max()),
                   by_role=np.bincount(result[:, 3]).tolist(), by_material=np.bincount(result[:, 2]).tolist())
    return points, joined, result, summary

def channel(c, spec, axis):
    if not spec.get('river_id'):
        return []
    db = c.ogr.Open(str(c.WORLD / 'water.gpkg'))
    reach = next(f for f in db.GetLayerByName('channels') if f['water_id']==spec['river_id'])
    xyz = np.array(reach.geometry().GetPoints())
    keep = cKDTree(axis).query(xyz[:, :2])[0] < spec['horizon_m']-50.
    ids = np.flatnonzero(keep)
    check(len(ids) > 1 and np.all(np.diff(ids)==1), 'Expected one continuous river reach')
    return np.column_stack([xyz[ids]*[1,-1,1], np.full(len(ids), reach['wet_half_width_m'])])


def vegetation(c, axes, meta, points, faces, tags, horizon, out):
    # Reuse the R07 density and species sampler. Cull on exact pavement and
    # lip, instead of assuming that every road has one constant width.
    tree = cKDTree(axes)
    ground = c.Ground()
    blocks = []
    asphalt = faces[np.isin(tags[:, 3], [LANE, PATCH, SHOULDER])]
    ring, _ = footprint(points, asphalt)
    sh.prepare(ring)
    line = ring.boundary
    for key in sorted(c.cells):
        records = list(woods.bake_cell(c, ground, key, tree, 1.7, min(1300., horizon-75.)))
        if not records:
            continue
        block = np.concatenate(records)
        x, y = block['x'].astype('f8'), block['y'].astype('f8')
        keep = ~sh.contains_xy(ring, x, -y)
        near = block['distance'] < 30.
        gap = sh.distance(sh.points(x[near], -y[near]), line)
        shrub = np.where(np.isin(block['code'][near]-woods.UNDER, [1,11,12,18,21,23]), .6, 1.)
        keep[near] &= gap > np.where(block['code'][near] < woods.UNDER, .55, shrub*block['radius'][near]+.08)
        for _, px, py, _, _, _, radius in meta['Pads']:
            keep &= (x-px)**2+(y-py)**2 > (radius+17.)**2
        for px, py, _, _, _, width in meta['Closures']:
            keep &= (x-px)**2+(y-py)**2 > (width*.5+2.)**2
        blocks.append(np.sort(block[keep], order=['patch','code']))
    rows = np.concatenate(blocks)
    payload = struct.pack('<8sI', b'SGWOODS1', len(rows)) + rows.tobytes()
    (out/'Woods.bin').write_bytes(payload)
    return dict(trees=int((rows['code'] < woods.UNDER).sum()), placements=len(rows))


def export(out, meta, axis, points, faces, tags, addr):
    check(np.isfinite(points).all() and np.isfinite(addr).all(), 'Nonfinite regional geometry')
    kind = tags[:, 3].copy()
    kind[kind==PATCH] = LANE
    kind[kind==YARD] = SHOULDER
    # UE convention on disk: metres East/South/Up, positive geometric Z.
    axis = axis.copy()
    axis[:, [2, 5]] *= -1.
    with (out/'Surface.bin').open('wb') as dest:
        dest.write(struct.pack('<8sIII', b'SADDLE01', len(axis), len(points), len(faces)))
        axis.astype('<f8').tofile(dest)
        (points*[1,-1,1]).astype('<f8').tofile(dest)
        np.column_stack([faces[:, [0,2,1]], kind]).astype('<u4').tofile(dest)
    tags.astype('<u4').tofile(out/'FaceInfo.bin')
    np.pad(addr, ((0,len(points)-len(addr)),(0,0))).astype('<f8').tofile(out/'Address.bin')
    for key, rows in meta.items():
        (out/(key+'.txt')).write_text(''.join(' '.join(map(str, row))+'\n' for row in rows), encoding='utf-8')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('spec', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    spec = json.loads(args.spec.read_text(encoding='utf-8-sig'))
    c = woods.load_county(args.source.resolve())
    roads, patches, meta = select_network(c, spec)
    strip, faces, tags, addr = corridor(c, roads, patches)
    limits, grid = bake.grid(c)
    meta['Grid'] = [grid]
    axis = np.vstack([r['axis'] for r in roads.values()])
    meta['River'] = channel(c, spec, axis[:,1:3])
    points, joined, result, summary = stitch(c, axis[:,1:3], strip, faces, tags, spec['horizon_m'], limits, meta['Pads'])
    out = args.output
    out.mkdir(exist_ok=True, parents=True)
    export(out, meta, axis, points, joined, result, addr)
    forest = vegetation(c, axis[:,1:3]*[1,-1], meta, points, joined, result, spec['horizon_m'], out)
    files = ['Surface.bin','Address.bin','FaceInfo.bin','Woods.bin']+[k+'.txt' for k in meta]
    summary.update(forest, version=1, roads=list(roads), junctions=list(patches.values()),
                   sha256={f:hashlib.sha256((out/f).read_bytes()).hexdigest() for f in files})
    (out/'Surface.json').write_text(json.dumps(summary, indent=2)+'\n', encoding='ascii')
    print(json.dumps(summary, indent=2))


if __name__ == '__main__':
    main()
