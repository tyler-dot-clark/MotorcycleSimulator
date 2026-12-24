"""Offline Boathouse checks. QGIS Python, a local Land01 snapshot and a fresh output directory."""
import argparse
from collections import Counter
import json
from pathlib import Path
import shutil
import struct

import numpy as np
from osgeo import ogr
from scipy.spatial import cKDTree
import shapely as sh
from shapely.ops import substring

import access
from access import check
import landscape
import pilot
import places
import sweep_work as sweep
import test_landscape
import test_pilot


SOURCE = ('pilot/Boathouse.gpkg', 'pilot/Height.tif', 'pilot/Terrain-cm.tif',
          'reference/Study-and-legacy.gpkg')
DRIVE = ('IN_E', 'DRIVE_E')


def moved_copy(package, scratch):
    """Move the infill gate 12 m along the lot boundary. Keep the road and stop fixed."""
    scratch.mkdir()
    for name in SOURCE:
        (scratch/name).parent.mkdir(exist_ok=True)
        shutil.copyfile(package/name, scratch/name)
    data = access.read(scratch, 'revision')
    boundary = data['patches']['H2Y']['geom'].boundary
    original = data['nodes']['HOME_E']['geom']
    station = boundary.project(original)
    gate = min((boundary.interpolate(station+d) for d in (-12., 12.)), key=lambda p: p.y)
    check(abs(gate.distance(original)-12.) < .001, 'Review the infill boundary')
    db = ogr.Open(str(scratch/SOURCE[0]), 1)
    try:
        for name in ('HOME_E', *DRIVE):
            table = 'links' if name in DRIVE else 'nodes'
            layer = db.GetLayerByName('revision_'+table)
            layer.SetAttributeFilter(f"{access.TABLES[table]} = '{name}'")
            row, = list(layer)
            shape = gate
            if name in DRIVE:
                points = list(data['links'][name]['geom'].coords)
                points[-1 if name == 'IN_E' else 0] = gate.coords[0]
                shape = sh.LineString(points)
                row.SetField('length_m', shape.length)
            row.SetGeometry(ogr.CreateGeometryFromWkb(shape.wkb))
            check(layer.SetFeature(row) == 0, f'Could not move {name}')
    finally:
        db.Close()


def details(folder):
    return access.keyed(json.loads((folder/'RiverDetails.json').read_text()), 'id')


def detail_discs(folder):
    # Compare the semantic register against the actual east/south rows loaded
    # by RiverPlaces.inl. Include cap corners, rail end posts and bale rims.
    items = list(details(folder).values())
    kinds = {'brick': 1, 'painted': 2, 'timber': 3, 'bale': 4}
    expected = np.array([(kinds[d['kind']], d['x'], -d['y'], -d['yaw'], d['height']) for d in items])
    actual = np.loadtxt(folder/'RiverDetails.txt', ndmin=2)
    check(actual.shape == expected.shape and np.allclose(expected, actual, rtol=0., atol=1.e-6),
          'Detail export differs from placement register')
    minimum = {1: .404, 2: 1.39, 3: 1.39}
    radii = np.array([r['radius'] for r in items])
    check(all(r >= minimum.get(kind, .715*h) for r, (kind, _, _, _, h) in zip(radii, actual)),
          'Obstacle disc smaller than rendered detail')
    return sh.points(actual[:, 1], -actual[:, 2]), radii


def obstacles(folder, rows):
    # Use the pilot's conservative trunk/tuft and undergrowth envelopes.
    # High crowns are not ground obstructions. Include retained and new records.
    points = landscape.positions(rows)
    radii = np.where(rows['code'] < landscape.UNDER, 1.65, np.maximum(1.3*rows['radius'], 1.3))
    new = np.isin(rows['stand'], [64, 65])
    groups = {'retained': (points[~new], radii[~new]), 'vegetation': (points[new], radii[new]),
              'details': detail_discs(folder)}
    for name, (xy, r) in groups.items():
        check(len(r) and sh.is_valid(xy).all() and np.isfinite(r).all() and (r > 0).all(), 'Bad '+name)
    return groups


