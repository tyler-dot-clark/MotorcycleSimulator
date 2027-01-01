from plan import *
from shapely.geometry import shape
from shapely.affinity import scale
eps=.075
shapes=[];plans=[]
for q in json.load(open('Parcel.geojson',encoding='utf-8-sig'))['features']:
 p=q['properties']
 field=scale(sh.make_valid(shape(q['geometry'])),1,-1,origin=(0,0))
 if field.is_empty:continue
 shapes.append(field);plans.append(p)
pindex=sh.STRtree(shapes)
cut=np.load('Cut.npz')
reg=sh.from_wkb(bytes(cut['wkb']))
sh.prepare(reg)
def contains(xy):return sh.contains_xy(reg,*xy.T)
def grid(x0,y0,x1,y1,step):
 return np.stack(np.meshgrid(np.arange(x0,x1,step),np.arange(y0,y1,step)),axis=-1).reshape(-1,2)
def points():
 border=np.array(reg.exterior.coords[:-1])
 boundary=border[(border[:,1]>=40)]
 # All southern tie vertices remain exactly seated on the master elevation.
 outerpts=sh.get_coordinates(sh.segmentize(reg.exterior,15.))
 outerpts=outerpts[outerpts[:,1]<40]
 it=[boundary,outerpts]
 for j,r in roads.items():
  n=math.ceil(getattr(r,'seam',r.L))
  s=np.linspace(0,getattr(r,'seam',r.L),n+1)
  if j==7:s=np.sort(np.r_[s,516,569])
  a=r.at(s)
  w=width(s,np.full(len(s),j))
  for offset in [s*0,*([s*0+1.775,s*0+3.55,s*0+5.325]if j in [3,75] else []),w,w+r.margin,w+r.margin+.63,w+r.margin+1.55,w+r.margin+3.2,w+r.margin+5.5]:
   for sign in ([-1,1]if np.any(offset)else[1]):
    p=a[:,1:3]+ortho(a[:,4:])*(sign*offset[:,None])
    if j==7 and offset.max()>5.2:p=p[(s<=516)|(s>=569)]
    if j==75:p=p[contains(p)]
    it.append(p)
 for x,y,_ in nodep:
  q=grid(x-12,y-12,x+12,y+12,.85)
  it.append(q[length(q-[x,y])<=11])
 for p,g in zip(plans,shapes):
  if p['kind']!='pad':
   edge=sh.get_coordinates(sh.segmentize(g.boundary,.85))
   for ring in [sh.buffer(g,.45),sh.buffer(g,-.4)]:
    it.append(sh.get_coordinates(sh.segmentize(ring,1.25)))
   it.append(edge)
   if p['kind']=='court' or p['kind']=='walk':
    xmin,ymin,xmax,ymax=g.bounds
    q=grid(xmin,ymin,xmax,ymax,1.3);it.append(q[sh.contains_xy(g,*q.T)])
  else:
   for d in (0,.38,1.65,3.5,5.5):
    ring=sh.buffer(g,d,quad_segs=2)
    it.append(sh.get_coordinates(sh.segmentize(ring,1.55)))
 for j in [7,75]:
  a=roads[j].at(np.arange(465,615,1)if j==7 else np.arange(1425,1462,.75))
  q=(a[:,1:3][:,None,:]+ortho(a[:,4:])[:,None,:]*np.arange(-28,28,.82)[None,:,None]).reshape(-1,2)
  it.append(q)
 q=grid(-8478,-1988,-3600,4046,15.)
 it.append(q[contains(q)])
 q=grid(-8400,-1760,-3900,3950,4.5)
 d=tree.query(q,distance_upper_bound=32)[0]
 it.append(q[np.isfinite(d)])
 it.append(grid(-6960,-570,-6035,225,3.))
 for p,g in layer('waterways'):
  if p['uid']!='channel-1':continue
  a=np.array(g.coords)[:,:2]*[1,-1]
  b=ortho(unit(np.gradient(a,axis=0)))
  for d in [-22,-18,-14,-9,0,9,14,18,22]:it.append(a+d*b)
 xy=np.concatenate(it)
 ix=np.arange(len(xy))
 choose=(ix<len(boundary)+len(outerpts)) | contains(xy)
 xy=xy[choose]
 # Cull coincidence and remove any accidental tiny triangles.
 pairs=cKDTree(xy).query_pairs(.115,output_type='ndarray')
 keep=np.ones(len(xy),bool)
 keep[pairs[:,1]]=False
 keep[:len(boundary)]=True
 xy=xy[keep]
 log('points',len(xy))
 return xy
def triangulate():
 xy=points()
 tri=Delaunay(xy)
 faces=tri.simplices
 cent=xy[faces].mean(1)
 faces=faces[contains(cent)]
 area=outer(xy[faces[:,1]]-xy[faces[:,0]],xy[faces[:,2]]-xy[faces[:,0]])*.5
 log('triangles',len(faces),area.min(),area.sum()-reg.area)
 assert np.all(area>0.)
 # Recut small discrepancies using the exact retained mesh boundary, replacing
 # only triangles that protrude. Delaunay remains the interior.
 if abs(area.sum()-reg.area)>.00001:
  # All triangle edges against original domain boundaries.
  keep=np.ones(len(faces),bool)
  edge=sh.STRtree(sh.get_parts(sh.get_segments(reg.exterior)) if False else sh.linestrings(np.stack([np.array(reg.exterior.coords)[:-1],np.array(reg.exterior.coords)[1:]],axis=1)))
  take=np.flatnonzero((cent[contains(cent),1]>3820.)|(cent[contains(cent),0]>-3680.))
  partial=sh.polygons(xy[faces[take]])
  sel=take[~sh.covers(reg,partial)]
  keep[sel]=False
  faces=faces[keep]
  # Recover voids between mesh boundary and original perimeter.
  h=faces.ravel()
  e=np.stack([h,np.roll(faces,-1,axis=1).ravel()],axis=1)
  ep=np.min(e,axis=1)*np.int64(len(xy))+np.max(e,axis=1)
  sort=np.argsort(ep);eps=ep[sort]
  ix=sort[(eps!=np.roll(eps,1))&(eps!=np.roll(eps,-1))]
  border=sh.polygonize(sh.linestrings(xy[e[ix]]))
  g=sh.union_all(sh.get_parts(border))
  missing=sh.difference(reg,g)
  log('trim',len(sel),missing.area,missing.geom_type)
  add=sh.get_parts(sh.constrained_delaunay_triangles(missing))
  if len(add):
   c=sh.get_coordinates(add).reshape(-1,4,2)[:,:3,:]
   err,ix=cKDTree(xy).query(c)
   assert err.max()<.001,err.max()
   aa=outer(xy[ix[:,1]]-xy[ix[:,0]],xy[ix[:,2]]-xy[ix[:,0]])
   ix[aa<0]=ix[aa<0,::-1]
   faces=np.concatenate([faces,ix[aa!=0]])
 assert np.all(outer(xy[faces[:,1]]-xy[faces[:,0]],xy[faces[:,2]]-xy[faces[:,0]])>0)
 area=outer(xy[faces[:,1]]-xy[faces[:,0]],xy[faces[:,2]]-xy[faces[:,0]])*.5
 log('final face count',len(faces),area.min(),area.sum()-reg.area)
 assert abs(area.sum()-reg.area)<.001
 np.savez('tri.npz',xy=xy,faces=faces)
if __name__=='__main__':triangulate()
