"""Atomic local selection for the isolated E ride. No edits to an active generation."""
import argparse
import hashlib
import json
import msvcrt
import os
from pathlib import Path
import re
import shutil
import struct
import sys
import tempfile
import time
import uuid

import engineer as eng

BASE=eng.ROOT/'Saved/FireTowerM6'
RIDE=BASE/'Ride'
SEED='TowerM6Seed.bin'
NAMES=[*eng.stage.NAMES,SEED]
ORIGIN=2780.6248500271722
D_INDEX='eb87beb9fb1d7dba626c888d55156a656c710804'
MAGIC=b'FTRIDE06'


def check(ok,message):
    if not ok:
        raise ValueError(message)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def key(value):
    return hashlib.sha256(json.dumps(value,sort_keys=True,allow_nan=False).encode()).hexdigest()


def packed(folder,name):
    data=(folder/name).read_bytes()
    check(0<len(data)<100_000_000,'Unsupported file size '+name)
    return struct.pack('<I',len(data))+hashlib.sha1(data).digest()


def reference():
    idx=b''.join(packed(eng.D,n) for n in NAMES[:-1])
    check(hashlib.sha1(idx).hexdigest()==D_INDEX and (eng.D/'M5.index').read_bytes()==idx,'D baseline changed')
    eng.join.check(eng.SimpleNamespace(study=eng.STUDY,master=eng.MASTER,data=eng.DATA,
                                       audit=eng.PROOF,preset=eng.PRESET))
    seed=BASE/SEED
    check(seed.is_file() and 0<seed.stat().st_size<=16000000,'Capture the D planting schedule first')
    return idx


def dependencies(source):
    files=[p for m in ('M4','M5','M6') for p in (eng.ROOT/'Tools'/('FireTower'+m)).glob('*.py')
           if m!='M6' or p.name not in ('metrics.py','scenery.py','fixtures.py','faults.py')]
    code={p.relative_to(eng.ROOT).as_posix():digest(p) for p in files}
    inputs={n:digest(p) for n,p in [('parent',eng.MASTER/'manifest.json'),('study',eng.STUDY/'manifest.json'),
           ('terrain',eng.DATA/'Terrain.f32'),('header',eng.TERRAIN),('D',eng.D/'M5.index'),('seed',BASE/SEED)]}
    return dict(source=digest(source),settings=digest(eng.PRESET),inputs=key(inputs),generator=key(code))


def header(keys,survey):
    return MAGIC+b''.join(bytes.fromhex(keys[k]) for k in ('source','settings','inputs','generator'))+struct.pack(
        '<3d',survey['length_m'],survey['crossing_m'],survey['east_m']-ORIGIN)


def verify(folder,generation,baseline):
    manifest=json.loads((folder/'record.json').read_bytes())
    pins=(folder/'M6.index').read_bytes()
    check(len(pins)==376 and hashlib.sha1(pins).hexdigest().upper()==generation and
          pins[:160]==header(manifest['keys'],manifest['survey']),'Invalid generation index or survey')
    for slot,name in enumerate(NAMES):
        block=packed(folder,name)
        check(block==pins[160+24*slot:184+24*slot] and digest(folder/name)==manifest['files'][name],
              'Payload mismatch '+name)
        if slot in (1,3,4):
            check(block==baseline[24*slot:24*slot+24],'Protected D payload changed '+name)
    return manifest


def selection(root):
    path=root/'Current.txt'
    if not path.exists():
        return None,None
    raw=path.read_bytes()
    check(re.fullmatch(rb'([0-9A-F]{40}\n){2}',raw),'Invalid selection')
    return raw.decode().splitlines()


def activate(root,new,old):
    # Writer lock covers both generation and activation. Atomic on the same volume.
    f=root/(uuid.uuid4().hex+'.pending')
    with f.open('xb') as out:
        out.write(f'{new}\n{old or new}\n'.encode('ascii'))
        out.flush()
        os.fsync(out.fileno())
    os.replace(f,root/'Current.txt')


def execute(root,source,rollback=False,full=False,interrupt=False):
    # All callers, including isolated selections, hold this lock until the swap.
    with (root/'writer.lock').open('a+b') as lock:
        lock.seek(0)
        msvcrt.locking(lock.fileno(),msvcrt.LK_NBLCK,1)
        return _execute_locked(root,source,rollback,full,interrupt)