def gaps(shape, groups, label, width=0.):
    """Exact point-to-plan distance less each disc radius and the route half-width."""
    result = {}
    for name, (xy, r) in groups.items():
        # A point on the shape gives an upper bound on the closest centre.
        # Add the largest radius so a large disc cannot hide behind a smaller one.
        bound = np.min(sh.distance(xy, shape.representative_point())) + r.max()
        near = sh.dwithin(xy, shape.envelope, bound)
        distance = sh.distance(xy[near], shape) - r[near] - width
        i = np.argmin(distance)
        check(distance[i] > 0, f'{name} blocked {label} at {xy[near][i]} ({distance[i]:.3f} m)')
        result[name] = float(distance[i])
    return result


def reject_post(shape, position):
    """The inside-cut fixture misses the tractor. The trailer must still catch it."""
    try:
        gaps(shape, {'post': (sh.points([position]), np.array([.12]))}, 'fixture')
    except ValueError as exc:
        check(str(exc).startswith('post blocked fixture'), str(exc))
    else:
        raise AssertionError('Missed inside-cut detail')


def equipment(folder, data, world, private, groups):
    solids = sweep.obstacles(folder, data, world)
    additions = {k: groups[k] for k in ('vegetation', 'details')}
    gate_clearance = {k: gaps(solids[k], additions, k) for k in ('posts', 'gate', 'barn')}
    line = sweep.route(data)
    check(len(line) == 7 and np.allclose(line[3], [-6143., -6629.], rtol=0.), 'Review driver line')
    line[3] += [.10, -.56]  # Same steering correction as the original R7 study.
    report = {}
    for name, driven, end in [('hay', line, -1), ('yard', line[::-1], 0)]:
        runs = []
        for step in (.1, .05):
            info, samples, parts, *_ = sweep.measure(driven, step, private, solids)
            wheels = sh.MultiPoint(samples[end, 10:].reshape(-1, 2))
            check(data['patches']['AGP']['geom'].contains(wheels), 'Hay not reached')
            swept = sh.union_all(list(parts.values()))
            info['limits_m'].update(gaps(swept, groups, 'equipment to '+name))
            reject_post(swept, info['blocked_rejected_en'])
            check(info['limits_m']['wheel_edge'] > .125, 'Wheel margin lost')
            runs.append(info)
        coarse, fine = runs
        delta = max(abs(fine['limits_m'][k]-d) for k, d in coarse['limits_m'].items())
        check(delta < .002, 'Refine sweep sample interval')
        report[name] = dict(fine, step_delta_m=delta)
    return report, gate_clearance


def support(folder, report, private, pad):
    roads, v, faces, tags = test_pilot.read(folder)
    public = (tags[:, 0] == pilot.LANE) & (tags[:, 2] == 2)
    lane = sh.coverage_union_all(sh.polygons(v[faces[public], :2]*[1, -1]))
    entry = report['aprons']['entrance:HOME_E']
    axis = sh.LineString([entry['junction'], entry['gate'], report['turns']['EAST_HOUSE']['center']])
    # At the throat a car crosses public gravel. Beyond the first five metres
    # only private loose triangles can support it. Include the service stop.
    whole = lane.union(private)
    inner = substring(axis, 5., axis.length)
    check(whole.covers(axis) and private.covers(inner), 'Drive disconnected')
    clearance = min(whole.boundary.distance(axis), private.boundary.distance(inner))
    check(clearance > 1., 'No continuous 2 m car corridor')
    check(lane.covers(pad) and lane.boundary.distance(pad) > 11., 'Public turn lost')
    return dict(drive_half_width_m=clearance, turn_loose_radius_m=lane.boundary.distance(pad),
                public_axes=access.digest({k: v.tolist() for k, v in roads.items()}))


def check_payload(folder, rows, vertices):
    """Read the two overlays and check that open-grown flags refer to actual stems."""
    check((folder/'Woodland.bin').read_bytes() == struct.pack('<8sI', b'LLWOODS1', len(rows)),
          'Woodland record mismatch')
    cover = (folder/'Living.bin').read_bytes()
    magic, count, n = struct.unpack_from('<8sII', cover)
    check(magic == b'LLCOVER2' and count == vertices and len(cover) == 16+4*count+8*n, 'Cover record mismatch')
    shade = np.frombuffer(cover, '<f4', offset=16+4*count).reshape(n, 2)
    trees = rows[rows['code'] < landscape.UNDER]
    stems = set(zip(trees['x'], trees['y']))
    marked = set(map(tuple, shade))
    check(len(marked) == n > 0 and marked <= stems, 'Missing, duplicate or detached shade trees')
    return sorted(shade.tolist())


