"""Build the Canoe Landing R2 private yard on the accepted Map C contact mesh.

Use QGIS Python. Inputs are read-only. No drive or script here grants a road
identity. All coordinates after read_study are absolute east, south, up metres.
"""
import argparse
import csv
import json
from pathlib import Path
import shutil
import struct

import numpy as np
from osgeo import ogr
from scipy.spatial import cKDTree
import shapely as sh

import landscape as land
import region
from region import check
from waterfront import Terrain, smooth


# Foundation offsets in metres above *original* center survey, independent
# of the displayed art. Porch and entrance share the shop foundation.
PADS = {'REF0066': .19, 'PORCH': None, 'GARAGE': .32, 'BAY1': 0., 'BAY2': 0.}
WALKS = ('WALK','ISSUE','BYPASS','CART','CART2')
PLAN = ('PARK','RETURN','WORK','LOAD','FLARE')
DRIVES = {'ACCESS':63,'TRAILER':64,'DELIVERY':64}


def survey(base,m):
    result={}
    for line in (base/'Roads.txt').read_text().splitlines():
        fields=line.split()
        road,i,n=map(int,fields[:3])
        result[road]=m.axis[i:i+n],float(fields[6])
    return result


def box_frame(shape):
    """Return authored frame. R2 frontages use the more east-west edge."""
    from shapely.affinity import rotate
    x,y=shape.centroid.coords[0]
    a,b=shape.exterior.coords[:2]
    yaw=round((np.degrees(np.arctan2(b[1]-a[1],b[0]-a[0]))+45.)%90.-45.,3)
    a,b,c,d=rotate(shape,-yaw,origin='centroid').bounds
    return x,y,yaw,c-a,d-b


def local(xy,shape,pad):
    x,y=xy[:,:2].T
    a,b,c,d=shape.bounds
    return (x>a-pad)&(x<c+pad)&(y>b-pad)&(y<d+pad)


def fit_datums(m,g):
    keys=[k for k in PADS if k!='PORCH']+['HARD']
    original=m.bed(np.array([g[k].centroid.coords[0] for k in keys]))
    check(np.isfinite(original).all(),'Unsupported slab')
    levels={k:round(z+PADS.get(k,0.),2) for k,z in zip(keys,original)}
    levels['PORCH']=levels['REF0066']
    return levels


