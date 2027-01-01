"""Drape paint after constraint recovery. The only lift is the existing 4 mm
render film. Optical breaks are driven by the actual side and parcel entrances."""
from Check import *
from Footprint import load_groups
from shapely.ops import substring
groups={name:sh.set_precision(g,0)for name,material,g in load_groups()}
openings=sh.union_all([groups[w]for w in ('drive','court','walk')])
sh.prepare(openings)
old=np.fromfile(src/'RoadsPaint.bin',dtype='<f4',offset=8).reshape(-1,13)
pieces=[];ids=[];schedules=[]
def add(q,value,name):
 if not len(q):return
 q=np.asarray(q)
 area=outer(q[:,1]-q[:,0],q[:,2]-q[:,0])
 q[area<0]=q[area<0,::-1]
 schedules.append([name,value,len(q)])
 pieces.append(q)
 ids.extend([len(schedules)-1]*len(q))
def parallel(corner,d,width,value,name,keep=None):
 h=d*width*.5
 q=np.stack([(corner-h)[:-1],(corner-h)[1:],(corner+h)[1:],(corner+h)[:-1]],axis=1)
 if keep is not None:q=q[keep]
 add(q,value,name)
def line(a,b,width,value,name):
 a=np.array(a);b=np.array(b)
 pts=np.linspace(a,b,math.ceil(length(b-a)/.185)+1)
 parallel(pts,ortho(unit(np.gradient(pts,axis=0))),width,value,name)
def cubic(a,b,d,e,frac=.43):
 t=np.linspace(0.,1.,math.ceil(length(b-a)/.18)+1)[:,None];u=1-t
 h=length(b-a)*frac
 q=a*u**3+3*(a+d*h)*u*u*t+3*(b-e*h)*u*t*t+b*t**3
 tangents=unit(np.gradient(q,axis=0));tangents[0]=d;tangents[-1]=e
 return q,ortho(tangents)
def corner():
 # Inner northbound lane and southbound median partition follow tangent curves.
 # The outer northbound approach yields and merges at the outside of the bend.
 r,t=roads[3],roads[7]
 def join(a,b,off,off2,width,value,key,fraction=.43,dash=False):
  s=t.L-b
  pt,n=cubic(r.point(a,off)[0],t.point(s,off2)[0],-r.at(a)[0,4:],-t.at(s)[0,4:],fraction)
  d=np.cumsum(length(np.diff(pt,axis=0)))
  mask=(d%3.0)<1.45 if dash else None
  parallel(pt,n,width,value,'N005 '+key,mask)
 for side in [-1,1]:join(12,12,.105*side,.105*side,.108,-.66,'center')
 join(12,12,6.89,3.34,.112,.74,'inside',.37)
 join(12,19,-6.89,-3.34,.112,.74,'outside',.48)
 join(10,15,-3.55,-3.34,.108,.66,'yield merge guide',.44,True)
 # Independent yield teeth, all three vertices meet the approach lane.
 for x in np.linspace(-6.46,-4.08,6):
  # Painted chevron made of two short strokes square to the inbound lane.
  for side in [-1,1]:
   a=r.point(10.,x+.164*side)[0];b=r.point(10.40,x)[0]
   line(a,b,.086,.78,'N005 outside yield')
