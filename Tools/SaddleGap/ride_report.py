"""Review fullscreen SaddleFast proof separately from the repeatable pace benchmark."""
import csv
import re
import sys
from pathlib import Path

from report import mean, percentile


def review(path):
    log = (path.parents[1] / 'run.log').read_text(errors='replace')
    with path.open(encoding='utf-8-sig') as f:
        rows = list(csv.DictReader(f))
    print(path.parents[1].name)
    for token in ('-fullscreen', 'EngineVoice V2 recorded layer active', 'SaddleFast pause station=',
                  'SaddleFast resume station=', 'SaddleCheck courses=6 recoveries=6 failures=0',
                  'FireTowerTest PASSED'):
        if token not in log:
            raise ValueError('Missing ' + token)
    pause, resume = log.index('SaddleFast pause station='), log.index('SaddleFast resume station=')
    start = log.index('SaddleFast riding case=0')
    print('mark log lines startup/drive/pause/after', [s.count('Marking Job Queue overflow') for s in
          (log[:start], log[start:pause], log[pause:resume], log[resume:])], 'pool', log.lower().count('page pool overflow'))
    moving = [r for r in rows if r['phase'] == '1' and int(r['paused']) == 0 and float(r['mps']) >= 2.]
    wall = [float(r['wallMs']) for r in moving]
    print('motion >=2 m/s, n, fps, mean/p95/p99/max ms', len(wall),
          *(round(v, 2) for v in (1000/mean(wall), mean(wall), percentile(wall, .95), percentile(wall, .99), max(wall))))
    print('whole trace s, dropped delta incl. resets', round(sum(float(r['wallMs']) for r in rows)/1000, 2),
          int(rows[-1]['dropped'])-int(rows[0]['dropped']))
    for case in range(6):
        match = re.search(rf'SaddleFast case={case} station=([.\d]+) seamMps=([.\d]+)', log)
        if not match:
            raise ValueError('Missing crossing ' + str(case))
        drive = [r for r in moving if int(r['course']) == case]
        index = min(range(len(drive)), key=lambda i: abs(float(drive[i]['station'])-float(match[1])))
        print('case', case, 'station/speed', *match.groups(), 'peak ms within two moving frames of straddle',
              max(float(r['wallMs']) for r in drive[max(0,index-2):index+3]))


if __name__ == '__main__':
    root = Path(__file__).resolve().parents[2] / 'Saved' / 'SaddleGap01' / 'Runs'
    review(sorted(root.glob((sys.argv[1] if len(sys.argv)>1 else '*') + '/Saved/SaddleFast.csv'))[-1])
