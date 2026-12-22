"""Compare completed VerifyFireTowerM6 runs on the same frozen binary pair."""
import json
import re
import sys
from pathlib import Path
import numpy as np


def match(ok, message):
    if not ok:
        raise ValueError(message)


def read(folder, name):
    return (folder / 'Saved' / name).read_bytes()


def summary(folder, hashes):
    info = json.loads((folder / 'trial.json').read_bytes())
    log = (folder / 'run.log').read_text(encoding='utf-8')
    match(hashes == info['sha256'] and info['generation'] in log, folder)
    match(re.search(r'FireTowerTest PASSED checks=\d+ failures=0', log), folder)
    out = dict(ready_s=round(info['startupSec'], 3), peak_MiB=round(info['peakBytes']/2**20, 2),
               video_MiB=round((info['dedicatedBytes'] or 0)/2**20, 2) or None,
               loaded=info['generation'].strip(), holds=log.count('TowerStream event=hold '),
               active_ms=re.findall(r'event=active tile=(\w+) gen=(\d+).*?elapsedMs=([\d.]+)', log))
    if folder.name.endswith('Drive'):
        d = np.genfromtxt(folder/'Saved/TowerM5Drive.csv', delimiter=',', names=True, dtype=None, encoding='utf8')
        out['rows'] = len(d)
        out['unsupported'] = int(((d['frontReach']==0) | (d['rearReach']==0)).sum())
        match(not out['unsupported'] and not out['holds'], folder)
    if folder.name.endswith('Cycle'):
        traces = re.findall(r'M6Witness .*?duplicate=(\d+) cookedMm=([\d.]+) display=(\d+) displayMm=([\d.]+)',log)
        if traces:
            t = np.asarray(traces,float)
            match(not t[:,0].any() and t[:,2].all(), folder)
            out.update(witnesses=len(t), cooked_mm=float(t[:,1].max()), display_mm=float(t[:,3].max()))
    if folder.name.endswith('Pace'):
        d = np.genfromtxt(folder/'Saved/TowerM5Pace.csv',delimiter=',',names=True,dtype=None,encoding='utf8')
        match(not d['dropped'].any() and not out['holds'], folder)
        for road in sorted(set(d['road'])):
            warm = d[(d['road']==road) & (d['round']>0)]
            match(len(set(warm['pass']))==6 and set(warm['round'])=={1,2,3}, folder)
            w = warm['wallMs']
            out[road] = dict(frames=len(w), ms=np.percentile(w,[50,95,99,100]).round(4).tolist(),
                             slow=int(sum(w>33.3)), stalls=int(sum(w>50)),
                             slow_stations=warm['station'][w>33.3].round(2).tolist(),
                             resident_MiB=re.findall('road='+road+r' dir=.*?residentMiB=([\d.]+)',log)[2:])
    return out


def main(trial):
    hashes = (trial/'freeze.txt').read_text().splitlines()
    result = {p.parent.name:summary(p.parent, hashes) for p in sorted(trial.glob('*/trial.json'))}
    base = read(trial/'DDrive','TowerM5Drive.csv')
    match(read(trial/'BaseEDrive','TowerM5Drive.csv').startswith(base), 'D vs base E drive')
    for group in [('DDrive','DCycle','DViews','BaseECycle','BaseEDrive','RestoredECycle'),
                  ('PrecisionECycle','FreshPrecisionECycle','PrecisionEDrive'),
                  ('BendECycle','FreshBendECycle','BendEDrive','BendEViews')]:
        ref = read(trial/group[0],'TowerM6Scenery.csv')
        for name in group[1:]:
            match(ref==read(trial/name,'TowerM6Scenery.csv'),name)
    def probes(name):
        return re.findall(r'M6(?:Witness|Edge) (.*)',(trial/name/'run.log').read_text(encoding='utf8'))
    for a,b in [('Base','Restored'),('Precision','FreshPrecision'),('Bend','FreshBend')]:
        x,y = probes(a+'ECycle'),probes(b+'ECycle')
        match(x and x==y, a+' loaded probes')
    for suffix in ('Up','Down'):
        a,b = [np.loadtxt(trial/(side+suffix)/'Saved/TowerDrive.csv',delimiter=',',skiprows=1)
               for side in ('D','E')]
        match(np.array_equal(a[:,[0,1,2,3,6]], b[:,[0,1,2,3,6]]), suffix)
    print(json.dumps(result, indent=2))


if __name__=='__main__':
    main(Path(sys.argv[1]))