def attachments(folder, rows, groups):
    """Test final roots and panel end posts on the tire mesh. Keep low grass under rails."""
    xy = sh.get_coordinates(landscape.positions(rows))
    records = np.loadtxt(folder/'RiverDetails.txt', ndmin=2)
    rail = records[np.isin(records[:, 0], [2, 3])]
    centers = rail[:, 1:3]*[1, -1]
    half = 1.32*sweep.unit(np.deg2rad(-rail[:, 3]))
    samples = np.vstack((xy, records[:, 1:3]*[1, -1], centers-half, centers+half))
    z = places._sample(folder/'Surface.bin', samples)
    new = np.isin(rows['stand'], [64, 65])
    trees = rows['code'] < landscape.UNDER
    old, added = xy[trees & ~new], xy[trees & new]
    old_gap = cKDTree(old).query(added)[0].min()
    new_gap = cKDTree(added).query(added, k=2)[0][:, 1].min()
    check(min(old_gap, new_gap) > 3.3, 'Conflicting trunk reserves')

    # Stubble may meet the foot of a sign. Check brush above the 74 cm low
    # verge class and trunks against signs, mailboxes, piers, rails and bales.
    upright = {}
    for key, mask in [('retained', ~new), ('vegetation', new)]:
        tall = rows['height'][mask] > .74
        upright[key] = tuple(a[tall] for a in groups[key])
    post_gaps = [gaps(p, upright, 'detail', r) for p, r in zip(*groups['details'])]
    markers = {}
    names = {4: 'lane_board', 5: 'turn_board', 6: 'west_mailbox', 7: 'east_mailbox'}
    for kind, x, y, *_ in np.loadtxt(folder/'FarmSites.txt'):
        if kind in names:
            markers[names[kind]] = gaps(sh.Point(x, -y), dict(upright, details=groups['details']),
                                        names[kind], 1.2 if kind < 6 else .36)
    check(len(markers) == 4, 'Lost sign or mailbox')
    return dict(supported=len(z), tree_to_original_m=old_gap, tree_to_tree_m=new_gap,
                closest_upright_m=min(min(d.values()) for d in post_gaps), marker_gaps_m=markers)


def working_ground(folder, data, rows):
    """Crop rows have their own writer. Cut hay can keep low cover and bales."""
    plants = landscape.positions(rows)
    patches = data['patches']
    for name in ('BEND', 'POINT', 'AGP'):
        inside = rows[sh.intersects(patches[name]['geom'], plants)]
        check(not len(inside) or (name == 'AGP' and inside['height'].max() <= .74), 'Plant inside '+name)
    bales = {'AGP': 0, 'AGY': 0}
    for key, d in details(folder).items():
        if d['kind'] == 'bale':
            name = 'AGP' if key.startswith('hay/field/') else 'AGY'
            check(patches[name]['geom'].buffer(-d['radius']).covers(sh.Point(d['x'], d['y'])),
                  'Bale outside working area '+key)
            bales[name] += 1
    check(all(bales.values()), 'Missing hay destination')
    return bales


def gardens(folder, data, rows):
    """Identify understory by its holding, independent of the export order."""
    plots, houses = data['patches'], access.inventory(data)
    roots = landscape.positions(rows)
    summary = {}
    for home, plot, drive in [('WEST_HOUSE', 'H1Y', 'DRIVE_W'), ('EAST_HOUSE', 'H2Y', 'DRIVE_E')]:
        chosen = (rows['stand'] == 65) & sh.contains(plots[plot]['geom'], roots)
        beds = {'plants': (roots[chosen], rows['radius'][chosen])}
        check(chosen.any(), 'Empty planting beds at '+home)
        summary[home] = dict(count=int(chosen.sum()), foundation_gap_m=gaps(houses[home], beds, home)['plants'],
                             drive_gap_m=gaps(data['links'][drive]['geom'], beds, drive, 1.7)['plants'])
    expected = json.loads((folder/'RiverAudit.json').read_text())['additions']['garden']
    check(sum(v['count'] for v in summary.values()) == expected, 'Garden inventory mismatch')
    return summary


