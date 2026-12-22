"""Drive the matched resident comparison from VerifyFireTowerM2.ps1."""
import csv
import json
import re
import shutil
import sys
from pathlib import Path

from generate import IDS, ROOT, check, digest, generate, reference, write

sys.path.insert(0, str(ROOT/'Tools/FireTowerM1'))
from verify import WORK, REPORT, git, motion, run_editor, stats


def lines(log, key):
    return re.findall(r'FireTowerM2 '+key+r' [^\r\n]+', log)


def reject(report, failure, tile):
    damaged = WORK/('fixture-'+failure)
    shutil.copytree(WORK/'A', damaged, ignore=shutil.ignore_patterns(tile) if failure=='missing' else None)
    if failure=='corrupt':
        with (damaged/tile).open('r+b') as f:
            f.seek(2048)
            byte = f.read(1)[0]
            f.seek(-1, 1)
            f.write(bytes([byte ^ 1]))
    _, log, record, _, _ = run_editor(failure, '-FireTowerM2Check', f'-FireTowerM2="{damaged}"', report)
    check(re.search(r'FireTowerM2 rejected .*[/\\]'+re.escape(tile)+' missing or changed', log) and
          all(s not in log for s in ('Ride ready','Fire Tower loaded','FireTowerM1 loaded',
                                     'FireTowerM2 resident','Fatal error','Unhandled Exception','Ensure condition failed')),
          f'Invalid {tile} rejection, see {failure}/run.log')
    record['expected_rejection'] = tile
    write(REPORT,report)