def read_study(kit, mesh, roads):
    ogr.UseExceptions()
    ds=ogr.Open(str(kit/'Canoe-Landing-R2.gpkg'))
    g, widths, layers = {}, {}, {}
    for layer in ds:
        name=layer.GetName()
        if name=='layer_styles':
            continue
        layers[name]=[]
        for feature in layer:
            k=feature['key']
            check(k not in g and feature['note'], 'Missing note or duplicate study ID')
            status=('concept' if name in ('proposed_surfaces','proposed_buildings','proposed_paths',
                    'fixtures','shop_zones','sunset_lights') else 'retain' if name in ('waterfront','carry_axis')
                    else 'study only' if name=='older_stack_studies' else 'reference' if name in
                    ('road_axes','junctions','water_axes','site_fragments') else 'test only')
            check(feature['status']==status, f'Review changed status for {k}')
            layers[name].append(k)
            p=sh.from_wkb(bytes(feature.geometry().ExportToWkb()))
            g[k]=sh.transform(p,lambda xy:xy*[1,-1])
            if name=='proposed_paths':
                widths[k]=feature['width_m']
    check(len(layers)==18 and len(g)==83, 'Review changed study inventory')
    for k,road,i in [('N029',63,0), ('N029',64,0), ('N068',63,-1), ('N069',64,-1)]:
        check(g[k].distance(sh.Point(roads[road][0][i,1:3]))<.001, 'Wrong Map C grid or road revision')
    deck=sh.MultiPoint(mesh.xyz[np.unique(mesh.faces[mesh.deck,:3]),:2]).convex_hull
    check(deck.hausdorff_distance(g['BRIDGE'])<.001, 'Timber alignment changed')
    check(g['SITE057'].exterior.is_ring and len(g['SITE057'].interiors)==1 and
          sh.Polygon(g['SITE057'].interiors[0]).covers(g['REF0066']), 'Review shop reserve')
    check(g['PAD'].centroid.distance(g['N068'])<.01, 'Visitor circle moved')
    for k,road in DRIVES.items():
        axis=sh.LineString(roads[road][0][:,1:3])
        start=sh.Point(g[k].coords[0])
        tie=axis.interpolate(axis.project(start))
        check(tie.distance(start)<1.,f'Review changed {k} tie')
        g[k]=sh.LineString([tie.coords[0],*g[k].coords[1:]])
    paths={k:g[k].buffer(widths[k]/2) for k in widths}
    # Splayed gravel meets the narrow shoulder on each approach. The 5.8 m
    # neck remains centered on the revised open end of the aisle.
    start,neck=g['ACCESS'].coords[:2]
    along=np.subtract(neck,start)
    along/=np.linalg.norm(along)
    across=along[::-1]*[1.,-1.]
    edge=[(2.5,0),(2.5,2.9),(.8,4.2),(.2,5.6),(0,7.8)]
    flare=sh.Polygon([start+across*sign*(widths['ACCESS']/2+a)+along*b
                      for sign,side in ((-1,edge),(1,edge[::-1])) for a,b in side])
    paths['ACCESS']=paths['ACCESS'].union(flare)
    for k in DRIVES:
        # End the approach at the road center rather than a semicircle
        # extending into the verge across the street.
        paths[k]=paths[k].intersection(g[k].buffer(12.,cap_style='flat'))
    gravel=sh.union_all([g[k] for k in PLAN]+[paths[k] for k in DRIVES])
    walks=sh.union_all([paths[k] for k in WALKS])
    return g, widths, gravel, walks


def distance(shape,q):
    return sh.distance(sh.points(q),shape)


def refine(m,g,gravel,walks,widths):
    """Keep existing face indices except inside cavities on unaddressed soil."""
    ground=sh.union_all([gravel,*[g[k] for k in PADS]])
    envelope=ground.buffer(3.).union(walks.buffer(.95))
    a,b,c,d=np.rint(np.array(envelope.bounds)+[-1,-1,1,1])
    q=np.mgrid[a:c:.5,b:d:.5].reshape(2,-1).T
    q=q[sh.contains_xy(envelope,*q.T)]
    # Tight chain around the stand strip. Its straight sides are independent
    # of the gravel grid, so a diagonal cannot clip off a motorcycle corner.
    hard=sh.get_coordinates(sh.segmentize(g['HARD'].boundary,.15))[:-1]
    # Trace both sides of the authored neck. Centroid tagging on a 50 cm
    # lattice alone would widen the 5.8 m neck to 6 m between the splays.
    from shapely.ops import substring
    drive=substring(g['ACCESS'],7.8,g['ACCESS'].length)
    sides=[sh.offset_curve(drive,j*widths['ACCESS']/2.).difference(g['PARK'])
           for j in (-1,1)]
    ring=np.vstack([hard,*[sh.get_coordinates(sh.segmentize(side,.225)) for side in sides]])
    q=q[cKDTree(ring).query(q)[0]>.14]
    deck=np.unique(m.faces[m.deck,:3])
    remap=np.delete(np.arange(len(m.xyz)),deck)
    prior=m.xyz[remap,:2]
    old=m.faces[~m.deck,:3].copy()
    inv=np.zeros(len(m.xyz),dtype='u4')
    inv[remap]=np.arange(len(remap))
    old=inv[old]
    fixed=np.unique(m.faces[(m.tags[:,3]!=0)&~m.deck,:3])
    q=q[cKDTree(m.xyz[fixed,:2]).query(q)[0]>1.16]
    tree=cKDTree(prior)
    q=np.vstack([ring,q[tree.query(q)[0]>.14]])
    gap,parent=tree.query(q)
    check(gap.min()>.05,'Old post at stand or entrance edge')
    # A wide lane has no interior posts. Keep all inserts off the public
    # surface and out of the visitor disk, even between its existing posts.
    near=local(m.xyz[m.faces[:,:3],:2].mean(1),envelope,12.)
    fixed_faces=m.faces[near&(m.tags[:,3]!=0),:3]
    block=sh.STRtree(sh.polygons(m.xyz[fixed_faces,:2]))
    keep=np.ones(len(q),bool)
    keep[block.query(sh.points(q),predicate='dwithin',distance=1.05)[0]]=False
    check(keep[:len(ring)].all(),'Stand or entrance intersects a protected feature')
    q,parent=q[keep],remap[parent[keep]]
    z=m.bed(q)
    m.index=None
    xy=np.vstack([prior,q])
    lo=prior.min(axis=0)
    new=region.local_refinement(xy-lo,prior-lo,old)
    kept=np.isin(old.view('V12').ravel(),new.astype('<u4').view('V12').ravel())
    count=kept.sum()
    chosen=np.flatnonzero(~m.deck)[~kept]
    check(np.array_equal(old[kept],new[:count]),'Unexpected cavity order')
    check(not m.tags[chosen].any(),'Delaunay cavity touched protected faces')
    extra=len(new)-len(old)
    check(extra==2*len(q),'Topology changed')
    selected=np.r_[chosen,np.arange(len(m.faces),len(m.faces)+extra)]
    remap=np.r_[remap,len(m.xyz)+np.arange(len(q))]
    m.xyz=np.vstack([m.xyz,np.c_[q,z]])
    m.faces=np.pad(m.faces,((0,extra),(0,0)))
    m.tags=np.pad(m.tags,((0,extra),(0,0)))
    m.faces[selected,:3]=remap[new[count:]]
    m.deck=np.pad(m.deck,(0,extra))
    return parent


