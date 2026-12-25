"""Read the actual R2 bake. Optional GIS trial uses a new disposable directory."""
import argparse
import json
from pathlib import Path
import shutil

import numpy as np
from osgeo import ogr
import shapely as sh

import paddles as p
from region import check, bake


def placements(folder):
    lines=(folder/'Paddles.txt').read_text().splitlines()
    rows={item[0]:np.array(item[1:],float) for item in map(str.split,lines)}
    check(len(rows)==len(lines)==32,'Missing or duplicate placement')
    return rows


def hashes(folder):
    inventory=json.loads((folder/'Surface.json').read_text())['sha256']
    names=[*inventory,'Surface.json']
    actual={k:p.land.digest((folder/k).read_bytes()) for k in names}
    check(all(actual[k]==v for k,v in inventory.items()),'Bake digest mismatch')
    return actual


def edit_copy(kit,work):
    """Move a working storage bay with its cart path, and the entry blade
    with both sightline targets. Raw handoff & approved outputs stay intact.
    """
    ogr.UseExceptions()
    check(not work.exists(),'Use a fresh experiment directory')
    work.mkdir(parents=True)
    copy=work/'MovedStudy'
    shutil.copytree(kit,copy)
    db=ogr.Open(str(copy/'Canoe-Landing-R2.gpkg'),1)
    changes={'BAY1':(-3.,0.),'CART':(-3.,0.),'ENTRY':(3.,-.5),
             'VIEWIN':(3.,-.5),'VIEWBACK':(3.,-.5)}
    for name in ('proposed_buildings','proposed_paths','fixtures','sight_checks'):
        layer=db.GetLayerByName(name)
        for feature in layer:
            k=feature['key']
            if k in changes:
                xy=sh.from_wkb(bytes(feature.geometry().ExportToWkb()))
                coords=sh.get_coordinates(xy)
                coords[-1 if k in ('CART','VIEWIN','VIEWBACK') else 0:]+=changes.pop(k)
                updated=sh.set_coordinates(xy,coords)
                feature.SetGeometry(ogr.CreateGeometryFromWkb(updated.wkb))
                layer.SetFeature(feature)
    db=None
    check(not changes,'GIS dependency missing')
    return copy


def edit_trial(base,kit,approved,work):
    study=edit_copy(kit,work)
    changed=work/'Moved'
    p.build(base,study,changed)
    before,after=map(placements,(approved,changed))
    check(before.keys()==after.keys(),'Identity changed')
    for k in before:
        if k in ('BAY1','ENTRY'):
            delta=after[k]-before[k]
            offset=[-3,0] if k=='BAY1' else [3,.5]
            check(np.allclose(delta[:2],offset) and abs(delta[2])>.01 and
                  np.all(delta[3:]==0),f'{k} placement did not follow GIS')
            print(k,'east/south/up change',delta[:3])
        else:
            check(np.allclose(after[k],before[k],atol=1.e-5,rtol=0),f'Unrelated {k} moved')
    old,new=map(hashes,(approved,changed))
    check(old['Surface.bin']!=new['Surface.bin'] and old['Living.bin']!=new['Living.bin'],
          'Grading or cover stale')
    check(all(new[k]==v for k,v in old.items() if k.startswith('Signs/') or
              k in ('Roads.txt','Water.txt','Trailer-path.csv','PlaceKeys.txt')),'Authored detail drift')
    m=p.Terrain(changed/'Surface.bin')
    g,widths,gravel,walks=p.read_study(study,m,p.survey(base,m))
    for k in ('VIEWIN','VIEWBACK'):
        check(g[k].distance(g['ENTRY'])<.001,'Sightline no longer meets the blade')
    check(g['CART'].coords[-1][0]==after['BAY1'][0],'Cart misses moved bay')
    posts=sh.get_coordinates(sh.segmentize(g['BAY1'].boundary,.15))
    check(abs(m.bed(posts)-after['BAY1'][2]).max()<1.e-6,'Roof supports miss moved foundation')
    restored=work/'Restored'
    p.build(base,kit,restored)
    check(hashes(restored)==old,'Approved source failed to repeat')
    print('GIS round trip PASS. 30 other placements retained. Restored files matched',len(old))


