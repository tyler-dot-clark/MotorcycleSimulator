"""Isolated selection failure tests and independent clean comparison directories."""
import argparse
import json
import shutil
import sqlite3
from contextlib import closing
from engineer import ORIGINAL, inspect
from pathlib import Path
from publisher import BASE, RIDE, SEED, execute, verify, reference, selection, activate, check, digest


def clean(name,trial):
    # The engineering directory is from a completely independent, cold rebuild.
    gen=selection(RIDE)[0]
    selected=RIDE/'generations'/gen
    target=BASE/trial/('Clean-'+name)
    folder=target/'generations'/gen
    shutil.copytree(BASE/'Engineering'/(name+'-full'),folder)
    for file in (SEED,'record.json','M6.index'):
        shutil.copyfile(selected/file,folder/file)
    record=verify(folder,gen,reference())
    check(all(digest(selected/k)==record['files'][k] for k in record['files']),'Clean mismatch')
    activate(target,gen,None)
    print('Independent payloads verified',gen,target)


def failure_tests(trial):
    area=BASE/trial/'Faults'
    area.mkdir(parents=True)
    baseline=reference()
    current,other=selection(RIDE)
    check(other!=current,'Run after a successful edit')
    # Only mutate disposable materials, including a separate simulated pointer.
    for ident in (current,other):
        shutil.copytree(RIDE/'generations'/ident,area/'generations'/ident)
    activate(area,current,other)
    bad=area/'invalid.gpkg'
    shutil.copyfile(ORIGINAL,bad)
    with closing(sqlite3.connect(bad)) as db:
        db.execute('DELETE FROM rtree_spur_geom')
        db.commit()
    evidence={}
    def reject(name,action):
        try:
            action()
        except Exception as e:
            evidence[name]=str(e)
        else:
            raise AssertionError('Did not reject '+name)
        check(selection(area)==selection(RIDE)==[current,other],'Previous selection lost')
        verify(area/'generations'/current,current,baseline)
    reject('bad input',lambda:inspect(bad))
    reject('interrupted',lambda:execute(area,None,rollback=True,interrupt=True))
    candidate=area/'generations'/other
    tile=candidate/'NW.cell'
    tile.rename(area/'intact.cell')
    reject('missing',lambda:execute(area,None,rollback=True))
    shutil.copyfile(area/'generations'/current/'NW.cell',tile)
    reject('mixed',lambda:execute(area,None,rollback=True))
    shutil.copyfile(area/'intact.cell',tile)
    with tile.open('r+b') as f:
        f.seek(100)
        v=f.read(1)[0]
        f.seek(100)
        f.write(bytes([v^1]))
    reject('corrupt',lambda:execute(area,None,rollback=True))
    print(json.dumps(evidence,indent=2))
    (area/'evidence.json').write_text(json.dumps(evidence,indent=2))


def rollback_tests(source,area,restored=None):
    """Copy both generations before damaging anything. Never touch the player selection."""
    baseline=reference()
    current,prior=selection(source)
    check(current and prior and prior!=current,'Expected a current and previous generation')
    area.mkdir(parents=True)
    evidence={}
    for ident in (current,prior):
        verify(source/'generations'/ident,ident,baseline)

    def case(name):
        folder=restored if restored and name=='damaged' else area/name
        folder.mkdir()
        for ident in (current,prior):
            shutil.copytree(source/'generations'/ident,folder/'generations'/ident)
        activate(folder,current,prior)
        return folder

    def refused(folder,reason,interrupted=False):
        before=(folder/'Current.txt').read_bytes()
        try:
            execute(folder,None,rollback=True,interrupt=interrupted)
        except (OSError,ValueError) as exc:
            check(isinstance(exc,InterruptedError)==interrupted,reason+' wrong rejection')
            check(before==(folder/'Current.txt').read_bytes(),reason+' changed selection')
            evidence[reason]=str(exc)
        else:
            raise AssertionError('Unexpected rollback '+reason)

    swap=case('healthy')
    for expected in ([prior,current],[current,prior]):
        execute(swap,None,rollback=True)
        check(selection(swap)==expected,'Ordinary undo or redo failed')
    evidence['healthy']='swapped twice'
    refused(swap,'interrupt healthy',True)
    damaged=case('bad-destination')
    (damaged/'generations'/prior/'NW.cell').write_bytes(b'broken')
    refused(damaged,'destination')
    (damaged/'generations'/current/'record.json').write_bytes(b'broken')
    refused(damaged,'both')
    failures=[]
    for name in ('missing','damaged','record'):
        folder=case(name)
        old=folder/'generations'/current
        tile=old/'NW.cell'
        if name=='missing':
            tile.rename(old/'NW.cell.saved')
        elif name=='damaged':
            with tile.open('r+b') as f:
                byte=f.read(1)
                f.seek(0)
                f.write(bytes([byte[0]^1]))
        else:
            (old/'record.json').write_bytes(b'{')
        def fingerprints():
            return {p.name:digest(p) for p in old.iterdir()}
        before=fingerprints()
        try:
            refused(folder,name+' interrupt',True)
            result=execute(folder,None,rollback=True)
            check(result['mode']=='restore' and result['generation']==prior,'Unexpected recovery result')
            check(selection(folder)==[prior,prior],'Damaged generation retained in redo')
            check(before==fingerprints(),'Damaged files lost')
            verify(folder/'generations'/prior,prior,baseline)
            refused(folder,name+' redo')
            evidence[name]=result
        except Exception as e:
            failures.append(name)
            evidence[name]=str(e)
        print(name, evidence[name] if name in failures else 'restored '+prior)
    (area/'evidence.json').write_text(json.dumps(evidence,indent=2))
    check(not failures,'Failed to restore '+', '.join(failures))


if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('trial')
    mode=p.add_mutually_exclusive_group()
    mode.add_argument('--clean',choices=['single','bend'])
    mode.add_argument('--restore',action='store_true',
                      help='Exercise rollback on copies of trial/Selections/bend and leave trial/Restored for Unreal')
    args=p.parse_args()
    check(Path(args.trial).name==args.trial and args.trial.isalnum(),'Use trial name only')
    if args.restore:
        trial=BASE/args.trial
        rollback_tests(trial/'Selections'/'bend',trial/'FaultsRestore',trial/'Restored')
    elif args.clean:
        clean(args.clean,args.trial)
    else:
        failure_tests(args.trial)