def axis_projection(a,q):
    """Nearest projected pavement station, without extrapolating across bends."""
    nearest=cKDTree(a[:,1:3]).query(q)[1]
    j=np.clip(nearest[:,None]+[-1,0],0,len(a)-2)
    p=a[j,1:4]
    d=a[j+1,1:4]-p
    t=np.sum((q[:,None]-p[:,:,:2])*d[:,:,:2],axis=2)/np.sum(d[:,:,:2]**2,axis=2)
    r=p+np.clip(t,0,1)[:,:,None]*d
    delta=np.linalg.norm(q[:,None]-r[:,:,:2],axis=2)
    return delta.min(1),r[np.arange(len(q)),delta.argmin(1),2]


def fair(q,z,amount):
    """Blend grades across irregular mesh spacing without flattening a slope.

    A moving least-squares plane at each post reproduces any existing plane
    exactly, even where the stand strip's 15 cm edge samples meet the yard.
    Fit only the unlocked rows and never update a fixed constraint.
    """
    active=np.flatnonzero(amount>0)
    # Include *all* ties in a fixed support radius. A k-nearest cutoff
    # on a regular lattice picks different neighbors after distant edits.
    tree=cKDTree(q)
    count=tree.query_ball_point(q[active],2.23,return_length=True).max()
    delta,j=tree.query(q[active],int(count),distance_upper_bound=2.23)
    j[j==len(q)]=0
    basis=np.ones((*j.shape,3))
    basis[:,:,1:]=q[j]-q[active,None,:]
    wt=basis*np.exp(-.5*(delta/1.36)**2)[:,:,None]
    cov=basis.transpose(0,2,1)@wt
    cov[:,1,1]+=.0001
    cov[:,2,2]+=.0001
    fit=np.einsum('bi,bji->bj',np.linalg.inv(cov)[:,0],wt)
    for _ in range(16):
        z[active]+=amount[active]*(np.sum(fit*z[j],axis=1)-z[active])