def approach(lane, station, sign):
    along = np.subtract(lane.interpolate(station+1).coords[0], lane.interpolate(station-1).coords[0])
    return lane.interpolate(station).coords[0]+sign*1.25*along[::-1]*[1, -1]/np.linalg.norm(along)


def turn_board(folder, data, rows):
    """Check the middle and both ends of the board against tall stems and brush in plan."""
    sites = np.loadtxt(folder/'FarmSites.txt')
    (_, x, y, _, tx, ty), = sites[sites[:, 0] == 5]
    lane = access.shared(data)
    station = lane.project(sh.Point(x, -y))
    rays = [sh.LineString([approach(lane, station-d, 1), (x-side*ty, -y-side*tx)])
            for d in range(15, 91, 15) for side in (-1., 0., 1.)]
    tall = rows[rows['height'] > 1.18]
    gap = sh.distance(landscape.positions(tall), sh.MultiLineString(rays))
    gap -= np.where(tall['code'] < landscape.UNDER, .45, tall['radius'])
    check(gap.min() > 0, 'Turn board obscured by '+str(tall[gap.argmin()]))
    return dict(rays=len(rays), minimum_gap_m=float(gap.min()))


def sightlines(folder, data, rows):
    """Diagnostic only. Test a single ray per approach against stems, brush and new props."""
    lane = access.shared(data)
    # Nominal 45 cm trunk radius below crowns. Brush uses its full radius.
    xy = sh.get_coordinates(landscape.positions(rows))
    radii = np.where(rows['code'] < landscape.UNDER, .45, rows['radius'])
    height = rows['height']
    if (folder/'RiverDetails.txt').exists():
        props = np.loadtxt(folder/'RiverDetails.txt', ndmin=2)
        points, radius = detail_discs(folder)
        xy = np.vstack((xy, sh.get_coordinates(points)))
        radii = np.r_[radii, radius]
        height = np.r_[height, props[:, 4]+.15]
    results = {}
    # Front-door glazing in FarmHome, including its 22 cm projection.
    for key, name, offset in [('W', 'WEST_HOUSE', 4.57), ('E', 'EAST_HOUSE', -5.64)]:
        junction = lane.project(data['nodes'][key]['geom'])
        center = np.array(data['buildings'][name]['geom'].coords[0])
        target = center + [offset, 0.]
        for sign, direction in [(1, 'out'), (-1, 'back')]:
            eye = approach(lane, junction-sign*28., sign)
            line = sh.LineString([eye, target])
            close = sh.dwithin(sh.points(xy), line, radii)
            roots = xy[close]
            sample = np.linspace(0., line.length, int(np.ceil(line.length))+1)
            axis = (target-eye)/line.length
            profile = eye+sample[:, None]*axis
            ground = places._sample(folder/'Surface.bin', np.vstack((eye, center, profile, roots)))
            base = ground[2+len(sample):]
            elevations = ground[:2]+[1.54, 2.]
            clearance = np.interp(sample, [0., line.length], elevations)-ground[2:2+len(sample)]
            dist = (roots-eye) @ axis
            side = (roots-eye) @ (axis[::-1]*[1, -1])
            half = np.sqrt(np.maximum(0., radii[close]**2-side**2))
            z = np.interp([dist-half, dist+half], [0., line.length], elevations)
            hits = (base+height[close] >= z.min(0)) & (base <= z.max(0))
            results[key+'_'+direction] = dict(eye_en=eye.tolist(), target_en=target.tolist(),
                                               min_above_ground_m=float(clearance.min()),
                                               possible_obstructions_en=roots[hits].tolist())
    return results


