"""Verify Fire Tower streaming in isolated Development Editor sessions."""
import json
from pathlib import Path
import re
import statistics
import sys

TOOLS = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(TOOLS/'FireTowerM2'), str(TOOLS/'FireTowerM1')]
from compare import lines
from generate import IDS, ROOT, check, digest, write
from verify import WORK, REPORT, git, run_editor

REFERENCE = ROOT/'Saved/FireTowerM2/20261221-210533-16680'
REVISION = '10407ac37832dc87c30602938591e73b23df0e05'
MANIFEST = 'df933e61a624c1941d59eaab923a1b15b032bb5c99cf5b755e22c764c3faffcb'


def control(path):
    check(digest(path/'manifest.json') == MANIFEST, f'Unexpected M2 manifest in {path}')
    data = json.loads((path/'manifest.json').read_bytes())
    for name, metadata in [('QT.route', data['route'])] + [(t+'.cell', data['cells'][t]) for t in IDS]:
        check(digest(path/name) == metadata['sha256'], f'M2 input changed: {path/name}')
    return data


def prepare(stage):
    source = REFERENCE
    if not (source/'A/manifest.json').exists():
        # A fresh M2 rebuild is valid only with identical digests and a passing report.
        source = next((p.parent for p in sorted(REFERENCE.parent.glob('*/report.json'), reverse=True)
                       if json.loads(p.read_bytes()).get('passed') and
                       (p.parent/'A/manifest.json').is_file() and digest(p.parent/'A/manifest.json') == MANIFEST), None)
        check(source, 'No passing M2 data. Run Tools/VerifyFireTowerM2.ps1 first.')
    baseline = json.loads((source/'report.json').read_bytes())
    check(baseline.get('passed') and (source != REFERENCE or baseline['revision'] == REVISION)
          and baseline['manifest_sha256'] == MANIFEST, 'Unverified M2 control')
    data = control(source/'A')
    check(data == baseline['data'] and len(baseline['crossings']) == 9, 'Mismatched M2 report')
    write(REPORT, dict(stage=stage, revision=git('rev-parse','HEAD'), status=git('status','--short'),
                       source=str(source/'A'), control_revision=baseline['revision'], manifest_sha256=MANIFEST,
                       data=data, crossings=baseline['crossings'], sessions={}, passed=False))
    print('Verified M2 inputs', source/'A')


def session(report, name, options, mode='M3', data=None):
    path = data or Path(report['source'])
    folder, log, record, result, _ = run_editor(
        name, '-FireTowerM2Check '+options, f'-FireTower{mode}="{path}"', report)
    passed = re.search(r'FireTowerTest PASSED checks=(\d+) failures=0', log)
    check(not record['errors'] and result.returncode == 0 and passed and 'Ride ready' in log and
          'Fire Tower loaded' not in log and 'FireTowerM1 loaded' not in log,
          f'{name} failed, inspect {folder}/run.log')
    record.update(checks=int(passed[1]), display=re.search('County display .+', log)[0],
                  init_s=float(re.search(r'\(Engine Initialization\) Total time: ([\d.]+)', log)[1]))
    return folder, log, record


def parity(report, log, record, direction='up'):
    source = Path(report['source']).parent
    baseline = json.loads((source/'report.json').read_bytes())['sessions']['M2-'+direction]
    previous = (source/('M2-'+direction)/'run.log').read_text(encoding='utf-8-sig', errors='replace')
    check(record['display'] == baseline['display'] and record['checks'] >= baseline['checks'],
          'Display settings differ or checks missing')
    # Retain logged reference precision for deterministic tire tests. Edge traces
    # at exact seams can resolve to either adjacent panel after registration.
    for token in ['Fire Tower planting plan=', 'Fire Tower rails=', 'Fire Tower forest trees=',
                  'FireTowerTest start direction=', 'FireTowerTest cross sections', 'FireTowerTest sweep S=',
                  'FireTowerTest drive dir=', 'FireTowerM2 landing boundary=', 'FireTowerM2 verge boundary=',
                  'FireTowerM2 recovered boundary=']:
        pattern = re.escape(token)+r'[^\r\n]+'
        values = re.findall(pattern, log)
        check(values and values == re.findall(pattern, previous), 'M2 parity mismatch for '+token)
    record.update(owners=lines(log, 'owners'),
                  warp_mm=float(re.search(r'cross sections maxWarpMm=([\d.]+)',log)[1]),
                  seams=lines(log,r'seam=\d+'), cooked=lines(log,'cooked'))
    check(record['owners'] == baseline['owners'] and len(record['owners']) == 4,
          'Plant or obstacle identities differ')
    check(record['warp_mm'] <= .25 and len(record['seams']) == 9 and len(record['cooked']) == 1,
          'Incomplete seam checks or pavement ripple')
    for i, seam in enumerate(record['seams'], 1):
        m = re.search(rf'seam={i} traces={30 if i == 8 else 25} maxMm=([\d.]+)', seam)
        check(m and float(m[1]) <= 1., 'Height limit or missing traces at crossing '+str(i))
    hits = re.search(r'cooked NW=(\d+) NE=(\d+) SW=(\d+) SE=(\d+) sliver=5',record['cooked'][0])
    check(hits and min(map(int,hits.groups())) > 0 and sum(map(int,hits.groups())) == 230,
          'Missing collision panel evidence')


