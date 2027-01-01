from pathlib import Path
import numpy as np, shapely as sh, json,sqlite3,os,sys,math,csv,struct,zlib,shutil,time
from scipy.spatial import cKDTree,Delaunay
from osgeo import gdal
from scipy.ndimage import map_coordinates
D=Path('C:/Dev')
GIS=D/'GIS/Miltown Build/Miltown'
base=D/'MT07Ride/Ride/Saved/Expansion03'
ride=D/'Miltown02/Ride/Saved/Expansion03'
src=base/'Profile/Yard'
root=Path(os.environ.get('ROAD_OUTPUT','Payload'));out=root/'Profile/Yard'
sys.path.insert(0,str(D/'ValleyLife/Fit'))
import ground,pages
conn=sqlite3.connect((GIS/'GIS/Miltown.gpkg').as_uri().replace('%20',' ')+'?mode=ro',uri=True)
conn.row_factory=sqlite3.Row
def layer(key):
 col=conn.execute('select column_name from gpkg_geometry_columns where table_name=?',(key,)).fetchone()[0]
 for s in conn.execute('select * from "'+key+'"'):
  d=dict(s);b=d.pop(col)
  if not b: continue
  yield d,sh.from_wkb(b[8+[0,32,48,48,64][(b[3]>>1)&7]:])
if __name__=='__main__':
 for key in ['axes','crossings','spans','rail_runs','bridge_decks','culvert_runs','junctions','tie_points','width_profile','vegetation','new_formation']:
  print(key)
  for i,(p,g) in enumerate(layer(key)):
   if key in ['axes','junctions','vegetation','new_formation'] and i>=1:break
   print(p,str(g)[:105])
 for f in (GIS/'Control').rglob('*.tif'):
  ds=gdal.Open(str(f));print(f.name,ds.RasterXSize,ds.GetGeoTransform(),ds.GetRasterBand(1).GetNoDataValue())
 ax,v,f=ground.load(src)
 print(len(ax),len(v),len(f),v.min(0),v.max(0))
 t=np.memmap(src/'FaceInfo.bin',mode='r',dtype='<u4').reshape(-1,4)
 print(ax[55245],ax[55435])
 i=np.flatnonzero(np.linalg.norm(v[:,:2]-ax[55245,1:3],axis=1)<10)
 print(v[i[np.argsort(np.linalg.norm(v[i,:2]-ax[55245,1:3],axis=1))[:7]]])
 print(np.unique(t[t[:,0]==75],axis=0))
 print([(int(p['uid'][-4:]),np.round(g.length,1),len(g.coords))for p,g in layer('axes')])
