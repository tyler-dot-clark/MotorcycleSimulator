"""Audit the personal Route 4 experiment from verify.ps1 manifests.

Run with --output Saved/ArtLab01/Pacing.json after AL{A00,B00,A01,B01,B02,A02,A03,B03}.
Use --label ALA00 for a single trial. A failed trial stays in the report.
GPU memory is the sampled whole device, process memory is PeakUsedPhysical.
"""
import argparse
import csv
import hashlib
import itertools
import json
import math
import re
from pathlib import Path

from frame_pacing import clock, fields, require, summarize, verify_ledger


ORDER = ('A00', 'B00', 'A01', 'B01', 'B02', 'A02', 'A03', 'B03')
LEGS = [-19, -201, 202, -202, 201, 19]
HEADER = 'frame,seconds,route_m,road,station,mps,wallMs,gameMs,renderMs,gpuMs,dropped,cell'


def one(lines, marker):
    hits = [line.split(marker, 1)[1] for line in lines if marker in line]
    require(len(hits) == 1, f'expected one {marker} record, found {len(hits)}')
    return hits[0]


def route(folder, lines):
    start = fields(one(lines, 'MapCLap start '))
    require(start['route'] == '4' and start['real'] == '1' and start['captures'] == '0'
            and float(start['hour']) == 12, 'expected uncaptured real-time noon Route 4')
    legs = [fields(line) for line in lines if 'MapCLap leg=' in line]
    require([(int(s['leg']), int(s['signedRoad'])) for s in legs] == list(enumerate(LEGS, 1)),
            'wrong signed route or missing return')
    done = fields(one(lines, 'MapCLap complete '))
    require(all(done[k] == v for k, v in dict(route='4', real='1', legs='6', pad='1',
                shots='0', failures='0').items()) and abs(float(done['progress']) - 3005.43) < .02,
            'incomplete Route 4, public pad or return')
    pace = fields(one(lines, 'MapCLap pace '))
    path, = (folder / 'Saved').glob('MapCLap_4_*.csv')
    require(path.name == pace['csv'], 'CSV does not belong to this ride')
    with path.open(encoding='utf-8-sig', newline='') as f:
        reader = csv.DictReader(f)
        require(reader.fieldnames == HEADER.split(','), 'unexpected timing columns')
        rows = [{k: float(v) for k, v in r.items()} for r in reader]
    meta, _, _ = summarize(rows, done)
    roads = [k for k, _ in itertools.groupby(r['road'] for r in rows)]
    require(roads == [19, 201, 202, 201, 19] and rows[0]['route_m'] == 0 and
            abs(rows[-1]['station'] - rows[0]['station']) < 3 and
            any(r['road'] == 202 and r['station'] > 550 for r in rows) and
            all(a['route_m'] <= b['route_m'] for a, b in zip(rows, rows[1:])) and
            0 <= float(done['progress']) - rows[-1]['route_m'] < 2 and
            0 < meta['game_s'] - rows[-1]['seconds'] < 1, 'incomplete CSV route')
    # UE logs integer-index samples from float32 wall times, rounded to .001 ms.
    # Report nearest rank from the .0001 ms CSV using the shared Route 3 math.
    times = sorted(r['wallMs'] for r in rows)
    n = len(times)
    require(int(pace['frames']) == n and all(abs(times[i] - float(pace[k])) < .0007
            for k, i in [('p50', n//2), ('p95', 95*n//100), ('p99', 99*n//100), ('max', -1)]),
            'log and CSV timing mismatch')
    phases = clock(lines)
    init, warm = (int(s['discarded']) for s in phases)
    ledger = fields(one(lines, 'Pacing ledger '))
    executed = verify_ledger(ledger, meta, init + warm)
    peak = float(done['peakMiB'])
    require(math.isfinite(peak) and peak > 0 and init >= 0 and warm >= 0, 'bad process counters')
    return dict(intervals=n, progress_m=float(done['progress']), p95_ms=meta['p_ms'][1],
                p99_ms=meta['p_ms'][2], max_ms=meta['p_ms'][4], above_16_67=meta['above'][0],
                over_100=meta['above'][3], init_drops=init, warm_drops=warm,
                driving_drops=meta['final_drops'], executed=executed, peak_mib=peak, ledger=ledger)


def settings(lines, trial, root):
    cmd = one(lines, 'LogInit: Command Line: ')
    args = re.split(r'\s+-', cmd.replace('"', '').replace('\\', '/'))
    required = {'/Game/Maps/FlintBend', 'ManualRide', 'dx12', 'fullscreen', 'LiveTest',
                'CountyReloadGraphics', 'ResX=1920', 'ResY=1080', 'DisablePython',
                'SaddleCheck', 'SaddleLayer=4', 'SaddleHour=12', 'FireTowerDown',
                'MapCDrive', 'MapCRoute=4', 'MapCReal', 'PaddlesParking', 'PaddlesMargins',
                'SaddleGap=' + (root / 'Saved/Land11/Yard07').as_posix(),
                'RoadSkin=' + (root / 'Saved/Land12/Turn/Landing.bin').as_posix()}
    require(required.issubset(args) and ('BoathouseCropTrial' in args) == trial,
            'wrong flags, variant or input paths')
    require(not any(re.match(r'csv|trace|MapCPacingTrace|MapCShots|RiverPass|nosound|RenderOffscreen',
                             arg, re.I) for arg in args), 'diagnostic or muted run')
    body = '\n'.join(lines)
    for item in ('Log file open,', 'Log file closed,', 'Saddle scene ready',
                 'County display light=day AA=TAA scale=100 grass=2 trees=2 shadows=2 mirrors=30 Hz',
                 'County clock preset=0 cycle=0 hour=12.0000', 'mirrors=live 576x176',
                 'EngineVoice local recording=1', 'EngineVoice V2 recorded layer active',
                 'FlintEnvironment active=1 river=1 stereo=1', 'Landing margins triangles=9522',
                 'Landing rendered cuts=9522 terminal=M_LandingSeal',
                 'Paddles parking finish=M_Kickstand faces=488', 'Boathouse sites=21 cropVertices=9538'):
        require(item in body, 'missing ' + item)
    require(re.search(r'FireTowerTest PASSED checks=[1-9]\d* failures=0\b', body) and
            not re.search(r'Fatal error|Assertion failed|Ensure condition failed|LogTemp: Error:|'
                          r'FireTowerTest FAILED|Living motion |Pacing snapshot ', body), 'failed run')
    # Compare normalized arguments without writing personal session IDs into reports.
    common = sorted(a for a in args if not a.startswith(('UserDir=', 'abslog='))
                    and a != 'BoathouseCropTrial')
    return hashlib.sha256(json.dumps(common).encode()).hexdigest()


def crops(lines, trial):
    events = [s for s in lines if 'BoathouseCrop ' in s]
    require(len(events) == (2 if trial else 0), 'unexpected number of crop records')
    result = {}
    if trial:
        for field in ('BEND', 'POINT'):
            event = fields(one(events, 'BoathouseCrop ' + field + ' '))
            require(event['active'] == '1' and min(int(event[k]) for k in ('segments', 'plants')) > 0
                    and re.fullmatch('[0-9a-fA-F]{8}', event['digest']), 'inactive crop ' + field)
            result[field] = {k: event[k] for k in ('segments', 'plants', 'digest')}
    return result


def warnings(lines):
    def count(topic):
        return sum(bool(re.search(topic, line, re.I) and
                        re.search(r'Warning:|Error:|overflow|over budget', line, re.I))
                   for line in lines)
    return dict(shadow_warnings=count(r'shadow|\bVSM\b|Marking Job Queue|Page Pool'),
                streaming_warnings=count(r'streaming'))


def audit(root, label, row):
    paths = root / 'Saved/SaddleGap01'
    plans = list((paths / 'Checks').glob('*-' + label + '.json'))
    require(len(plans) == 1, f'expected one manifest for {label}, found {len(plans)}')
    manifest = json.loads(plans[0].read_text(encoding='utf-8-sig'))
    entry, = manifest['Runs']
    require(manifest['Requested'] == 1 and entry['Run'] == 'Check4-12-Down' and entry['Log'],
            'wrong or incomplete request')
    log = Path(entry['Log'])
    folder = log.parent
    require(folder.parent == paths / 'Runs' and folder.name.endswith('-Check4-12-Down-' + label),
            'unexpected log location')
    lines = log.read_text(encoding='utf-8', errors='replace').splitlines()
    trial = label[-3] == 'B'
    row.update(run=folder.name, **warnings(lines))
    row.update(route(folder, lines))
    device = folder / 'device.csv'
    row['device_mib'] = None
    if device.exists():
        with device.open(encoding='utf-8-sig') as f:
            row['device_mib'] = max(int(r[1]) for r in csv.reader(f))
    require(entry['ExitCode'] == 0, 'failed process exit')
    row.update(settings=settings(lines, trial, root), crops=crops(lines, trial))
    profile = (folder / 'Saved/Automation/CountyGraphics.json').read_bytes()
    row['profile'] = hashlib.sha256(profile).hexdigest()
    issues = [k for k in ('over_100', 'warm_drops', 'driving_drops',
                           'shadow_warnings', 'streaming_warnings') if row[k]]
    if not label.endswith('00') and row['p99_ms'] >= 16.67:
        issues.append('p99_ms')
    row['issues'] = issues


def compare(root, labels):
    rows = []
    common = placement = previous = None
    for label in labels:
        row = dict(label=label, warmup=label.endswith('00'))
        rows.append(row)
        try:
            audit(root, label, row)
            if previous and row['run'] <= previous:
                row['issues'].append('wrong trial order')
            previous = row['run']
            signature = row['settings'], row['profile']
            common = common or signature
            if signature != common:
                row['issues'].append('launch settings changed')
            if row['crops']:
                placement = placement or row['crops']
                if placement != row['crops']:
                    row['issues'].append('placement changed')
        except (KeyError, OSError, ValueError, TypeError, IndexError, csv.Error) as exc:
            row['issues'] = [str(exc)]
    return rows


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    group = p.add_mutually_exclusive_group()
    group.add_argument('--label', help='single run ending in A00, B00, A01 etc.')
    group.add_argument('--prefix', default='AL')
    p.add_argument('--output', type=Path)
    args = p.parse_args()
    labels = [args.label] if args.label else [args.prefix + key for key in ORDER]
    if not all(re.fullmatch(r'\w*[AB]0[0-3]', label) for label in labels):
        p.error('invalid trial label')
    results = compare(Path(__file__).resolve().parents[2], labels)
    if args.output:
        with args.output.open('x', encoding='utf-8') as dst:
            json.dump(results, dst, indent=2)
    for result in results:
        print(json.dumps(result))
    raise SystemExit(int(any(r['issues'] for r in results)))