def protect(base,current,old,m,g):
    previous,active=map(hashes,(base,current))
    changed={'FaceInfo.bin','Surface.bin','Surface.json','Address.bin','Living.bin',
             'Cover.bin','Woods.bin','Woodland.bin'}
    check(all(k in changed or active[k]==v for k,v in previous.items()),'Unrelated layer changed')
    n,v=len(old.faces),len(old.xyz)
    check(np.array_equal(old.axis,m.axis) and np.array_equal(old.xyz[:,:2],m.xyz[:v,:2]),'Source drift')
    keep=np.isin(old.tags[:,3],[p.region.LANE,p.region.PATCH,p.region.YARD])|old.deck
    posts=old.faces[keep,:3]
    check(np.array_equal(old.faces[keep],m.faces[:n][keep]) and
          np.array_equal(old.tags[keep],m.tags[:n][keep]) and
          np.array_equal(old.xyz[posts],m.xyz[posts]),'Lane, junction, old property or timber changed')
    check(np.array_equal(old.faces[old.deck],m.faces[m.deck]),'Unexpected deck')
    perimeter=[set(map(tuple,bake.open_edges(t.faces[~t.deck,:3]))) for t in (old,m)]
    check(perimeter[0]==perimeter[1],'Holes or new edges in contact mesh')
    check((m.tags[n:,:2]==0).all(),'Private surface received public road or junction ID')
    check(np.linalg.norm(np.array(g['PAD'].exterior.coords)-g['N068'].coords[0],axis=1).min()>12.99,
          'N068 diameter reduced')
    print('Protected faces',keep.sum(),'new posts',len(m.xyz)-v,'unchanged outer edges',len(perimeter[1]))


def index_site(m,features):
    """Restrict the query cache, never change the contact data."""
    local=p.local(m.xyz[m.faces[:,0]],features,15.)&~m.deck
    m.tri=m.xyz[m.faces[local,:3]]
    m.index=sh.STRtree(sh.polygons(m.tri[:,:,:2]))
    return local


def stations(line,step=.05):
    return sh.get_coordinates(sh.line_interpolate_point(line,np.arange(0,line.length,step)))


def inspect_yard(current,old,m,g,local,widths):
    rows=placements(current)
    for k,r in rows.items():
        check(np.linalg.norm(r[:2]-g[k].centroid.coords[0])<.0001,'Misplaced '+k)
    for k in p.PADS:
        pts=sh.get_coordinates(sh.segmentize(g[k].exterior,.1))
        check(abs(m.bed(pts)-rows[k][2]).max()<.00001,'Buried or floating '+k)
    for k in ('DOOR','HATCH','ROOF','ICE','TASK','SILL','WINDOW','STOCK','RAIL'):
        check(g['REF0066'].union(g['PORCH']).buffer(.001).covers(g[k]) and
              rows[k][2]==rows['REF0066'][2],f'Detached shop fixture {k}')
    private=local&(m.tags[:,0]==0)&(m.tags[:,3]==p.region.YARD)
    check((m.faces[private,3]==p.region.SHOULDER).all() and
          np.isin(m.tags[private,2],[2,5]).all(),'Bad private contact')
    lot,strip=[sh.coverage_union_all(sh.polygons(m.xyz[m.faces[private&(m.tags[:,2]==material),:3],:2]))
               for material in [2,5]]
    check(strip.symmetric_difference(g['HARD']).area<1.e-6,'Slab coverage differs from GIS')
    for i in range(1,9):
        check(lot.covers(g[f'CAR{i}']),'Car on a soft edge')
    for i in range(1,5):
        check(strip.covers(g[f'BIKE{i}']),'Bike on gravel')
    neck=stations(g['ACCESS'],.25)[32:77]
    directions=np.gradient(neck,axis=0)
    side=directions[:,::-1]*[1,-1]/np.linalg.norm(directions,axis=1)[:,None]
    crosses=sh.linestrings(np.stack([neck-side*5,neck+side*5],axis=1))
    measured=sh.length(sh.intersection(crosses,lot))
    check(abs(measured-widths['ACCESS']).max()<.001,'Entrance was quantized')
    print('Neck range',measured.min(),measured.max())
    a,b,c,d=strip.bounds
    pts=np.mgrid[a:c+.05:.1,b:d+.05:.1].reshape(2,-1).T
    stand=rows['HARD']
    target=stand[2]+(pts-stand[:2])@[.01,-.01]
    change=target-old.bed(pts)
    check(np.max(np.abs(m.bed(pts)-target))<1.e-6,'Firm plane drift')
    print('Stand 10 cm samples',len(pts),'area',strip.area,'delta m',change.min(),change.max())
    # Screen for isolated sumps, and explicitly require downhill exits
    # at the lowest sample of each visitor surface. Building sills are flat.
    adjacent=np.full(len(m.xyz),np.inf)
    for i,j in ((0,1),(1,2),(2,0)):
        a,b=m.faces[local,i],m.faces[local,j]
        np.minimum.at(adjacent,a,m.xyz[b,2])
        np.minimum.at(adjacent,b,m.xyz[a,2])
    posts=np.unique(m.faces[private,:3])
    check(np.all(adjacent[posts]<=m.xyz[posts,2]+1.e-6),'Isolated low spot on gravel')
    for k in ('PARK','HARD','RETURN'):
        selected=posts[p.distance(g[k],m.xyz[posts,:2])<.001]
        outlet=selected[m.xyz[selected,2].argmin()]
        drop=m.xyz[outlet,2]-adjacent[outlet]
        check(drop>.002,'No drainage exit at '+k)
        print(k,'low point',m.xyz[outlet,2],'downhill neighbor drop',drop)
    approaches=local&np.isin(m.tags[:,3],[p.region.LANE,p.region.PATCH])
    surface=sh.coverage_union_all(sh.polygons(m.xyz[m.faces[approaches|private,:3],:2]))
    for k,limit in [('ACCESS',.03),('TRAILER',.05),('DELIVERY',.13),('WALK',.11),('ISSUE',.05)]:
        pts=stations(g[k])
        z=m.bed(pts)
        peak=np.max(abs(np.diff(z)))/.05
        check(peak<limit,'Grade or missing support '+k)
        margin=0.
        if k in p.DRIVES:
            margin=surface.boundary.distance(g[k])
            check(surface.covers(g[k]) and margin>1.35,'Missed approach '+k)
        print(k,'length',g[k].length,'peak',peak,'edge margin',margin)
    # Five unbroken transitions from asphalt through the driveway to the lot.
    axis=stations(g['ACCESS'],.025)
    across=np.array([1.,0.])
    for x in [-2.,-1.,0.,1.,2.]:
        q=axis+x*across
        z=m.bed(q)
        check(np.max(abs(np.diff(z)))<.001 and surface.covers(sh.LineString(q)),
              'Gravel entrance ledge or gap')
    return surface