def events(log, record):
    record['stream'] = re.findall(r'TowerStream [^\r\n]+', log)
    return [dict(re.findall(r'(\w+)=([^\s]+)', line)) for line in record['stream']]


def cycles(log, record):
    check('TowerStream cycles=11 failures=0' in log, 'NE release cycle checks incomplete')
    audit = events(log,record)
    rows = [r for r in audit if 'cycle' in r]
    check(len(rows) == 22, 'Expected warm-up plus ten pairs of cycle measurements')
    resources = set()
    for i, row in enumerate(rows):
        restored = i % 2
        expected = dict(cycle=str(1+i//2), tile='NE', state='restored' if restored else 'absent',
                        gen=str(1+i//2+restored), cpu=str(restored), collision=str(restored),
                        scene='1', sw='1', dead='1')
        check(all(row.get(k) == v for k,v in expected.items()), f'Unexpected NE lifecycle probe {i+1}: {row}')
        parts, size = int(row['parts']), int(row['bytes'])
        if restored:
            check(min(parts, size) > 0, 'Missing restored resources')
            resources.add((parts,size))
        else:
            check(parts == size == 0, 'Leaked detailed NE resources')
    check(len(resources) == 1, 'NE per-generation object count or allocation changed')
    parts, size = resources.pop()
    times = [float(r['elapsedMs']) for r in rows[3::2]]
    check(min(times) > 0, 'Missing request-to-active timing')
    record['cycles'] = dict(restored_parts=parts, restored_bytes=size, first_reload_ms=float(rows[1]['elapsedMs']),
                            warm_median_ms=statistics.median(times), warm_max_ms=max(times))
    for i, phase in enumerate(('absent','restored')):
        ram = [float(r['ramMiB']) for r in rows[2+i::2]]
        record['cycles'][phase+'_ram_mib'] = dict(samples=ram, delta=ram[-1]-ram[0],
                                                 low=min(ram), high=max(ram))


def cycle(report):
    _, log, record = session(report, 'M3-cycle', '-FireTowerM3Cycle')
    parity(report, log, record)
    cycles(log, record)
    write(REPORT, report)
    print('M3-cycle passed', record['cycles'], flush=True)


def check_drive(log, record, sign):
    result = re.search(rf'M3Drive dir={sign} crossings=9\b[^\r\n]*\bfailures=0\b', log)
    check(result, 'Incomplete continuous traversal')
    record['drive'] = result[0]
    check('TowerStream turnaround=1' in log if sign > 0 else 'TowerStream recovery=1' in log,
          'Missing turnaround or recovery')
    rows = events(log, record)
    check(not any(r.get('event') in ('hold','rejected') for r in rows), 'Unexpected hold or rejection')
    # Audit temporal ordering as well as live counts. Separate release requests,
    # actual reclamation, completed decode, registration, and first tire use.
    transitions = record['lifecycle'] = {}
    for tile in IDS:
        history = [r for r in rows if r.get('tile') == tile and 'event' in r]
        check(history and history[0]['event'] == 'active' and history[0]['gen'] == '1',
              f'Missing {tile} startup')
        counts = ('parts','instances','bytes','faces','panels')
        initial = [int(history[0][key]) for key in counts]
        check(min(initial) > 0, f'Incomplete {tile} startup')
        for event in history:
            if event['event'] in ('active','released'):
                values = [int(event[k]) for k in counts]
                expected = initial if event['event'] == 'active' else [0]*len(counts)
                check(values == expected, f'{tile} resource drift: {event}')
        timeline = transitions[tile] = {}
        for event in history:
            key = event['event']+'_'+event['gen']
            timeline.setdefault(key, float(event['station']))
        if tile not in ('NE','SE'):
            continue
        keys = ['release_requested_1','released_1']
        if sign > 0:
            keys.extend(['request_2','ready_2','active_2','tire_2'])
        check([k for k in timeline if k in keys] == keys, f'{tile} lifecycle incomplete: {timeline}')
        if sign > 0:
            check(timeline['active_2'] < timeline['tire_2'], f'{tile} activation not ahead of tire')
            if tile == 'NE':
                check(4530 < timeline['tire_2'] < 4540, 'No NE re-entry at crossing 8')
    print(record['drive'], transitions, flush=True)


def drive(report):
    for direction, sign in [('up',1), ('down',-1)]:
        options = '-FireTowerM3Drive' + (' -FireTowerDown' if sign < 0 else '')
        _, log, record = session(report, 'M3-'+direction, options)
        check_drive(log, record, sign)
        write(REPORT, report)


def run(stage):
    report = json.loads(REPORT.read_bytes())
    check(report['stage'] == stage and not report['sessions'], 'Use a fresh M3 output directory')
    report['build_log'] = 'build.txt' if (WORK/'build.txt').exists() else None
    try:
        if stage == 'A':
            cycle(report)
        elif stage == 'B':
            drive(report)
        control(Path(report['source']))
        check(git('rev-parse','HEAD') == report['revision'], 'Revision changed')
        report['passed'] = True
    finally:
        write(REPORT, report)
    print('M3'+stage+' checks passed', REPORT)


if __name__ == '__main__':
    {'prepare':prepare, 'run':run}[sys.argv[1]](sys.argv[3])
