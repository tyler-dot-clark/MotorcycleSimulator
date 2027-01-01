from mesh import *
from scipy.ndimage import gaussian_filter1d
from shapely.ops import substring
def projlocal(line,xy):
 d=np.r_[0., np.cumsum(length(np.diff(line[:,:2],axis=0)))]
 dist=sh.line_locate_point(sh.LineString(line),sh.points(xy))
 return np.stack([np.interp(dist,d,c)for c in line.T],axis=-1)
gdal.UseExceptions()
h=gdal.Open(str(GIS/'Control/Height.tif')).ReadAsArray().astype('f8')
c=gdal.Open(str(GIS/'Control/Terrain-cm.tif')).ReadAsArray(3000,9900,6000,6400).astype('f4')
def soil(q):
 x,y=q.T
 return map_coordinates(h,[(12000+y)/10,(12000+x)/10],order=1)+map_coordinates(c,[2100+y,9000+x],order=1,mode='nearest')*.01
ch=np.array(next(g for p,g in layer('waterways')if p['uid']=='channel-1').coords)[:,:2]*[1,-1]
if ch[0,1]>ch[-1,1]:ch=ch[::-1]
cha=sh.LineString(ch);mid=cha.project(sh.Point(-6122.4065,109.7073));cha=substring(cha,mid-520,mid+245)
ch=np.array(cha.coords)
# Build vertices matching the authorized mapped channel and a continuous creekbed.
chdist=np.r_[0.,np.cumsum(length(np.diff(ch,axis=0)))]
jpoint=cha.project(sh.Point(-6122.4065,109.7073))
cw=199.3618-.00119*(chdist-jpoint)
flow=np.array(next(layer('culvert_runs'))[1].coords)*[1,-1,1]
flowdir=unit(np.gradient(flow[:,:2],axis=0))
d0=np.r_[-19:0];d1=np.r_[1:20]
def extension(t,index):
 return flow[index]+t[:,None]*np.r_[flowdir[index],-.00035]
flow=np.concatenate([extension(d0,0),flow,extension(d1,-1)])
def rivers(xy,z):
 for i,l in enumerate([np.c_[ch,cw],flow]):
  tree0=cKDTree(l[:,:2])
  r=np.flatnonzero(tree0.query(xy,distance_upper_bound=28 if not i else 8)[0]<(28 if not i else 8))
  p=projlocal(l,xy[r])
  d=length(p[:,:2]-xy[r])
  if i==0:
   flat=p[:,2]-1.45+1.56*ramp((d-5.)/8.5)
   z[r]=mix(flat,np.maximum(z[r],p[:,2]+.9),ramp((d-12.9)/7))
   z[r]=mix(z[r],soil(xy[r]),ramp((d-20)/8))
  else:
   z[r]=mix(p[:,2]-.27,z[r],ramp((d-1)/2.8))
def grade_parcel(xy,z):
 # Multi-source walk profiles and level building terraces compete by distance.
 choices=[j for j,p in enumerate(plans)if p.get('z') is not None or p.get('axis')]
 dd=np.full(len(xy),1000.)
 zz=z.copy()
 q=cKDTree(xy)
 for n in choices:
  p=plans[n];g=shapes[n]
  ll=g.bounds
  l=np.array(ll[:2]);r=np.array(ll[2:])
  ix=np.array(q.query_ball_point((l+r)*.5,np.linalg.norm(l-r)*.5+6.),int)
  if not len(ix):continue
  d=sh.distance(g,sh.points(xy[ix]))
  if p.get('axis'):
   elev=projlocal(np.array(p['axis'])*[1,-1,1],xy[ix])[:,2]
   d=d*1.4+.06
  else:
   elev=np.full(len(d),p['z'])
  keep=(d<dd[ix])&(d<6.)
  dd[ix[keep]]=d[keep]
  zz[ix[keep]]=elev[keep]
 # Retain broad landform, provide positive fall at terrace lip.
 z[:]=mix(zz-.012*np.minimum(dd,1.1),z,ramp((dd-.5)/5.5))
 return dd
