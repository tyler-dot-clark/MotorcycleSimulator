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


if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('trial')
    p.add_argument('--clean',choices=['single','bend'])
    args=p.parse_args()
    check(Path(args.trial).name==args.trial and args.trial.isalnum(),'Use trial name only')
    if args.clean:
        clean(args.clean,args.trial)
    else:
        failure_tests(args.trial)