def grade(m,g,widths,gravel,roads,levels):
    posts=local(m.xyz,sh.union_all([gravel,*[g[k] for k in PADS]]),12.)
    posts[m.faces[np.isin(m.tags[:,3],[region.LANE,region.PATCH,region.YARD]),:3]]=False
    ids=np.flatnonzero(posts)
    q=m.xyz[ids,:2]
    z=m.xyz[ids,2]
    before=z.copy()
    free=smooth((5.5-distance(gravel,q))/4.5)
    # Remove the ditch only within each private tie. Extend the existing
    # pavement cross section slightly and ease into the uphill property.
    for k,road in DRIVES.items():
        axis,half=roads[road]
        side=distance(g[k],q)
        if k=='TRAILER':
            side=np.minimum(side,distance(g['FLARE'],q))
        across,crest=axis_projection(axis,q)
        off=np.maximum(0,across-half)
        a,b=g[k].coords[:2]
        toward=(q-a)@(np.subtract(b,a))>0.
        fade=toward*smooth((widths[k]/2+5.5-side)/2.6)*smooth((10.-off)/8.5)
        free*=smooth((off-.45)/1.25)*np.where(side<widths[k]/2+6.,toward,True)
        # The crossfall is shallow at the junction with the existing asphalt.
        z+=fade*(crest-.007*off-z)
    # Preserve broader east-west rise. N068 relative north is 7425 − south.
    x,y,yaw,width,depth=box_frame(g['HARD'])
    c,s=np.cos(np.radians(yaw)),np.sin(np.radians(yaw))
    dx,dy=((q-[x,y])@np.array([[c,-s],[s,c]])).T
    hard=distance(g['HARD'],q)
    plane=levels['HARD']+.01*(dx-dy)
    z+=smooth((6.5-hard)/6.5)*(plane-z)
    front=smooth((-dy-.5)/1.75)
    free*=smooth((hard-.18-.35*front)/(1.35+1.3*front))
    building=g['REF0066'].union(g['PORCH'])
    for k in PADS:
        if k=='PORCH':
            continue
        blend={'REF0066':7.6,'GARAGE':4.6}.get(k,2.3)
        shape=building if k=='REF0066' else g[k]
        edge=distance(shape,q)
        weight=smooth((blend+.67-edge)/blend)
        z+=weight*(levels[k]-z)
        free*=smooth((edge-.62)/1.5)
    # The easements at the uphill corner of the strip and the west end
    # of the porch overlap. Taper the rise using distance to the nearest
    # edge, leaving the whole slab and bike pad on their intended planes.
    limit=levels['HARD']+.01*(np.clip(dx,-width/2,width/2)-np.clip(dy,-depth/2,depth/2))
    space=.127*np.maximum(hard-.12,0.)
    z=np.clip(z,limit-space,limit+space)
    fair(q,z,free)
    z=np.clip(z,limit-space,limit+space)
    m.xyz[ids,2]=z
    m.index=None
    # Use one triangle partition for rendering, collision and material. No
    # second layer, public road graph changes or new spawn permissions.
    centers=m.xyz[m.faces[:,:3],:2].mean(1)
    chosen=sh.contains_xy(gravel,*centers.T)&~np.isin(m.tags[:,3],[region.LANE,region.PATCH,region.YARD])
    hard=sh.contains_xy(g['HARD'],*centers.T)
    check(np.all(chosen[hard]),'Stand outside the gravel')
    m.tags[chosen]=[0,0,2,region.YARD]
    m.tags[hard,2]=5
    m.faces[chosen,3]=region.SHOULDER
    return dict(max_fill_m=max(z-before),max_cut_m=max(before-z),
                changed_heights=int(np.sum(abs(z-before)>1.e-7)),
                private_faces=int(chosen.sum()),stand_faces=int(hard.sum()))


