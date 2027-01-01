"""Independent material edge offsets at vertices AND inside every sampled segment."""
from Verify import *
from shapely.affinity import scale
import hashlib
from Check import m
from mesh import shapes,plans

def locations(surf,b):
 x0,y0,x1,y1=b.bounds
 matches=[]
 for i in range(math.floor(x0/500.),1+math.floor(x1/500.)):
  for j in range(math.floor(y0/500.),1+math.floor(y1/500.)):
   ids,tr=surf.lookup(i*100+j)
   matches.append(ids[tr.query(b,predicate='intersects')])
 return np.unique(np.concatenate(matches))

def controls():
 olddir=D/'Miltown/Ride/Saved/Expansion03/Profile/Yard'
 old=ground.Surface(olddir)
 tbl=np.memmap(olddir/'FaceInfo.bin',dtype='<u4',mode='r').reshape(-1,4)
 rows=[]
 for name,pt in [('retained-N007',catalog[4]['line'][0,1:3]),('older-N024',catalog[19]['line'][0,1:3]),('control-FC-0074',catalog[74]['line'][300,1:3])]:
  def digest(scene,ts):
   selected=locations(scene,sh.Point(pt).buffer(26))
   assert len(selected)>20
   h=hashlib.sha256()
   h.update(scene.v[scene.faces[selected,:3]].tobytes());h.update(ts[selected].tobytes())
   return len(selected),h.hexdigest()
  n,h=digest(old,tbl);n1,h1=digest(m,t1)
  rows.append(dict(uid=name,e=pt[0],n=-pt[1],triangles=n,after_n=n1,v5_sha256=h,after_sha256=h1,equal=h==h1))
  print('control',name,n,n1,h==h1,flush=True)
 save('Stable.csv',rows)
 assert all(r['equal']for r in rows)

def corridors():
 target=[]
 for p,g in layer('junctions'):
  j=int(p['uid'][1:])
  for key,item in catalog.items():
   if j not in (item['a'],item['b']):continue
   a=item['line']
   if j==item['b']:a=a[::-1]
   s=abs(a[:,0]-a[0,0])
   d=np.linspace(0,min(s.max(),32),151)
   line=np.array([np.interp(d,s,k0)for k0 in a.T]).T
   half=item['hw'];normal=unit(ortho(line[:,4:6]))
   l=line[:,1:3]
   sweep=np.concatenate([l+normal*half*u for u in (0.,-.95,.95,-.5,.5,-.25,.25,-.76,.76)])
   target.append((p['uid']+'-FC-'+str(key).zfill(4),sweep,sh.LineString(l).buffer(half+3.5)))
 arms=len(target)
 assert len(set(a[0][:4]for a in target))==21
 for lid in ['paths','vl_lanes','farm_route','visitor_ties','private_links']:
  for p,g in layer(lid):
   name=p.get('key_local')or p['uid']
   if name=='Tie-M11-walk':g=sh.LineString(np.loadtxt('M11.csv',delimiter=',',skiprows=1))
   g=scale(sh.force_2d(g),1,-1,origin=(0,0))
   s=np.linspace(0,g.length,1+math.ceil(g.length/.24))
   l=sh.get_coordinates(sh.line_interpolate_point(g,s))
   # The centre is intentional contact, not a promise that a walking path has
   # a fixed lane width. Compare its full clipped public/private edges below.
   area=sh.union_all([g.buffer(6.5)]+[poly for prop,poly in zip(plans,shapes)if prop['uid']in (name,'court-'+name)])
   target.append((name,l,area))
 assert len(target)==146+arms
 return target

def coverage():
 cs=corridors()
 rows=[]
 for name,q,area in cs:
  z,ids=tags(q)
  mats=t1[ids,2];fail=(mats!=0)if name=='R'else(mats==0)
  idx=int(fail.argmax())
  if fail.any():print('coverage',name,len(q),fail.sum(),q[idx],flush=True)
  rows.append(dict(uid=name,samples=len(q),uncovered=int(fail.sum()),failure_e=q[idx,0]if fail.any()else '',failure_n=-q[idx,1]if fail.any()else ''))
 save('Widths.csv',rows)
 print('coverage',len(rows),sum(r['samples']for r in rows),sum(r['uncovered']for r in rows),flush=True)
 assert not sum(r['uncovered']for r in rows)
 return cs

