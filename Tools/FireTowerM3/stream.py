"""Verify Fire Tower streaming in isolated Development Editor sessions."""
import csv
import json
from pathlib import Path
import re
import shutil
import statistics
import sys

TOOLS = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(TOOLS/'FireTowerM2'), str(TOOLS/'FireTowerM1')]
from compare import lines, profile
from generate import IDS, ROOT, check, digest, write
from verify import WORK, REPORT, git, run_editor, stats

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
    initial = re.findall(r'TowerStream event=active tile=(\w+) gen=1 reason=startup ',log)
    check(f'FireTowerM2 resident QTCELL02 stations=5063 rootFaces=0 from {path}' in log and
          sorted(initial) == (sorted(IDS) if mode == 'M3' else []), f'{name} wrong data or mode')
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


def faults(report):
    damaged = {}
    for defect in ('missing','corrupt'):
        target = damaged[defect] = WORK/('fixture-'+defect)
        target.mkdir()
        for name in ['manifest.json','QT.route']+[i+'.cell' for i in IDS]:
            if name=='NE.cell' and defect=='missing':
                continue
            shutil.copyfile(Path(report['source'])/name, target/name)
        if defect=='corrupt':
            with (target/'NE.cell').open('r+b') as f:
                f.seek(2048)
                byte = f.read(1)[0]
                f.seek(-1,1)
                f.write(bytes([byte ^ 1]))
        _, log, record, _, _ = run_editor('M3-'+defect, '-FireTowerM2Check', f'-FireTowerM3="{target}"', report)
        check(re.search(r'FireTowerM2 rejected .*[/\\]NE\.cell missing or changed', log) and
              'FireTowerM3 rejected initial set' in log and
              all(s not in log for s in ('Ride ready','Fire Tower loaded','FireTowerM1 loaded',
                                         'FireTowerM2 resident','Fatal error','Unhandled Exception','Ensure condition failed')),
              f'Invalid startup rejection for {defect}')
        record['expected_rejection'] = defect+' NE.cell'
        write(REPORT,report)
    flags = ('-FireTowerM3Fault ' + ' '.join(f'-FireTowerM3{k.title()}="{p}"' for k,p in damaged.items()))
    _, log, record = session(report, 'M3-fault', flags)
    audit = [r['event'] for r in events(log,record) if r.get('tile')=='NE' and 'event' in r]
    check('TowerStream faults=4 failures=0' in log and audit.count('rejected')==2 and
          audit.count('stale')>=1 and audit.count('hold')>=3 and
          audit[::-1].index('active') < audit[::-1].index('rejected'),
          'Fault injection, safe hold or subsequent reactivation incomplete')
    print('Startup and in-play fault checks passed',flush=True)


def views(report):
    for mode, direction, flags in [('M2','up','-FireTowerViews'), ('M3','down','-FireTowerDown'),
                                    ('M3','up','-FireTowerViews -FireTowerM3Views')]:
        name = mode+'-'+direction+'-views'
        folder, log, r = session(report, name, flags, mode)
        parity(report, log, r, direction)
        events(log, r)
        if direction == 'up':
            png = sorted(p.name for p in (folder/'Saved/Screenshots').rglob('*.png'))
            standard = [n for n in png if n.startswith('FireTower_Up_')]
            check(len(standard) == 21 and report.setdefault('views',standard) == standard, 'Unpaired helmet views')
            r['screenshots'] = png
            if mode == 'M3':
                check('TowerStream views=6 failures=0' in log and
                      all(any(n.startswith(f'M3{state}_{d:04d}') for n in png)
                          for d in (12,1047,1933,3611,4975,5049) for state in ('Vacant','Restored')),
                      'Missing released/restored view pairs')
        print(name,'passed',r['checks'],flush=True)
        write(REPORT,report)


def timing(report):
    for mode in ('M2','M3'):
        folder, log, r = session(report, mode+'-motion', '-FireTowerMotion -FireTowerM1Profile', mode)
        profile(folder, log, r, report['crossings'])
        for i, sample in enumerate(r['rounds']):
            with (folder/'Saved'/(f'TowerMotion{i}.csv' if i else 'TowerMotion.csv')).open() as f:
                sample['wall_ms']['over16_67'] = sum(float(x['wallDt']) > .01667
                                                      for x in csv.DictReader(f) if x['type']=='frame')
        r['warm_ms']['over16_67'] = sum(p['wall_ms']['over16_67'] for p in r['rounds'][1:])
        r['gpu_sampler_available'] = r['device_peak_mib'] is not None
        r['dropped'] = sum(p['dropped'] for p in r['rounds'])
        events(log, r)
        write(REPORT, report)
        print(mode,'motion',r['warm_ms'],flush=True)
    a,b = [report['sessions'][v+'-motion'] for v in ('M2','M3')]
    check(a['settings']==b['settings'] and a['display']==b['display'], 'Unmatched motion settings')
    report['p99_change_percent'] = 100*(b['warm_ms']['p99']/a['warm_ms']['p99']-1)
    if report['p99_change_percent'] > 0:
        print('Review p99 increase %.3f%%' % report['p99_change_percent'],flush=True)
    check(not a['dropped'] and not b['dropped'], 'Dropped motion steps')
    check(report['p99_change_percent'] <= 10, 'Warm p99 increased over 10%. Inspect motion logs.')


