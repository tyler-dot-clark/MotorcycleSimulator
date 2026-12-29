"""Disposable local-edit and rebuild check for expansion_boundary.py.

QGIS Python -B Tools/MapC/expansion_boundary_test.py WORLD CONTROL_JOINED BOUNDARY NEW_STUDY
The junction move is a test of local attachment and regeneration in the
derived ENU mesh, not a recommended change to the authored road alignment.
"""
import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
import shapely as sh

import expansion_boundary as boundary
import test_pilot
from region import check, woods


def relocate(axis, meta, xyz, faces, report):
    junction = next(j for j in meta['Junctions'] if int(j[0]) == report['junction'])
    center = np.array([junction[1], -junction[2]])
    # Shift the fork west across the nearest 125 m foliage ownership seam.
    edge = round(center[0]/125.)*125.
    delta = edge-1.-center[0]
    check(-10 < delta < 0. and center[0] > edge, 'Expected fork near its ownership edge')

    def offset(xy):
        radius = np.linalg.norm(xy-center, axis=1)
        w = np.clip((90.-radius)/68., 0., 1.)
        return delta*w*w*(3.-2.*w)

    original = xyz.copy()
    xyz[:, 0] += offset(xyz[:, :2])
    changed = (original[:, 0] != xyz[:, 0])[faces].any(axis=1)
    tris = xyz[faces[changed]]
    check(np.linalg.det(tris[:, 1:, :2]-tris[:, :1, :2]).min() > 0, 'Inverted triangle')
    for row in meta['Roads'][-3:]:
        start, count = row[1:3]
        road = axis[start:start+count]
        move = offset(road[:, 1:3])
        road[:, 1] += move
        tangent = np.gradient(road[:, 1:3], axis=0)
        near = move != 0
        road[near, 4:] = tangent[near]/np.linalg.norm(tangent[near], axis=1)[:, None]
    junction[1] += delta
    report['edit'] = dict(from_en=center.tolist(), dx_m=float(delta), ownership_edge_m=edge,
                          radius_m=90., changed_triangles=int(changed.sum()))


def check_decks(base, edit, replay):
    before = json.loads((base/'Yard/Surface.json').read_text())
    after = json.loads((edit/'Yard/Surface.json').read_text())
    # Ignore separate runtime payloads added after baking the combined yard.
    same = [name for name in [*before['sha256'], 'Surface.json']
            if boundary.sha(base/'Yard'/name) == boundary.sha(replay/'Yard'/name)]
    check(len(same) == len(before['sha256'])+1, 'Restoration changed the bake')
    for file in ['Stations.csv', 'Landing.bin']:
        check(boundary.sha(base/file) == boundary.sha(replay/file), 'Sidecar restoration failed')
    changes = sorted(k for k in before['sha256'] if before['sha256'][k] != after['sha256'][k])
    for yard in [base/'Yard', edit/'Yard', replay/'Yard']:
        population = (yard/'Woods.bin').read_bytes()
        check((yard/'Woodland.bin').read_bytes() == b'LLWOODS1'+population[8:12], 'Stale population marker')
        report = json.loads((yard/'Surface.json').read_text())
        pages = b''.join((yard/'District'/f"{v['page']}.bin").read_bytes() for _, v in sorted(report['woods_cells'].items()))
        check(population.endswith(pages), 'Cell concatenation mismatch')
    if 'Woodland.bin' in changes:
        changes.remove('Woodland.bin')
    check(changes == ['Junctions.txt', 'Surface.bin', 'Woods.bin'], f'Unexpected mutation: {changes}')
    check((base/'Landing.bin').read_bytes()[24:] == (edit/'Landing.bin').read_bytes()[24:],
          'Landing cuts changed beyond their binding header')
    axes, v, f, tags = test_pilot.read(base/'Yard')
    shifted, w, g, kinds = test_pilot.read(edit/'Yard')
    check(np.array_equal(f, g) and np.array_equal(tags, kinds), 'Ownership or material change')
    check(axes.keys() == shifted.keys(), 'Changed road identities')
    affected = sorted(k for k in axes if not np.array_equal(axes[k], shifted[k]))
    check(affected == [68, 69, 70], 'Distant road moved')
    center = np.array(after['edit']['from_en'])*[1, -1]
    far = np.linalg.norm(v[:, :2]-center, axis=1) > after['edit']['radius_m']
    check(np.array_equal(v[far], w[far]), 'Distant mesh movement')
    remote = hashlib.sha256(v[far].tobytes()).hexdigest()
    changed_cells = sorted(k for k in before['woods_cells']
                           if before['woods_cells'][k] != after['woods_cells'].get(k))
    check(changed_cells == ['20_05'], f'Distant cell variation: {changed_cells}')
    a, b = [np.fromfile(p/'Yard/Woods.bin', woods.ROW, offset=12) for p in [base, edit]]

    for points, forest in [(v, a), (w, b)]:
        strip = (np.isin(tags[:, 0], affected) | (tags[:, 1] == before['junction']))
        strip &= np.isin(tags[:, 3], [1, 2, 5])
        footprint, _ = boundary.r.footprint(points, f[strip])
        check(not sh.contains_xy(footprint, forest['x'], forest['y']).any(), 'Plant on pavement or shoulder')

    def far_hash(rows):
        keep = ((rows['x'] < -7000.) | (rows['x'] >= -6000.) |
                (rows['y'] < 8000.) | (rows['y'] >= 9000.))
        return hashlib.sha256(rows[keep].tobytes()).hexdigest()

    check(far_hash(a) == far_hash(b), 'Distant forest drift')
    return dict(replay_files=len(same)+2, changed_road_axes=affected, changed_yard_files=changes,
                unchanged_vertex_count=int(far.sum()), distant_mesh_sha256=remote,
                affected_source_cells=changed_cells, distant_woods_sha256=far_hash(a),
                moved_centerline_max_error_m=after['max_axis_error_m'], moved_tire_probes=after['probes'],
                moved_turn=after['turn_loop'], edit=after['edit'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('world', 'control', 'boundary', 'study'):
        parser.add_argument(key, type=Path)
    args = parser.parse_args()
    test_pilot.identities()
    args.study.mkdir(parents=True, exist_ok=False)
    edit, replay = args.study/'Moved', args.study/'Restored'
    boundary.build(args.world, args.control, edit, local_edit=relocate)
    boundary.build(args.world, args.control, replay)
    data = check_decks(args.boundary, edit, replay)
    (args.study/'Results.json').write_text(json.dumps(data, indent=2)+'\n')
    print('Boundary locality and restoration', json.dumps(data, indent=2))


if __name__ == '__main__':
    main()
