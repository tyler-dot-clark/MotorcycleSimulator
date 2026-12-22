"""Run from VerifyFireTowerM1.ps1 using UE's standard-library Python."""
import csv
import json
import math
from pathlib import Path
import re
import shutil
import statistics
import subprocess
import sys
import time

from road import ROOT, INPUT, build_pair, check_inputs, digest, require, save

WORK = Path.cwd()
EDITOR = Path(sys.argv[2]) / 'Engine/Binaries/Win64/UnrealEditor.exe'
REPORT = WORK/'report.json'
BASE = ('/Game/Maps/FlintBend -ManualRide -WheelRide -BalanceRide -County -CountyShowcase '
        '-dx12 -noraytracing -nosplash -game -NoLiveCoding -FireTowerRide -SkipTitle -FireTowerBlend '
        '-CountyTest -unattended -nosound -RenderOffscreen -windowed -ResX=1920 -ResY=1080 '
        '-ExecCmds="r.MaxAnisotropy 16,r.Tonemapper.Sharpen 0.35,r.Lumen.Reflections.Allow 0,'
        'r.Lumen.DiffuseIndirect.Allow 0,r.VSync 0,t.MaxFPS 0"')


def git(*args):
    return subprocess.check_output(['git','-C', ROOT, *args], text=True).strip()


def stats(rows, crossings):
    times = sorted(float(r['wallDt'])*1000 for r in rows)
    require(times and all(math.isfinite(t) and t > 0 for t in times), 'Invalid wall times')
    spikes = []
    for r in rows:
        if float(r['wallDt'])*1000 > 33.3:
            s = float(r['s'])
            spikes.append(dict(run=int(r['run']), station=s, frame=int(r['frame']),
                               ms=1000*float(r['wallDt']), nearest_m=min(abs(s-x) for x in crossings)))
    return dict(frames=len(times), median=statistics.median(times), p95=times[math.ceil(.95*len(times))-1],
                p99=times[math.ceil(.99*len(times))-1], worst=max(times), over33_3=len(spikes), spikes=spikes)


def motion(folder, log, crossings, runs=8):
    rounds, warm = [], []
    require('FireTowerM1 helmet noon size=1920x1080 cap=0.00 vsync=0' in log, 'Mismatched viewport or synchronization')
    require(log.count('FireTowerTest moving run=') == 4*runs, 'Incomplete motion passes')
    for n in range(4):
        path = folder/'Saved'/('TowerMotion%d.csv'%n if n else 'TowerMotion.csv')
        with path.open(newline='') as f:
            rows = list(csv.DictReader(f))
        frames = [r for r in rows if r['type']=='frame']
        sections = []
        for k in range(runs):
            steps = {int(r['step']):r for r in rows if r['type']=='step' and int(r['run'])==k}
            view = [r for r in frames if int(r['run'])==k and int(r['step'])>=24]
            require(len(steps)>=198 and len(view)>10, f'Incomplete motion window {n}/{k}')
            require(all(float(r['frontN'])>0 and float(r['rearN'])>0 and
                        float(r['frontGrip'])==float(r['rearGrip'])==1 and
                        abs(float(r['actorPitch'])-float(r['chord']))<.003 for r in steps.values()),
                    f'Support or pitch disagreement {n}/{k}')
            def jump(values):
                return max(abs(a-b) for a,b in zip(values,values[1:]))
            sections.append(dict(run=k, helmet_deg=jump([float(r['helmetPitch']) for r in view]),
                eye_mm=1000*jump([float(r['helmetZ'])-float(steps[int(r['step'])]['z']) for r in view]),
                min_load_n=min(min(float(r['frontN']),float(r['rearN'])) for r in steps.values())))
        mem = re.search(rf'FireTowerM1 pass={n} residentMiB=([\d.]+) peakMiB=([\d.]+)',log)
        require(mem, f'Missing memory sample for pass {n}')
        rounds.append(dict(wall_ms=stats(frames,crossings), sections=sections,
            resident_mib=float(mem[1]), peak_mib=float(mem[2]),
            dropped=int(frames[-1]['dropped'])-int(frames[0]['dropped'])))
        if n: warm.extend(frames)
    return dict(rounds=rounds, warm_ms=stats(warm,crossings),
                settings=re.search(r'FireTowerM1 helmet noon .+',log)[0])