def pace(report):
    for mode in ('M2','M3'):
        folder, log, r = session(report, mode+'-pace', '-FireTowerM3Pace -FireTowerM1Profile', mode)
        audit = events(log, r)
        totals = re.search(r'M3Pace steps=(\d+) frames=(\d+) dropped=(\d+) failures=0',log)
        memory = re.search(r'M3Pace peakMiB=([\d.]+) residentMiB=([\d.]+)',log)
        with (folder/'Saved/TowerPace.csv').open(encoding='utf-8-sig') as f:
            rows = list(csv.DictReader(f))
        check(totals and memory and rows and len(rows)==int(totals[2]) and
              int(rows[-1]['step'])==int(totals[1]) and float(rows[-1]['station'])>=1030 and
              not int(totals[3]) and not any(int(row['dropped']) for row in rows), 'Incomplete pace evidence')
        frames = [dict(wallDt=float(row['wallMs'])/1000, s=row['station'], frame=i, run=0)
                  for i,row in enumerate(rows,1)]
        with (folder/'gpu.csv').open() as f:
            gpu = [int(row[-1]) for row in csv.reader(f) if len(row)==3 and row[-1].strip().isdigit()]
        r.update(steps=int(totals[1]), dropped=int(totals[3]), peak_mib=float(memory[1]),
                 resident_mib=float(memory[2]), device_peak_mib=max(gpu, default=None),
                 wall_ms=stats(frames,report['crossings']),
                 over_budget=sum(row['wallDt']>1/60 for row in frames),
                 peak_mps=max(float(row['mps']) for row in rows),
                 max_stream_ms=max(float(row['streamMs']) for row in rows))
        r['wall_ms']['over16_67'] = sum(row['wallDt']>.01667 for row in frames)
        if mode=='M3':
            check(not any(x.get('event') in ('hold','rejected') for x in audit), 'Pace interruption')
            for tile in ('NE','SE'):
                history = [(x.get('event'),x.get('gen')) for x in audit if x.get('tile')==tile]
                expected = [('released','1'),('request','2'),('ready','2'),('active','2')]
                check([e for e in history if e in expected]==expected, f'No complete {tile} reload')
            r['reloads'] = [e for e in audit if e.get('event')=='active' and e['gen']!='1']
        write(REPORT,report)
        print(mode,'pace',r['wall_ms'],'peak stream ms',r['max_stream_ms'],flush=True)
    a,b = (report['sessions'][k+'-pace'] for k in ('M2','M3'))
    check(a['display']==b['display'], 'Pace display mismatch')
    report['pace_p99_change_percent'] = 100*(b['wall_ms']['p99']/a['wall_ms']['p99']-1)


def regression(report):
    reg = json.loads((WORK/'regression.json').read_text(encoding='utf-8-sig'))
    check(report['revision']==reg['revision'] and reg['status']=='Passed' and
          {'County60','Pitch'} <= {x['id'] for x in reg['tests'] if x['status']=='Passed'}, 'Stock checks')
    report.update(module=reg['module'], regression=reg['output'])


def run(stage):
    report = json.loads(REPORT.read_bytes())
    check(report['stage'] == stage and not report['sessions'], 'Use a fresh M3 output directory')
    report['build_log'] = 'build.txt' if (WORK/'build.txt').exists() else None
    try:
        stages = dict(A=cycle, B=drive, Motion=timing, Views=views, Faults=faults, Pace=pace)
        if stage == 'C':
            regression(report)
        for key in (['A','Faults','B','Views','Pace','Motion'] if stage == 'C' else [stage]):
            stages[key](report)
            write(REPORT,report)
        control(Path(report['source']))
        check(git('rev-parse','HEAD') == report['revision'], 'Revision changed')
        report['passed'] = True
    except Exception as exc:
        report['failure'] = str(exc)
        raise
    finally:
        write(REPORT, report)
    print('M3'+stage+' checks passed', REPORT)


if __name__ == '__main__':
    {'prepare':prepare, 'run':run}[sys.argv[1]](sys.argv[3])