def verify(package, world, control, base, folder):
    before, after = test_pilot.manifest(base), test_pilot.manifest(folder)
    check({key for key in before if before[key] != after[key]} == {'Woods.bin', 'Surface.json'},
          'Changed R7 contact, places or other pilot files')
    manifest = json.loads((folder/'Surface.json').read_text())
    check(manifest['sha256'] == {k: v for k, v in after.items() if k != 'Surface.json'}, 'Stale inventory')
    data = access.read(package, 'revision')
    report = access.validate_data(data, 'revision', access.Groundwork(world), access.Terrain(package))
    check(report == json.loads((folder/'Access.json').read_text()), 'Stale access report')
    terrain = test_pilot.validate(package, control, base, 'revision')
    rows = landscape.read_rows(folder/'Woods.bin')
    retained = rows[~np.isin(rows['stand'], [64, 65])]
    check(landscape.pack(retained) == (base/'Woods.bin').read_bytes(), 'Pilot plant identity drift')
    cover = test_landscape.baked_layers(package, folder, {'revision': rows})
    cover['shade_east_south'] = check_payload(folder, rows, sum(cover['cover_by_index']))
    cover['bales'] = working_ground(folder, data, rows)
    cover['gardens'] = gardens(folder, data, rows)
    groups = obstacles(folder, rows)
    paths = {k: rec['geom'] for k, rec in data['links'].items()}
    pad = paths['A4'].interpolate(-18.)
    openings = {k: gaps(path, groups, k, access.WIDTH[access.ACCESS[k]]/2) for k, path in paths.items()}
    for key, turn in report['turns'].items():
        openings[key] = gaps(sh.Point(turn['center']), groups, key, turn['proposed_radius_m'])
    openings['turn'] = gaps(pad, groups, 'turn', 12.)
    openings['carry'] = gaps(landscape.CARRY, groups, 'carry', 2.)
    for code, x, y, _, _, _, radius in np.loadtxt(folder/'Pads.txt'):
        name = 'business'+str(int(code))
        openings[name] = gaps(sh.Point(x, -y), groups, name, radius)
    private = sweep.ground(folder)
    swept, gates = equipment(folder, data, world, private, groups)
    return dict(terrain=terrain, cover=cover, support=support(folder, report, private, pad),
                fixtures=attachments(folder, rows, groups),
                board=turn_board(folder, data, rows),
                sightlines=sightlines(folder, data, rows),
                openings_m=openings, obstacle_counts={k: len(v[0]) for k, v in groups.items()},
                equipment=swept, gate_clearance_m=gates)


def locality(original, moved):
    before, after = [json.loads((p/'Access.json').read_text()) for p in (original, moved)]
    for key in ('lineage', 'places', 'public_links', 'turns', 'anchor'):
        check(before[key] == after[key], 'Moved '+key)
    check(len(before['objects']) == 71 and before['objects'].keys() == after['objects'].keys(), 'ID drift')
    changed = {k for k, v in before['objects'].items() if v != after['objects'][k]}
    check(changed == {'node:HOME_E', 'entrance:HOME_E', 'link:IN_E', 'link:DRIVE_E'}, 'Unrelated change')
    for name, route in before['routes'].items():
        actual = after['routes'][name].copy()
        if name == 'EAST_HOUSE':
            actual['length_m'] = route['length_m']
        check(actual == route, 'Travel rights changed '+name)
    drives = []
    for report in (before, after):
        a = report['aprons']['entrance:HOME_E']
        drives.append(sh.LineString([a['junction'], a['gate'], report['turns']['EAST_HOUSE']['center']]))
    check(abs(sh.Point(drives[0].coords[1]).distance(sh.Point(drives[1].coords[1]))-12.) < .001,
          'Missing test displacement')
    for key in ('FieldRows', 'Pads', 'PlaceKeys', 'SegmentKeys', 'Roads', 'Ends', 'Junctions', 'River'):
        check((original/(key+'.txt')).read_bytes() == (moved/(key+'.txt')).read_bytes(), key+' drift')
    sites = [np.loadtxt(p/'FarmSites.txt') for p in (original, moved)]
    check(np.array_equal(sites[0][np.any(sites[0] != sites[1], axis=1), 0], [7]), 'Expected east mailbox only')
    left, right = [rows[rows[:, 0] == 7, 1:3] for rows in sites]
    mailbox = float(np.linalg.norm(left-right))
    check(mailbox > 1., 'Mailbox stayed behind')

    # Count duplicates. A binary record includes species, dimensions, orientation,
    # distance, variant and patch. An order-insensitive comparison preserves all of them.
    near = sh.union_all(drives)
    old, new = [Counter(map(bytes, landscape.read_rows(p/'Woods.bin'))) for p in (original, moved)]
    removed, added = old-new, new-old
    changes = np.frombuffer(b''.join((removed+added).elements()), dtype=landscape.ROW)
    check(removed and added and np.isin(changes['stand'], [64, 65]).any(), 'No living vegetation response')
    distances = sh.distance(landscape.positions(changes), near)
    check(distances.max() <= 25., 'Replanted beyond driveway neighborhood')
    rows = landscape.read_rows(original/'Woods.bin')
    distant = rows[~sh.dwithin(landscape.positions(rows), near, 25.)]
    check(len(distant) > 20000, 'No distant comparison set')

    first, last = details(original), details(moved)
    check(first.keys() == last.keys(), 'Detail identity drift')
    changed_details = {}
    for key in sorted(first):
        if first[key] == last[key]:
            continue
        a, b = [sh.Point(items[key]['x'], items[key]['y']) for items in (first, last)]
        check(a.distance(drives[0]) <= 25 and b.distance(drives[1]) <= 25 and a.distance(b) > 0,
              'Unexpected change to '+key)
        changed_details[key] = a.distance(b)
    check(len(changed_details) >= 2, 'No response at the infill entrance')
    return dict(changed_ids=sorted(changed), stable_ids=len(before['objects'])-len(changed),
                gate_en=[line.coords[1] for line in drives], mailbox_shift_m=mailbox,
                detail_shift_m=changed_details, stable_details=len(first)-len(changed_details),
                removed=sum(removed.values()), added=sum(added.values()),
                max_distance_m=float(distances.max()), unchanged_outside_25m=len(distant))