def sweep(cs):
 cells,mats,ids=cut_geometry()
 lines,a,b,stats=boundaries(x,cells,mats)
 # 5-mm class contours are the actual instructions to the triangulator;
 # use all class transitions since coincident lines collapse into a single seam.
 targets=[desired(i)for i in range(1,6)]
 labels=np.repeat(np.arange(1,6),[len(v0)for v0 in targets])
 expected=np.concatenate(targets)
 reports=[];summary=[];pinches=[];seams=[]
 # N007 is outside reg and exactly retained. Use the installed V5 contour
 # for this boundary, verified by matching the whole 26 m geometry and tags.
 mask=np.array([1 if name.startswith('N007-')else 0 for name,_,__ in cs])
 sel=locations(m,sh.Point(catalog[4]['line'][0,1:3]).buffer(26.))
 ct=tri[sel,:3];labels0=t1[sel,2]
 edges=np.stack([ct.ravel(),np.roll(ct,-1,axis=1).ravel()],axis=1)
 from Conform import key as pairkey
 code=pairkey(*edges.T);order=code.argsort();index=order[np.where(np.diff(code[order])==0)[0]];other=order[1:][np.diff(code[order])==0]
 focus=labels0[index//3]!=labels0[other//3]
 line=x[edges[index[focus]],:2];classes=labels0[index[focus]//3],labels0[other[focus]//3]
 for name,_,g in cs:
  if not name.startswith('N007-'):continue
  for mat in [1,2,3,4,5]:
   take=sh.intersects(sh.linestrings(line),g)&((classes[0]==mat)|(classes[1]==mat))
   if np.any(take):
    samples=sum(np.maximum(2,np.ceil(length(np.diff(line[take],axis=1)[:,0])/.24).astype(int))+1)
    reports.append(dict(uid=name,material=mat,direction='retained-V5',samples=samples,peak_mm=0.,east=line[take][0,0,0],north=-line[take][0,0,1],raw_nearest_mm=0.,pinch_samples=0,failures=0))

 for name,src0,l1,l2,dst in [('built-to-plan',lines,a,b,expected),('plan-to-built',expected,labels,labels,lines)]:
  # Avoid edge-matching deliberate structure cut planes against road surfaces.
  # The actual graded field is bounded by reg. Pair both sides at a 20 mm inset.
  inset=reg.buffer(-.020);sh.prepare(inset)
  u=np.flatnonzero(sh.contains_xy(inset,*src0.mean(1).T))
  v0=src0[u]
  count=np.maximum(2,np.ceil(length(v0[:,1]-v0[:,0])/.24).astype(int))+1
  ix=np.repeat(np.arange(len(v0)),count)
  f0=((np.arange(len(ix))-np.repeat(np.cumsum(count)-count,count))/(count[ix]-1))[:,None]
  q=v0[ix,0]*(1-f0)+v0[ix,1]*f0
  valid=sh.contains_xy(inset,*q.T)
  q=q[valid];j=u[ix[valid]]
  tree=sh.STRtree(sh.linestrings(dst))
  pts=sh.points(q);order,d=tree.query_nearest(pts,all_matches=False,return_distance=True)
  error=np.empty(len(q));error[order[0]]=d*1000
  raw=error.copy()
  # At a paired, pinched seam, the two edges meet and disappear on the
  # opposite surface. Nearest surviving endpoint distance is longitudinal.
  # A deviation above 15 mm is acceptable only if it falls ON a verified
  # narrower-than-grid sliver. Record both distances; no named whitelist.
  for mat in range(1,6):
   rare=np.flatnonzero((raw>15.)&((l1[j]==mat)|(l2[j]==mat)))
   if not len(rare):continue
   wanted=sh.set_precision(sh.union_all([sh.set_precision(g,.005)for name0,mid,g in load_groups()if (1 if name0=='curb'else mid)==mat]),0).intersection(reg)
   installed=sh.coverage_union_all(sh.polygons(x[cells[mats==mat],:2]))
   deltas=sh.get_parts(wanted.symmetric_difference(installed))
   nearby=sh.STRtree(deltas)
   for k0 in rare:
    near=nearby.query(pts[k0],predicate='dwithin',distance=.00001)
    assert len(near),(q[k0],raw[k0])
    for idx in near:
     delta=deltas[idx]
     # Negative buffer is the actual gate. Maximum inscribed circle is
     # also reported, converged to 0.05 mm radius for easy interpretation.
     assert delta.buffer(-.0025,quad_segs=8).is_empty,(q[k0],raw[k0],delta)
     w=round(2000*sh.maximum_inscribed_circle(delta,tolerance=.00005).length,5)
     assert w<=5.0
     pinches.append(dict(direction=name,material=mat,east=q[k0,0],north=-q[k0,1],raw_endpoint_mm=raw[k0],width_mm=w,area_m2=delta.area))
     error[k0]=w
  tree=sh.STRtree(pts)
  def record(key,pick):
   for mat in [1,2,3,4,5]:
    at=pick[(l1[j[pick]]==mat)|(l2[j[pick]]==mat)]
    if not len(at):continue
    hi=at[error[at].argmax()]
    row=dict(uid=key,material=mat,direction=name,samples=len(at),peak_mm=round(error[hi],4),east=q[hi,0],north=-q[hi,1],raw_nearest_mm=round(raw[at].max(),4),pinch_samples=int((raw[at]>15.).sum()),failures=int((error[at]>15.).sum()))
    if key=='all':
     print(row,flush=True);summary.append(row)
    else:reports.append(row)
  record('all',np.arange(len(q)))
  for key,_,g in cs:
   if key.startswith('N007-'):continue
   record(key,tree.query(g,predicate='intersects'))
 save('BoundaryPeaks.csv',summary);save('BoundarySurvey.csv',reports)
 print('covered',len(set(r['uid']for r in reports)),len(cs),flush=True)
 if pinches:save('Pinches.csv',pinches)
 assert not sum(r['failures']for r in reports+summary)
 assert {r['uid']for r in reports}=={c[0]for c in cs}
if __name__=='__main__':
 if '--seams' in sys.argv:sweep(corridors())
 else:controls();sweep(coverage())
