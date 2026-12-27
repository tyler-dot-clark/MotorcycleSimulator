"""Audit real-time, personal Yard07 runs from verify.ps1 -Personal -Farm3ESeed.

--prefix FC3 scores FC3{A00,B00,A01,B01,B02,A02,A03,B03} in that order.
Use --label FC3A01 or --labels FC3A01 FC3B01 for a subset. Keep warm-up
and failed runs in the report. --route 3 --paddles selects the visitor detour.
"""
import argparse
import csv
import hashlib
import itertools
import json
import math
import re
from pathlib import Path

from artlab_pacing import HEADER, ORDER, crops, one, warnings
from frame_pacing import clock, fields, require, summarize, verify_ledger


# Signed RoadId sequence, route length and completion station on the accepted bake.
ROUTES = {
    3: ([-19, 20, 61, 22, 63, -63, -22, 21, 62, 201, 19], 3254.6, 3252.81),
    4: ([-19, -201, 202, -202, 201, 19], 3007.2, 3005.43),
    5: ([-19, 20, 61, 21, 62, 202, -202, -62, -21, -61, -20, 19], 4334.7, 4332.95),
}
EXPECTED_CROPS = {
    'BEND': dict(segments='132', plants='2376', digest='9d046a39'),
    'POINT': dict(segments='131', plants='2050', digest='0575e422'),
}


