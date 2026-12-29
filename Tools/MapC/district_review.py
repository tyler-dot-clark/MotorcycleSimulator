"""Refresh the private Expansion 02 atlas. Read existing evidence only.

python -B Tools/MapC/district_review.py --yard Saved/Expansion02/Creek/Yard \
    --manifest Saved/Expansion02/Proof.json --out Saved/Expansion02/Atlas

Proof.json contains arrays of powered and timing run names (pointers in
Saved/Expansion02), personal road IDs explicitly reviewed, open_crossings
approved for this local build, and optional notes. Example:
{"powered":["Loop"],"timing":["East"],"personal":[],"open_crossings":["W04","W14"]}
Run selection is the operator's attestation of matching build and inputs.
Failed or superseded evidence is kept separate. Omit manifest for graph only.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct
from collections import defaultdict

from expansion_pages import identities, text_rows, check
from ride_expansion import plans, original


ROOT = Path('Saved/Expansion02')
SURVEY = Path('Saved/Expansion01/Atlas')
REFERENCE = Path('Saved/Expansion01/Ready/Yard')


def digest(path):
    h = hashlib.sha256()
    with path.open('rb') as file:
        for chunk in iter(lambda: file.read(1024*1024), b''):
            h.update(chunk)
    return h.hexdigest()


def graph(yard, data, approved):
    layers, source = data['layers'],data['roads']
    mapping = identities(yard, SURVEY/'network.json')['roads']
    ledger = yard/'ExpansionMapping.json'
    if ledger.exists():
        actual = json.loads(ledger.read_text(encoding='utf-8'))['roads']
        check({int(k):v for k,v in actual.items()} == mapping, 'Stale runtime mapping')
    by_slot = {r['slot']: r for r in mapping.values()}
    with (yard/'Surface.bin').open('rb') as stream:
        magic, count, _, _ = struct.unpack('<8sIII', stream.read(20))
        check(magic == b'SADDLE01', 'Unexpected surface format')
        samples = list(struct.iter_unpack('<6d', stream.read(count*48)))
    ends = {int(k): tuple(map(int, pair)) for k, *pair in text_rows(yard/'Ends.txt')}
    for slot, index, size, start, *_ in text_rows(yard/'Roads.txt'):
        k = int(slot)
        row = by_slot[k]
        row['road'] = 'fork' if row['parent']=='segment:fork' else row['parent']
        row['axis'] = [(s-float(start), x, -y)
                       for s, x, y, *_ in samples[int(index):int(index)+int(size)]]
        row['ends'] = ends[k][:2]
        row['water'] = [code for code, road, _, x, y in layers['crossings']
                        if road == row['road'] and
                        min((east-x)**2+(north-y)**2 for _, east, north in row['axis']) < 100.]
        row['closed'] = set(row['water']) - approved
    home = by_slot[19]['ends'][1]
    def connected(reverse):
        reached = {home}
        while True:
            prior = len(reached)
            for piece in by_slot.values():
                a, b = piece['ends'][::-1] if reverse else piece['ends']
                if piece['closed']:
                    continue
                if a in reached:
                    reached.add(b)
                if b in reached and source[piece['road']]['direction'] == 'Two-way':
                    reached.add(a)
            if len(reached) == prior:
                return reached
    reached = connected(False) & connected(True)
    for piece in by_slot.values():
        piece['connected'] = not piece['closed'] and all(n in reached for n in piece['ends'])
    # Partial arms include a few generated metres behind their physical bar.
    # Cut the visible coverage at the surveyed closure sample, on either end.
    for piece in by_slot.values():
        piece['limits'] = (0., piece['axis'][-1][0])
    for x, y, *_ in text_rows(yard/'Closures.txt'):
        nearest, k, at = min(((e-float(x))**2+(n+float(y))**2, k, at)
                             for k, piece in by_slot.items() for at, e, n in piece['axis'])
        first, last = by_slot[k]['limits']
        check(nearest<1.e-9 and first<at<last, 'Unmatched or repeated closure')
        by_slot[k]['limits'] = (at,last) if at<last*.5 else (first,at)
    return by_slot


def measure(graph):
    return sum(s['limits'][1]-s['limits'][0] for s in graph.values() if s['connected'])


def evidence(name, yard, timed, routes):
    pointer = ROOT/(name+'.txt')
    path = Path(pointer.read_text(encoding='utf-8-sig').strip())/'run.log' if pointer.is_file() else Path(name)
    text = path.read_text(encoding='utf-8', errors='replace')
    label = pointer.stem if pointer.is_file() else path.parent.name
    info = dict(name=label, logSHA256=digest(path), timing=timed, status='unverified', laps=[])
    command = next((line for line in text.splitlines() if 'LogInit: Command Line:' in line), '')
    if '-Expansion02' not in command or str(yard.resolve()).lower() not in command.lower():
        info['status'] = 'different profile'
        return info
    if 'FireTowerTest PASSED' not in text or 'FireTowerTest FAILED' in text:
        info['status'] = 'failed or incomplete'
        return info
    active = None
    for line in text.splitlines():
        if 'MapCLap ' not in line and 'Expansion swept ' not in line and 'Expansion traveled ' not in line:
            continue
        values = dict(re.findall(r'(\w+)=([\d.-]+)', line))
        if 'MapCLap start ' in line:
            check(active is None, f'Unfinished lap {label}')
            active = dict(route=int(values['route']), real=bool(int(values['real'])), legs=[], spans=[])
        elif 'MapCLap leg=' in line:
            active['legs'].append(int(values['signedRoad']))
        elif 'Expansion swept ' in line:
            active['spans'].append([int(values['signedRoad']), float(values['low']), float(values['high'])])
        elif 'Expansion traveled ' in line:
            active.update(meters=float(values['meters']), warm=bool(int(values['warm'])))
        elif 'MapCLap pace ' in line:
            active['wall'] = {k: float(values[k]) for k in ('p95','p99','max')}
        elif 'MapCLap complete ' in line:
            if (not active['legs'] or int(values['failures']) or int(values['dropped']) or
                    not active['spans'] or active.get('meters',0)<=0 or
                    (active['route'] in routes and active['legs'] != routes[active['route']]) or
                    (timed and (not active['real'] or 'wall' not in active or '-P2Delivery' in command))):
                info['status'] = 'ineligible result'
                return info
            active['progress'] = float(values['progress'])
            info['laps'].append(active)
            active = None
    if active is None and info['laps']:
        info['status'] = 'passed'
    return info


def merged(ranges):
    out = []
    for a, b in sorted(ranges):
        if not out or a > out[-1][1]:
            out.append([a,b])
        else:
            out[-1][1] = max(out[-1][1], b)
    return out


def line(points, low, high):
    pairs = [[round(x,2), round(y,2)] for s,x,y in points if low-.001 <= s <= high+.001]
    return pairs[::4]+pairs[-1:] if len(pairs)>1 else []


def district(data, yard, proof):
    opened = set(proof.get('open_crossings', []))
    personal = set(proof.get('personal', []))
    layers = data['layers']
    baseline = graph(REFERENCE, data, set())
    current = graph(yard, data, opened)
    known = {x for piece in current.values() for x in piece['water']}
    check(opened <= known, f'Crossings outside current axes {opened-known}')
    check(personal <= {p['road'] for p in current.values()}, 'Unexpected owner feedback key')
    routes = plans()
    for code, name in ((15,'Old Post return'), (17,'Porch Row return'), (18,'Marquee Lane one-way')):
        if code not in routes or any(abs(n) not in current for n in routes[code]):
            continue
        legs = original(routes[code])
        data['routes'][name] = legs
        data['checks']['rides_m'][name] = round(sum(data['roads'][leg[:-1]]['length'] for leg in legs),3)
        for road_id in {leg[:-1] for leg in legs}:
            data['roads'][road_id]['routes'].append(name)
    timed = set(proof.get('timing', []))
    selected = list(dict.fromkeys(proof.get('powered', [])+sorted(timed)))
    logs = [evidence(n, yard, n in timed, routes) for n in selected]
    powered, pace = defaultdict(list), defaultdict(list)
    journeys, completed = [], {}
    for log in logs:
        if log['status'] != 'passed':
            continue
        for lap in log['laps']:
            if lap['route'] in routes and lap['route'] not in (16,19) and 'meters' in lap:
                journeys.append(lap['meters'])
                legs = original(lap['legs'])
                for name, itinerary in data['routes'].items():
                    if itinerary == legs:
                        completed.setdefault(name, []).append([log['name'], lap['meters']])
            for leg, lo, hi in lap['spans']:
                k = abs(leg)
                check(0 <= lo <= hi <= current[k]['axis'][-1][0]+.002, 'Evidence outside current axis')
                check(leg>0 or data['roads'][current[k]['road']]['direction']=='Two-way', 'Reverse one-way credit')
                if hi-lo < .5:
                    continue
                powered[k].append([lo,hi])
                if log['timing']:
                    pace[k].append([lo,hi])
    generated = defaultdict(list)
    sampled = defaultdict(lambda:defaultdict(set))
    def register(k, label, points):
        for _,x,y in points:
            cell = f'{int((12000-y)//1000):02}_{int((12000+x)//1000):02}'
            sampled[cell][label].add(k)
    strokes = []
    for slot, piece in current.items():
        k = piece['road']
        lo, hi = piece['parent_begin_m'],piece['parent_end_m']
        layer = 'Connected' if piece['connected'] else 'Generated only'
        start, end = piece['limits']
        strokes.append((k, layer, line(piece['axis'], start, end)))
        register(k,layer,(p for p in piece['axis'] if start<=p[0]<=end))
        entry = dict(slot=slot, key=piece['key'], start=round(lo+start,3), end=round(lo+end,3),
                     connected=piece['connected'], closed=sorted(piece['closed']), powered=[], timing=[],
                     personal=k in personal, directions=[])
        generated[k].append(entry)
        for source, field, style in [(powered, 'powered', 'Powered sweep'), (pace, 'timing', 'Timing sample')]:
            for a,b in merged(source.get(slot, [])):
                entry[field].append([round(a+lo,3),round(b+lo,3)])
                coords = line(piece['axis'],a,b)
                if coords:
                    strokes.append((k, style, coords))
                    register(k,style,(p for p in piece['axis'] if a<=p[0]<=b))
        for run in logs:
            if run['status']=='passed':
                for lap in run['laps']:
                    for leg in sorted(set(lap['legs'])):
                        if abs(leg)==slot:
                            entry['directions'].append(f"{run['name']} {leg:+d}")
    for k, road in data['roads'].items():
        road['district02'] = generated.get(k, [])
        road['current_blocks'] = [s for s in road['blocked'] if s not in opened]
    for k, cell in data['cells'].items():
        cell['district02'] = {layer:sorted(ids) for layer,ids in sampled[k].items()}
    layers['stops'] = [row for row in layers['stops'] if not row[0].endswith(' limit')]
    for x,y,*_ in text_rows(yard/'Closures.txt'):
        layers['stops'].append(['Limit',float(x),-float(y)])
    points = [p for _,_,line_points in strokes for p in line_points]
    xs,ys = zip(*points)
    limits = [min(xs),min(ys),max(xs),max(ys)]
    lengths = [b-a for spans in powered.values() for a,b in merged(spans)]
    total = sum(s['parent_end_m']-s['parent_begin_m'] for s in current.values())
    untested = sorted({p['road'] for k, p in current.items() if p['connected'] and not powered[k]})
    return dict(profile=yard.parent.name, geometry=digest(yard/'Surface.bin'), generated=round(total,3),
                baseline=round(measure(baseline),3), connected=round(measure(current),3),
                gain=round(measure(current)-measure(baseline),3), uniqueSweep=round(sum(lengths),3),
                untested=untested, completed=completed,
                longest=round(max(journeys,default=0),3), limits=limits, strokes=strokes,
                personal=sorted(personal), open=sorted(opened), pending=sorted(known-opened),
                notes=proof.get('notes',''), evidence=logs)


def write(out, data):
    check(out.resolve().is_relative_to(ROOT.resolve()), 'Private output under Saved/Expansion02 only')
    out.mkdir(exist_ok=True, parents=True)
    encoded = json.dumps(data, ensure_ascii=False, allow_nan=False, separators=(',',':'))
    (out/'Coverage.json').write_text(encoded, encoding='utf-8')
    shutil.copyfile(SURVEY/'network.json', out/'network.json')
    with (out/'Cells.csv').open('w',encoding='utf-8-sig',newline='') as f:
        table = csv.writer(f)
        labels = ('Connected','Generated only','Powered sweep','Timing sample')
        table.writerow(['id','stand','relief_m', *labels,'original_parts','earlier_evidence'])
        for key,cell in data['cells'].items():
            table.writerow([key,cell['stand'],json.dumps(cell['relief']),
                            *[', '.join(cell['district02'].get(label,[])) for label in labels],
                            ', '.join(cell['parts']),', '.join(cell['engine'])])
    with (out/'Roads.csv').open('w', encoding='utf-8-sig', newline='') as f:
        table = csv.writer(f)
        table.writerow(['id','name','source_m','status','segment','slot','start_m','end_m','powered_ranges_m',
                        'timed_ranges_m','powered_legs','reviewed_by_owner','blocked','access','earlier_evidence'])
        for key,r in data['roads'].items():
            for item in r['district02'] or [{}]:
                status = ('Connected' if item['connected'] else 'Generated') if item else (
                          'Separate study' if key=='TR-07' else 'Held' if key.startswith('TR-') else 'Source only')
                table.writerow([key,r['name'],r['length'],status,item.get('key'),item.get('slot'),
                                item.get('start'),item.get('end'),json.dumps(item.get('powered', [])),
                                json.dumps(item.get('timing', [])),', '.join(item.get('directions', [])),
                                item.get('personal',False),', '.join(r['current_blocks']),r['access'],r['rider']])
    old = (SURVEY/'Review.html').read_text(encoding='utf-8')
    image = re.search(r'relief.src="data:image/png;base64,([^"]+)"',old).group(1)
    template = Path(__file__).with_name('expansion_survey.html').read_text(encoding='utf-8')
    html = template.replace('@@RELIEF@@',image).replace('@@DATA@@',encoded.replace('<',r'\u003c'))
    (out/'Review.html').write_text(html, encoding='utf-8')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--yard', type=Path, required=True)
    cli.add_argument('--manifest', type=Path)
    cli.add_argument('--out', type=Path, default=ROOT/'Atlas')
    args = cli.parse_args()
    manifest = json.loads(args.manifest.read_text(encoding='utf-8-sig')) if args.manifest else {}
    payload = json.loads((SURVEY/'Coverage.json').read_text(encoding='utf-8'))
    result = payload['district'] = district(payload, args.yard, manifest)
    write(args.out, payload)
    print(json.dumps({k:v for k,v in result.items() if k != 'strokes'}))
