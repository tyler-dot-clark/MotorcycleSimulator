"""Prepare independent authoring cases for a frozen M6 verification trial.
Only writes under a fresh trial folder, never the player's selection.
"""
import argparse
import json
from pathlib import Path
import shutil
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import fixtures
import publisher as p
from engineer import ORIGINAL, PRESET, read_line, profile_limits


CASES = {'original': 0., 'single': .2, 'bend': 8., 'third': 'third'}


def controls(path, case):
    # Check input independently before loading any generated route.
    original = np.array(read_line(ORIGINAL)[0].coords)
    saved = np.array(read_line(path)[0].coords)
    distances = np.r_[0., np.linalg.norm(np.diff(original, axis=0), axis=1).cumsum()]
    reference = original.copy()
    if case == 'single':
        reference[161, 0] -= .20
    if case == 'third':
        span = (distances > 100) & (distances < 220)
        reference[span, 1] += 3*(1 + np.cos(np.pi*(distances[span]-160)/60))
    if case == 'bend':
        at = np.flatnonzero(np.diff(original[:, 1] >= 0)).item()
        crossing = np.interp(0., original[at:at+2, 1], distances[at:at+2])
        span = abs(distances-crossing) < 60
        reference[span, 0] -= 4*(1 + np.cos(np.pi*(distances[span]-crossing)/60))
    p.check(saved.shape == (196, 2) and np.allclose(saved, reference, atol=1e-9, rtol=0),
            f'Wrong source for {case}')
    line = read_line(path)[0]
    from shapely.geometry import LineString
    intersection = line.intersection(LineString([(line.bounds[0]-1, 0), (line.bounds[2]+1, 0)]))
    return dict(source=p.digest(path), length_m=line.length, crossing_m=line.project(intersection),
                east_m=intersection.x)


def prepare(trial, case):
    original = trial/'Selections'/'original'
    root = trial/'Selections'/case
    path = trial/'Fixtures'/(case+'.gpkg')
    if not path.exists():
        fixtures.generate(path, CASES[case])
    target = controls(path, case)
    if not root.exists():
        if case == 'original':
            root.mkdir(parents=True)
        else:
            shutil.copytree(original, root)
    report = trial/(case+'.json')
    if not report.exists():
        result = p.execute(root, path)
        report.write_text(json.dumps(result, indent=2, default=str))
    result = json.loads(report.read_bytes())
    gen = result['generation']
    changed = case != 'original'
    p.check(result['mode'] == ('incremental' if changed else 'clean'), 'Unexpected build mode')
    p.check(result['keys']['source'] == target['source'] and p.selection(root)[0] == gen, 'Unexpected source')
    if changed:
        p.check(result['reused'] == ['NE.cell','SE.cell','QT.route',p.SEED], 'Wrong cell reuse')
        p.check(p.selection(root)[1] == p.selection(original)[0], 'Wrong previous version')
    repeat = p.execute(root, path)
    p.check(repeat['mode']=='unchanged' and repeat['generation']==gen and
            not repeat['built'] and not repeat['changed'], 'Rebuilt unchanged input')
    (trial/(case+'-repeat.json')).write_text(json.dumps(repeat, indent=2))
    if changed:
        clean = trial/('Clean-'+case)
        clean.mkdir()
        full = p.execute(clean, path)
        p.check(full['mode']=='clean' and full['generation']==gen, 'Clean generation mismatch')
        for file in [*p.NAMES, 'M6.index', 'record.json']:
            p.check((root/'generations'/gen/file).read_bytes()==(clean/'generations'/gen/file).read_bytes(),
                    'Clean mismatch '+file)
        (trial/(case+'-clean.json')).write_text(json.dumps(full, indent=2, default=str))
    return dict(**target, generation=gen)


def reject_tight_copy(trial):
    """Push the same single vertex too far and require a station-specific refusal."""
    from osgeo import ogr
    ogr.UseExceptions()
    work = trial/'Rejected'
    shutil.copytree(trial/'Selections'/'original', work)
    invalid = work/'tight.gpkg'
    shutil.copyfile(ORIGINAL, invalid)
    ds = ogr.Open(str(invalid), 1)
    layer = ds.GetLayerByName('spur')
    feature = layer.GetNextFeature()
    geom = feature.GetGeometryRef()
    geom.SetPoint_2D(161, geom.GetX(161)-1.10, geom.GetY(161))
    layer.SetFeature(feature)
    ds.ExecuteSQL('RECOMPUTE EXTENT ON spur')
    feature = geom = layer = ds = None
    before = (work/'Current.txt').read_bytes()
    try:
        p.execute(work, invalid)
    except ValueError as exc:
        p.check('radius' in str(exc) and 'station' in str(exc), str(exc))
        p.check((work/'Current.txt').read_bytes()==before, 'Failed edit altered selection')
        (work/'rejection.txt').write_text(str(exc))
        print('Expected rejection', exc)
    else:
        raise AssertionError('Accepted radius below preset minimum')


def reject_limits():
    # Flat, finite control with one-metre spacing. Change one constraint at a time.
    preset = json.loads(PRESET.read_bytes())
    s = np.arange(101.)
    v = np.array([[0., 0.], [10., 0.], [20., 0.]])
    grade = np.zeros_like(s)
    grade[40:] = .01
    profile_limits(s, 0*s, 0., v, preset)
    for label, z, xy in [('Grade %', s*.091, v), ('Terminal grade %', s*.021, v),
                         ('Grade change', grade.cumsum(), v),
                         ('Radius', 0*s, np.array([[0.,0.],[1.,0.],[2.,.2]]))]:
        try:
            profile_limits(s, z, 0., xy, preset)
        except ValueError as exc:
            p.check(str(exc).startswith(label), str(exc))
            print('Expected rejection', exc)
        else:
            raise AssertionError('Accepted invalid '+label)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('trial')
    args = parser.parse_args()
    p.check(args.trial.isalnum() and args.trial.lower() != 'ride', 'Use a fresh trial name')
    trial = p.BASE/args.trial
    p.check((trial/'freeze.txt').is_file(), 'Freeze the trial with DDrive first')
    reject_limits()
    expected = {}
    for case in CASES:
        expected[case] = prepare(trial, case)
        print(case, expected[case], flush=True)
        (trial/'expected.json').write_text(json.dumps(expected, indent=2))
    reject_tight_copy(trial)