def run_editor(name, options, source_flags, report):
    folder = WORK/name
    folder.mkdir()
    logpath = folder/'run.log'
    flags = f'{BASE} -UserDir="{folder}" -abslog="{logpath}" {options}'
    flags += ' '+source_flags
    cmd = subprocess.list2cmdline([str(EDITOR), str(ROOT/'MotorcycleSimulator.uproject')])+' '+flags
    save(folder/'launch.json',dict(command=cmd, profile='fresh, isolated, no personal files'))
    print('Running',name,flush=True)
    gpu = None
    profile = '-FireTowerM1Profile' in options
    start = time.monotonic()
    with (folder/'gpu.csv').open('w') as stream:
        if profile and shutil.which('nvidia-smi'):
            gpu = subprocess.Popen(['nvidia-smi','--query-gpu=timestamp,name,memory.used',
                '--id=0','--format=csv,noheader,nounits','--loop-ms=500'],
                stdout=stream,stderr=subprocess.STDOUT,creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            result = subprocess.run(cmd,cwd=ROOT,timeout=480)
        finally:
            if gpu and gpu.poll() is None:
                gpu.terminate()
                gpu.wait()
    log = logpath.read_text(encoding='utf-8-sig',errors='replace')
    errors = [line for line in log.splitlines() if re.search(r': Error:|Fatal error|Ensure condition failed|Unhandled Exception', line)]
    record = dict(elapsed_s=round(time.monotonic()-start,3),exit=result.returncode,
                  warnings=[line for line in log.splitlines() if ': Warning:' in line],errors=errors)
    report['sessions'][name] = record
    save(REPORT,report)
    return folder, log, record, result, gpu


def session(name, data, options, report, negative=False):
    source_flags = f'-FireTowerM1="{data}"' if data else '-FireTowerM1Check'
    folder, log, record, result, gpu = run_editor(name, options, source_flags, report)
    logpath = folder/'run.log'
    errors = record['errors']
    profile = '-FireTowerM1Profile' in options
    if negative:
        require('FireTowerM1 rejected' in log and 'Ride ready' not in log and 'Fire Tower loaded' not in log
                and 'FireTowerM1 loaded' not in log and 'Fatal error' not in log and 'Unhandled Exception' not in log,
                f'Bad candidate did not fail closed, see {logpath}')
        record['expected_rejection'] = True
        return
    passed = re.search(r'FireTowerTest PASSED checks=(\d+) failures=0',log)
    require(not errors and result.returncode==0 and passed, f'{name} failed, see {logpath}')
    source = 'offline' if data else 'control'
    actual = re.search(rf'FireTowerM1 source={source} stations=5063 vertices=186584 faces=372578 sha1=(\w+)', log)
    require(actual and actual[1].lower()==report['runtime_sha1'], f'{name} surface mismatch')
    if data:
        require(f'FireTowerM1 loaded QTROAD01 blended from {data}' in log and 'Fire Tower loaded' not in log,
                f'{name} wrong candidate')
    else:
        require('Fire Tower loaded FireTower-TerrainBlend.ftm' in log, 'Wrong control')
    require('Fire Tower planting plan=D21DA2DD misplaced=0' in log and
            'Fire Tower rails=21 (1961.78m) walls=12 (1166.87m)' in log, 'Scenery drift')
    record.update(checks=int(passed[1]),source=source,sha1=actual[1],
                  display=re.search(r'County display .+',log)[0],
                  setup_s=float(re.search(r'Fire Tower triangles=.*setup=([\d.]+)s',log)[1]))
    if profile:
        record.update(motion(folder, log, report['survey']['crossings_m']))
        if gpu:
            with (folder/'gpu.csv').open() as f:
                vram=[int(row[-1]) for row in csv.reader(f) if len(row)==3 and row[-1].strip().isdigit()]
            if vram: record['device_peak_mib']=max(vram)
    else:
        direction = -1 if '-FireTowerDown' in options else 1
        require(f'FireTowerTest drive dir={direction} verge=0' in log and 'FireTowerTest airborne steps=' in log
                and 'FireTowerTest edge Z=' in log and log.count('FireTowerTest sweep S=')==6,
                f'{name} incomplete checks')
        record['warp_mm']=float(re.search(r'cross sections maxWarpMm=([\d.]+)',log)[1])
        require(record['warp_mm'] < .25, 'Height tolerance')
        if '-FireTowerViews' in options:
            require(len(list((folder/'Saved/Screenshots').rglob('FireTower*.png')))==21, 'Missing views')
    save(REPORT,report)
    print(name,'passed',record['checks'],'checks,',len(record['warnings']),'warnings',flush=True)


def verify(report):
    import hashlib
    check_inputs(INPUT)
    require(report['revision']==git('rev-parse','HEAD'), 'Revision changed')
    reg=json.loads((WORK/'regression.json').read_text(encoding='utf-8-sig'))
    require(reg['status']=='Passed' and reg['revision']==report['revision'] and
            {'Build','County60','Pitch'} <= {t['id'] for t in reg['tests'] if t['status']=='Passed'},
            'Build or stock checks incomplete')
    report.update(regression=reg['output'], module=reg['module'], sessions={})
    data=WORK/'A'
    report['runtime_sha1']=hashlib.sha1((data/'QT.road').read_bytes()).hexdigest()
    bad=WORK/'corrupt-copy'
    shutil.copytree(data,bad)
    with (bad/'QT.road').open('r+b') as f:
        f.write(b'!')
    session('reject',bad,'',report,negative=True)
    for name,source in [('control',None),('candidate',data)]:
        session(name+'-up',source,'-FireTowerViews',report)
        session(name+'-down',source,'-FireTowerDown',report)
    for name,source in [('control',None),('candidate',data)]:
        session(name+'-motion',source,'-FireTowerMotion -FireTowerM1Profile',report)
    reference, candidate = (report['sessions'][n+'-motion'] for n in ('control','candidate'))
    require(reference['display']==candidate['display'] and reference['settings']==candidate['settings'],
            'Performance settings differ')
    for build in ('A','B'):
        for name, expected in report['sha256'].items():
            require(digest(WORK/build/name)==expected,'Output changed')
    check_inputs(INPUT)
    report['passed']=True
    save(REPORT,report)
    print('M1 verified',REPORT)


if __name__=='__main__':
    if sys.argv[1]=='build':
        start=time.monotonic()
        run=build_pair(WORK/'BuildRoad.exe',WORK)
        run.update(revision=git('rev-parse','HEAD'), status=git('status','--short'),
                   editor=str(EDITOR),baseline='1a7a95b488ffebe056f10abe9958f3e7ed237435',
                   pair_seconds=time.monotonic()-start, passed=False)
        save(REPORT,run)
        print('Matched two clean builds',run['sha256'])
    elif sys.argv[1]=='ride':
        verify(json.loads(REPORT.read_text()))
