"""QGIS Python: test_woodland.py R2 Groundwork Edges Landscape Woodland

Use --regenerate to rebuild, edit and restore from reordered inputs. Include
--access Land01 EdgesHold to check that replay against the original pilots.
All sight tests are plan envelopes. Verify visibility and fades in Unreal.
"""
import argparse
import json
from pathlib import Path
import struct
import tempfile
from unittest.mock import patch

import numpy as np
import shapely as sh

import hymnal
from living_landscape import roots
from region import check
import test_hymnal
from test_hymnal_places import fixtures, screen
import test_living as living


def check_bakes(edges, baseline, candidate):
    before, after = living.hashes(baseline), living.hashes(candidate)
    check(before['Woods.bin'] == 'db413e486aad66531cfe2be94038f98d4f620a54c9857ced67a992865cd8c8f0'
          and before['Living.bin'] == '1fbffddb2d15f9000471fe14f26cf354a07c21ddd85f7082f0f03d8725b90164',
          'Expected accepted Living Landscape 01')
    check(set(after) == set(before) | {'Woodland.bin'}, 'Unexpected C files')
    check({n for n in before if before[n] != after[n]} == {'Woods.bin', 'Surface.json', 'Living.sha256'},
          'Changed B ground, road, placements or metadata')
    check(after['Surface.bin'] == hymnal.digest(edges/'Surface.bin'), 'Edges surface drift')
    check((candidate/'Living.sha256').read_text().splitlines() ==
          [f'{after[n]}  {n}' for n in sorted(after) if n != 'Living.sha256'], 'C manifest')
    summary = json.loads((candidate/'Surface.json').read_text())
    check(summary.pop('sha256') == {n: d for n, d in after.items() if n not in ('Living.sha256', 'Surface.json')},
          'C surface inventory')
    original = json.loads((baseline/'Surface.json').read_text())
    original.pop('sha256')
    check(summary == original, 'Surface metadata drift')
    block = living.plants(candidate)
    payload = (candidate/'Woods.bin').read_bytes()
    check(payload == struct.pack('<8sI', b'SGWOODS1', len(block)) + block.tobytes(), 'Woods payload')
    check((candidate/'Woodland.bin').read_bytes() == struct.pack('<8sI', b'LLWOODS1', len(block)),
          'C marker or plant count')
    added = block['stand'] == 65
    check(added.any() and block[~added].tobytes() == living.plants(baseline).tobytes(),
          'Expected additive treatment with every B record retained')
    extra = block[added]
    check(set(extra['code']) == {1, 3, 4, 7, 38, 53, 58, 59, 60}, 'Missing or unhandled woodland form')
    check(np.all(np.isfinite([extra[n] for n in ('x', 'y', 'height', 'radius', 'yaw', 'distance')]))
          and (extra['height'] > 0).all() and (extra['radius'] > 0).all(), 'Invalid addition')
    check(set(test_hymnal.cell(roots(extra)*[1, -1])) == {2309}, 'Addition outside study')
    print('All B records retained, new woodland rows', len(extra))
    return block, extra


def view(lane, station, sign):
    along = np.subtract(lane.interpolate(station+1).coords[0], lane.interpolate(station-1).coords[0])
    along *= sign / np.linalg.norm(along)
    right = np.array([along[1], -along[0]])
    return lane.interpolate(station).coords[0] + 1.3*right, along, right


def openings(plan, extra):
    lane = sh.LineString(plan['lanes'][0]['xy'])
    homes = {f['row']['id']: sh.Polygon(f['xy'][0]) for f in plan['houses']}
    oak, = [f['xy'] for f in plan['tree_cues'] if f['row']['tree_id'] == 'AC-18']
    hay = (-2525., -11400.)
    check(any(poly.contains(sh.Point(hay)) for poly in hymnal.polygons(plan, 'fields')), 'Hay target')
    tall = extra[extra['height'] > .74]
    check(len(tall), 'Missing tall layer')
    p = sh.points(roots(tall))

    def clear(name, shape):
        gap = float(np.min(sh.distance(p, shape) - tall['radius']))
        check(gap > 0, f'New blocker at {name} ({gap:.3f} m)')
        return round(gap, 3)

    for lawn in hymnal.polygons(plan, 'lawns'):
        clear('lawn', lawn)
    for drive in plan['drives']:
        key = drive['row']['id']
        for sign in (-1, 1):
            eye = view(lane, drive['row']['station_m'] - 28*sign, sign)[0]
            clear(key, sh.LineString([eye, homes[key].centroid.coords[0]]))
    targets = [('long drive', 404., 1, homes['HY4-1'].centroid.coords[0]),
               ('hay return', 490., -1, hay), ('oak return', 142., -1, oak)]
    for name, station, sign, target in targets:
        ray = sh.LineString([view(lane, station, sign)[0], target])
        print(name, 'nearest new tall envelope m', clear(name, ray))


