"""Reproducible local build. Never writes to installed ride, baseline or previous bake."""
import csv,sys,json,time,subprocess,hashlib,os,shutil
from pathlib import Path
base=Path(__file__).resolve().parent
work=base/'Rebuilds'/time.strftime('%Y%m%d-%H%M%S')
work.mkdir(parents=True,exist_ok=False)
def sha(p):return hashlib.file_digest(open(p,'rb'),'sha256').hexdigest()
files='Assemble4d Bake Check common Conform Contact Court cross Drain DrainCheck Finish fit Footprint Index Mark mesh plan Portal Release Start turns V4'
inputs=[f+'.py'for f in files.split()]+['Cut.npz','Parcel.geojson','Controls.geojson']
for p in inputs:shutil.copyfile(base/p,work/p)
(work/'Inputs.json').write_text(json.dumps({p:sha(work/p)for p in inputs},indent=1))
print('Clean bake',work,flush=True)
proc=[sys.executable,'-B']
env={**os.environ,'OPENBLAS_NUM_THREADS':'1','ROAD_OUTPUT':'Checked'}
subprocess.run(proc+['Release.py','--seed'],cwd=work,check=True,env=env)
ref=list(csv.DictReader(open(base/'Return/Installation.csv')))
outputs={x.relative_to(work/'Checked').as_posix():sha(x) for x in (work/'Checked').rglob('*') if x.is_file()}
expected={r['path']:r['sha256']for r in ref}
errors=[k for k in set(outputs)|set(expected) if outputs.get(k)!=expected.get(k)]
report=dict(expected_files=len(expected),written_files=len(outputs),differing=sorted(errors),hashes=outputs)
(work/'Proof.json').write_text(json.dumps(report,indent=1))
print('Reproduction',len(expected),len(outputs),errors,flush=True)
assert not errors
if '--only-bake'not in sys.argv:
 shutil.copyfile(base/'Inspect.html',work/'Inspect.html')
 for file in 'Verify Wheels Survey Fixtures'.split():shutil.copyfile(base/(file+'.py'),work/(file+'.py'))
 for name in ['DrainCheck','Verify','Wheels','Survey','Fixtures']:
  subprocess.run(proc+[name+'.py'],cwd=work,check=True,env=env)
 print('Inspection passed in',work)
