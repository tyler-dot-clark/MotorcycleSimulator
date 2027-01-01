from plan import *
import collections
m=ground.Surface(out)
t1=np.memmap(out/'FaceInfo.bin',dtype='<u4',mode='r').reshape(-1,4)
rank=np.array([1,3,2,2,3,3,3])
def rank_query(q):
 keys=np.floor(q/500).astype(int) @np.array([100,1])
 sets=[];ids=[];heights=[]
 for k in np.unique(keys):
  index,tree=m.lookup(int(k))
  ii=np.flatnonzero(keys==k)
  ix,t=tree.query(sh.points(q[ii]));take=ii[ix];fid=index[t]
  a,b,c=m.v[m.faces[fid,:3]].transpose(1,0,2)
  u,v=b-a,c-a
  d=q[take]-a[:,:2]
  det=outer(u,v)
  y=outer(u,d)/det
  w=outer(d,v)/det
  keep=(y>=-1.e-9)&(w>=-1.e-9)&(y+w<1.+1.e-9)
  h=a[:,2]+w*u[:,2]+y*v[:,2]
  sets.append(take[keep]);ids.append(fid[keep]);heights.append(h[keep])
 rows=np.concatenate(sets);fid=np.concatenate(ids);h=np.concatenate(heights)
 if len(np.unique(rows))!=len(q):raise ValueError('missing coverage')
 top=np.full(len(q),-np.inf)
 np.maximum.at(top,rows,h)
 def drive(ts):
  kinds=rank[ts[fid,2]]
  order=np.lexsort((fid,-kinds,rows))
  pick=order[np.r_[True,np.diff(rows[order])>0]]
  road=ts[fid[pick],0]
  best=kinds[pick]
  floor=np.full(len(q),np.inf)
  np.minimum.at(floor,rows,np.where(kinds==best[rows],h,np.inf))
  return h[pick],floor,road,best,fid[pick]
 return top,drive(t1)


def tags(xy):
 # At exact shared lines, a maximum-Z query may return either layer on a
 # numerical tie. Resolve ambiguous deck ends by the production contact rule
 # and separately fail if a gap to the visible top exceeds 0.25 mm.
 z,own=m.query(xy*[1,-1],True)
 sel=np.where((abs(xy[:,0]+6122.)<44.)&(abs(xy[:,1]-110.)<21.)&(t1[own,2]==0))[0]
 if len(sel):
  h,v=rank_query(xy[sel])
  prefer=v[3]==3
  if np.any(prefer):
   assert np.max(h[prefer]-v[0][prefer])<.00025
   own[sel[prefer]]=v[4][prefer]
 return z,own
def pct(x):return np.round(np.percentile(x,[0,50,95,100]),5).tolist()
readings={}
def probes():
 for j,r in roads.items():
  s=np.linspace(0,r.L,math.ceil(r.L/.24)+1)
  d=width(s,np.full(len(s),j))
  curves=[np.zeros_like(d),d*.63,-d*.63,.94*d,-.94*d]
  if j in (3,75):
   curves.extend([np.full_like(s,a)for a in [-8.60,-5.325,-1.775,1.775,5.325,8.6]])
  q=np.concatenate([r.point(s,w) for w in curves])
  z,owner=tags(q)
  z=z.reshape(len(curves),len(s))
  labels=t1[owner]
  a=r.at(s)
  grade=np.diff(z,axis=1)/np.diff(s)
  ext=(z[0]-a[:,3])
  model=t1[owner,2].reshape(len(curves),-1)
  ground_fail=np.sum(model==0)
  maxg=np.unravel_index(np.abs(grade).argmax(),grade.shape)
  readings[j]=dict(samples=len(q),ground_misses=int(ground_fail),max_grade_pct=round(100*abs(grade[maxg]),3),max_dev_axis_m=float(np.max(abs(ext))),worst_curve=maxg[0].item(),worst_station_m=float(s[maxg[1]]))
  log(j,len(s),ground_fail,'grade',np.round(abs(grade[maxg]),3),maxg[0],round(s[maxg[1]],2),'err',round(max(abs(ext)),3),'at',round(s[abs(ext).argmax()],1))
 Path('SurfaceChecks.json').write_text(json.dumps(readings,indent=1))
def access():
 q=json.load(open('Parcel.geojson',encoding='utf8'))['features']
 rez={}
 for item in q:
  p=item['properties']
  if p.get('z')is None:continue
  ring=sh.geometry.shape(item['geometry']).boundary
  pts=sh.get_coordinates(sh.segmentize(ring,1.))
  z,_=m.query(pts,True)
  rez[p['uid']]=round(float(np.max(np.abs(z-p['z']))),4)
 print('pad edges',len(rez),list(sorted(rez.items(),key=lambda p:-p[1]))[:10])
 Path('TerraceCheck.json').write_text(json.dumps(rez,indent=1))
if __name__=='__main__':probes();access()
