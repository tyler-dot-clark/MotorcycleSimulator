"""Compare frozen VerifyFireTowerM6 runs with a pre-launch input manifest."""
import argparse
import hashlib
import json
import re
import struct
from pathlib import Path

import numpy as np


# A label describes the intended input, independent of the launcher selection it saw.
RUNS = {
    'legacy': ('Original',),
    'control': ('DDrive', 'DCycle', 'DViews', 'DUp', 'DDown', 'DPace'),
    'original': ('BaseEDrive', 'BaseECycle', 'RestoredECycle', 'RestoredEDrive'),
    'single': ('PrecisionEDrive', 'PrecisionECycle', 'FreshPrecisionECycle'),
    'bend': ('BendEDrive', 'BendECycle', 'FreshBendECycle', 'BendEViews', 'EUp', 'EDown', 'EPace'),
    'third': ('ThirdEDrive', 'ThirdECycle', 'FreshThirdECycle'),
}
INTENT = {label: case for case, labels in RUNS.items() for label in labels}
ORIGIN_EAST_M = 2780.6248500271722


def match(ok, message):
    if not ok:
        raise ValueError(message)


def read(folder, name):
    return (folder / 'Saved' / name).read_bytes()


def expected_inputs(manifest, cases):
    """Check that expected source hashes and landmark surveys are pinned by each index."""
    editable = cases - {'legacy', 'control'}
    inputs = json.loads(manifest.read_bytes()) if editable else {}
    checked = {}
    for case in sorted(editable):
        match(case in inputs, f'Missing expected input {case}')
        entry = inputs[case]
        gen = entry['generation']
        match(re.fullmatch('[0-9A-F]{40}', gen), f'{case}: invalid expected generation')
        index = manifest.parent / 'Selections' / case / 'generations' / gen / 'M6.index'
        pins = index.read_bytes()
        match(len(pins) == 376 and pins[:8] == b'FTRIDE06' and
              hashlib.sha1(pins).hexdigest().upper() == gen, f'{case}: wrong generation index')
        match(pins[8:40].hex() == entry['source'], f'{case}: wrong saved input')
        target = (entry['length_m'], entry['crossing_m'], entry['east_m'] - ORIGIN_EAST_M)
        match(np.allclose(struct.unpack_from('<3d', pins, 136), target, rtol=0, atol=1e-6),
              f'{case}: index disagrees with expected survey')
        checked[case] = (gen, target)
    match(len({gen for gen, _ in checked.values()}) == len(checked),
          'Distinct inputs share a generation')
    return checked


def check_run(name, info, log, inputs):
    case = INTENT[name]
    loaded = re.findall(r'FireTowerM6 generation=(\w+) length=([\d.]+) crossing=([\d.]+) worldX=([-\d.]+)', log)
    junction = 'FireTowerM5 QTCELL05 QT-WO'
    if case == 'legacy':
        match(info['generation'] == 'FireTowerTest PASSED' and junction not in log and
              'FireTowerM6 generation=' not in log and 'FireTowerTest drive dir=1 verge=0' in log,
              f'{name}: expected original mountain')
        return
    match(junction in log, f'{name}: missing loaded junction')
    if case == 'control':
        match(info['generation'] == junction and 'FireTowerM6 generation=' not in log and
              'WO-01=25 length=619.935886 ' in log, f'{name}: expected D')
    else:
        gen, target = inputs[case]
        match(info['generation'].strip() == f'FireTowerM6 generation={gen}' and
              len(loaded) == 1 and loaded[0][0] == gen, f'{name}: expected {case} generation {gen}')
        # The launch record prints six decimals.
        match(np.allclose(np.asarray(loaded[0][1:], float), target, rtol=0, atol=1e-6),
              f'{name}: wrong {case} landmarks')
    markers = {
        'Drive': 'M5Drive movements=6 recoveries=' + ('3' if case == 'control' else '5') + ' failures=0',
        'Cycle': 'M5Cycle PASSED', 'Views': 'M6Views captures=4 failures=0',
        'Pace': 'M5Pace passes=16 failures=0',
        'Up': 'M3Drive dir=1 crossings=9 ', 'Down': 'M3Drive dir=-1 crossings=9 ',
    }
    match(any(name.endswith(suffix) and marker in log for suffix, marker in markers.items()),
          f'{name}: missing stage evidence')
    # Distinguish repeat launches of the same data, including clean and restored runs.
    match(re.search(r'LogInit: Command Line: .*?-abslog=.*?[\\/]' + name + r'[\\/]run\.log', log),
          f'{name}: log belongs to another run')


