import os,sys,runpy,gc
os.environ['ROAD_OUTPUT']='Checked'
def phase(p):
 runpy.run_path(p+'.py',run_name='__main__')
 gc.collect()
if '--paint' not in sys.argv:phase('Bake')
phase('Mark')
phase('Finish')
