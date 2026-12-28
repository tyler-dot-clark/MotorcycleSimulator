"""Read a Graphics 01 check folder or private pointer. Keep readbacks out of timing."""
import argparse
import json
import math
import re
from pathlib import Path
from statistics import mean

from materials01_metrics import check, delivery, laps, memory, mirror_trace, pacing, text, timing


def report(path):
    folder = Path(text(path)) if path.is_file() else path
    log = text(folder / 'run.log')
    match = re.search(r'LogInit: Command Line: (.*)', log)
    check(match and 'FireTowerTest PASSED' in log, 'incomplete run')
    args = match[1].split()
    check(all(x in args for x in ('-MapCReal', '-PaceMetrics', '-ResX=1920', '-ResY=1080',
                                  '-Vegetation06', '-Materials01', '-Performance021')), 'unexpected timing configuration')
    check('Veg06 converted=10557 fallback=0' in log and 'Materials01 active=1' in log, 'asset fallback')
    check(not any(x in args for x in ('-P021Capture', '-MapCShots', '-P021Events', '-SaddleMirrorTrace',
                                      '-SaddleFreezeMirrors', '-MapCPacingTrace', '-P2Freeze')), 'capture in timing data')
    plants = sum(map(int, re.findall(r'BoathouseCrop .*? plants=(\d+)', log)))
    check(plants == (162097 if '-LandingFields01' in args else 4426), f'crop count {plants}')
    field = re.search(r'Materials01 active=1 .*?field=(\S+)', log)
    clumps = re.search(r'G01 field clumps=(\d+)', log)
    if clumps:
        check('-Graphics01' in args and int(clumps[1]) > 0 and field and
              field[1] == '/Game/ArtLab/Materials01/M_FieldDistance.M_FieldDistance',
              'missing pasture material or field clumps')
    trace = mirror_trace(log) if '-P2Delivery' in args else None
    samples = list(memory(folder))
    inputs = dict(re.findall(r'G01 ([rt]\.\S+?)=(\S+)', log))
    if '-Graphics01' in args:
        check('G01 preset=' in log and 'G01 rear=' in log and 't.MaxFPS' in inputs, 'missing runtime settings')
    variants = re.findall(r"G01 study pass=\d+ (\S+)", log)
    selected = re.findall(r"G01 preset=(.*)", log)
    peaks = list(map(int, re.findall(r"G01 peakOverBudgetBytes=(\d+)", log)))
    result = dict(name=path.stem, plants=plants, clumps=int(clumps[1]) if clumps else 0,
                  field=field[1] if field else None, config=inputs if not variants else {}, dll=text(folder / 'DLL.sha256'),
                  warnings=len(re.findall('texture streaming pool.*over|page pool overflow|P2Delivery (?:unreadable|skipped)', log, re.I)),
                  legs=[])
    rows, seen = [], []
    for start, info, warm in laps(folder, log):
        index = len(result['legs'])
        if variants:
            info['study'] = variants[index-1] if index else "reference"
        if peaks:
            info['peakOverBudgetBytes'] = peaks[index]
        if selected:
            info['selection'] = selected[index if variants else 0]
        observations = [s for s in samples if warm[0]['seconds'] <= (s[0] - start).total_seconds() <= warm[-1]['seconds']]
        if trace:
            info.update(delivery(warm, trace))
        else:
            info.update(timing(warm, observations))
            pace = pacing(warm)
            for k in ('slowestHz', 'slowFrom', 'slowTo', 'lateStreak', 'mirrorHz'):
                info[k] = pace.get(k)
            worst = max(warm, key=lambda r: r['wallMs'])
            info['worstStation'] = worst['station']
            info['overBudget'] = [(r['station'], r['wallMs']) for r in warm if r['wallMs'] > 16.67]
            info['worst142'] = max((r['wallMs'] for r in warm if r['road'] == 22 and 142 <= r['station'] <= 146), default=None)
        rows.extend(warm)
        seen.extend(observations)
        result['legs'].append(info)
    check(rows, 'no verified legs')
    if peaks:
        check(len(peaks) == len(result['legs']), 'partial pool samples')
    if variants:
        requested = next(x.split('=',1)[1] for x in args if x.startswith('-StudySequence='))
        check(variants == requested.split('~') and len(result['legs']) == 1+len(variants), 'incomplete variants')
        return result
    total = delivery(rows, trace) if trace else timing(rows, seen)
    if not trace:
        wall = sorted((r['wallMs'] for r in rows), reverse=True)
        total['low01Fps'] = 1000 / mean(wall[:math.ceil(len(rows) / 1000)])
    total['lost'] = sum(x['fullLost'] for x in result['legs'])
    result['total'] = total
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('runs', nargs='+', type=Path)
    parser.add_argument('--json', action='store_true')
    options = parser.parse_args()
    reports = [report(p) for p in options.runs]
    if options.json:
        print(json.dumps(reports, indent=2, allow_nan=False))
    else:
        for item in reports:
            for row in [item['total']] if 'total' in item else item['legs']:
                print(item['name'], row.get('study', ''), 'warnings', item['warnings'], ' '.join(
                    f'{k}={v:.2f}' for k, v in row.items() if isinstance(v, (int, float))))
