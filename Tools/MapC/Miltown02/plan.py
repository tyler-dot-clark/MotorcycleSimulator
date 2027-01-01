from common import *
gdal.UseExceptions()
def outer(a,b): return a[:,0]*b[:,1]-a[:,1]*b[:,0]
def ortho(a):return np.stack([-a[:,1],a[:,0]],axis=-1)
def unit(x):return x/np.maximum(np.linalg.norm(x,axis=1)[:,None],.00000001)
def length(x):return np.linalg.norm(x,axis=-1)
def ramp(x):
 u=np.clip(x,0.,1.)
 return u*u*(3-2*u)
def mix(x,y,k):return x+(y-x)*k
def nums(lst):return ' '.join(f'{v:.10f}'for v in lst)
def rows(k):return (src/(k+'.txt')).read_text(encoding='utf8').strip().splitlines()
def write(k,arr):
 (out/(k+'.txt')).write_text(''.join(s+'\n'for s in arr),encoding='utf8',newline='\n')
ax,v,f=ground.load(src)
t=np.memmap(src/'FaceInfo.bin',dtype='<u4',mode='r').reshape(-1,4)
addr=np.memmap(src/'Address.bin',dtype='<f8',mode='r').reshape(-1,2)
start=time.time()
def log(*a):print(round(time.time()-start,2),*a,flush=True)
def k(d):return int(d[3:])
def width(s,j):return hw[j]+np.zeros_like(s)
class Road:
 def __init__(self,p,g,ofs):
  self.key=k(p['uid'])
  self.p=p
  self.a=int(p['from_node'][1:]); self.b=int(p['to_node'][1:])
  a=np.asarray(g.coords)*[1,-1,1]
  self.L=g.length;self.begin=ofs
  dist=np.r_[0.,np.cumsum(length(np.diff(a[:,:2],axis=0)))]
  if self.key==75:
   # Authoritative retained stub, to better than 0.1 mm at join.
   stub=ax[55245:55436]
   self.seam=self.L-(stub[-1,0]-stub[0,0])
   m=dist<self.seam-.12
   a=np.r_[a[m],stub[:,1:4]]
   dist=np.r_[dist[m],stub[:,0]-stub[-1,0]+self.L]
  assert np.all(np.diff(dist)>1e-7),(self.key,np.min(np.diff(dist)))
  dirs=unit(np.gradient(a[:,:2],axis=0))
  if self.key==75:dirs[m.sum():]=stub[:,4:]
  self.axis=np.c_[dist,a,dirs];self.line=sh.LineString(a)
  self.material={'Asphalt':1,'Chip seal':4,'Gravel':2}[p['surface']]
  self.shoulder={'Paved':1,'Curb':5,'Earth':3,'Gravel':2,'None':3}[p['shoulder']]
  self.margin=p['margin_m']; self.hw=p['width_m']*.5
 def at(self,d):
  d=np.atleast_1d(d)
  q=np.array([np.interp(d,self.axis[:,0],v)for v in self.axis.T]).T
  q[:,4:]=unit(q[:,4:])
  return q
 def point(self,d,w=0.):
  a=self.at(d)
  return a[:,1:3]+ortho(a[:,4:])*np.atleast_1d(w)[:,None]
roads={}
offset=ax[-1,0]+10
hw=np.zeros(256);margin=hw.copy();beg=hw.copy();mat=hw.astype(int);shoulder=mat.copy()
for p,g in layer('axes'):
 if k(p['uid']) in (3,75):p.update(width_m=14.2,margin_m=1.55,shoulder='Paved',lanes=4)
 road=Road(p,g,offset)
 j=road.key
 roads[j]=road
 offset+=road.L+10.
 hw[j],margin[j],beg[j],mat[j],shoulder[j]=road.hw,road.margin,road.begin,road.material,road.shoulder