def box(anchor,forward,lo,hi,half):
    a=np.array([lo,hi,hi,lo])[None,:,None]
    b=np.array([-half,-half,half,half])[None,:,None]
    return sh.polygons(anchor[:,None]+forward[:,None]*a+forward[:,None,::-1]*[-1.,1.]*b)


def pickup(g,widths):
    route=g['ISSUE']
    pts=stations(route)
    # Walk a 5 m hull from the racks around the curved issue path.
    forward=np.gradient(pts,axis=0)
    forward/=np.linalg.norm(forward,axis=1)[:,None]
    bodies=box(pts,forward,-2.5,2.5,.50)
    # Quarter turn at the existing carry junction into the westward route.
    t=np.linspace(0,np.pi/2,91)
    pivot=box(np.tile(pts[0],(len(t),1)),np.c_[np.sin(t),np.cos(t)],-2.5,2.5,.50)
    hulls=np.r_[bodies,pivot]
    obstacles=sh.union_all([g[k] for k in ('PAD','R1','R2','SIGN','DOCK')])
    clear=sh.distance(hulls,obstacles).min()
    margin=min(g[k].distance(g['PAD'])-widths[k]*.5 for k in ('WALK','ISSUE'))
    check(margin>2.8 and clear>.25,'Canoe or pickup conflict')
    print('Walk and pickup margin to disk',margin,'m. Hull clearance to studied fixtures',clear)


def woodland(current,old,m,g,gravel,walks,surface):
    # Woods.bin carries only XY. SaddleWoods.inl evaluates final contact for
    # each placement. Re-sample every survivor near the property in both meshes.
    rows=p.land.read_rows(current/'Woods.bin')
    xy=np.c_[rows['x'],rows['y']].astype(float)
    nearby=p.local(xy,gravel.union(walks),8.)
    q=xy[nearby]
    heights=m.bed(q)
    check(np.isfinite(heights).all(),'Plant has no terrain support')
    check(not sh.intersects_xy(surface,*q.T).any(),'Plant on lane or yard')
    tall=rows[nearby]['height']>.24
    margin=p.distance(g['VIEWIN'].union(g['VIEWBACK']),q[tall])-rows[nearby]['radius'][tall]
    check(margin.min()>1.,'Blocked entry view')
    delta=abs(heights-old.bed(q))
    print('Local vegetation',len(q),'changed ground',np.sum(delta>.001),'max change',delta.max(),
          'min sightline radius spare',margin.min())


