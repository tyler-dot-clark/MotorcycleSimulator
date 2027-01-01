from fit import *
m=ground.Surface(out);tags=lambda q:m.query(q*[1,-1],True)
src4=dict(np.load('Fit4.npz'))
for index,sign in ((13,1),(len(flow)-14,-1)):
 v=src4['v'];f=src4['f'];t=src4['t']
 p=flow[index];u=flowdir[0 if index==13 else -1]*sign;o=np.array([-u[1],u[0]])
 # A narrow vertical opening with two separate lips. Downstream mouth uses local inward distance.
 ds=np.array([-5.8,-4.5,-3.,-2.,-1.,-.45,-.2,-.03,0.,.20,.5,1.,1.8,2.6,3.4])
 offs=np.array([-3.15,-2.55,-2.15,-1.812,-1.632,-1.3,-.75,0.,.75,1.3,1.632,1.812,2.15,2.55,3.15])
 d,a=np.meshgrid(ds,offs,indexing='ij')
 xy=p[:2]+d.ravel()[:,None]*u+a.ravel()[:,None]*o
 z=tags(xy)[0].reshape(d.shape)
 water=p[2]-.00035*d*sign
 h=water+.944+.11*ramp(d/2.)
 wt=ramp((3.15-abs(a))/1.3)
 grade=mix(water-.27,h,ramp((abs(a)-1.63)/.185))
 grade=mix(water-.27,grade,ramp((d+5.8)/4.))
 grade=mix(grade,z,ramp((abs(a)-1.8)/1.35)*ramp(-d/1.42))
 low=mix(z,grade,ramp((d+5.8)/2.2)*np.maximum(wt,ramp((d+3)/2.5)))
 high=np.maximum(h,z)
 high=mix(z,high,ramp((3.15-abs(a))/1.3))
 z=np.where(d<0,low,high)
 rows=np.arange(d.size).reshape(d.shape)
 ring=np.r_[rows[0,:],rows[1:,-1],rows[-1,-2::-1],rows[-2:0:-1,0]]
 b=sh.Polygon(xy[ring])
 near=np.flatnonzero(length(v[f[:,0],:2]-p[:2])<36.)
 sel=near[sh.intersects(sh.polygons(v[f[near],:2]),b)]
 # The road crown is untouched. Replace only the ground around each end.
 assert not (t[sel,3]==1).any(),np.unique(t[sel],axis=0)
 old=sh.union_all(sh.polygons(v[f[sel],:2]))
 cut=sh.difference(old,b)
 assert abs(cut.area+b.area-old.area)<1e-5
 add=sh.get_coordinates(sh.get_parts(sh.constrained_delaunay_triangles(cut))).reshape(-1,4,2)[:,:3,:]
 err,ext=cKDTree(np.r_[v[:,:2],xy]).query(add)
 assert err.max()<.0001
 new=np.c_[xy,z.ravel()]
 # Preserve a flat invert exactly to the mouth, separate from the roof edge.
 lowedge=rows[8].copy()
 fringe=np.where(abs(offs)<=1.633)[0]
 lowedge[fringe]=np.arange(len(fringe))+len(xy)
 new=np.r_[new,np.c_[xy[rows[8,fringe]],np.full(len(fringe),p[2]-.27)]]
 ids=[]
 for row in range(len(rows)-1):
  r=rows[row];s=lowedge if row==7 else rows[row+1]
  ids.extend(np.c_[r[:-1],s[:-1],s[1:]])
  ids.extend(np.c_[r[:-1],s[1:],r[1:]])
 faces=np.r_[ext,np.array(ids)+len(v)]
 src4['v']=xyz=np.r_[v,new]
 j,s,dist,off,hi=proj(new[:,:2])
 src4['a']=np.r_[src4['a'],np.c_[beg[j]+s,off]]
 A=outer(xyz[faces[:,1],:2]-xyz[faces[:,0],:2],xyz[faces[:,2],:2]-xyz[faces[:,0],:2])
 faces[A<0]=faces[A<0,::-1]
 assert abs(abs(A).sum()*.5-old.area)<1.e-5 and abs(A).min()>1.e-9
 meta=classify(xyz[:,:2],faces)
 f[sel]=faces[:len(sel)];t[sel]=meta[:len(sel)]
 src4['f']=np.r_[f,faces[len(sel):]]
 src4['t']=np.r_[t,meta[len(sel):]]
 print(index,len(sel),len(faces),np.unique(meta,axis=0),old.bounds)
from Drain import roof_cover
roof_cover(src4,flow)
np.savez('Fit4c.npz',**src4)