def paint(base,out,m,parent,g,gravel,walks):
    buf=(base/'Living.bin').read_bytes()
    magic,n,_=struct.unpack_from('<8sII',buf)
    check(magic==b'LLCOVER2' and n+len(parent)==len(m.xyz),'Invalid living cover')
    prior=np.frombuffer(buf,'u1',4*n,offset=16).reshape(n,4)
    color=np.vstack([prior,prior[parent]])
    old=np.fromfile(base/'Cover.bin','u1')
    cover=np.r_[old,old[parent]]
    q=m.xyz[:,:2]
    posts=local(q,gravel.union(walks),3.)
    posts[m.faces[np.isin(m.tags[:,3],[region.LANE,region.PATCH])|(m.tags[:,0]==63)&(m.tags[:,3]==6),:3]]=False
    ids=np.flatnonzero(posts)
    xy=q[ids]
    x,y=xy.T
    grain=np.sin(.45*x+1.24*y)+np.cos(x*2.12-.8*y)
    # Feathered apron, wheel-polished center and two gently worn tracks.
    edge=distance(gravel,xy)
    inside=sh.contains_xy(gravel,x,y)
    yaw=np.radians(box_frame(g['HARD'])[2])
    cross=(xy-g['ACCESS'].coords[-1])@[-np.sin(yaw),np.cos(yaw)]
    wear=np.minimum(distance(g['ACCESS'],xy),abs(cross))
    track=np.exp(-((wear-1.05)/.32)**2)
    wet=smooth(1-distance(g['RAIL'],xy)/3.)
    weight=smooth((1.25+.21*grain-edge)/1.25)
    weight[inside]=1.
    walk=smooth((.55-distance(walks,xy))/.75)
    walk[sh.contains_xy(walks,x,y)]=1.
    rgb=np.tile([.247,.184,.129,.91],(len(ids),1))
    rgb[:,:3]*=(.985+.077*grain-.15*track-.39*wet-.09*walk)[:,None]
    blend=np.maximum(walk,weight)[:,None]
    color[ids[(color[ids,3]==0)&(blend[:,0]>0)]]=[41,40,19,85]
    color[ids]=np.rint(color[ids]*(1.-blend)+255.*rgb*blend)
    cover[ids[blend[:,0]>.62]]=7
    cover.tofile(out/'Cover.bin')
    (out/'Living.bin').write_bytes(buf[:8]+struct.pack('<I',len(m.xyz))+buf[12:16]+color.tobytes()+buf[16+4*n:])


def vegetation(base,out,g,gravel,walks):
    rows=land.read_rows(base/'Woods.bin')
    xy=np.c_[rows['x'],rows['y']].astype(float)
    sight=sh.union_all([g['VIEWIN'],g['VIEWBACK'],g['FORK'].buffer(2.)])
    structure=sh.union_all([g[k] for k in PADS])
    ids=np.flatnonzero(local(xy,sh.union_all([sight,structure,gravel,walks]),12.))
    q=xy[ids]
    radius=rows['radius'][ids]
    limit=np.where(rows['height'][ids]>3.,np.maximum(radius*.55,1.5),radius*1.2)
    # Secondary grass along roads sprouts at an offset from its seed.
    # Leave its envelope outside the lot and the pedestrian paths too.
    seed=rows[ids]
    fringe=(seed['distance']<16.)&~np.isin(seed['stand'],[19,64,65])
    reach=np.where(seed['code']<32,1.48,np.maximum(.96,radius*1.23))
    limit[fringe]=np.maximum(limit[fringe],reach[fringe]+.12)
    exclude=(distance(gravel,q)<limit+.27)|(distance(walks,q)<limit+.28)
    exclude|=(distance(structure,q)<radius*1.1+.83)
    exclude|=(distance(sight,q)<radius+1.1)&(rows['height'][ids]>.24)
    keep=np.ones(len(rows),bool)
    keep[ids[exclude]]=False
    left=rows[keep]
    from paddles_grove import details
    left=details(left,g,gravel,walks)
    (out/'Woods.bin').write_bytes(land.pack(left))
    (out/'Woodland.bin').write_bytes(struct.pack('<8sI',b'LLWOODS1',len(left)))
    return dict(placements=len(left),trees=int((left['code']<32).sum()))