def read_json(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def sha(data):
    return hashlib.sha256(data).hexdigest()


def coverage(lines, trial):
    records = [s.split('Farm3E ', 1)[1] for s in lines if 'Farm3E ' in s and 'Command Line:' not in s]
    if not trial:
        require(not any(re.match('active=|site=|sites=|cover |verge |road=|craft |plant', s) for s in records)
                and not any('FarmOak ' in s or '/Game/ArtLab/' in s for s in lines),
                'Farm3E generated content in control')
        return None
    info = fields('active=' + one(lines, 'Farm3E active='))
    require(info['active'] == '1' and info['roads'] == '13' and info['sites'] == '21',
            'inactive or incomplete Farm3E coverage')
    require(info['stage'] == '3' and info['seams'] == '11' and
            all(int(info[k]) > 0 for k in ('junctionFaces', 'privateFaces', 'groundFaces')),
            'incomplete surface treatment')
    require(not any(re.search(r'fallback(?!s?=0\b)|missing|inactive', s, re.I) for s in records),
            'unexpected Farm3E fallback')
    sites = [fields(s) for s in records if s.startswith('site=')]
    site_types = [1, 2, 3, 4, 5, 6, 7] + [9, 8] * 6 + [10, 11]
    require([(int(s['site']), int(s['type'])) for s in sites] == list(enumerate(site_types, 1)),
            'missing or mismatched site')
    require(all(int(s['parts']) > 0 for s in sites[:19]) and all(s['parts'] == '0' for s in sites[19:]),
            'missing rural detail or changed timber bearings')
    total = fields('sites=' + one(lines, 'Farm3E sites='))
    require(total['sites'] == '21' and total['applied'] == '19' and total['retained'] == '2' and
            int(total['parts']) == sum(int(s['parts']) for s in sites), 'site parts ledger mismatch')
    expected = [18, 19, 20, 21, 22, 61, 62, 63, 64, 65, 68, 201, 202]
    roads = [fields(s) for s in records if s.startswith('road=')]
    verges = [fields(s) for s in records if s.startswith('verge ')]
    require(sorted(int(s['road']) for s in roads) == expected and len({s['owner'] for s in roads}) == 13
            and all(int(s['laneFaces']) > 0 and float(s['metres']) > 0 for s in roads),
            'missing road owner')
    require(sorted((s['road'], s['owner']) for s in roads) == sorted((s['road'], s['owner']) for s in verges),
            'missing verge owner')
    counts = fields(one(lines, 'Farm3E cover '))
    require(all(int(counts[k]) > 0 for k in ('green', 'dry', 'hay', 'pages'))
            and sum(int(s['tufts']) for s in verges) + int(counts['fence']) ==
            int(counts['green']) + int(counts['dry'])
            and re.fullmatch('[0-9a-fA-F]{8}', counts['digest']), 'cover ledger mismatch')
    craft = fields(one(lines, 'Farm3E craft '))
    oak = fields('active=' + one(lines, 'FarmOak active='))
    planting = fields(one(lines, 'Farm3E planting '))
    require(craft.get('ready') == '1' and craft.get('mesh') == '1' and craft.get('materials') == '6',
            'incomplete farm finishes')
    require(oak.get('active') == '1' and oak.get('lods') == '5'
            and all(int(oak[k]) > 0 for k in ('stand', 'shade', 'pages'))
            and re.fullmatch('[0-9a-fA-F]{8}', oak['digest']), 'oak fallback or incomplete canopy')
    require(planting.get('templates') == '23' and int(planting['prepared']) > 0
            and re.fullmatch('[0-9a-fA-F]{8}', planting['signature']), 'incomplete plant deployment')
    digest = sha(json.dumps([sites, roads, verges, counts, info, craft, oak, planting], sort_keys=True).encode())
    return dict(cover=counts, sites=total, surface=info, digest=digest, craft=craft, oak=oak, planting=planting)


def settings(root, folder, lines, trial, route, hour, paddles, baseline=False):
    # Allow only the exact normal game flags and this measurement harness.
    # Matching traces, captures or altered settings in *both* runs are still bad.
    seed = root / 'Saved/ArtLab01/Seed'
    module = fingerprint = None
    if not baseline:
        receipt = (folder / 'Seed.sha256').read_bytes()
        require(receipt and receipt == seed.with_suffix('.sha256').read_bytes(), 'wrong launch seed')
        fingerprint = sha(receipt)
        module = (folder / 'DLL.sha256').read_text(encoding='ascii').strip()
        require(re.fullmatch('[0-9a-fA-F]{64}', module), 'missing module hash')
    graphics = read_json(seed / 'County/Graphics.json')
    require(graphics['light'] == graphics['cycle'] == 0, 'launch seed is not fixed noon')
    preset, light = {12: (0, 'day'), 18: (1, 'golden')}[hour]
    graphics['light'] = preset
    profile = folder / 'Saved/Automation/CountyGraphics.json'
    require(read_json(profile) == graphics, 'graphics differ from launcher')
    session = (seed / 'EngineAudio/AudioV2Session.txt').read_text(encoding='utf-8-sig').strip()
    require(re.fullmatch('[0-9-]{1,64}', session), 'invalid personal audio session')
    args = re.split(r'\s+-', one(lines, 'LogInit: Command Line: ').strip().replace('"', '').replace('\\', '/'))
    base = {
        '/Game/Maps/FlintBend', 'ManualRide', 'WheelRide', 'BalanceRide', 'County', 'CountyShowcase',
        'dx12', 'noraytracing', 'nosplash', 'game', 'NoLiveCoding', 'SkipTitle', 'CountyTest',
        'unattended', 'fullscreen', 'LiveTest', 'CountyReloadGraphics', 'MT07AudioV2', 'ImpactAudition',
        'MT07Session=' + session, 'ResX=1920', 'ResY=1080',
        'ExecCmds=r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,r.Lumen.DiffuseIndirect.Allow 0',
        'SaddleGap=' + (root / 'Saved/Land11/Yard07').as_posix(),
        'SaddleCheck', 'SaddleLayer=4', f'SaddleHour={hour}', 'SaddleSeconds=18', 'FireTowerDown',
        'DisablePython', 'PaddlesParking', 'PaddlesMargins',
        'RoadSkin=' + (root / 'Saved/Land12/Turn/Landing.bin').as_posix(),
        'BoathouseCropTrial', 'MapCDrive', f'MapCRoute={route}', 'MapCReal', 'MapCLand', 'MapCRegion',
    }
    if paddles:
        base.update(('PaddlesVisit', 'PaddlesMiss', 'PaddlesPace'))
    expected = base | {'UserDir=' + folder.as_posix(), 'abslog=' + (folder / 'run.log').as_posix()}
    if trial:
        expected.add('FlintCountyFarm3E')
    require(sorted(args) == sorted(expected), 'unexpected launch arguments, input, capture or variant')
    body = '\n'.join(lines)
    for marker in (
        'Log file open,', 'Log file closed,', 'Saddle scene ready', 'GPU: NVIDIA GeForce RTX 3070',
        f'County display light={light} AA=TAA scale=100 grass=2 trees=2 shadows=2 mirrors=30 Hz',
        f'County clock preset={preset} cycle=0 hour={hour}.0000', 'mirrors=live 576x176',
        'EngineVoice local recording=1', 'EngineVoice V2 recorded layer active',
        'FlintEnvironment active=1 river=1 stereo=1', 'Landing margins triangles=9522',
        'Landing rendered cuts=9522 terminal=M_LandingSeal', 'Paddles parking finish=M_Kickstand faces=488',
        'Boathouse sites=21 cropVertices=9538',
    ):
        require(marker in body, 'missing ' + marker)
    require(re.search(r'FireTowerTest PASSED checks=[1-9]\d* failures=0\b', body) and
            not re.search(r'Fatal error|Assertion failed|Ensure condition failed|LogTemp: Error:|'
                          r'FireTowerTest FAILED|Living motion |Pacing snapshot |Screenshot saved as', body, re.I),
            'failed game or diagnostic contamination')
    require(not any((folder / 'Saved/Screenshots').rglob('*.png')), 'captured stills in scored run')
    require(crops(lines, True) == EXPECTED_CROPS, 'crop count or placement digest changed')
    # Do not serialize user directory names or personal recording IDs.
    return dict(settings=sha(json.dumps(sorted(base)).encode()), seed=fingerprint, module=module,
                profile=sha(profile.read_bytes()), crops=EXPECTED_CROPS, farm3e=trial,
                coverage=coverage(lines, trial))


def window(rows):
    """Intervals whose samples fall inside a selected section of the powered lap."""
    times = sorted(r['wallMs'] for r in rows)
    n = len(times)
    require(n, 'missing measurement window')
    return dict(intervals=n, p50_ms=times[math.ceil(.5*n)-1], p95_ms=times[math.ceil(.95*n)-1],
                p99_ms=times[math.ceil(.99*n)-1], max_ms=times[-1],
                above_16_67=sum(t > 16.67 for t in times), above_33_33=sum(t > 33.33 for t in times),
                over_100=sum(t > 100 for t in times),
                mean_gpu_ms=round(math.fsum(r['gpuMs'] for r in rows)/n, 3) or None)


def timings(folder, lines, route, hour, paddles):
    legs, length, progress = ROUTES[route]
    if paddles:
        require(route == 3, 'visitor detour requires Route 3')
        length, progress = 3325.1, 3323.34
        visit = fields(one(lines, 'Paddles visitor '))
        require(visit['miss'] == visit['pad'] == visit['rejoin'] == '1' and visit['unsupported'] == '0',
                'visitor detour not completed')
    start = fields(one(lines, 'MapCLap start '))
    require(int(start['route']) == route and start['real'] == '1' and start['captures'] == '0'
            and float(start['hour']) == hour and float(start['length']) == length,
            'wrong route, light, capture mode or real-time mode')
    actual = [fields(s) for s in lines if 'MapCLap leg=' in s]
    require([(int(s['leg']), int(s['signedRoad'])) for s in actual] == list(enumerate(legs, 1)),
            'wrong signed route or missing return')
    done = fields(one(lines, 'MapCLap complete '))
    require(all(int(done[k]) == v for k, v in dict(route=route, real=1, legs=len(legs), pad=1,
                shots=0, failures=0).items()) and abs(float(done['progress']) - progress) < .02,
            'incomplete route, public pad or return')
    pace = fields(one(lines, 'MapCLap pace '))
    path, = (folder / 'Saved').glob('MapCLap_*.csv')
    require(path.name == pace['csv'] and path.name.startswith(f'MapCLap_{route}_'), 'CSV identity')
    with path.open(encoding='utf-8-sig', newline='') as f:
        reader = csv.DictReader(f)
        require(reader.fieldnames == HEADER.split(','), 'unexpected timing columns')
        rows = [{k: float(v) for k, v in r.items()} for r in reader]
    meta, _, _ = summarize(rows, done)
    ids = list(map(abs, legs))
    if paddles:
        ids.insert(ids.index(63)+1, 0)
    require([k for k, _ in itertools.groupby(r['road'] for r in rows)] ==
            [k for k, _ in itertools.groupby(ids)], 'incomplete CSV road sequence')
    require(rows[0]['route_m'] == 0 and abs(rows[0]['station'] - 323.54) < .02
            and abs(rows[-1]['station'] - rows[0]['station']) < 3
            and (route == 3 or any(r['road'] == 202 and r['station'] > 550 for r in rows))
            and all(0 <= b['route_m'] - a['route_m'] < 3 for a, b in zip(rows, rows[1:]))
            and 0 <= progress - rows[-1]['route_m'] < 2 and 0 < meta['game_s'] - rows[-1]['seconds'] < 1,
            'incomplete CSV route')
    times = sorted(r['wallMs'] for r in rows)
    n = len(times)
    require(int(pace['frames']) == n and all(abs(times[i] - float(pace[k])) < .0007
            for k, i in [('p50', n//2), ('p95', 95*n//100), ('p99', 99*n//100), ('max', -1)]),
            'log and CSV timing mismatch')
    init, warm = (int(s['discarded']) for s in clock(lines))
    ledger = fields(one(lines, 'Pacing ledger '))
    executed = verify_ledger(ledger, meta, init + warm)
    peak = float(done['peakMiB'])
    require(math.isfinite(peak) and peak > 0 and init >= 0 and warm >= 0, 'bad process counters')
    # Use the actual signed return-leg trigger, not a guessed midpoint in seconds.
    starts = [float(s['progress']) for s in actual]
    require(starts[0] == 0 and all(a < b < progress for a, b in zip(starts, starts[1:])),
            'invalid signed leg progress')
    turn = starts[legs.index(-63 if route == 3 else -202)]
    sections = dict(outbound=window([r for r in rows if r['route_m'] < turn]),
                    return_home=window([r for r in rows if r['route_m'] >= turn]))
    if route == 3:
        sections['canoe_approach'] = window([r for r in rows if r['road'] in (22, 63, 0)])
        if paddles:
            sections['visitor_yard'] = window([r for r in rows if r['road'] == 0])
    return dict(intervals=n, progress_m=float(done['progress']), p50_ms=meta['p_ms'][0],
                p95_ms=meta['p_ms'][1], p99_ms=meta['p_ms'][2], max_ms=times[-1],
                fps=round(1000*n/math.fsum(times), 3), above_16_67=meta['above'][0],
                above_33_33=meta['above'][1], over_100=meta['above'][3],
                mean_gpu_ms=meta['mean_threads_ms'][2] or None, mean_game_ms=meta['mean_threads_ms'][0] or None,
                mean_render_ms=meta['mean_threads_ms'][1] or None, init_drops=init, warm_drops=warm,
                driving_drops=meta['final_drops'], executed=executed, peak_mib=peak, ledger=ledger,
                sections=sections)


def audit(root, label, route, hour, paddles, result, baseline=False):
    if baseline:
        require(re.fullmatch('[A-Za-z0-9_]+', label), 'invalid baseline label')
    else:
        require(re.fullmatch('[A-Za-z0-9_]*[AB][0-9]{2}', label), 'expected a label ending in A01, B01 etc.')
    trial = not baseline and label[-3] == 'B'
    path = root / 'Saved/SaddleGap01'
    plans = list((path / 'Checks').glob('*-' + label + '.json'))
    require(len(plans) == 1, f'expected one manifest for {label}, found {len(plans)}')
    manifest = read_json(plans[0])
    entry, = manifest['Runs']
    check = f'Check4-{hour}-Down'
    require(manifest['Requested'] == 1 and entry['Run'] == check and entry['Log'], 'wrong request')
    log = Path(entry['Log'])
    folder = log.parent
    require(folder.parent == path / 'Runs' and log.name == 'run.log' and
            folder.name.endswith(f'-{check}-{label}'), 'unexpected log location')
    lines = log.read_text(encoding='utf-8-sig', errors='replace').splitlines()
    result.update(run=folder.name, **warnings(lines))
    require(entry['ExitCode'] == 0, 'unsuccessful or incomplete process')
    result.update(settings(root, folder, lines, trial, route, hour, paddles, baseline))
    result.update(timings(folder, lines, route, hour, paddles))
    device = folder / 'device.csv'
    if device.exists():
        with device.open(encoding='utf-8-sig') as f:
            result['device_mib'] = max((int(r[1]) for r in csv.reader(f)), default=None)
    if manifest.get('DevicePolling'):
        require(result['device_mib'], 'missing device samples')
    issues = result['issues']
    issues.extend(k for k in ('over_100', 'warm_drops', 'driving_drops',
                              'shadow_warnings', 'streaming_warnings') if result[k])
    if not result['warmup']:
        if result['p99_ms'] >= 16.67:
            issues.append('p99_ms')
        if result['fps'] < 60:
            issues.append('fps')


def compare(root, labels, route=4, hour=12, paddles=False, baseline=False):
    require(not baseline or len(labels) == 1, 'pre-instrumentation reference must be separate')
    common = previous = placement = None
    results = []
    for label in labels:
        item = dict(label=label, warmup=label.endswith('00'), route=route, hour=hour, paddles=paddles,
                    pre_instrumentation=baseline,
                    device_mib=None, issues=[])
        results.append(item)
        try:
            audit(root, label, route, hour, paddles, item, baseline)
            if previous and item['run'] <= previous:
                item['issues'].append('wrong trial order')
            previous = item['run']
            signature = item['settings'], item['profile'], item['seed'], item['module']
            common = common or signature
            if signature != common:
                item['issues'].append('launch settings changed')
            if item['coverage']:
                placement = placement or item['coverage']
                if placement != item['coverage']:
                    item['issues'].append('Farm3E placement changed')
        except (KeyError, OSError, ValueError, TypeError, IndexError, csv.Error, ArithmeticError) as exc:
            item['issues'].append(str(exc))

    # Preserve the actual AB / BA order. Singletons have no paired GPU sample.
    for i in range(0, len(results)-1, 2):
        a, b = sorted(results[i:i+2], key=lambda r: r.get('farm3e', False))
        if (a.get('farm3e') is False and b.get('farm3e') is True and a['warmup'] == b['warmup']
                and a.get('mean_gpu_ms') and b.get('mean_gpu_ms')):
            delta = round(b['mean_gpu_ms'] - a['mean_gpu_ms'], 3)
            b['gpu_delta_ms'] = delta
            if delta > .5 and not b['warmup']:
                b['issues'].append('investigate GPU increase > 0.5 ms')
    return results


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--label', help='single trial, e.g. FC3A01')
    group.add_argument('--baseline', help='pre-instrumentation control only, module and seed receipts unavailable')
    group.add_argument('--labels', nargs='+', help='ordered trial subset')
    group.add_argument('--prefix', default='FC3')
    parser.add_argument('--route', type=int, default=4, choices=ROUTES)
    parser.add_argument('--hour', type=int, default=12, choices=(12, 18))
    parser.add_argument('--paddles', action='store_true')
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    single = args.baseline or args.label
    labels = [single] if single else args.labels or [args.prefix+k for k in ORDER]
    report = compare(Path(__file__).resolve().parents[2], labels, args.route, args.hour, args.paddles,
                     args.baseline is not None)
    if args.output:
        with args.output.open('x', encoding='utf-8') as f:
            json.dump(report, f, indent=2)
    for record in report:
        print(json.dumps(record))
    raise SystemExit(int(any(r['issues'] for r in report)))
