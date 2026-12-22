"""Independent post-build checks on staged runtime files. No UE or QGIS session."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import numpy as np
import shapely as sh

import build as b


def norm(x):
    return np.linalg.norm(x,axis=-1)


def unit(x):
    return x/norm(x)[...,None]


def load(folder,owner,cut):
    name=b.CELLS[owner]
    v,f,s,deck,p,band,basis,meta=b._records((folder/(name+'.cell')).read_bytes(),
                                         b'QTCELL05',b.LAYOUT+[('u1',4)])
    assert len(v)==len(s)==len(deck) and np.isfinite([v[:,0],v[:,1],v[:,2],s,deck[:,1]]).all()
    assert ((v[:,:2]-cut)*[1 if owner&1 else -1, 1 if owner&2 else -1]>=0).all()
    assert len(f)==len(p)==len(band)==len(meta)
    tri=np.column_stack([v,s,deck[:,1]])[f[:,:3]]
    k=f[:,3]
    road,role,permission,reserved=meta.T
    assert (permission==(role==1)).all() and not reserved.any()
    assert ((role!=1)|((road==1)&(k==1))|((road==2)&(k==2))).all()
    assert ((k!=2)|((role>=1)&(role<=4))).all()
    assert np.array_equal(p>=b.BASE,road==2)
    assert np.all(np.diff(basis['face'].astype(int))>0)
    normal=unit(np.cross(tri[:,1,:3]-tri[:,0,:3],tri[:,2,:3]-tri[:,0,:3]))
    assert normal[:,2].min()>0
    assert norm(normal[basis['face']]-basis['vectors'][:,1]).max()<1e-5
    return tri,np.column_stack([k,p,band,road,role,permission]),normal


def topology(tri):
    # Coincident route boundaries keep separate station addresses. Weld by
    # position only for this test, with 0.1 micrometre numerical tolerance.
    a=tri[:,:,:3].reshape(-1,3)
    _,i,ids=np.unique(a[:,:2].round(7),axis=0,return_index=True,return_inverse=True)
    zerr=float(np.max(abs(a[i[ids],2]-a[:,2])))
    assert zerr<1e-7
    nodes=a[i,:2]
    f=ids.reshape(-1,3)
    edges=np.concatenate([f[:,[i,(i+1)%3]] for i in range(3)])
    key=np.sort(edges,axis=1)
    e,rev,n=np.unique(key[:,0]*len(nodes)+key[:,1],return_inverse=True,return_counts=True)
    total=np.bincount(rev,weights=np.sign(edges[:,0]-edges[:,1]))
    assert n.max()==2 and np.all(total[n==2]==0)
    outer=e[n==1]
    ends=nodes[np.column_stack([outer//len(nodes),outer%len(nodes)])]
    sides=(ends==nodes.min(axis=0)).all(axis=1)|(ends==nodes.max(axis=0)).all(axis=1)
    assert sides.any(axis=1).all(), 'Unexpected open edge'
    assert len(nodes)-len(e)+len(f)==1
    return dict(faces=len(tri), welded_nodes=len(i), open_outer_edges=len(ends),
                open_inner_edges=0, max_shared_z_error_m=zerr)


class Probe:
    """Barycentric lookup via independent spatial index, with M3 material priority."""
    def __init__(self,t,a):
        self.t=t
        self.a=a
        self.tree=sh.STRtree(sh.box(*t[:,:,:2].min(axis=1).T,*t[:,:,:2].max(axis=1).T))

    def sample(self,x):
        q,j=self.tree.query(sh.points(x),predicate='dwithin',distance=1.e-7)
        v=self.t[j]
        u,w=v[:,1]-v[:,0],v[:,2]-v[:,0]
        dx,dy=(x[q]-v[:,0,:2]).T
        den=u[:,0]*w[:,1]-u[:,1]*w[:,0]
        b1=(dx*w[:,1]-dy*w[:,0])/den
        b2=(dy*u[:,0]-dx*u[:,1])/den
        keep=(b1>=-1e-9)&(b2>=-1e-9)&(b1+b2<=1+1e-9)
        order=np.flatnonzero(keep)
        rank=np.array([2,0,1,2])[self.a[j[order],0]]
        order=order[np.lexsort((j[order],rank,q[order]))]
        ids=order[np.diff(q[order],prepend=-1)!=0]
        assert len(ids)==len(x), ('Missing support',x[np.setdiff1d(np.arange(len(x)),q[ids])][:4])
        p=v[ids,0]+u[ids]*b1[ids,None]+w[ids]*b2[ids,None]
        return p,self.a[j[ids]],unit(np.cross(u[ids,:3],w[ids,:3]))


def at(axis,s,offset=0):
    x,y,_,dx,dy=(np.interp(s,axis[:,0],col) for col in axis[:,1:].T)
    h=np.hypot(dx,dy)
    return np.column_stack([x-dy/h*offset,y+dx/h*offset])


def seam_report(data,cut,route,ref,crossing):
    # Evaluate both tyre tracks, both edges, centre, diagonal entries,
    # outer gravel shoulders and the ground just beyond the road edge.
    probe={name:Probe(*data[name][:2]) for name in ('NW','SW')}
    station=np.linspace(crossing-6,crossing+6,1201)
    tracks=np.vstack([at(route,station,d) for d in
                      (-3.5,-2.85,-2.6,-2.59,-1.3,0,1.3,2.59,2.6,2.85,3.5,
                       np.linspace(-2.9,2.9,len(station)),np.linspace(2.9,-2.9,len(station)))])
    g=tracks[:,1]>=cut[1]
    actual=np.empty((len(tracks),5))
    for tag,mask in [('NW',~g),('SW',g)]:
        pts,attrs,normal=probe[tag].sample(tracks[mask])
        raw,info,n=ref.sample(tracks[mask])
        assert (attrs[:,3]==2).all() and (attrs[:,0]==info[:,0]).all()
        actual[mask]=pts
    r,_,_=ref.sample(tracks)
    err=abs(actual-r).max(axis=0)
    assert err.max()<.001
    h=actual[:,2].reshape(-1,len(station))
    base=r[:,2].reshape(h.shape)
    def pitch(z):
        return np.degrees(np.arctan((z[:,140:]-z[:,:-140])/1.4))
    delta=float(np.max(abs(pitch(h)-pitch(base))))
    # Both representations must agree exactly ON the cell boundary too.
    x=np.linspace(np.mean(tracks[:,0])-6,np.mean(tracks[:,0])+6,1001)
    cross=np.column_stack([x,np.full_like(x,cut[1])])
    north,na,nn=probe['NW'].sample(cross)
    south,sa,sn=probe['SW'].sample(cross)
    assert np.array_equal(na,sa)
    angle_err=float(norm(nn-sn).max())
    assert angle_err<1e-6
    assert np.max(abs(north-south))<.001
    return dict(path_samples=len(tracks),on_cut_samples=len(cross),
                max_z_error_m=float(err[2]), max_station_error_m=float(err[3]),
                max_lateral_error_m=float(err[4]), max_pitch_change_deg=delta,
                max_border_height_difference_m=float(np.max(abs(north[:,2]-south[:,2]))),
                max_normal_difference=angle_err)


def road_report(sw,nw,route,qt,r,r_master,*,expected_bend_pct=-9.):
    a=Probe(*sw[:2])
    c=Probe(*nw[:2])
    p=r['parent_s_m']
    through=np.linspace(p-19,p+19,1901)
    x=np.vstack([at(qt,through,d) for d in (-3.48,-1.75,0.,1.75,3.48)])
    original=Probe(*b.piece(r_master/'SW.cell')[:2])
    base,attr,n0=original.sample(x)
    actual,info,n=a.sample(x)
    assert np.array_equal(info,attr) and np.max(abs(actual-base))<1.e-7
    assert np.max(abs(n-n0))<1.e-7
    movements=[]
    for direction in (1,-1):
        for into in (True,False):
            # Curve between a short QT approach and a straight WO exit
            # via the intersection of the two offset tangents.
            approach=at(qt,[p-direction*11,p],direction*(1.75 if into else -1.75))
            end=at(route,[0.,11.],1.3 if into else -1.3)
            u=approach[1]-approach[0]
            v=end[0]-end[1]
            mid=approach[0]+np.linalg.solve(np.column_stack([u,-v]),end[1]-approach[0])[0]*u
            t=np.linspace(0,1,1201)[:,None]
            turn=(1-t)**2*approach[0]+2*t*(1-t)*mid+t*t*end[1]
            if not into: turn=turn[::-1]
            _,attributes,normal=a.sample(turn)
            kinds=attributes[:,0]
            assert np.isin(kinds,[1,2]).all() and np.sum(kinds[1:]!=kinds[:-1])==1
            # At least one full wheelbase of each material around the
            # changeover. A bike straddling this point has mixed grip.
            change=np.flatnonzero(kinds[1:]!=kinds[:-1])[0]
            run=norm(np.diff(turn,axis=0))
            assert run[:change].sum()>1.4 and run[change+1:].sum()>1.4
            movements.append(dict(qt_direction=direction if into else -direction,into=into,
                                  from_kind=int(kinds[0]),to_kind=int(kinds[-1]),
                                  samples=len(kinds),max_slope_pct=float(100*norm(normal[:,:2]/normal[:,2:]).max())))
    bend=np.linspace(220,250,601)
    z,_,_=a.sample(at(route,bend))
    grade=(z[-1,2]-z[0,2])/.30
    assert abs(grade-expected_bend_pct)<.001, (grade, expected_bend_pct)
    edge=[]
    for d in (-2.595,2.595):
        side,_,_=a.sample(at(route,bend,d))
        edge.append(float(100*np.max(abs(np.diff(side[:,2]))/norm(np.diff(side[:,:2],axis=0)))))
    theta=np.linspace(0,2*np.pi,721)
    centre=route[-1,1:3]
    ring=centre+np.column_stack([np.cos(theta),np.sin(theta)])*6.99
    pad,tags,_=c.sample(ring)
    assert (tags[:,0]==2).all() and (tags[:,3]==2).all()
    assert (tags[:,5]==0).all()
    return dict(qt_through_samples=len(x),qt_max_change_m=float(abs(actual[:,2]-base[:,2]).max()),
                qt_max_normal_error=float(norm(n-n0).max()),turns=movements,
                bend_grade_pct=float(grade),left_right_edge_peak_pct=edge,
                pad_ring_samples=len(theta),pad_ring_diameter_m=13.98,pad_height_range_m=float(np.ptp(pad[:,2])))


def design_report(data,t,a,study,*,expected_peak_pct=-9.):
    # Compare all split WO vertices back to their M4 source planes. Only
    # the outside banks and the explicit apron can move at a mating edge.
    errors=[]
    for name in ('SW','NW'):
        tri,tag,_=data[name]
        wo=tag[:,3]==2
        src=tag[wo,1]-b.BASE
        assert np.array_equal(tag[wo],a[src])
        points=tri[wo]
        x=points[:,:,:2]-t[src,0:1,:2]
        ab=t[src,1,:2]-t[src,0,:2]
        ac=t[src,2,:2]-t[src,0,:2]
        dx=t[src,1,2]-t[src,0,2]
        dy=t[src,2,2]-t[src,0,2]
        gradient=np.linalg.solve(np.stack([ab,ac],axis=1),np.column_stack([dx,dy])[:,:,None])
        expected=t[src,0,2,None]+(x@gradient)[:,:,0]
        errors.append(np.column_stack([tag[wo,4],tag[wo,0],abs(points[:,:,2]-expected).max(axis=1)]))
    roles,kind,delta=np.vstack(errors).T
    locked=np.isin(roles,[1,2,4,5])
    assert delta[locked].max()<1.e-6
    report=b.read(study/'report.json')
    assert abs(report['grades']['proposed']['30m']['grade_pct']-expected_peak_pct)<1.e-4
    return dict(checked_faces=len(delta),peak_running_error_m=float(delta[locked].max()),
                apron_max_adjustment_m=float(delta[roles==3].max()),
                apron_gravel_max_adjustment_m=float(delta[(roles==3)&(kind==2)].max()),
                bank_max_adjustment_m=float(delta[roles==6].max()))


def audit(root,study,master):
    manifest=b.read(root/'manifest.json')
    for name,h in manifest['sha1'].items():
        assert hashlib.sha1((root/name).read_bytes()).hexdigest()==h
    assert (root/'QT.route').read_bytes()==(master/'QT.route').read_bytes()
    assert b.digest(study/'manifest.json')==manifest['study']==b.PIN
    cut=np.array(b.read(master/'manifest.json')['cut_xy'])
    data={name:load(root,i,cut) for i,name in enumerate(b.CELLS)}
    result={'sha1':manifest['sha1'],'topology':topology(np.concatenate([x[0] for x in data.values()]))}
    r=b.read(study/'report.json')
    bfr=(root/'WO.route').read_bytes()
    magic,departure,apron,pad,width,radius,n=struct.unpack_from('<8s5dI',bfr)
    assert magic==b'WOROUT05' and abs(departure-1317.851)<.001 and pad==7 and radius==16
    assert width==5.2 and apron==6
    axis=np.frombuffer(bfr,'<f8',offset=52).reshape(n,6)
    assert abs(axis[-1,0]-619.936)<.001
    source,t,a,_=b.branch(study,r)
    assert np.array_equal(axis,source)
    crossing=np.flatnonzero((axis[:-1,2]>=cut[1])&(axis[1:,2]<cut[1]))
    assert len(crossing)==1
    i=crossing[0]
    station=axis[i,0]+(axis[i+1,0]-axis[i,0])*(cut[1]-axis[i,2])/(axis[i+1,2]-axis[i,2])
    assert abs(station-513.229)<.001
    result['design']=design_report(data,t,a,study)
    result['seam']=seam_report(data,cut,axis,Probe(t,a),station)
    qt=b._records((root/'QT.route').read_bytes(),b'QTROUT02',[('<f8',w) for w in (1,6,3,1,1,1)])[1]
    result['roads']=road_report(data['SW'],data['NW'],axis,qt,r,master)
    return result


if __name__=='__main__':
    if not __debug__: raise SystemExit('Run without -O for checks')
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--candidate',type=Path,required=True)
    ap.add_argument('--study',type=Path,default=b.ROOT/'Saved'/'FireTowerM4'/'build-20261222-001516-075-844')
    ap.add_argument('--master',type=Path,default=b.ROOT/'Saved'/'FireTowerM2'/'20261221-210533-16680'/'A')
    args=ap.parse_args()
    print(json.dumps(audit(args.candidate,args.study,args.master),indent=2,allow_nan=False))
