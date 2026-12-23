"""Read UE's separate profiling captures. Never substitute these frames for timing runs."""
import csv
import re
import sys
from pathlib import Path
from statistics import mean

root = Path(__file__).resolve().parents[2] / 'Saved' / 'SaddleGap01' / 'Runs'
keys = ['VSM/REQUESTED_THIS_FRAME_PAGES', 'VSM/STATIC_INVALIDATED_PAGES',
        'VSM/DYNAMIC_INVALIDATED_PAGES', 'VSM/WPO_CONSIDERED_PAGES',
        'VSM/NON_NANITE_INSTANCES_DRAWN', 'GPU/ShadowDepths', 'GPU/ShadowProjection',
        'GPU/Basepass', 'GPU/TAA', 'GPU/Postprocessing']


def measure(folder):
    body = (folder / 'run.log').read_text(errors='replace')
    if 'FireTowerTest PASSED' not in body:
        return
    path = next(folder.glob('Saved/Profiling/CSV/*.csv'), None)
    if not path:
        return
    csv.field_size_limit(32*1024*1024)
    with path.open(encoding='utf-8-sig') as f:
        rows = [r for r in csv.DictReader(f) if (r.get('VSM/OVERFLOW_FLAGS') or '').isdigit()]
    if not rows:
        raise ValueError('No VSM frame statistics in ' + str(path))
    flags = [int(r['VSM/OVERFLOW_FLAGS']) for r in rows]
    warm = rows[80:]
    counts = [sum(bool(v & mask) for v in data) for mask, data in [(1, flags[:80]), (1, flags[80:]), (4, flags)]]
    costs = [round(mean(float(r[k] or 0) for r in warm), 3) for k in keys]
    overlaps = re.findall(r'overlap performance Warning, (\d+), .*?\.([A-Za-z0-9_]+)\s*$', body, re.M)
    names = dict(re.findall(r'Saddle caster (\w+) group=(\w+)', body))
    top = sorted(((int(n), names.get(id_, id_)) for n, id_ in overlaps), reverse=True)
    yield [folder.name, len(rows), *counts, body.count('Marking Job Queue overflow'), *costs,
           ' '.join(f'{key}:{n}' for n,key in top[:4])]


if __name__ == '__main__':
    writer = csv.writer(sys.stdout, lineterminator='\n')
    writer.writerow(['run','sampled','markFirst80','markLater','pool','logLines',*keys,'topBounds'])
    for run in sorted(root.glob(sys.argv[1] if len(sys.argv)>1 else '*')):
        if run.is_dir() and (run/'run.log').exists():
            writer.writerows(measure(run))