def anchors(kit,out,m,g):
    boxes=[*PADS,'HARD','PARK',*[f'CAR{i}' for i in range(1,9)],*[f'BIKE{i}' for i in range(1,5)]]
    records={k:box_frame(g[k]) for k in boxes}
    with (kit/'Fixtures.csv').open(encoding='utf-8-sig') as f:
        for row in csv.DictReader(f):
            k=row['anchor']
            # CSV describes artwork. The editable GIS feature owns position.
            yaw=90. if k in ('FORK','ENTRY') else 0. if k in ('SIGN','DOCK') else records['REF0066'][2]
            x,y=g[k].centroid.coords[0]
            records[k]=(x,y,yaw,float(row['trial_width_m'] or 0.),float(row['trial_height_m'] or 0.))
    z=m.bed(np.array(list(records.values()))[:,:2])
    check(np.isfinite(z).all(),'Unsupported placement')
    with (out/'Paddles.txt').open('w',encoding='ascii',newline='\n') as f:
        for k,(x,y,yaw,w,h),level in zip(records,records.values(),z):
            f.write(f'{k} {x:.5f} {y:.5f} {level:.6f} {yaw:.3f} {w:.4f} {h:.4f}\n')
    (out/'Signs').mkdir()
    for art in sorted((kit/'Signs').glob('*.png')):
        shutil.copyfile(art,out/'Signs'/art.name)
    shutil.copyfile(kit/'Trailer-path.csv',out/'Trailer-path.csv')


def build(base,kit,out):
    check(not out.exists(),'Use a fresh Phase 4.2 directory')
    manifest=json.loads((base/'Surface.json').read_text())
    for name,digest in manifest['sha256'].items():
        check(land.digest((base/name).read_bytes())==digest,f'Source drift {name}')
    m=Terrain(base/'Surface.bin')
    roads=survey(base,m)
    g,widths,gravel,walks=read_study(kit,m,roads)
    levels=fit_datums(m,g)
    parent=refine(m,g,gravel,walks,widths)
    report=grade(m,g,widths,gravel,roads,levels)
    report['levels_m']=levels
    a,b,c=m.xyz[m.faces[~m.deck,:3]].transpose(1,0,2)
    ns=np.cross(b-a,c-a)
    check(ns[:,2].min()>0 and abs(ns[:,2].sum()/2-manifest['area_m2'])<1.e-4,'Bad coverage')
    shutil.copytree(base,out)
    with (out/'Surface.bin').open('wb') as f:
        f.write(struct.pack('<8sIII',b'SADDLE01',len(m.axis),len(m.xyz),len(m.faces)))
        for block in (m.axis,m.xyz,m.faces):
            block.tofile(f)
    m.tags.tofile(out/'FaceInfo.bin')
    with (out/'Address.bin').open('ab') as f:
        f.write(bytes(16*len(parent)))
    paint(base,out,m,parent,g,gravel,walks)
    anchors(kit,out,m,g)
    manifest.update(**vegetation(base,out,g,gravel,walks))
    manifest.update(vertices=len(m.xyz),triangles=len(m.faces),paddles=report,
                    by_role=np.bincount(m.tags[:,3]).tolist(),by_material=np.bincount(m.tags[:,2]).tolist(),
                    minimum_area_m2=ns[:,2].min()/2,max_slope=np.max(np.linalg.norm(ns[:,:2],axis=1)/ns[:,2]))
    manifest['sha256']={p.relative_to(out).as_posix():land.digest(p.read_bytes()) for p in out.rglob('*')
                        if p.is_file() and p.name!='Surface.json'}
    (out/'Surface.json').write_text(json.dumps(manifest,sort_keys=True,indent=2)+'\n',newline='\n')
    print(out,report,'vegetation',manifest['placements'])


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for arg in ('base','kit','out'):
        parser.add_argument(arg,type=Path)
    build(**vars(parser.parse_args()))