def depth(lane, block, station, bearings):
    # Sample brush discs along the oblique wooded strip and beyond the turn.
    # Distinct 10 m bands separate depth from multiple plants in a single row.
    eye, along, right = view(lane, station, 1)
    mid = block[(block['height'] >= 1.2) & (block['height'] < 6.)]
    xy = roots(mid)-eye
    bands = []
    for angle in np.deg2rad(bearings):
        ray = along*np.cos(angle) + right*np.sin(angle)
        d = xy @ ray
        hit = (d > 0) & (d < 125) & (abs(xy[:, 0]*ray[1]-xy[:, 1]*ray[0]) < mid['radius'])
        bands.append(len(np.unique(d[hit]//10)))
    return np.array(bands)


def verify(package, edges, baseline, candidate):
    block, extra = check_bakes(edges, baseline, candidate)
    # Existing suite runs the full Edges wheel and apron checks on B. All
    # terrain, contact, marker and access files in C are byte identical to B.
    living.verify(package, edges, baseline)
    plan = hymnal.plan(package/'Hymnal', False)
    print('C sight check', screen(plan, candidate))
    with tempfile.TemporaryDirectory() as tmp:
        fixtures(plan, candidate, Path(tmp))
    blocked = block.copy()
    track = plan['drives'][0]
    i = np.flatnonzero(block['stand'] == 65)[0]
    blocked[i]['x'], blocked[i]['y'] = np.array(track['xy'][1])*[1, -1]
    try:
        living.audit_openings(plan, blocked)
    except ValueError as error:
        check(str(error).startswith('Blocked '+track['row']['id']+' '), str(error))
        print('C negative clearance fixture rejected', error)
    else:
        raise AssertionError('New woodland at an entrance went undetected')
    living.audit_openings(plan, block)
    openings(plan, extra)
    lane = sh.LineString(plan['lanes'][0]['xy'])
    for station, bearings in [(404., range(5, 36)), (526., range(-15, 16))]:
        layers = [depth(lane, living.plants(folder), station, bearings)
                  for folder in (edges, baseline, candidate)]
        print(station, 'mean occupied bands A/B/C', [round(float(a.mean()), 2) for a in layers])
        check((layers[2] >= layers[1]).all() and (layers[2] > layers[1]).any(),
              f'No added brush depth at {station}')


def regenerate(args):
    plan = hymnal.plan

    def inset(source, shuffle):
        trial = plan(source, shuffle)
        lawn, = [f for f in trial['lawns'] if f['row']['id'] == 'HY2-1']
        boundary = sh.Polygon(lawn['xy'][0]).buffer(-5., join_style='mitre')
        lawn['xy'] = [np.array(boundary.exterior.coords).tolist()]
        return trial

    expected = living.hashes(args.candidate)
    with tempfile.TemporaryDirectory(dir=args.candidate.parent) as tmp:
        for variant in ('clean', 'edit', 'restored'):
            folder = Path(tmp)/variant
            with patch.object(hymnal, 'plan', inset if variant == 'edit' else plan):
                hymnal.build(args.package, args.world, folder, shuffle=variant == 'restored',
                             crown=True, protect=True, edges=True, living=True, woodland=True)
            actual = living.hashes(folder)
            if variant != 'edit':
                check(actual == expected, 'Unstable C '+variant)
                print(variant, 'identical including marker and manifest')
                continue
            check(actual['Surface.bin'] == expected['Surface.bin'], 'Lawn changed road')
            lawn, = [f for f in plan(args.package/'Hymnal', False)['lawns'] if f['row']['id'] == 'HY2-1']
            poly = sh.Polygon(lawn['xy'][0])
            delta = np.setxor1d(living.plants(folder), living.plants(args.candidate))
            xyz = test_hymnal.read(folder)[1]
            changed = (living.paint(folder) != living.paint(args.candidate)).any(axis=1)
            for label, xy in [('plants', roots(delta)), ('floor', xyz[changed, :2]*[1, -1])]:
                check(len(xy) and sh.distance(poly, sh.points(xy)).max() < 12., label+' edit leaked or ineffective')
                print('HY2-1 local edit', label, len(xy))
            print('Of those plants, new woodland cohort', int((delta['stand'] == 65).sum()))
        if args.access:
            pilots, held = args.access
            test_hymnal.audit(argparse.Namespace(package=args.package, world=args.world, pilots=pilots,
                                                 on=args.candidate, off=held, shuffle=folder))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('package', 'world', 'edges', 'baseline', 'candidate'):
        parser.add_argument(name, type=Path)
    parser.add_argument('--regenerate', action='store_true')
    parser.add_argument('--access', nargs=2, type=Path, metavar=('PILOTS', 'HOLD'))
    args = parser.parse_args()
    if args.access and not args.regenerate:
        parser.error('--access requires --regenerate')
    verify(args.package, args.edges, args.baseline, args.candidate)
    if args.regenerate:
        regenerate(args)
