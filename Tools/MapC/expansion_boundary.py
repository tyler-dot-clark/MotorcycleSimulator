"""Opt-in Map C boundary. Extend one existing stub into a full source junction.

QGIS Python, from the repository root:
  python -B Tools/MapC/expansion_boundary.py WORLD CONTROL_JOINED NEW_DEST
Use only the trusted private Groundwork reader and a fresh output directory.
Control paths and original Groundwork tables are read-only.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import shutil
import struct
import zlib

import numpy as np
from scipy.spatial import cKDTree, Delaunay
import shapely as sh

import check_region
import region as r
from region import check


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def rows(path, name):
    return [line.split() for line in (path / (name + '.txt')).read_text().splitlines()]


def load(base):
    with (base/'Surface.bin').open('rb') as stream:
        magic, ns, nv, nf = struct.unpack('<8sIII', stream.read(20))
        check(magic == b'SADDLE01', 'Expected a Saddle mesh')
        axis = np.fromfile(stream, '<f8', 6*ns).reshape(-1, 6)
        axis[:, [2, 5]] *= -1
        v = np.fromfile(stream, '<f8', 3*nv).reshape(-1, 3)*[1, -1, 1]
        f = np.fromfile(stream, '<u4').reshape(nf, 4)[:, [0, 2, 1]].astype(int)
    tags = np.fromfile(base/'FaceInfo.bin', '<u4').reshape(nf, 4)
    addr = np.fromfile(base/'Address.bin', '<f8').reshape(nv, 2)
    return axis, v, f, tags, addr


def routes(base, source, roads, axis, addr, fresh_addr, stem, arms):
    # Preserve old local keys and all other roads' global station addresses.
    # The former clipped stem moves to the tail as one contiguous interval.
    meta = {k: rows(base, k) for k in ('Roads', 'Ends', 'SegmentKeys', 'Limits', 'Junctions')}
    original = next(row for row in meta['Roads'] if int(row[0]) == stem)
    i, count = map(int, original[1:3])
    old_axis = axis[i:i+count]
    old_begin, old_end = old_axis[[0, -1], 0]
    check(np.allclose(old_axis[:, 1:], roads[stem]['axis'][:count, 1:], atol=1e-8, rtol=0),
          'Extension must resume the approved graded alignment from the same endpoint')
    meta['Roads'].remove(original)
    for row in meta['Roads']:
        if int(row[1]) > i:
            row[1] = int(row[1]) - count
    meta['Ends'] = [row for row in meta['Ends'] if int(row[0]) != stem]
    axis = np.delete(axis, np.s_[i:i+count], axis=0)
    origin = axis[-1, 0] + 10.
    # Use the unchanged input column for each interval classification.
    incoming = fresh_addr[:, 0].copy()
    for k in [stem, *arms]:
        road = roads[k]
        samples = road['axis'].copy()
        shift = axis[-1, 0]+10. - samples[0, 0]
        select = (incoming >= samples[0, 0]-.001) & (incoming <= samples[-1, 0]+.001)
        fresh_addr[select, 0] += shift
        samples[:, 0] += shift
        meta['Roads'].append([k, len(axis), len(samples), samples[0, 0], samples[-1, 0],
                              samples[-1, 0]-samples[0, 0], road['width']*.5, road['name']])
        meta['Ends'].append(next(e for e in source['Ends'] if e[0] == k))
        axis = np.vstack((axis, samples))
        if k != stem:
            meta['SegmentKeys'].append([k, k, 'segment:'+road['key']])
    mask = (addr[:, 0] >= old_begin-.001) & (addr[:, 0] <= old_end+.001)
    addr[mask, 0] += origin-old_begin
    known = {int(row[0]) for row in meta['Junctions']}
    meta['Junctions'].extend(row for row in source['Junctions'] if row[0] not in known)
    meta['Closures'] = source['Closures']
    meta['Limits'][0][1] = axis[-1, 0]
    return axis, meta, old_end-old_begin


def insert(c, v, f, t, a, strip, faces, tags, addr, corridor):
    # Compare planar vertices to the accepted deck. The terminal cross section
    # is shared in full, including both five-post aprons. Never duplicate it.
    distance, local = cKDTree(v[:, :2]).query(strip[:, :2])
    added = corridor & (distance[faces] > 1.e-7).any(1)
    tri = faces[added]
    foot, _ = r.footprint(strip, tri)
    ids = np.unique(tri)
    weld = ids[distance[ids] <= 1.e-7]
    check(len(weld) >= 3 and np.array_equal(strip[weld], v[local[weld]]), 'Unmatched end section')
    new_ids = np.setdiff1d(ids, weld)
    local[new_ids] = len(v) + np.arange(len(new_ids))
    outline = foot.buffer(40.)
    turf = np.isin(t[:, 3], [0, r.BANK])
    cut = turf & sh.contains_xy(outline, v[:, 0], v[:, 1])[f].any(1)
    # Resolve pinched corners by including remaining terrain in a vertex fan.
    for _ in range(10):
        i, n = np.unique(r.bake.open_edges(f[cut])[:, 0], return_counts=True)
        if n.max() == 1:
            break
        cut |= turf & np.isin(f, i[n > 1]).any(1)
    shape, _ = r.footprint(v, f[cut])
    check(shape.covers(foot), 'Extension collides with protected geometry')
    gap = shape.difference(foot)
    check(gap.is_valid and gap.geom_type == 'Polygon' and not gap.interiors, 'Split terrain cavity')
    points = np.vstack((v, strip[new_ids]))
    rim = sh.get_coordinates(sh.orient_polygons(gap))[:-1]
    err, ring = cKDTree(points[:, :2]).query(rim)
    check(err.max() == 0., 'Breakline discontinuity')
    edges = np.stack((ring, np.roll(ring, -1)), axis=1)
    low, high = points[:, :2].min(0)-1., points[:, :2].max(0)+1.
    protected = sh.box(*low, *high).difference(gap)
    limits, _ = r.bake.grid(c)
    grid, _, _ = r.adaptive_grid(strip[ids, :2], limits, 160.)
    xy = r.ground_points(grid, protected, edges, points)
    h = r.bake.elevations(c.Ground(), np.vstack((xy, rim)), limits)
    delta = points[ring, 2] - h[len(xy):]
    proximity, nearest = cKDTree(rim).query(xy, k=4, distance_upper_bound=2.)
    w = np.maximum(0., 1-proximity/2)
    correction = np.sum(w*np.r_[delta, 0.][nearest], axis=1)/np.maximum(1.e-8, w.sum(axis=1))
    z = h[:len(xy)] + correction*w[:, 0]
    remap = np.r_[ring, len(points)+np.arange(len(xy))]
    points = np.vstack((points, np.column_stack((xy, z))))
    ground = remap[Delaunay(points[remap, :2]-low).simplices]
    centers = points[ground, :2].mean(axis=1)
    ground = ground[sh.contains_xy(gap, centers[:, 0], centers[:, 1])]
    ground = r.recover_constraints(points, ground, protected, edges, low, high)
    u, b = (points[ground[:, 1:]] - points[ground[:, :1]]).transpose(1, 0, 2)
    n = np.cross(u, b)
    check(n[:, 2].min() > 0. and abs(n[:, 2].sum()/2-gap.area) < 1e-5, 'Terrain area disagreement')
    gt = np.zeros((len(ground), 4), int)
    gt[np.linalg.norm(n[:, :2], axis=1) > .75*n[:, 2], 3] = r.BANK
    joined = np.vstack((f[~cut], local[tri], ground))
    info = np.vstack((t[~cut], tags[added], gt))
    address = np.vstack((a, addr[new_ids], np.zeros((len(xy), 2))))
    active, compact = np.unique(joined.ravel(), return_inverse=True)
    xyz, compact = points[active], compact.reshape(-1, 3)
    check(np.array_equal(xyz[compact[:(~cut).sum()]], v[f[~cut]]), 'Legacy triangle changed')
    before = r.bake.open_edges(f)
    after = r.bake.open_edges(compact)
    check(np.array_equal(v[before], xyz[after]), 'Unexpected interior edge')
    check(len(xyz)-len(compact)/2-len(after)/2 == len(v)-len(f)/2-len(before)/2,
          'Unexpected topology change')
    report = dict(shared_posts=len(weld), new_source_faces=len(tri), removed_terrain=int(cut.sum()),
                  retained_faces=int((~cut).sum()), stitched_faces=len(ground), rim=len(after))
    return xyz, compact, info, address[active], active, cut, report


def materials(base, out, active, cut):
    # Transfer the approved field masks verbatim for retained posts. New
    # unowned ground uses the existing stand treatment, outside the trials.
    cover = np.fromfile(base/'Cover.bin', 'u1')
    old = active < len(cover)
    classes = np.zeros(len(active), 'u1')
    classes[old] = cover[active[old]]
    classes.tofile(out/'Cover.bin')
    payload = (base/'Living.bin').read_bytes()
    magic, n, trees = struct.unpack_from('<8sII', payload)
    check(magic == b'LLCOVER2' and n == len(cover) and len(payload) == 16+4*n+8*trees, 'Living mismatch')
    colors = np.zeros(len(active), '<u4')
    colors[old] = np.frombuffer(payload, '<u4', n, 16)[active[old]]
    (out/'Living.bin').write_bytes(struct.pack('<8sII', magic, len(active), trees)+colors.tobytes()+payload[16+4*n:])
    skin = (base.parent/'Landing.bin').read_bytes()
    magic, mesh, tags, count, crc = struct.unpack_from('<8s4I', skin)
    check(magic == b'ROADCUT1' and zlib.crc32(skin[24:]) == crc and
          [zlib.crc32((base/f).read_bytes()) for f in ('Surface.bin', 'FaceInfo.bin')] == [mesh, tags],
          'Source skin mismatch')
    rows = np.frombuffer(skin, '<u4', offset=24).reshape(count, 11).copy()
    check(not cut[rows[:, 0]].any(), 'Changed an authored landing face')
    rows[:, 0] = np.cumsum(~cut)[rows[:, 0]] - 1
    hashes = [zlib.crc32((out/f).read_bytes()) for f in ('Surface.bin', 'FaceInfo.bin')]
    (out.parent/'Landing.bin').write_bytes(struct.pack('<8s4I', magic, *hashes, count, zlib.crc32(rows))+rows.tobytes())


def assemble(c, base, stem):
    spec = json.loads(Path(__file__).with_name('motorworks.json').read_text())
    spec['roads'].append(stem)
    roads, patches, source = r.select_network(c, spec)
    strip, faces, tags, addr = r.corridor(c, roads, patches)
    axis, v, f, t, a = load(base)
    current = {int(row[0]) for row in rows(base, 'Roads')}
    arms = sorted(set(roads)-current)
    check(len(arms) == 2, 'Require a verified three-way junction without a bridge')
    axis, meta, stub = routes(base, source, roads, axis, a, addr, stem, arms)
    patch = int(patches[roads[stem]['nodes'][1]][1:])
    corridor = np.isin(tags[:, 0], [stem, *arms]) | (tags[:, 1] == patch)
    points, joined, info, address, active, cut, report = insert(
        c, v, f, t, a, strip, faces, tags, addr, corridor)
    report.update(roads=[int(row[0]) for row in meta['Roads']], stub_m=float(stub), branch_arms=arms,
                  junction=patch, vertices=len(points), triangles=len(joined))
    return axis, meta, points, joined, info, address, active, cut, report


def vegetation(c, base, out, axis, meta, xyz, faces, tags, report):
    # Start at the previous cap. Reuse the Groundwork stand sampler only
    # where the new corridor is the closer influence. Retain authored rows.
    stem = int(meta['Roads'][-3][0])
    start = meta['Roads'][-3][1]
    axis_xy = axis[:, 1:3]*[1, -1]
    handoff = start + np.searchsorted(axis[start:, 0]-axis[start, 0], report['stub_m']-.001)
    old = cKDTree(axis_xy[:handoff+1])
    new = cKDTree(axis_xy[handoff:])
    ground = c.Ground()
    distance = 460.
    low, high = axis_xy[handoff:].min(0)-distance-5, axis_xy[handoff:].max(0)+distance+5
    # Include both lips and the complete junction surface. A clipped stem
    # has only one connection to the old network.
    mask = (np.isin(tags[:, 0], [stem, *report['branch_arms']]) | (tags[:, 1] == report['junction']))
    mask &= np.isin(tags[:, 3], [r.LANE, r.PATCH, r.SHOULDER])
    contact, _ = r.footprint(xyz, faces[mask])
    sh.prepare(contact)
    frame = xyz[:, :2]*[1, -1]
    check((low > frame.min(0)).all() and (high < frame.max(0)).all(), 'Terrain horizon too small')

    def keep(block, original):
        xy = np.column_stack((block['x'], block['y'])).astype(float)
        d = new.query(xy, distance_upper_bound=distance)[0]
        changed = np.isfinite(d) & (old.query(xy)[0] > d+4.)
        authored = block['stand'] >= 64
        selected = (~changed | authored) if original else changed
        near = selected & (d < 40.)
        if original:
            near |= selected & (d < 120.) & (block['code'] < r.woods.UNDER)
        coords = xy[near]*[1, -1]
        gap = sh.distance(sh.points(coords), contact)
        shrub = np.where(np.isin(block['code'][near]-r.woods.UNDER, [1,11,12,18,21,23]), .60, 1.)
        selected[near] &= gap > np.where(block['code'][near] < r.woods.UNDER,
                                         .55, shrub*block['radius'][near]+.08)
        for x, y, _, _, _, width in meta['Closures']:
            selected &= ~np.isfinite(d) | (((xy-[x, y])**2).sum(1) > (width*.5+2.)**2)
        check(not np.any(original & authored & ~selected), 'Authored exclusion changed')
        return block[selected]

    source = np.fromfile(base/'Woods.bin', r.woods.ROW, offset=12)
    blocks = [keep(source, True)]
    indexed = {}
    for key in sorted(c.cells):
        samples = list(r.woods.bake_cell(c, ground, key, new, 1.7, distance))
        if samples:
            placed = np.sort(keep(np.concatenate(samples), False), order=['patch', 'code'])
            if len(placed):
                indexed[key] = dict(rows=len(placed), sha256=hashlib.sha256(placed.tobytes()).hexdigest())
                # Preserve the independent seed payload before the skyline merge.
                folder = out/'District'
                folder.mkdir(exist_ok=True)
                cell = int(key.replace('_', ''))
                with (folder/f'{cell}.bin').open('xb') as handle:
                    handle.write(placed.tobytes())
                (folder/f'{cell}.crc').write_text(str(zlib.crc32(placed.tobytes())), encoding='ascii')
                indexed[key]['page'] = cell
                blocks.append(placed)
    records = np.concatenate(blocks)
    report.update(woods_cells=indexed, retained_placements=len(blocks[0]), placements=len(records),
                  trees=int((records['code'] < r.woods.UNDER).sum()))
    (out/'Woodland.bin').write_bytes(struct.pack('<8sI', b'LLWOODS1', len(records)))
    (out/'Woods.bin').write_bytes(struct.pack('<8sI', b'SGWOODS1', len(records))+records.tobytes())


def check_contacts(dest, report):
    axis, v, f, t, _ = load(dest/'Yard')
    roads = rows(dest/'Yard', 'Roads')
    samples = []
    ext = roads[-3:]
    errors = {}
    for row in ext:
        k, i, count = map(int, row[:3])
        road = axis[i:i+count].copy()
        road[:, 0] -= road[0, 0]
        end, half = road[-1, 0], float(row[6])
        spans = np.arange(.1, end-.1, .25)
        if k == int(ext[0][0]):
            seam = np.interp(8000., -road[:, 2], road[:, 0])
            report['cell_seam_m'] = float(seam)
            spans = np.unique(np.r_[spans, seam, report['stub_m']])
        x, y, z, tx, ty = [np.interp(spans, road[:, 0], col) for col in road.T[1:]]
        xy = np.column_stack((x, y))
        flank = np.column_stack((ty, -tx))*half*.85
        # Junction approach may begin inside J023, so include all travel.
        heights = check_region.sample(v, f[np.isin(t[:, 3], [r.LANE, r.PATCH, r.SHOULDER])],
                                      np.vstack((xy, xy-flank, xy+flank))).reshape(3,-1)
        error = abs(heights[0]-z)
        errors[k] = float(error.max())
        check(error.max() < .05, f'Check lane {k}, station {spans[np.argmax(error)]}, delta {error.max()}')
        check(np.max(abs(np.diff(heights, axis=1))) < .1, 'Abrupt contact height change')
        for values in zip(spans, x, -y, *heights):
            samples.append([k, *['%.7f'%value for value in values]])
    report.update(probes=3*len(samples), max_axis_error_m=errors)
    with (dest/'Stations.csv').open('w', newline='') as stream:
        writer = csv.writer(stream)
        writer.writerow(['road', 'station_m', 'east_m', 'south_m', 'center_z_m', 'left_z_m', 'right_z_m'])
        writer.writerows(samples)
    # A 3.75 m radius loop tests physical support on the junction. This is
    # geometric support only, independent of steering and grip.
    anchor = axis[int(ext[-1][1]), 1:3]
    theta = np.linspace(0, 2*np.pi, 361)
    ring = anchor+3.75*np.stack([np.cos(theta), np.sin(theta)], axis=1)
    nearby = (np.abs(v[:, :2]-anchor) < 4.).all(axis=1)
    values = check_region.sample(v, f[nearby[f].any(axis=1)], ring)
    report['turn_loop'] = dict(radius_m=3.75, probes=len(values), relief_m=float(np.ptp(values)))
    check(np.max(abs(np.diff(values))) < .04, 'Turn loop discontinuity')
    print('Turn', report['turn_loop'], errors, 'seam', report['cell_seam_m'])


def build(world, source, dest, local_edit=None):
    base = source/'Yard'
    check(not dest.exists() and not dest.resolve().is_relative_to(source.resolve()) and
          not dest.resolve().is_relative_to(world.resolve()), 'Choose an empty, separate directory')
    before = json.loads((base/'Surface.json').read_text())
    for name, digest in before['sha256'].items():
        check(sha(base/name) == digest, f'Control hash mismatch {name}')
    c = r.woods.load_county(world.resolve())
    axis, meta, v, f, t, a, active, cut, report = assemble(c, base, 68)
    if local_edit:
        local_edit(axis, meta, v, f, report)
    print(report, flush=True)
    out = dest/'Yard'
    out.mkdir(parents=True)
    regenerated = {'Surface.bin', 'Address.bin', 'FaceInfo.bin', 'Living.bin', 'Cover.bin', 'Woods.bin', 'Woodland.bin'}
    regenerated.update(k+'.txt' for k in meta)
    for name in before['sha256']:
        check((base/name).resolve().is_relative_to(base.resolve()), 'Input outside control')
        if name not in regenerated:
            (out/name).parent.mkdir(exist_ok=True)
            shutil.copyfile(base/name, out/name)
    r.export(out, meta, axis, v, f, t, a)
    materials(base, out, active, cut)
    vegetation(c, base, out, axis, meta, v, f, t, report)
    crc = {p.name: '%08x'%zlib.crc32(p.read_bytes()) for p in [dest/'Landing.bin', *sorted(out.iterdir())] if p.is_file()}
    print(json.dumps(crc, indent=2), flush=True)
    check_contacts(dest, report)
    report.update(version=2, case='expansion01', by_material=np.bincount(t[:, 2]).tolist(),
                  by_role=np.bincount(t[:, 3]).tolist(), crc32=crc, control_sha256=sha(base/'Surface.json'),
                  skin_sha256=sha(dest/'Landing.bin'), sha256={name:sha(out/name) for name in before['sha256']})
    (out/'Surface.json').write_text(json.dumps(report, sort_keys=True, indent=2)+'\n')
    print('Verified deck', report['placements'], 'placements', report['trees'], 'trees')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('world', 'control', 'destination'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    build(args.world, args.control, args.destination)


if __name__ == '__main__':
    main()
