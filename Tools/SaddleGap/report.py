"""Summarize actual frame samples. Uses only the Python standard library."""
import csv
import math
from pathlib import Path
import re
from statistics import mean
import sys


def percentile(values, p):
    return sorted(values)[math.ceil(len(values) * p) - 1]


def summarize(path):
    with path.open(encoding="utf-8-sig") as file:
        rows = list(csv.DictReader(file))
    folder = path.parents[1]
    frames = [r for r in rows if float(r['seconds']) >= 2.]
    if not frames:
        raise ValueError("Insufficient frames")
    wall = [float(r["wallMs"]) for r in frames]
    samples = folder / "device.csv"
    gpu = []
    if samples.exists():
        with samples.open(encoding="utf-8-sig") as file:
            gpu = [int(r[1]) for r in csv.reader(file) if len(r) == 3 and r[1].strip().isdigit()]
    body = (folder / "run.log").read_text(errors="replace")
    verified = 'FireTowerTest PASSED' in body and 'SaddlePace end' in body
    # Reject early diagnostics that sought a different clock time without loading its sky.
    hour = re.search(r'SaddlePace start=.*?hour=([0-9.]+)', body)
    clock = re.search(r'County clock preset=(\d+) cycle=(\d+) hour=([0-9.]+)', body)
    verified &= bool(hour and clock and abs(float(clock[3])-float(hour[1])) < .01)
    crossings = [i for i in range(1, len(rows)) if rows[i]['cell'] != rows[i-1]['cell']]
    # Inspect five sampled frames around each recorded road cell change.
    seam = [float(row['wallMs']) for i in crossings for row in rows[max(0, i-2):i+3]]
    scene = re.search(r'Saddle scene ready .*?build=([0-9.]+)s', body)
    init = re.search(r'Timing20 mode=Ride phase=init .*?discarded=(\d+).*?maxMs=([0-9.]+)', body)
    memory = re.search(r'peakMiB=([0-9.]+)', body)
    return [folder.name, verified, len(frames), round(1000 / mean(wall), 2),
            round(max(float(r['wallMs']) for r in rows if float(r['seconds']) < 2.), 2),
            *(round(ms, 2) for ms in (mean(wall), percentile(wall, .95), percentile(wall, .99), max(wall))),
            *(round(mean(float(r[col]) for r in frames), 2) for col in ('gameMs', 'renderMs', 'gpuMs')),
            rows[-1]['dropped'], memory[1] if memory else '', max(gpu, default=''),
            scene[1] if scene else '', len(crossings), round(max(seam), 2) if seam else '',
            init[1] if init else '', init[2] if init else '']


if __name__ == '__main__':
    root = Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[2]/'Saved'/'SaddleGap01'/'Runs'
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow(('run,pass,n,fps,initialMaxMs,avgMs,p95Ms,p99Ms,maxMs,gameMs,renderMs,gpuMs,'
                  'dropped,peakMiB,deviceMiB,sceneBuildSec,cellChanges,crossingMaxMs,'
                  'startupDiscardedSteps,startupMaxMs').split(','))
    for path in sorted(root.glob('*/Saved/SaddlePace.csv')):
        out.writerow(summarize(path))