def longlines():
 for j in [75,3,7,81,82,83,84,101,105,106,100]:
  r=roads[j];hi=getattr(r,'seam',r.L)
  highway=j in (75,3,7,81,82,83,84)
  def line_run(lo,stop,w,thick,value,label,side=0,interrupt=False):
   s=np.linspace(lo,stop,math.ceil((stop-lo)/.50)+1)
   pos=r.point(s,w);normal=ortho(r.at(s)[:,4:])
   keep=np.ones(len(s)-1,bool)
   if interrupt:
    mid=(s[1:]+s[:-1])*.5
    outer=r.point(mid,side*(r.hw+r.margin+.18))
    # Break edge lines at the actual crossing widths and drive mouths.
    keep&=~sh.intersects_xy(openings,*outer.T)
    for node,delta,sign in [(r.a,mid,1),(r.b,hi-mid,-1)]:
     if node==7 or node==6: continue
     for q in roads.values():
      if j==q.key or node not in [q.a,q.b]:continue
      approach=q.at(0 if node==q.a else q.L)[0,4:]*(1 if node==q.a else -1)
      direction=r.at(0 if sign==1 else r.L)[0,4:]
      cross=direction[0]*approach[1]-direction[1]*approach[0]
      if abs(cross)<.36 or np.sign(cross)!=side:continue
      center=sign*(r.hw-.21)*(approach@direction)/abs(cross)
      keep&=abs(delta-center)>(q.hw+q.margin+1.48)/abs(cross)
   parallel(pos,normal,thick,value,f'FC-{j:04} '+label,keep)
  for side in [-1,1]:
   lo=12 if j==3 else (10. if not highway else 0.)
   stop=hi-12 if j==7 else (hi-10. if not highway else hi)
   line_run(lo,stop,side*.105,.108,-.66 if highway else -.51,'double-yellow')
   if highway or j in [101,105]:
    low=12. if j==3 else (7. if j in (81,101,105)else 0.)
    end=hi-(19. if side<0 else 12.)if j==7 else stop
    line_run(low,end,side*(r.hw-.21),.112,.74 if highway else .52,'edge-white',side,True)
   if j in (75,3):
    # Use one phase through N006. Trim the last dash to the existing tie.
    phase=0. if j==75 else roads[3].L
    low=(10. if side<0 else 12.) if j==3 else 0.
    ticks=[]
    for start in np.arange(-12.192,hi+13,12.192)-phase%12.192:
     a=max(low,start);b=min(hi,start+3.048)
     if b-a>.18:ticks.append(np.linspace(a,b,9))
    s=np.array(ticks).ravel();keep=np.arange(1,len(s))%9!=0
    parallel(r.point(s,side*3.55),ortho(r.at(s)[:,4:]),.119,.70,f'FC-{j:04} divider',keep)
 for j,r in roads.items():
  if r.shoulder!=5:continue
  s=np.linspace(6.7,r.L-6.7,math.ceil((r.L-13.4)/.4)+1)
  for side in [-1,1]:
   pt=r.point(s,side*(r.hw+.105));mid=(pt[1:]+pt[:-1])*.5
   keep=sh.contains_xy(groups['curb'],*mid.T)
   parallel(pt,ortho(r.at(s)[:,4:]),.132,.51,f'FC-{j:04} curb',keep)
def lot():
 def en(a,b,w,val,label):line(np.array(a)*[1,-1],np.array(b)*[1,-1],w,val,label)
 def arrow(pt,d):
  p=np.array(pt);u=np.array(d)/length(np.array(d));v=ortho(u[None,:])[0]
  en(p-u*1.52,p+u*.92,.164,.81,'V arrow')
  for k in [-1,1]:en(p+v*k*.58+u*.22,p+u,.149,.81,'V arrow')
 arrow([-6252.5,175.4],[-.16,-1])
 arrow([-6247.9,177.3],[.08,1])
 for n in np.arange(-6256.5,-6245.,1.):en([n,165.24],[n,166.76],.253,.57,'F crossing')
 painted=set()
 for p,geom in layer('bays'):
  a=np.asarray(geom.exterior.coords)
  dist=length(np.diff(a,axis=0))
  for i in np.flatnonzero(dist>3.0):
   key=tuple(sorted((tuple(a[i]),tuple(a[i+1]))))
   if key in painted:continue
   painted.add(key)
   # Inset a half stripe, including its square end caps, from the bay apron.
   mid=np.asarray(geom.centroid.coords[0]);p0,p1=a[i],a[i+1]
   n=(mid-(p0+p1)*.5);n=.085*n/length(n);d=(p1-p0)*.032
   en(p0+n+d,p1+n-d,.135,.92,'lot divider')
 for f in json.load(open('Controls.geojson'))['features']:
  key=f['properties']['uid']
  if not key.startswith('ML-control'):continue
  j,node=map(int,key[11:].split('-'));r=roads[j]
  sgn=1 if node==r.b else -1
  d=8.5 if node not in [89,85]else 10.4
  if j==98:d=11.
  s=r.L-d if sgn==1 else d
  line(r.point(s,sgn*.08)[0],r.point(s,sgn*(r.hw-.14))[0],.34,.76,key+' bar')
