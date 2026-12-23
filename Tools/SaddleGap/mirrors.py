"""Read -SaddleMirrorTrace runs separately from uninstrumented timings."""
import re
import sys
from pathlib import Path
from statistics import mean
from report import percentile

root = Path(__file__).resolve().parents[2] / 'Saved' / 'SaddleGap01' / 'Runs'
pattern = re.compile(r'SaddleMirror frame=(\d+) time=([\d.]+) dtMs=([\d.]+) scheduled=(\d) '
                     r'ageMs=([\d.]+) hz=([\d.]+) reset=(\d)')


def trace(file):
    body = file.read_text(errors='replace')
    all_ticks = list(pattern.finditer(body))
    if not all_ticks or 'FireTowerTest PASSED' not in body:
        return
    captures = [m for m in all_ticks if m[4] == '1']
    ids = set(m[1] for m in captures)
    resets = set(m[1] for m in all_ticks if m[7] == '1')
    start = next((m.start() for m in re.finditer(r'SaddlePace start=|SaddleFast riding case=0', body)), 0)
    ticks = [m for m in all_ticks if m.start() >= start]
    if not ticks:
        return
    warm = float(ticks[0][2]) + 2
    scheduled = [m for m in captures if float(m[2]) >= warm]
    if len(scheduled) < 2:
        return
    hz = (len(scheduled)-1) / (float(scheduled[-1][2])-float(scheduled[0][2]))
    ages = [float(m[5]) for m in scheduled[1:]]
    print(file.parent.name, 'captures', len(scheduled), 'Hz', round(hz, 2), 'mean/p95/max ms',
          *(round(v, 2) for v in (mean(ages), percentile(ages, .95), max(ages))),
          'duplicates', len(captures)-len(ids), 'reset frames', len(resets), 'missed', len(resets-ids))


if __name__ == '__main__':
    for path in sorted(root.glob((sys.argv[1] if len(sys.argv) > 1 else '*') + '/run.log')):
        trace(path)