def profile(folder, log, record, crossings):
    observed = re.findall(r'FireTowerM2 crossed run=(\d+) boundary=(\d+) round=(\d+)',log)
    check(sorted(tuple(map(int, row)) for row in observed) ==
          sorted((i,1+(i-8)//2,n) for n in range(4) for i in range(8,26)), 'Missing straddling event')
    record.update(motion(folder,log,crossings,runs=26))
    frames = []
    for n in range(1,4):
        with (folder/'Saved'/f'TowerMotion{n}.csv').open() as f:
            frames.extend(r for r in csv.DictReader(f) if r['type']=='frame')
    record['over_budget'] = sum(float(r['wallDt'])>1/60 for r in frames)
    record['base_warm_ms'] = stats([r for r in frames if int(r['run'])<8],crossings)
    record['crossing_warm_ms'] = stats([r for r in frames if int(r['run'])>=8],crossings)
    record['per_crossing_ms'] = [stats([r for r in frames if int(r['run']) in (8+2*i,9+2*i)],crossings)
                                 for i in range(9)]
    with (folder/'gpu.csv').open() as f:
        vram = [int(row[-1]) for row in csv.reader(f) if len(row)==3 and row[-1].strip().isdigit()]
        record['device_peak_mib'] = max(vram,default=None)


def test(report, mode, case, options):
    name = mode+'-'+case
    path = WORK/'A' if mode=='M2' else Path(report['source'])
    folder,log,r,result,_ = run_editor(name,'-FireTowerM2Check '+options,f'-FireTower{mode}="{path}"',report)
    passed = re.search(r'FireTowerTest PASSED checks=(\d+) failures=0',log)
    check(not r['errors'] and result.returncode==0 and passed and 'Ride ready' in log and
          'Fire Tower loaded' not in log, f'{name} failed, inspect {folder}/run.log')
    r.update(checks=int(passed[1]), owners=lines(log,'owners'), display=re.search('County display .+',log)[0],
             setup_s=float(re.search(r'Fire Tower triangles=.*setup=([\d.]+)s',log)[1]),
             init_s=float(re.search(r'\(Engine Initialization\) Total time: ([\d.]+)',log)[1]))
    check('Fire Tower planting plan=D21DA2DD misplaced=0' in log and
          'Fire Tower rails=21 (1961.78m) walls=12 (1166.87m)' in log and
          len(r['owners'])==4 and all('duplicates=0 missing=0' in x for x in r['owners']), 'Scene drift')
    check(report.setdefault('owners',r['owners'])==r['owners'], 'Unmatched scene identities')
    if mode=='M1':
        check(f'FireTowerM1 loaded QTROAD01 blended from {path}' in log and
              'source=offline stations=5063 vertices=186584 faces=372578 sha1=C7C1E212E8A6CDD3BE468ABB7FE44F13912F6FF0' in log and
              'FireTowerM2 resident' not in log, 'Wrong control')
    else:
        check(f'FireTowerM2 resident QTCELL02 stations=5063 rootFaces=0 from {path}' in log
              and 'FireTowerM1 loaded' not in log, 'Fallback')
        r['tiles'] = lines(log,'tile=\\w+.cell')+lines(log,'rendered')+lines(log,'support')
        for i,tile in enumerate(IDS):
            cell = report['data']['cells'][tile]
            check(f"tile={tile}.cell vertices={cell['vertices']} faces={cell['faces']} queryParent=" in log and
                  f"rendered tile={i} faces={cell['faces']} " in log and
                  re.search(rf'support tile={i} panels=[1-9]\d* triangles=[1-9]',log), f'Incomplete {tile}')
    if case=='motion':
        profile(folder,log,r,report['crossings'])
    else:
        r['warp_mm'] = float(re.search(r'cross sections maxWarpMm=([\d.]+)',log)[1])
        r['seams'] = lines(log,r'seam=\d+')
        r['cooked'] = lines(log,'cooked')
        direction = -1 if case=='down' else 1
        check(r['warp_mm']<.25 and len(r['seams'])==9 and len(r['cooked'])==1 and
              'sliver=5' in r['cooked'][0] and
              all(f"seam={i} traces={30 if i==8 else 25} " in log for i in range(1,10)) and
              all(key in log for key in (f'drive dir={direction} verge=0', 'FireTowerTest edge Z=',
                  'verge boundary=1 grass=1 rejoin=1',f'landing boundary=8 dir={direction}',
                  f'recovered boundary=7 dir={direction}')), 'Boundary checks incomplete')
        if case=='up':
            views = sorted(p.name for p in (folder/'Saved/Screenshots').rglob('FireTower*.png'))
            check(len(views)==21 and report.setdefault('views',views)==views, 'Unmatched views')
    write(REPORT,report)
    print(name,'passed',r['checks'],'checks',len(r['warnings']),'warnings',flush=True)


def verify(report):
    reg = json.loads((WORK/'regression.json').read_text(encoding='utf-8-sig'))
    check(report['revision']==git('rev-parse','HEAD')==reg['revision'] and reg['status']=='Passed' and
          {'Build','County60','Pitch'} <= {x['id'] for x in reg['tests'] if x['status']=='Passed'}, 'Stock checks')
    report.update(module=reg['module'],regression=reg['output'],sessions={})
    reject(report,'missing','NE.cell')
    reject(report,'corrupt','SW.cell')
    for case,options in [('up','-FireTowerViews'),('down','-FireTowerDown'),('motion','-FireTowerMotion -FireTowerM1Profile')]:
        for mode in ('M1','M2'):
            test(report,mode,case,options)
    a,b = [report['sessions'][v+'-motion'] for v in ('M1','M2')]
    check(a['settings']==b['settings'] and a['display']==b['display'], 'Unmatched preset')
    report['p99_change_percent'] = 100*(b['warm_ms']['p99']/a['warm_ms']['p99']-1)
    for dest in [WORK/'A',WORK/'B']:
        check(digest(dest/'manifest.json')==report['manifest_sha256'] and
              digest(dest/'QT.route')==report['data']['route']['sha256'] and
              all(digest(dest/(k+'.cell'))==report['data']['cells'][k]['sha256'] for k in IDS), 'Output changed')
    check(str(reference())==report['source'] and git('rev-parse','HEAD')==report['revision'], 'Inputs changed')
    report['passed'] = True
    write(REPORT,report)
    print('M2 automated comparison passed', REPORT)


if __name__=='__main__':
    if sys.argv[1]=='build':
        run = generate(WORK)
        crossings = [float(v) for line in run['audit'] for v in re.findall(r' center=([\d.]+)',line)]
        check(len(crossings)==9,'Missing crossing survey')
        run.update(revision=git('rev-parse','HEAD'),status=git('status','--short'),crossings=crossings,passed=False)
        write(REPORT,run)
        print('M2 clean builds match',run['manifest_sha256'])
    elif sys.argv[1]=='ride':
        verify(json.loads(REPORT.read_text()))
