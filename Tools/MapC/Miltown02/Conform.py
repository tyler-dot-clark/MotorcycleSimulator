"""Insert plan constraints in the host mesh. An unconstrained Delaunay seed is
permitted only after all missing segments have been recovered in their exact cavities."""
from Footprint import *
import mesh
from collections import defaultdict
def network(groups):
 # Five millimetres is comfortably below a tyre groove and the renderer centimetre grid.
 # Snap at intersections before segmentizing so each neighbour receives the same vertices.
 curves=[sh.set_precision(g.boundary,.005)for _,_,g in groups]
 paths=sh.union_all(curves,grid_size=.005)
 paths=sh.segmentize(sh.set_precision(paths,0),.87)
 q,h=sh.get_coordinates(sh.get_parts(paths),return_index=True)
 E=np.flatnonzero(np.diff(h)==0)
 p,ix=np.unique(q,axis=0,return_inverse=True);ix=ix.ravel()
 s=np.column_stack([ix[E],ix[E+1]])
 log('edges',len(p),len(s),'min m',length(p[s[:,0]]-p[s[:,1]]).min())
 return p,s
def key(a,b):return np.minimum(a,b).astype('int64')*2**32+np.maximum(a,b)
def missing(tri,s):
 edges=key(tri,np.roll(tri,-1,axis=1)).ravel()
 return s[~np.isin(key(*s.T),edges)]
def recover(x,tri,segments):
 # Maintain dynamic endpoint incidence only around gaps, including their full crossing fans.
 failed=missing(tri,segments)
 log('constraint gaps',len(failed))
 if len(failed)==0:return
 marked=np.zeros(len(x),bool);marked[failed]=True
 nearby=np.any(marked[tri],axis=1)
 marked[tri[nearby]]=True
 nearby=np.any(marked[tri],axis=1)
 incident=defaultdict(set)
 def add(i):
  for v in tri[i]:incident[v].add(i)
 for i in np.where(nearby)[0]:add(i)
 touched=False
 def ensure(v):
  if not marked[v]:
   incident[v]=set(np.where(np.any(tri==v,axis=1))[0]);marked[v]=True
 def sides(a,b,c):
  d=x[b]-x[a];v=x[c]-x[a]
  return d[0]*v[1]-d[1]*v[0]
 def cavity(a,b):
  if incident[a]&incident[b]:return
  route=[];cur=a
  for idx in sorted(incident[a]):
   t=[v for v in tri[idx]if v!=a]
   u,v=t
   d=sides(a,b,u);e=sides(a,b,v)
   if d*e>=0:continue
   if sides(u,v,a)*sides(u,v,b)>=0:continue
   route.append(idx);break
  if not route:raise ValueError(('no start',a,b,x[a],x[b],tri[list(incident[a])]))
  left=[a,u];right=[a,v]
  while len(route)<100:
   ensure(u);ensure(v)
   nxt=incident[u]&incident[v]-{route[-1]}
   if len(nxt)!=1:raise ValueError(('broken ring',u,v,x[u],x[v],nxt))
   idx=next(iter(nxt));route.append(idx)
   w=next(k for k in tri[idx]if k!=u and k!=v)
   if w==b:break
   if sides(a,b,w)*d>0:
    u=w;left.append(u)
   else:
    v=w;right.append(v)
  else:raise ValueError(('cycle',route[:9],a,b,x[a],x[b],x[left[:9]],x[right[:9]]))
  rebuilt=[]
  for part in (left,right):
   ids=part+[b]
   if len(ids)==3:rebuilt.append(ids)
   else:
    polygon=sh.Polygon(x[ids])
    assert polygon.is_valid, (ids,x[ids])
    q=sh.get_coordinates(sh.constrained_delaunay_triangles(polygon)).reshape(-1,4,2)[:,:3]
    err,ref=cKDTree(x[ids]).query(q)
    assert err.max()<1e-6
    rebuilt.extend(np.array(ids)[ref])
  assert len(rebuilt)==len(route)
  for i in route:
   for v in tri[i]:incident[v].discard(i)
  for i,tt in zip(route,rebuilt):
   tri[i]=tt if sides(*tt)>0 else tt[::-1];add(i)
 for a,b in failed:cavity(a,b)
 assert not len(missing(tri,segments))
def main():
 groups=load_groups()
 p,s=network(groups)
 # Exact deck planes override the millimetre snap. This avoids a wedge in which
 # the bed could compete with the top span at the equal-class abutment.
 for st in [516.,569.]:
  r=roads[7];a=r.at(st)[0]
  d=p-a[1:3];offset=d@a[4:];u=outer(np.broadcast_to(a[4:],d.shape),d)
  mask=(abs(offset)<.008)&(abs(u)<5.2)
  p[mask]=r.point(np.full(mask.sum(),st),u[mask])
 seed=mesh.points()
 boundary=np.array(reg.exterior.coords[:-1]);n=np.sum(boundary[:,1]>=40.)
 # The retained tie section and every existing boundary vertex are authoritative.
 k=cKDTree(seed[:n]);d,ref=k.query(p)
 good=contains(p)&(d>.038)
 ids=np.where(good,np.cumsum(good)+n-1,ref)
 s=ids[s[np.all((good|(d<=.038))[s],axis=1)]]
 s=np.unique(np.sort(s[s[:,0]!=s[:,1]],axis=1),axis=0)
 # Keep non-constraint mesh points away from segments, without affecting the cut edge.
 p=p[good];rest=seed[n:]
 d,_=cKDTree(p).query(rest,distance_upper_bound=.48)
 m=d>=.48
 keep=(rest[:,1]<40)&(sh.distance(reg.boundary,sh.points(rest))<.001)if False else np.zeros(len(rest),bool)
 # Outer walls of the far terrain are cut-locked.
 xy=np.r_[seed[:n],p,rest[m|keep]]
 np.savez('Sketch.npz',xy=xy,s=s)
 mesh.points=lambda:xy
 mesh.triangulate()
 d=np.load('tri.npz')
 tri=d['faces'].copy()
 recover(xy,tri,s)
 areas=outer(xy[tri[:,1]]-xy[tri[:,0]],xy[tri[:,2]]-xy[tri[:,0]])*.5
 log('recovered',len(xy),len(tri),areas.min(),areas.sum()-reg.area)
 assert areas.min()>1e-9 and abs(areas.sum()-reg.area)<.001
 np.savez('tri.npz',xy=xy,faces=tri)
if __name__=='__main__':main()
