"""QGIS Python: test_hymnal_places.py R2-package enabled-bake. Never mutate the bake."""
import argparse
import copy
import json
from pathlib import Path
import random
import shutil
import tempfile

import numpy as np
import shapely as sh

import hymnal_places
from region import check, woods


def fixtures(layers, bake, out):
    shutil.copyfile(bake/'Surface.bin', out/'Surface.bin')

    def run(data):
        (out/'Trial.json').write_text(json.dumps({'layers': data}), encoding='utf8')
        return hymnal_places.apply(out, out)

    def same():
        for name in ['HymnalSites.txt', 'HymnalRows.txt']:
            check((out/name).read_bytes() == (bake/name).read_bytes(), 'Changed '+name)

    shuffled = copy.deepcopy(layers)
    rng = random.Random(353)
    for records in shuffled.values():
        rng.shuffle(records)
    report = run(shuffled)
    same()
    for issue, expected in [('footing', 'Update building proxy'), ('blocked', 'blocks access'),
                            ('narrow', 'Check working opening'), ('detached', 'Detached Hymnal field gate')]:
        candidate = copy.deepcopy(shuffled)
        if issue == 'footing':
            candidate['houses'][0]['xy'][0][2][0] += .6
        elif issue == 'blocked':
            candidate['drives'][0]['xy'][-1] = candidate['barns'][0]['xy'][0][1]
        elif issue == 'narrow':
            candidate['gates'][0]['row']['width_m'] = 3.
        else:
            candidate['gates'][1]['xy'][0] += 1.
        try:
            run(candidate)
        except ValueError as exc:
            check(expected in str(exc), f'{issue} failed for wrong reason: {exc}')
        else:
            raise AssertionError('Accepted '+issue)
    check(run(layers) == report, 'Shuffled support mismatch')
    same()
    return report


def screen(layers, bake):
    sites = np.loadtxt(bake/'HymnalSites.txt')
    check(sites.shape == (17, 6) and sorted(sites[:, 0]) == [*range(1, 15), 14, 15, 15], 'Marker set')
    check(np.allclose(np.linalg.norm(sites[:, 4:], axis=1), 1.), 'Marker orientation')
    for kind, letter in [(14, 'A'), (15, 'B')]:
        ends = sites[sites[:, 0] == kind, 1:3] * [1, -1]
        gate = next(g for g in layers['gates'] if g['row']['gate_id'].endswith('G'+letter))
        check(np.linalg.norm(ends.mean(0)-gate['xy']) < .001, 'Gate center drift')
        check(np.linalg.norm(ends[1]-ends[0])-.152 >= gate['row']['width_m'], 'Gatepost encroachment')

    data = np.fromfile(bake/'Woods.bin', dtype=woods.ROW, offset=12)
    xy = np.column_stack((data['x'], -data['y']))
    heights = {}
    for tree in layers['tree_cues']:
        indexes = np.flatnonzero(np.linalg.norm(xy-tree['xy'], axis=1) < .002)
        check(len(indexes) == 1, 'Expected one authored tree')
        i = indexes[0]
        check(abs(data['radius'][i]-tree['row']['crown_m']) < .001, 'Wrong crown')
        heights[tree['row']['tree_id']] = float(data['height'][i])
    check(heights['AC-18'] > heights['AC-19'] > heights['AC-20'] > heights['AC-21'], 'Swapped tree age')

    # XY crown discs only. Elevation, readability and lighting require rendered review.
    lane = sh.LineString(layers['lanes'][0]['xy'])
    marker = sites[sites[:, 0] == 7][0, 1:3] * [1, -1]
    station = lane.project(sh.Point(marker))
    check(station < lane.project(sh.Point(layers['entrances'][0]['xy'])), 'Late turn cue')
    crowns = sh.points(xy)
    gaps = []
    for distance in (100, 75, 50, 35, 25, 15, 10, 5):
        s = station-distance
        u = np.subtract(lane.interpolate(s+1).coords[0], lane.interpolate(s-1).coords[0])
        eye = lane.interpolate(s).coords[0] + 1.3*np.array([u[1], -u[0]])/np.linalg.norm(u)
        sight = sh.LineString([eye, marker])
        gaps.append(float(np.min(sh.distance(sight, crowns)-data['radius'])))
    check(min(gaps) > 0., 'Review obscured turnaround cue')
    return dict(heights_m=heights, sign_station_m=round(station, 3),
                rays=len(gaps), nearest_crown_m=round(min(gaps), 3))


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('package', type=Path)
    parser.add_argument('bake', type=Path)
    args = parser.parse_args()
    plan = json.loads((args.package/'Hymnal/Trial.json').read_text(encoding='utf8'))['layers']
    with tempfile.TemporaryDirectory(dir=args.bake.parent) as folder:
        result = fixtures(plan, args.bake, Path(folder))
    result['sight'] = screen(plan, args.bake)
    print(json.dumps(result, indent=2))