def trailer(current,m,g,surface):
    data=np.loadtxt(current/'Trailer-path.csv',delimiter=',',skiprows=1)
    check(len(data)==4292 and (data[:,8]==1).sum()==1 and np.diff(data[:,1]).min()>0,
          'Recheck working court trajectory')
    rear,hitch,axle=np.split(data[:,2:8]*([1,-1]*3),3,axis=1)
    u,v=rear-hitch,hitch-axle
    for axis,length in ((u,1.2),(v,4.25)):
        norm=np.linalg.norm(axis,axis=1)
        check(abs(norm-length).max()<.001,'Hitch length changed')
        axis/=norm[:,None]
    cosine=np.sum(u*v,axis=1)
    angle=np.arccos(np.clip(cosine,-1.,1.))
    gap=.10+1.30*cosine-1.08*np.sin(angle)
    check(gap.min()>.25 and np.degrees(angle.max())<45.,'Tow articulation')
    truck=box(rear,u,-1.10,4.05,1.05)
    trailer=box(hitch,v,-6.25,0.,1.08)
    stop=data[:,8]==1
    load=box(hitch[stop],v[stop],-6.25,-1.30,1.08)
    check(truck[stop][0].hausdorff_distance(g['PKSTOP'])<.001 and
          load[0].hausdorff_distance(g['TRSTOP'])<.001,'Wrong load stop')
    # Consolidate adjacent 5 cm stations conservatively before the union.
    bands=[sh.get_coordinates(b).reshape(len(data),5,2) for b in [truck,trailer]]
    path=sh.union_all([sh.convex_hull(sh.multipoints(np.concatenate([ends[:-1],ends[1:]],axis=1)))
                       for ends in bands])
    clearance=path.distance(surface.boundary)
    garage=path.distance(g['GARAGE'])
    check(surface.covers(path) and clearance>.30 and garage>2.2,'Vehicle runs out of yard')
    rows=p.land.read_rows(current/'Woods.bin')
    xy=np.c_[rows['x'],rows['y']].astype(float)
    nearby=p.local(xy,path,12.)
    tree=(p.distance(path,xy[nearby])-rows['radius'][nearby]).min()
    check(tree>.5,'Vegetation in trailer sweep')
    print('Tow samples',len(data),'angle',np.degrees(angle.max()),'longitudinal gap',gap.min(),
          'margin to contact boundary',clearance,'garage',garage,'vegetation rim',tree)
    underbody(m,rear,hitch,axle,u,v)


def underbody(m,rear,hitch,axle,u,v):
    """Conservative clearance witness, not a vehicle/suspension model.
    Pitch and roll derive from terrain at all virtual wheels, including
    pickup hitch displacement behind the rear axle.
    """
    def support(anchor,forward,half_track):
        right=forward[:,::-1]*[-1,1]
        left_z,right_z=[m.bed(anchor+sign*right*half_track) for sign in (-1,1)]
        return .5*(left_z+right_z),(right_z-left_z)/(2.*half_track)
    rear_z,rear_roll=support(rear,u,.85)
    front_z,front_roll=support(rear+3.2*u,u,.85)
    axle_z,axle_roll=support(axle,v,.9)
    truck_grade=(front_z-rear_z)/3.2
    hitch_ground=rear_z-truck_grade*1.2
    tow_grade=(hitch_ground-axle_z)/4.25
    check(np.max(abs(truck_grade-tow_grade))<.12,'Excessive pitch change at hitch')
    for name,origin,direction,z,pitch,roll,start,end,width,height in [
            ('pickup',rear,u,rear_z,truck_grade,.5*(front_roll+rear_roll),-1.10,4.05,1.05,.19),
            ('drawbar',hitch,v,hitch_ground,tow_grade,axle_roll,-1.30,0.,.07,.40),
            ('load',hitch,v,hitch_ground,tow_grade,axle_roll,-6.25,-1.30,1.08,.26)]:
        clear=np.inf
        right=direction[:,::-1]*[-1.,1.]
        for station in np.linspace(start,end,13):
            t=np.linspace(-width,width,5)
            q=origin[:,None]+station*direction[:,None]+right[:,None]*t[None,:,None]
            ground=m.bed(q.reshape(-1,2)).reshape(len(q),-1)
            level=(z+station*pitch+height)[:,None]+roll[:,None]*t
            clear=np.minimum(clear,(level-ground).min())
        check(clear>.06,'Ground strike or lost support '+name)
        print(name,'max pitch',np.abs(pitch).max(),'max roll',np.abs(roll).max(),'min clearance',clear)


def verify(base,kit,current,trial=None):
    old,m=[p.Terrain(folder/'Surface.bin') for folder in (base,current)]
    g,widths,gravel,walks=p.read_study(kit,m,p.survey(base,m))
    protect(base,current,old,m,g)
    envelope=sh.union_all([gravel,walks,g['SWEEP']])
    index_site(old,envelope)
    local=index_site(m,envelope)
    surface=inspect_yard(current,old,m,g,local,widths)
    woodland(current,old,m,g,gravel,walks,surface)
    pickup(g,widths)
    trailer(current,m,g,surface)
    if trial:
        edit_trial(base,kit,current,trial)
    print('PASS Paddles & Bait arrival, parking, foundations, working court, pickup and protected network')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for arg in ('base','kit','current'):
        parser.add_argument(arg,type=Path)
    parser.add_argument('--trial',type=Path,help='Fresh local directory for GIS change and restore proof')
    verify(**vars(parser.parse_args()))
