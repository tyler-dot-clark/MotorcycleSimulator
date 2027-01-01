import runpy,sys,gc
def task(name):
 print('running',name,flush=True)
 runpy.run_path(name+'.py',run_name='__main__');gc.collect()
if '--seed' in sys.argv:
 for n in ['Footprint','Conform']:task(n)
if '--index-only' not in sys.argv:
 from fit import fit
 fit()
 task('V4')
 from Assemble4d import build
 build('Fit4.npz');gc.collect()
 task('Portal')
 build();gc.collect()
task('Index')
task('Check')
task('Start')