def grade_road(xy,z,dd):
 slot,s,d,u,hi=proj(xy)
 w=width(s,slot)
 paved=mat[slot]!=2
 excess=np.maximum(d-w,0.)
 verge=d-w-margin[slot]
 dn,i,node=unitIds(xy)
 # slab response. Preserve station heights; ease crossfall into junction grade.
 cross=np.where(slot==75,1-ramp((s-2540.)/142.),1.)
 cross*=np.where(slot==7,ramp((np.abs(s-542.5)-27.)/14.),1.)
 slope=-.014*np.minimum(w,d)*cross
 lip=-.035*np.minimum(excess,margin[slot])
 drain=np.where(shoulder[slot]==5,.025*ramp(excess/.65),0.)
 bed=hi+slope+lip+drain
 bed=mix(nodep[i,2]+np.sum((xy-nodep[i,:2])*grade[i],axis=1),bed,ramp((dn-7.5)/8.))
 # Smooth, low outlets instead of a high berm on either side.
 terrain=bed-.16*ramp(verge/1.75)*np.where(shoulder[slot]==5,0.,1.)
 blend=ramp((verge-.08)/np.where(shoulder[slot]==5,4.2,7.8))
 blend=np.maximum(blend,ramp((verge-.04)/np.maximum(.6,dd+.35)))
 # Reinforce entrance support all the way to the shoulder.
 blend=np.where((verge<.28)&(dn>7.),blend*ramp(verge/.28),blend)
 # Leave an independent underpass below W05, and meet its two joints exactly.
 drop=(slot==7)&(s>515.95)&(s<569.05)
 blend[drop]=np.maximum(blend[drop],ramp(np.minimum(s[drop]-516,569-s[drop])/6.))
 z[:]=mix(terrain,z,blend)
 # The bridge approach ends in a vertical seat. Set the ground vertices on
 # the joint to the exact deck height and keep the invert below it.
 for station,sign in [(516.,1),(569.,-1)]:
  r=roads[7];a=r.at(station)[0]
  delta=xy-a[1:3];gamma=sign*(delta@a[4:]);mu=abs(outer(np.broadcast_to(a[4:],delta.shape),delta))
  mask=(gamma>-.000001)&(gamma<4.)&(mu<5.55)
  ceiling=a[3]-.035*np.clip(mu[mask]-3.55,0.,1.55)
  z[mask]=np.where(abs(gamma[mask])<.000001,ceiling,np.minimum(z[mask],ceiling-.04*gamma[mask]))
 # A narrow turning arm may be nearer than the wide highway even within the
 # highway's own edge. The shared crossfall plane therefore owns the full
 # disposition plus the running shoulder before easing onto both crowns.
 mask=dn<25.
 if np.any(mask):
  dev=xy[mask]-nodep[i[mask],:2]
  plane=nodep[i[mask],2]+(dev*grade[i[mask]]).sum(1)
  radii=np.where(node[mask]==5,12.,np.where(node[mask]==6,10.,0.))
  w=ramp((radii+11.-dn[mask])/11.)*(radii>0)
  z[mask]=mix(z[mask],plane,w)
 return np.c_[beg[slot]+s,u]
def classify(xy,faces):
 # No edge geometry is inferred from a face center. The input triangles are
 # constrained by ALL finish boundaries. Interior sampling identifies the owning
 # polygon and the nearest address within that class after triangulation.
 from Footprint import load_groups
 groups=load_groups()
 q=xy[faces].mean(1)
 result=np.zeros((len(q),4),'<u4')
 for kind,material,polygon in groups:
  polygon=sh.set_precision(polygon,.005)
  sh.prepare(polygon)
  ids=np.where(sh.contains_xy(polygon,*q.T)&(result[:,2]==0))[0]
  if kind in ('court','drive','walk'):
   result[ids]=[0,0,material,6];continue
  pt=q[ids]
  j,s,d,u,hi=proj(pt)
  dn,i,key=unitIds(pt)
  role=np.where((d<=hw[j]+.005)&(kind in ('lane','chip','private')),1,2)
  # Junction id is only a graph classification for turn recovery. It never
  # determines the visible boundary, material, width or grade.
  junction=np.isin(key,[5,6,11,78,79,80,81,82,83,84,85,86,87,88,89,91,92,94])&(dn<np.maximum(4.5,hw[j]+.8))&(kind in ('lane','private','chip'))
  result[ids,0]=j; result[ids,2]=material; result[ids,3]=role
  result[ids[junction],0]=0;result[ids[junction],1]=key[junction]+200;result[ids[junction],3]=5
 return result

def fit():
 tri=np.load('tri.npz')
 xy=tri['xy'];faces=tri['faces']
 # A deck joint must also match each crossfall breakpoint, not just the end
 # plane. Slide the closest interior constraint within its own seam only.
 for st in (516.,569.):
  r=roads[7];a=r.at(st)[0]
  near=np.flatnonzero(length(xy-a[1:3])<5.)
  near=near[abs((xy[near]-a[1:3])@a[4:])<1e-7]
  for u in (-3.55,3.55):
   target=r.point(st,u)[0];dist=length(xy[near]-target)
   assert dist.min()<.22
   xy[near[dist.argmin()]]=target
 z=soil(xy)
 rivers(xy,z)
 dd=grade_parcel(xy,z)
 ad=grade_road(xy,z,dd)
 # Existing boundary z and ids are authoritative at all seam nodes.
 n=np.sum(np.array(reg.exterior.coords[:-1])[:,1]>=40)
 old=np.unique(f[cut['idx'],:3])
 err,idx=cKDTree(v[old,:2]).query(xy[:n]);assert err.max()<.001
 ids=old[idx]
 z[:n]=v[ids,2]
 log('grade',z.min(),z.max(),len(xy),n)
 patch=classify(xy,faces)
 log('class',np.bincount(patch[:,3]))
 np.savez('Fit.npz',v=np.c_[xy,z],a=ad,f=faces,t=patch,b=ids)
if __name__=='__main__':fit()