def rebuild(land, world, review, out):
    import river_land

    package, scratch = land/'Flint-County-Codex', out/'Study'
    control, r7 = land/'Control', land/'R7'
    original = {name: test_pilot.digest(package/name) for name in SOURCE}
    expected, baseline = test_pilot.manifest(review), test_pilot.manifest(r7)
    legacy = not json.loads((r7/'Surface.json').read_text()).get('timber_carry')
    out.mkdir(parents=True, exist_ok=False)
    result = {'review': verify(package, world, control, r7, review),
              'R7_sightlines': sightlines(r7, access.read(package, 'revision'), landscape.read_rows(r7/'Woods.bin'))}
    moved_copy(package, scratch)
    try:
        pilot.build(scratch, world, control, 'revision', out/'Moved', legacy_carry=legacy)
        river_land.build(scratch, world, out/'Moved', out/'MovedLiving')
        result['moved'] = verify(scratch, world, control, out/'Moved', out/'MovedLiving')
        check(result['review']['support']['public_axes'] == result['moved']['support']['public_axes'],
              'Public profile changed')
        check(result['review']['cover']['shade_east_south'] == result['moved']['cover']['shade_east_south'],
              'Authored shade moved')
        result['locality'] = locality(review, out/'MovedLiving')
        print('Local changes', result['locality'])
    finally:
        shutil.copyfile(package/SOURCE[0], scratch/SOURCE[0])
    pilot.build(scratch, world, control, 'revision', out/'Restored', shuffled=True, legacy_carry=legacy)
    river_land.build(scratch, world, out/'Restored', out/'RestoredLiving')
    check(test_pilot.manifest(out/'Restored') == baseline == test_pilot.manifest(r7), 'R7 replay drift')
    check(test_pilot.manifest(out/'RestoredLiving') == expected == test_pilot.manifest(review), 'B replay drift')
    for source in (package, scratch):
        check(original == {name: test_pilot.digest(source/name) for name in SOURCE}, 'Source changed')
    result['restored_sha256'] = dict(inputs=original, pilot=baseline, living=expected)
    (out/'Proof.json').write_text(json.dumps(result, indent=2, sort_keys=True, allow_nan=False)+'\n')
    print('PASS access, equipment both ways, local edit and exact replay', len(baseline), len(expected))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('land01', 'world', 'review', 'out'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    rebuild(args.land01, args.world, args.review, args.out)
