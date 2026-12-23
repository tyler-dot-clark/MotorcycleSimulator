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
    # A fixed sky with the same hour as a cycling one is not interchangeable.
    label = re.search(r'-Pace(\d)-([.\d]+)-([.\d]+)(-Down)?(?:-|$)', folder.name)
    run = re.search(r'SaddlePace start=([\d.]+) sign=(-?1) duration=([\d.]+)', body)
    if label:
        sky = {'12': ('0', '0'), '18': ('1', '0')}.get(label[2])
        verified &= bool(clock and run and abs(float(clock[3])-float(label[2])) < .01
                         and (clock.group(1, 2) == sky if sky else clock[2] == '1')
                         and float(run[1]) == float(label[3])
                         and int(run[2]) == (-1 if label[4] else 1)
                         and re.search(r'Saddle FC-0079 .* layer=' + label[1], body))
    controlled = all(t in body for t in (
        'Using Forced RHI: D3D12', 'systemresolution.resx="1920"', 'systemresolution.resy="1080"',
        'AA=TAA scale=100 grass=2 trees=2 shadows=2 mirrors=30 Hz',
        'r.VSync = "0"', 't.MaxFPS = "0"', '-RenderOffscreen', '-nosound'))
    start = body.find('SaddlePace start=')
    marking = [m.start() for m in re.finditer('Marking Job Queue overflow', body)]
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
            init[1] if init else '', init[2] if init else '', controlled,
            run[3] if run else '', sum(i < start for i in marking), sum(i >= start for i in marking),
            len(re.findall('page pool overflow', body, re.I)), frames[0]['dropped'],
            int(rows[-1]['dropped']) - int(frames[0]['dropped'])]


if __name__ == '__main__':
    root = Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[2]/'Saved'/'SaddleGap01'/'Runs'
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow(('run,pass,n,fps,initialMaxMs,avgMs,p95Ms,p99Ms,maxMs,gameMs,renderMs,gpuMs,'
                  'dropped,peakMiB,deviceMiB,sceneBuildSec,cellChanges,crossingMaxMs,'
                  'startupDiscardedSteps,startupMaxMs,controlled,seconds,markStartup,markRide,pool,settleDropped,warmDropped').split(','))
    pattern = sys.argv[2] if len(sys.argv) > 2 else '*'
    for path in sorted(root.glob(pattern + '/Saved/SaddlePace.csv')):
        out.writerow(summarize(path))