def summary(folder, hashes, inputs):
    info = json.loads((folder / 'trial.json').read_bytes())
    log = (folder / 'run.log').read_text(encoding='utf-8')
    match(hashes == info['sha256'] == (folder/'hashes.txt').read_text().splitlines(), folder)
    check_run(folder.name, info, log, inputs)
    match(re.search(r'FireTowerTest PASSED checks=\d+ failures=0', log), folder)
    out = dict(ready_s=round(info['startupSec'], 3), peak_MiB=round(info['peakBytes']/2**20, 2),
               video_MiB=round((info['dedicatedBytes'] or 0)/2**20, 2) or None,
               loaded=info['generation'].strip(), holds=log.count('TowerStream event=hold '),
               active_ms=re.findall(r'event=active tile=(\w+) gen=(\d+).*?elapsedMs=([\d.]+)', log))
    if folder.name.endswith('Drive'):
        d = np.genfromtxt(folder/'Saved/TowerM5Drive.csv', delimiter=',', names=True, dtype=None, encoding='utf8')
        match(d.size > 0, f'{folder.name}: missing tire samples')
        out['rows'] = len(d)
        out['unsupported'] = int(((d['frontReach']==0) | (d['rearReach']==0)).sum())
        match(not out['unsupported'] and not out['holds'], folder)
    if folder.name.endswith('Cycle'):
        traces = re.findall(r'M6Witness .*?duplicate=(\d+) cookedMm=([\d.]+) display=(\d+) displayMm=([\d.]+)',log)
        match(folder.name == 'DCycle' or traces, f'{folder.name}: missing contact probes')
        if traces:
            t = np.asarray(traces,float)
            match(not t[:,0].any() and t[:,2].all(), folder)
            out.update(witnesses=len(t), cooked_mm=float(t[:,1].max()), display_mm=float(t[:,3].max()))
    if folder.name.endswith('Pace'):
        d = np.genfromtxt(folder/'Saved/TowerM5Pace.csv',delimiter=',',names=True,dtype=None,encoding='utf8')
        match(not d['dropped'].any() and not out['holds'], folder)
        match(set(d['road']) == {'QT', 'WO'} and np.isfinite(d['wallMs']).all() and (d['wallMs'] > 0).all(),
              f'{folder.name}: invalid pace sites or times')
        for road in sorted(set(d['road'])):
            warm = d[(d['road']==road) & (d['round']>0)]
            match(len(set(warm['pass']))==6 and set(warm['round'])=={1,2,3}, folder)
            for n in range(1,4):
                match(set(warm['dir'][warm['round'] == n]) == {-1,1}, f'{folder.name}: missing direction')
            w = warm['wallMs']
            out[road] = dict(frames=len(w), ms=np.percentile(w,[50,95,99,100]).round(4).tolist(),
                             slow=int(sum(w>33.3)), stalls=int(sum(w>50)),
                             slow_stations=warm['station'][w>33.3].round(2).tolist(),
                             resident_MiB=re.findall('road='+road+r' dir=.*?residentMiB=([\d.]+)',log)[2:])
    return out


def report(trial, manifest, partial=False):
    hashes = (trial/'freeze.txt').read_text().splitlines()
    match(len(hashes) == 2 and all(re.fullmatch(r'[0-9a-fA-F]{64}', h) for h in hashes),
          'Expected a frozen editor and game module')
    present = {p.parent.name for p in trial.glob('*/trial.json')}
    missing = sorted(INTENT.keys() - present)
    unexpected = sorted(present - INTENT.keys())
    match(not unexpected, f'Unexpected trial labels: {unexpected}')
    match(present, 'No completed runs')
    match(partial or not missing, f'Incomplete trial, missing {missing}. Use --partial for interim data.')
    inputs = expected_inputs(manifest, {INTENT[name] for name in present})
    result = {name: summary(trial/name, hashes, inputs) for name in sorted(present)}
    if {'DDrive', 'BaseEDrive'} <= present:
        base = read(trial/'DDrive', 'TowerM5Drive.csv')
        match(read(trial/'BaseEDrive', 'TowerM5Drive.csv').startswith(base), 'D vs base E drive')
    if {'BaseEDrive', 'RestoredEDrive'} <= present:
        match(read(trial/'BaseEDrive', 'TowerM5Drive.csv') == read(trial/'RestoredEDrive', 'TowerM5Drive.csv'),
              'Restored wheel contact')
        def recoveries(name):
            return re.findall(r'M5Recovery case=.*', (trial/name/'run.log').read_text(encoding='utf8'))
        rows = recoveries('BaseEDrive')
        match(len(rows) == 5 and rows == recoveries('RestoredEDrive'), 'Restored recovery poses')
    for group in (RUNS['control'] + RUNS['original'], RUNS['single'], RUNS['bend'], RUNS['third']):
        ref = None
        for name in group:
            if name in present and name.endswith(('Drive', 'Cycle', 'Views')):
                records = read(trial/name, 'TowerM6Scenery.csv')
                match(records and (ref is None or records == ref), f'{name}: scenery mismatch')
                ref = records

    def probes(name):
        return re.findall(r'M6(?:Witness|Edge) (.*)',(trial/name/'run.log').read_text(encoding='utf8'))
    for a,b in [('Base','Restored'),('Precision','FreshPrecision'),('Bend','FreshBend'),('Third','FreshThird')]:
        if {a+'ECycle', b+'ECycle'} <= present:
            x,y = probes(a+'ECycle'), probes(b+'ECycle')
            match(x and x == y, a+' loaded probes')
    for suffix in ('Up','Down'):
        if {'D'+suffix, 'E'+suffix} <= present:
            a,b = [np.loadtxt(trial/(side+suffix)/'Saved/TowerDrive.csv',delimiter=',',skiprows=1)
                   for side in ('D','E')]
            match(np.array_equal(a[:,[0,1,2,3,6]], b[:,[0,1,2,3,6]]), suffix)
    return dict(status='partial' if missing else 'complete', missing=missing, **result)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('trial', type=Path)
    parser.add_argument('--expected', type=Path, help='Independent input manifest (default TRIAL/expected.json)')
    parser.add_argument('--partial', action='store_true', help='Report verified runs and list omitted checks')
    args = parser.parse_args()
    try:
        print(json.dumps(report(args.trial, args.expected or args.trial/'expected.json', args.partial),
                         indent=2, allow_nan=False))
    except (ValueError, OSError, KeyError, TypeError) as error:
        parser.error(str(error))