newaxis=np.concatenate([a.axis for a in roads.values()])
ids=np.repeat(list(roads),[len(a.axis)for a in roads.values()])
dirs=np.diff(newaxis[:,1:3],axis=0,append=newaxis[-1:,1:3])
end=np.r_[ids[1:]!=ids[:-1],True]
vec=unit(dirs)
segment=length(dirs)
segment[end]=0
tree=cKDTree(newaxis[:,1:3])
def proj(xy):
 _,near=tree.query(xy)
 srcs=np.where(end[near],np.maximum(near-1,0),near)
 prev=np.maximum(near-1,0)
 def locate(idx):
  d=xy-newaxis[idx,1:3]
  along=np.clip(np.sum(d*vec[idx],axis=-1),0,segment[idx])
  return length(d-vec[idx]*along[:,None]),along
 d1,s1=locate(srcs)
 d2,s2=locate(prev)
 other=(d2<d1)&~end[prev]
 ix=np.where(other,prev,srcs)
 ds=np.where(other,s2,s1)
 d=np.where(other,d2,d1)
 lateral=outer(vec[ix],xy-newaxis[ix,1:3])
 s=newaxis[ix,0]+ds
 z=newaxis[ix,3]+(newaxis[ix+1,3]-newaxis[ix,3])*(ds/segment[ix])
 return ids[ix],s,d,lateral,z
nodes={int(p['uid'][1:]):(np.array(g.coords[0])*[1,-1,1],np.array([p['grade_e'],-p['grade_n']]))for p,g in layer('junctions')if p['uid']!='N007'}
nodesid=np.array(list(nodes))
nodep=np.array([a for a,b in nodes.values()])
grade=np.array([b for a,b in nodes.values()])
nodeTree=cKDTree(nodep[:,:2])
def unitIds(xy):
 dn,i=nodeTree.query(xy)
 return dn,i,nodesid[i]
def init():
 out.mkdir(parents=True,exist_ok=True)
 lines=[]
 points=[]
 n=0
 for row in rows('Roads'):
  k0,at,num,rest=row.split(' ',3)
  if int(k0)==75:continue
  lines.append(f'{k0} {n} {num} {rest}')
  points.append(ax[int(at):int(at)+int(num)])
  n+=int(num)
 ends=[r for r in rows('Ends')if not r.startswith('75 ')]
 keys=[r for r in rows('SegmentKeys')if not r.startswith('75 ')]
 layers=[]
 for j,a in roads.items():
  p=a.p
  points.append(a.axis.copy())
  points[-1][:,0]+=a.begin
  lines.append(f"{j} {n} {len(a.axis)} {a.begin} {a.begin+a.L} {a.L} {a.hw} {p['title']}")
  n+=len(a.axis)
  keys.append(f"{j} {j} segment:{p['uid']}")
  ends.append(f"{j} {a.a} {a.b} {200+a.a} {200+a.b if a.b!=7 else 6}")
  layers.append(dict(type='Feature',properties=dict(p,ue_station_begin=a.begin,ue_station_end=a.begin+a.L,stable_key='segment:'+p['uid']),geometry={'type':'LineString','coordinates':(a.axis[:,1:4]*[1,-1,1]).tolist()}))
 write('Roads',lines);write('SegmentKeys',keys);write('Ends',ends)
 write('Junctions',rows('Junctions')+[str(200+j)+' '+nums(x) for j,(x,b) in nodes.items()])
 write('Closures',[r for r in rows('Closures')if not r.startswith('-4257.7798')])
 assert len(rows('Closures'))==9 and len(lines)==81
 z=rows('Limits')[0].split()
 z[1]=str(points[-1][-1,0])
 write('Limits',[' '.join(z)])
 Path('Axes.geojson').write_text(json.dumps(dict(type='FeatureCollection',features=layers),ensure_ascii=False),encoding='utf8')
 return np.concatenate(points)
if __name__=='__main__':
 tx=init()
 print(len(tx),np.min(np.diff(tx[:,0])),roads[75].seam)
 print([(j,a.a,a.b,round(a.L))for j,a in roads.items()])
