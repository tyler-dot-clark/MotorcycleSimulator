"""Round paved returns in the existing triangulation without overlapping decals."""
import numpy as np
import shapely as sh
from scipy.interpolate import LinearNDInterpolator
import expansion_boundary as old
import region as r
from region import check


def refine(src,v,f,t,addr,report):
    # The negative buffer rolls a circle along both paved edges. Include
    # paved shoulders, so the arc meets the actual highway edge tangentially.
    roads=np.flatnonzero(np.isin(t[:,3],[r.LANE,r.SHOULDER,r.PATCH]))
    protected=np.unique(np.fromfile(src.parent/'Landing.bin','<u4',offset=24).reshape(-1,11)[:,0])
    frozen=np.zeros(len(f),bool)
    frozen[protected]=True
    vertices=v[f[:,0],:2]
    pts,addresses,children,owners=[],[],[],[]
    record={}
    for key,e,n,*_ in old.rows(src,'Junctions'):
        j=int(key)
        center=np.array([float(e),-float(n)])
        ids=roads[np.max(abs(vertices[roads]-center),1)<24.]
        joint=ids[(t[ids,1]==j)&(t[ids,3]==r.PATCH)]
        # Never bridge distinct material classes at a gravel priority change.
        if not len(joint) or not np.all(np.isin(t[joint,2],[1,4])):
            record[key]={'retained':'mixed or loose contact'}
            continue
        paved=ids[np.isin(t[ids,2],[1,4])]
        radius=4.9 if np.any(np.isin(t[ids,0],report['highway155'])) else 4.15
        core=sh.union_all(sh.polygons(v[f[paved],:2]))
        limit=sh.Point(center).buffer(17.)
        curve=core.buffer(radius,quad_segs=24).buffer(-radius,quad_segs=24)
        # Ignore sub-centimetre tessellation slivers and incidental road bends.
        lobes=[g for g in sh.get_parts(curve.difference(core)) if g.area>.12 and limit.contains(g)]
        if not lobes:
            record[key]={'retained':'no paved corner'}
            continue
        fillet=sh.union_all(lobes)
        # A narrow band of fines follows the arc instead of ending in a
        # sharp triangle between dissimilar soft shoulder widths.
        lip=fillet.buffer(.43,quad_segs=8)
        near=np.flatnonzero(np.max(abs(vertices-center),1)<21.)
        selected=near[(~frozen[near]) & (np.isin(t[near,3],[0,r.APRON,r.BANK]) |
                       ((t[near,3]==r.SHOULDER)&np.isin(t[near,2],[2,3,5])))]
        polys=sh.polygons(v[f[selected],:2])
        hits=np.flatnonzero(sh.intersects(polys,lip))
        # Extend the adjoining pavement grade onto the return before
        # splitting. Blend back over the verge. Keep every travelled point,
        # the private skin, and the original axis fixed.
        base=np.unique(f[paved])
        grade=LinearNDInterpolator(v[base,:2],v[base,2])
        around=np.setdiff1d(np.unique(f[selected]),np.r_[base,np.unique(f[protected])])
        xy=v[around,:2]
        fall=np.clip(1.-sh.distance(sh.points(xy),fillet)/2.5,0.,1.)
        design=grade(xy)
        change=np.nan_to_num(design-v[around,2])*fall*fall*(3.-2.*fall)
        v[around,2]+=change
        lookup={tuple(v[i,:2].round(7)):i for i in np.unique(f[selected[hits]])}
        total=0.
        material=int(t[joint[0],2])
        for h in hits:
            row=selected[h]
            face=f[row].copy()
            xyz=v[face]
            inv=np.linalg.inv(xyz[1:,:2]-xyz[0,:2])
            tri=polys[h]
            if tri.intersection(lip).area<1.e-9:
                continue
            tag=t[row].copy()
            # Carry a real shoulder owner on the soft side, never a private drive.
            if tag[3]!=r.SHOULDER:
                closest=ids[np.argmin(np.linalg.norm(vertices[ids]-xyz[:,:2].mean(0),axis=1)+
                                      (t[ids,0]==0)*100.)]
                margin=[int(t[closest,0]),j,3,r.SHOULDER]
            else:
                margin=tag
            parts=[]
            for shape,owner in ((tri.intersection(fillet),[0,j,material,r.PATCH]),
                                (tri.intersection(lip).difference(fillet),margin),
                                (tri.difference(lip),tag)):
                for region in sh.get_parts(shape):
                    if region.area<1.e-10:
                        continue
                    for s in sh.get_parts(sh.constrained_delaunay_triangles(region)):
                        if s.area<1.e-10:
                            continue
                        rowids=[]
                        for xy in np.array(sh.orient_polygons(s).exterior.coords[:3]):
                            snap=tuple(xy.round(7))
                            if snap not in lookup:
                                uv=(xy-xyz[0,:2])@inv
                                w=np.r_[1.-uv.sum(),uv]
                                lookup[snap]=len(v)+len(pts)
                                pts.append([*xy,w@xyz[:,2]])
                                addresses.append(w@addr[face])
                            rowids.append(lookup[snap])
                        if len(set(rowids))==3:
                            parts.append((rowids,owner,s.area))
                            if owner[3]==r.PATCH:
                                total+=s.area
            check(parts and abs(sum(p[2] for p in parts)-tri.area)<2.e-7,'split area '+key)
            f[row],t[row]=parts[0][:2]
            for child,owner,_ in parts[1:]:
                children.append(child)
                owners.append(owner)
        record[key]=dict(max_fill_m=round(float(np.max(abs(change))),4),arcs=len(lobes),radius_m=radius,added_m2=round(total,3),
                         excluded_m2=round(fillet.area-total,3))
    report['returns']=record
    print('returns',record,flush=True)
    check(pts and 'arcs' in record['22'],'Workshop returns missing')
    return (np.vstack([v,pts]),np.vstack([f,np.asarray(children,dtype=f.dtype)]),
            np.vstack([t,np.asarray(owners,dtype=t.dtype)]),np.vstack([addr,addresses]))
