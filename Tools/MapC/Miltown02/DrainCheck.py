from turns import *
from fit import flow
def verify():
 s=flow[13:40]
 n=ortho(unit(np.gradient(s[:,:2],axis=0)))
 allc=[]
 for a in (.02,.15,.33,.51,.66,.83,.98):
  p=s.copy()
  p[:,:2]+=n*1.632*(2*a-1)
  q=np.concatenate([mix(p[:-1],p[1:],f)for f in [.05,.21,.41,.65,.83,.95]])
  h,i=tags(q[:,:2]);cover=h-q[:,2]-.92
  r=t1[i,0]==75
  print('cover',a,'open',cover.min(),'road',np.min(cover[r]),flush=True)
  allc.append(dict(fraction=a,probes=len(q),min_over_bed_m=float(cover.min()),min_over_road_m=float(np.min(cover[r])),e=q[cover.argmin(),0],n=-q[cover.argmin(),1]))
 save('W16.csv',allc)
 p=flow[[9,10,11,12,40,41,42,43]]
 print('depth',(p[:,2]-tags(p[:,:2])[0]).round(3))
 assert np.min(p[:,2]-tags(p[:,:2])[0])>.24
 assert min(p['min_over_road_m']for p in allc)>.56
 assert min(p['min_over_bed_m']for p in allc)>-.003
if __name__=='__main__':verify()