def _execute_locked(root,source,rollback,full,interrupt):
    start=time.perf_counter()
    baseline=reference()
    gens=root/'generations'
    gens.mkdir(exist_ok=True)
    current,prior=selection(root)
    old=gens/current if current else None
    redo=current
    result={'from':current,'built':[],'reused':NAMES,'changed':[]}
    if rollback:
        check(prior and prior!=current,'No previous verified generation')
        ident=prior
        folder=gens/ident
        # A damaged current generation must not block an independently verified
        # destination. Store a single selection (two equal IDs) to disable redo.
        record=verify(folder,ident,baseline)
        result['mode']='rollback'
        try:
            previous=verify(old,current,baseline)
        except (OSError,ValueError,KeyError,TypeError,OverflowError,struct.error,RecursionError) as exc:
            previous=None
            redo=None
            result.update(mode='restore',invalid_current=str(exc))
    else:
        previous=verify(old,current,baseline) if old else None
        source=source.resolve(strict=True)
        check(source.suffix.lower()=='.gpkg' and not Path(str(source)+'-wal').exists() and
              not Path(str(source)+'-journal').exists(),'Save and close the edited GeoPackage before generation')
        keys=dependencies(source)
        if previous and previous['keys']==keys and not full:
            folder,ident,record=old,current,previous
            result['mode']='unchanged'
        else:
            with tempfile.TemporaryDirectory(dir=root,prefix='staging-') as scratch:
                work=Path(scratch)
                snap=work/'Gravel.gpkg'
                shutil.copyfile(source,snap)
                check(digest(snap)==keys['source'],'Source changed while reading')
                survey=eng.inspect(snap)
                stage=work/'data'
                stage.mkdir()
                clean=full or not old or previous['keys']['generator']!=keys['generator'] or previous['keys']['inputs']!=keys['inputs']
                stats=eng.build(snap,stage,None if clean else old)
                shutil.copyfile(BASE/SEED,stage/SEED)
                check(dependencies(source)==keys,'Inputs changed while engineering the road')
                payloads={n:digest(stage/n) for n in NAMES}
                pins=header(keys,survey)+b''.join(packed(stage,n) for n in NAMES)
                (stage/'M6.index').write_bytes(pins)
                ident=hashlib.sha1(pins).hexdigest().upper()
                record=dict(keys=keys,survey=survey,files=payloads)
                (stage/'record.json').write_text(json.dumps(record,sort_keys=True,indent=2),encoding='utf8')
                verify(stage,ident,baseline)
                if survey['changed_points']==0:
                    check(pins[160:352]==baseline,'Unedited E does not match D')
                result.update(mode='clean' if clean else 'incremental',built=stats['built'],
                              reused=stats['reused']+[SEED],engineering=stats)
                folder=gens/ident
                if full:
                    check(current==ident and previous==record,'Clean result differs from selected generation')
                    result['mode']='full-check'
                elif not folder.exists():
                    stage.rename(folder)
                verify(folder,ident,baseline)
    result['changed']=[n for n in NAMES if not previous or record['files'][n]!=previous['files'][n]]
    result.update(generation=ident,survey=record['survey'],keys=record['keys'])
    for label in ('built','changed','reused'):
        result[label+'_bytes']=sum((folder/n).stat().st_size for n in result[label])
    if interrupt:
        raise InterruptedError('Injected interruption before activation')
    if current!=ident:
        activate(root,ident,redo)
    result['seconds']=round(time.perf_counter()-start,3)
    return result


def main():
    p=argparse.ArgumentParser(description=__doc__)
    group=p.add_mutually_exclusive_group(required=True)
    group.add_argument('--source',type=Path)
    group.add_argument('--rollback',action='store_true')
    p.add_argument('--full',action='store_true')
    p.add_argument('--interrupt',action='store_true')
    a=p.parse_args()
    check(__debug__,'Validation requires assertions')
    RIDE.mkdir(parents=True,exist_ok=True)
    log=BASE/'Builds'
    log.mkdir(exist_ok=True)
    report=log/(time.strftime('%Y%m%d-%H%M%S')+'-'+str(os.getpid())+'.json')
    try:
        result=execute(RIDE,a.source,a.rollback,a.full,a.interrupt)
    except Exception as exc:
        report.write_text(json.dumps(dict(error=str(exc),selection=selection(RIDE))),encoding='utf8')
        raise
    report.write_text(json.dumps(result,indent=2,allow_nan=False,default=str),encoding='utf8')
    if 'invalid_current' in result:
        print('Redo disabled. Damaged generation retained for diagnosis:',result['from'],result['invalid_current'])
    print(result['mode'],result['generation'],result['seconds'],'seconds')
    print('Survey:',result['survey'])
    for label in ('built','reused','changed'):
        print(label,result[label+'_bytes'],'bytes:',', '.join(result[label]) or 'none')
    print('Evidence:',report)


if __name__=='__main__':
    try:
        main()
    except Exception as exc:
        sys.exit('M6: '+type(exc).__name__+' '+str(exc))