def bake():
 longlines();corner();lot()
 q=np.concatenate(pieces);id=np.array(ids);colors=np.array([p[1]for p in schedules])
 xyz=[];labels=[];reject=[]
 for step in range(6):
  log('drape pass',step,len(q))
  # Native stream carries float world metres. Sample directly at the serialized XY.
  q=q.astype('<f4').astype('f8')
  xy=q.reshape(-1,2)
  z,own=tags(xy);z=z.reshape(-1,4)
  # Reject gravel, grass and visibly unsupported films. Check both triangle centres
  # and the diagonals against the final contact plane at runtime precision.
  a=np.array([[1/3,1/3,1/3,0],[1/3,0,1/3,1/3],[.5,0,.5,0],[.5,.5,0,0],[0,0,.5,.5]])
  check=(a@q).reshape(-1,2);h,k=tags(check)
  bad=~np.all(np.isin(t1[own,2].reshape(-1,4),[1,4,5]),axis=1)|~np.all(np.isin(t1[k,2].reshape(-1,len(a)),[1,4,5]),axis=1)
  dz=z@a.T-h.reshape(-1,len(a))
  # Exact cuts in the small, highly curved apron pieces. Split the longer side
  # first. In the rare unresolved case fall back to receiver triangle clipping.
  fine=(dz.min(1)<-.0027)|(dz.max(1)>.0045)
  use=~fine&~bad
  if np.any(bad):
   for k0 in np.unique(id[bad]):
    i=np.flatnonzero(bad&(id==k0))
    reject.append([schedules[k0][0],len(i),*q[i[0]].mean(0)])
  rr=use.nonzero()[0]
  xyz.append(np.c_[np.dstack((q[rr],z[rr])).reshape(-1,12),colors[id[rr]]])
  labels.append(id[rr])
  log('active',len(rr),'unsupported',bad.sum(),'refine',sum(fine&~bad), 'limits',dz[rr].min() if len(rr) else 0,dz[rr].max() if len(rr) else 0)
  redo=np.flatnonzero(fine&~bad)
  if len(redo)==0:break
  p=q[redo];ids1=id[redo]
  shorter=length(p[:,0]-p[:,1])<length(p[:,0]-p[:,3])
  p[shorter]=p[shorter][:,[1,2,3,0]]
  b,c=(p[:,0]+p[:,1])*.5,(p[:,2]+p[:,3])*.5
  q=np.concatenate([np.stack([p[:,0],b,c,p[:,3]],axis=1),np.stack([b,p[:,1],p[:,2],c],axis=1)])
  id=np.tile(ids1,2)
 if len(redo):raise ValueError(('drape',len(redo),q[:2]))
 print('unsupported',reject[:16],flush=True)
 sched=np.concatenate(labels);parts=np.concatenate(xyz).astype('<f4');idx=np.argsort(sched,kind='stable')
 fresh=parts[idx];sched=sched[idx]
 packed=np.concatenate([old,fresh])
 assert len(packed)<499999
 with (out/'RoadsPaint.bin').open('wb')as z:
  z.write(b'ROADS01P');packed.tofile(z)
 np.save('Paint.npy',fresh)
 np.save('Label.npy',sched)
 Path('Paint.json').write_text(json.dumps(dict(schedules=schedules,rejected=reject)))
 log('total',len(packed),'fresh',len(fresh))
if __name__=='__main__':bake()
