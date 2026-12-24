"""Build the reversible MapC03 Bellflower window in east/north coordinates.

Without switches the bake reproduces H5. Use --crown --protect --edges for
the ride comparison. The independent switches constrain the survey ridge,
exclude private grades from the seal and constrain the seal/gravel boundary.
Add --off for held sites with matching support topology, or --shuffle for a
reordered active replay. Each invocation requires a fresh output directory.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import struct

import numpy as np
import shapely as sh
from scipy.spatial import cKDTree
from scipy.ndimage import gaussian_filter1d
import region as r
from region import check
from pilot import codebook, axis_for, fade, region_address
import hymnal_places

PATCH = 7007
TURN = np.array([-2495.25, -11560.82])
RADIUS = 9.25
J = 280


def rows(path):
    with path.open(encoding='utf-8-sig') as f:
        return list(csv.DictReader(f))


def plan(src, shuffle):
    data = json.loads((src/'Trial.json').read_text(encoding='utf8'))
    check((data['trial'], data['host'], data['xy']) == ('TR-07', 'FC-0172', 'east,north'), 'Unknown trial')
    layers = {}
    for name, items in data['layers'].items():
        if shuffle:
            items.reverse()
        layers[name] = sorted(items, key=lambda x: json.dumps(x['row'], sort_keys=True))
    return layers


def access(a, enabled):
    branch = sh.LineString(a['lanes'][0]['xy'])
    sites = {}
    for item in a['drives']:
        k = item['row']['id']
        check(branch.distance(sh.Point(item['xy'][0])) < .002, k)
        sites[k] = enabled
    links = {x['row']['link_id']: x for x in a['tracks']}
    nodes={x['row']['node_id']:sh.Point(x['xy']) for x in a['nodes']}
    root,=[x['row']['node_id'] for x in a['nodes'] if x['row']['kind']=='tie']
    check(len(links)==len(a['tracks']) and len(nodes)==len(a['nodes']), 'Duplicate track or node')
    for key,link in links.items():
        for i,role in [(0,'src'),(-1,'dst')]:
            check(nodes[link['row'][role]].distance(sh.Point(link['xy'][i]))<.002, key)
    check(nodes[root].distance(sh.Point(a['entrances'][0]['xy']))<.002, 'Farm tie node')
    for item in a['routes']:
        chain = item['row']['via'].split()
        cursor = sh.Point(a['entrances'][0]['xy'])
        check(branch.distance(cursor) < .002, 'Farm tie')
        target=item['row']['target']
        node=root
        for key in chain:
            if key not in links:
                sites[target]=False
                break
            link=links[key]
            check(link['row']['src']==node, 'Disconnected '+key)
            node=link['row']['dst']
            check(cursor.distance(sh.Point(link['xy'][0])) < .002, key)
            cursor = sh.Point(link['xy'][-1])
        else:
            check(node==target+'-STOP', 'Wrong destination')
            sites[target]=enabled
    check(len(sites) == 7, 'Four homes + shed and both field legs required')
    return sites


def network(c, src, a, enabled):
    h = r.source_lines(c)[172]
    full = h['axis']
    reference = np.loadtxt(src/'Bellflower.csv', delimiter=',', skiprows=1)
    check(np.max(abs(reference[:, 1:] - full[:, 1:4])) < .001 and h['material']==4, 'Host drift')
    # Cut only at whole stations, inside both original junction mouths.
    host = full[35:-35].copy()
    h.update(full=full, axis=host, lo=host[0,0], hi=host[-1,0])
    strip, faces, tags, addr = r.corridor(c, {172:h}, {})
    tie = full[J]
    q = rows(src/'Approaches.csv')[0]
    check(int(q['host_vertex'])==J and abs(float(q['station_m'])-tie[0])<.001 and
          abs(tie[3]-float(q['host_z']))<.001 and not tags[:,1].any(), 'Host tie drift')
    xy = np.asarray(a['lanes'][0]['xy'])
    profile = np.loadtxt(src/'Vertical-study.csv', delimiter=',', skiprows=1, usecols=(2,3,5))
    check(np.max(abs(profile[:,:2]-xy))<.001 and np.linalg.norm(xy[0]-tie[1:3])<.001, 'Lane drift')
    z = profile[:,2].copy()
    lane = axis_for(xy,z,host[-1,0]+20.)
    meta = dict(Route=[['MapC03'],['Bellflower Road']], Roads=[], Ends=[], SegmentKeys=[], Intervals=[],
                Junctions=[], Closures=[], Rails=[], Banks=[])
    lines = []
    def edge(slot, key, name, source, axis, nodes, label, width):
        lo,hi = axis[[0,-1],0]
        meta['Roads'].append([slot,sum(map(len,lines)),len(axis),lo,hi,hi-lo,width,name])
        meta['Ends'].append([slot,*nodes])
        meta['SegmentKeys'].append([slot,key,'segment:'+label])
        meta['Intervals'].append([slot,source,lo if slot==1 else tie[0] if slot==2 else 0.,
                                  hi if slot==1 else host[-1,0] if slot==2 else hi-lo])
        lines.append(axis)
    for i,sign in [(9,-1),(-10,1)]:
        _,x,y,z,tx,ty=host[i]
        meta['Closures'].append([x,-y,z,tx*sign,-ty*sign,7.])
    tags[:,0]=1
    if enabled:
        west,east = full[35:J+1],full[J:-35].copy()
        east[:,0]+=10.
        edge(1,172,h['name'],h['key'],west,(9101,9102,0,PATCH),'FC-0172.west',3.)
        edge(2,1000172,h['name'],h['key'],east,(9102,9103,PATCH,0),'FC-0172.east',3.)
        edge(3,1000007,'Hymnal Lane','TR-07',lane,(9102,9104,PATCH,0),'TR-07',2.65)
        meta['Junctions']=[[PATCH,tie[1],-tie[2],tie[3]]]
        tags[addr[faces,0].mean(1)>tie[0],0]=2
        tags[(np.abs(addr[faces,0].mean(1)-tie[0])<6.5)&(tags[:,3]==r.LANE)]=[0,PATCH,4,r.PATCH]
        addr[addr[:,0]>tie[0],0]+=10.
    else:
        edge(1,172,h['name'],h['key'],host,(9101,9103,0,0),'FC-0172',3.)
    codebook(meta['SegmentKeys'])
    axis=np.vstack(lines)
    meta['Limits']=[[host[0,0],axis[-1,0],125.,150.]]
    return meta,axis,host,lane,tie,strip,faces,tags,addr


def polygons(a,k):
    return [sh.Polygon(f['xy'][0]) for f in a[k]]


def posts(a,lane):
    # Same support grid for both controls. Retain source apron connectivity.
    out=[]
    for group,spacing,radius in [('lanes',.50,8.),('drives',.75,5.),('tracks',1.,6.)]:
        for item in a[group]:
            line=sh.LineString(item['xy'])
            x,y,u,v=line.bounds
            grid=np.mgrid[np.floor(x-radius):u+radius:spacing,np.floor(y-radius):v+radius:spacing].reshape(2,-1).T
            ids=cKDTree(np.array(line.segmentize(1.).coords)).query(grid)[0]<radius
            out.append(grid[ids])
    for g in polygons(a,'houses')+polygons(a,'barns')+polygons(a,'turning')+polygons(a,'yards'):
        x,y,u,v=g.bounds
        out.append(np.mgrid[np.floor(x-5):u+5:.5,np.floor(y-5):v+5:.5].reshape(2,-1).T)
    # Add paired posts along the two material breaks. Regular square
    # posts alone leave stair steps on diagonals.
    line=sh.LineString(lane[:,1:3])
    q=sh.get_coordinates(sh.line_interpolate_point(line,np.arange(6.,line.length,.25)))
    normal=np.gradient(q,axis=0)[:,::-1]*[1.,-1.]
    normal/=np.linalg.norm(normal,axis=1)[:,None]
    for side in (-1.,1.):
        for width in (2.65,3.30):
            out.append(q+normal*side*width)
    for ring in [polygons(a,'turning')[0].buffer(-.55),sh.Point(TURN).buffer(RADIUS,quad_segs=48)]:
        out.append(sh.get_coordinates(ring.boundary.segmentize(.16)))
    return np.vstack(out)


def breaklines(lane,crown,edges):
    # Subdivide each metre-scale chord in quarters so every change of
    # grade and heading is a vertex, even on the inside of a bend.
    def quarters(q):
        mid=np.linspace(q[:-1],q[1:],4,endpoint=False,axis=1)
        return np.vstack((mid.reshape(-1,2),q[-1]))

    lines=[]
    axis=lane[:,1:3]
    station=lane[:,0]-lane[0,0]
    radius=np.linalg.norm(axis-TURN,axis=1)
    if crown:
        # Follow the survey through the T blend until the bulb takes over.
        lines.append(quarters(axis[(station>=6.) & (radius>=13.)]))
    if edges:
        # Intersect the two adjoining offsets at each survey knot. These
        # miters keep both chord distances equal to the sealed half-width.
        # Leave the flared junction and the asymmetric turning pad alone.
        normal=np.diff(axis,axis=0)[:,::-1]*[1.,-1.]
        normal/=np.linalg.norm(normal,axis=1)[:,None]
        miter=(normal[:-1]+normal[1:])*.5
        miter/=np.sum(miter**2,axis=1,keepdims=True)
        interior=((station>=15.) & (radius>=24.))[1:-1]
        for side in (-1.,1.):
            lines.append(quarters((axis[1:-1]+side*2.65*miter)[interior]))
    return lines


def check_lines(points,faces,lines):
    # stitch appends each breakline in station order. Require a shared
    # directed edge on both sides of *every* span before applying grades.
    end=len(points)
    for line in reversed(lines):
        first=end-len(line)
        check(np.array_equal(points[first:end,:2],line),'Breakline post drift')
        near=faces[((faces>=first)&(faces<end)).any(axis=1)]
        a,b=near.ravel(),np.roll(near,-1,axis=1).ravel()
        for direction in (-1,1):
            mask=(a>=first)&(b>=first)&(a<end)&(b<end)&(b-a==direction)
            check(np.array_equal(np.sort(np.minimum(a,b)[mask]),np.arange(first,end-1)),
                  'Broken lane edge')
        end=first


def fit(c,limits,a,lane,tie,points,faces,tags,addr,protect=False):
    xy=points[:,:2]
    center=xy[faces].mean(1)
    protected=np.unique(faces[np.isin(tags[:,3],[r.LANE,r.PATCH])])
    ref=points[protected].copy()
    # Recover the tangent plane at the host travel edge. Fade to the trial
    # beyond the old apron, crown the sealed surface, drop both gravel lips.
    local=ref[np.linalg.norm(ref[:,:2]-tie[1:3],axis=1)<4.8]
    plane=np.linalg.lstsq(np.column_stack([local[:,:2]-tie[1:3],np.ones(len(local))]),
                          local[:,2],rcond=None)[0]
    forward=np.array([tie[5],-tie[4]])
    def section(q):
        ids,station,d=region_address(lane,q,31.)
        rel=q[ids]-tie[1:3]
        f=rel@forward
        w=2.65+3.35*fade((10.-f)/7.)
        radius=np.linalg.norm(q[ids]-TURN,axis=1)
        return ids,station,d,f,w,radius
    i,station,d,f,width,radius=section(xy)
    lateral=abs(d)
    if protect:
        # Preserve the public section at each vertex. Ease into private
        # grading over the next two metres with zero weight slope at the lip.
        grading=np.ones(len(points))
        grading[i]=fade((lateral-width)/2.)
    base=np.interp(station,lane[:,0],lane[:,3])
    z=base-.016*lateral-.027*np.maximum(0.,lateral-width)
    z+=fade((14.-f)/11.)*(plane[2]+(xy[i]-tie[1:3])@plane[:2]-z)
    bulb=fade((24.-radius)/10.)
    z+=bulb*(lane[-1,3]-.009*radius-z)
    factor=np.maximum(fade((width+4.5-lateral)/3.6),bulb)
    points[i,2]+=(f>=2.96)*factor*(z-points[i,2])
    mask=(f>3.)&(lateral<width+1.5)
    addr[i[mask]]=np.column_stack((station,d))[mask]
    idx,_,d,f,width,radius=section(center)
    free=~np.isin(tags[idx,3],[r.LANE,r.PATCH])&(f>2.95)
    sealed=abs(d)<width
    tags[idx[free&(abs(d)<width+.65)]]=[3,0,2,r.SHOULDER]
    tags[idx[free&sealed&(f<7.)]]=[0,PATCH,4,r.PATCH]
    tags[idx[free&sealed&(f>=7.)]]=[3,0,4,r.LANE]
    tags[idx[free&(radius<RADIUS)]]=[3,0,4,r.YARD]
    # The bulb sits 5 m right of its approach. Build its actual
    # asymmetric throat inside the reservation, not just a tangent disk.
    turn=polygons(a,'turning')[0]
    throat=turn.buffer(-.55)
    tags[sh.contains_xy(throat,*center.T)]=[3,0,4,r.YARD]
    check(sh.contains(polygons(a,'turning')[0],sh.Point(TURN).buffer(RADIUS+.35)), 'Turn envelope')
    # All private contacts are loose shoulders. Their graph is never exported
    # as travel edges. Fair the interior and keep the lane crossfall at ties.
    ground=c.Ground()
    for group,width in [('tracks',2.25),('drives',1.75)]:
        for item in a[group]:
            path=np.asarray(sh.LineString(item['xy']).segmentize(.75).coords)
            raw=r.bake.elevations(ground,path,limits)
            axis=axis_for(path,gaussian_filter1d(raw,4.,mode='nearest'))
            k,s,d=region_address(axis,xy,width+4.)
            alpha=fade((width+3.5-abs(d))/3.)*fade((s/5.))*fade((axis[-1,0]-s)/4.)
            if protect:
                alpha*=grading[k]
            points[k,2]+=alpha*(np.interp(s,axis[:,0],axis[:,3])-.018*abs(d)-points[k,2])
            k,_,d=region_address(axis,center,width+.3)
            tags[k[(abs(d)<width)&(tags[k,3]==0)]]=[0,0,2,r.SHOULDER]
    for g in polygons(a,'yards'):
        tags[sh.contains_xy(g,*center.T)]=[0,0,2,r.SHOULDER]
    for g in polygons(a,'houses')+polygons(a,'barns'):
        ids=np.flatnonzero(sh.contains_xy(g.buffer(13.),*xy.T))
        d=sh.distance(g,sh.points(xy[ids]))
        level=np.median(points[ids[d==0],2])
        points[ids,2]+=fade((12.-d)/11.)*(level-points[ids,2])
    points[protected]=ref
    n=np.cross(points[faces[:,1]]-points[faces[:,0]],points[faces[:,2]]-points[faces[:,0]])
    slope=np.linalg.norm(n[:,:2],axis=1)/n[:,2]
    public=np.isin(tags[:,3],[1,5,6])
    print('max slopes',np.max(slope[public]),np.max(slope[tags[:,3]==2]),np.max(slope))
    check(np.max(slope[public])<.12 and np.isfinite(slope).all(), 'Ride surface spike')


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def build(package, world, out, enabled=True, shuffle=False, crown=False, protect=False, edges=False, living=False,
          woodland=False):
    check(not woodland or living, 'Woodland requires Living cover')
    check(not living or (enabled and crown and protect and edges), 'Living requires the accepted active Edges switches')
    src=package/'Hymnal'
    for folder,manifest in [(world,package/'Notes/Groundwork-inputs.sha256'),(package,package/'Manifest.sha256')]:
        for line in manifest.read_text(encoding='utf8').splitlines():
            expected,name=line.split(maxsplit=1)
            check(digest(folder/name)==expected,'Source drift '+name)
    a=plan(src,shuffle)
    sites=access(a,enabled)
    check(not enabled or all(sites.values()), "Incomplete access network")
    c=r.woods.load_county(world.resolve())
    meta,axis,host,lane,tie,strip,faces,tags,addr=network(c,src,a,enabled)
    limits,grid=r.bake.grid(c)
    meta['Grid']=[grid]
    guide=np.vstack([host[:,1:3],lane[:,1:3]])
    lines=breaklines(lane,crown,edges)
    points,joined,result,summary=r.stitch(c,guide,strip,faces,tags,1450.,limits,[],posts(a,lane),lines)
    check_lines(points,joined,lines)
    addr=np.pad(addr,((0,len(points)-len(addr)),(0,0)))
    if enabled:
        fit(c,limits,a,lane,tie,points,joined,result,addr,protect)
    out.mkdir(parents=True,exist_ok=False)
    r.export(out,meta,axis,points,joined,result,addr)
    if enabled:
        report=hymnal_places.apply(package,out)
        (out/'PlaceReport.json').write_text(json.dumps(report,indent=2,sort_keys=True))
    land(package,a,c,guide,out,points,enabled,living,woodland)
    (out/'Access.json').write_text(json.dumps(sites,sort_keys=True))
    vectors=points[joined[:,1:]]-points[joined[:,0,None]]
    normal=np.cross(vectors[:,0],vectors[:,1])
    summary.update(max_slope=float(np.max(np.linalg.norm(normal[:,:2],axis=1)/normal[:,2])))
    summary.update(version=3,enabled=enabled,by_role=np.bincount(result[:,3]).tolist(),
                   by_material=np.bincount(result[:,2]).tolist(),
                   sha256={f.name:digest(f) for f in sorted(out.iterdir())})
    (out/'Surface.json').write_text(json.dumps(summary,indent=2))
    if living:
        check(summary['sha256']['Surface.bin']=='6c2c57a8ba167c1e06fee9ce89f4000c2a76af9d0da72b2e04020fac45212132',
              'The approved Edges surface changed')
        manifest=''.join(f'{digest(f)}  {f.name}\n' for f in sorted(out.iterdir()))
        (out/'Living.sha256').write_text(manifest,encoding='ascii')
    print(out,len(points),len(joined),summary['by_role'])


def codes_at(data,xy):
    col,row=((12000.+xy)/5.).astype(int).T
    return data.ReadAsArray()[row,col]


def land(package,a,c,guide,out,points,enabled,living=False,woodland=False):
    from osgeo import gdal
    ground=r.woods
    g=c.Ground()
    original={}
    review=rows(package/'Hymnal/Review-vegetation.csv')
    for entry in review:
        k,layer=entry['cell'],entry['category']
        if (k,layer) not in original:
            original[k,layer]=c.placements(k,g.cell(k),layer)
        v,code,*_=original[k,layer]
        i=int(entry['record'])
        check(code[i]==int(entry['type_code']) and
              np.linalg.norm(v[i,:2]-[float(entry['east']),float(entry['north'])])<.001,'Root drift '+str(entry))
    data=gdal.Open(str(package/'Atlas/Land-use.tif'))
    check(data.GetGeoTransform()==(-12000.,5.,0.,12000.,0.,-5.),'Atlas transform')
    x,y=points[:,:2].T
    codes=data.ReadAsArray()[np.minimum(4799,((12000-y)/5).astype(int)),np.minimum(4799,((12000+x)/5).astype(int))]
    # Translate only supported floors. Never infer access, fences or crops.
    palette=np.zeros(256,'u1')
    palette[1]=3
    palette[[2,3,4,5,6,7,11,12,13,29]]=2
    colors=palette[codes]
    if enabled:
        for name,value in [('lawns',1),('fields',5),('yards',7)]:
            for poly in polygons(a,name):
                colors[sh.contains_xy(poly,x,y)]=value
    colors.tofile(out/'Cover.bin')
    tree=cKDTree(guide*[1,-1])
    blocks=[]
    for k in sorted(c.cells):
        records=list(ground.bake_cell(c,g,k,tree,0.,1300.))
        if records:
            blocks.extend(records)
    block=np.concatenate(blocks)
    if enabled and not living:
        # Recover the mixed wood edge where the Groundwork open-field
        # cohort missed the later woodland plan. Retain original stems.
        rng=np.random.default_rng(701)
        xy=rng.uniform([-2670.,11474.],[-2360.,11685.],(3500,2))
        xy=xy[codes_at(data,xy)==3]
        trees=block[block['code']<ground.UNDER]
        near=cKDTree(np.column_stack((trees['x'],trees['y']))).query(xy)[0]
        xy=xy[near>4.]
        def cohort(q,h,radius,code):
            v=np.zeros(len(q),dtype=ground.ROW)
            v['x'],v['y']=q.T
            v['height'],v['radius'],v['code']=h,radius,code
            v['stand']=3
            v['variant']=rng.integers(0,256,len(q))
            v['yaw']=rng.uniform(0,360,len(q))
            v['distance']=tree.query(q)[0]
            x,y=(q%1000//125).astype(int).T
            v['patch']=y*8+x
            return v
        n=len(xy)
        heights=rng.uniform(9.,24.,n)
        # Small clusters in the undergrowth, and a broken verge.
        border=guide[len(guide)-len(a['lanes'][0]['xy']):]*[1.,-1.]
        normal=np.gradient(border,axis=0)[:,::-1]*[1.,-1.]
        fringe=np.repeat(border,5,axis=0)+np.repeat(normal,5,axis=0)*(
            rng.choice([-1.,1.],len(border)*5)*rng.uniform(3.7,6.8,len(border)*5))[:,None]
        m=len(fringe)
        block=np.concatenate((block,cohort(xy,heights,heights*.27,rng.choice([1,2,3,4,7],n)),
                              cohort(xy+[2.,-1.],rng.uniform(.5,2.,n),rng.uniform(.7,1.7,n),38),
                              cohort(fringe,rng.uniform(.08,.39,m),rng.uniform(.24,.7,m),rng.choice([33,50],m))))
    roots=np.column_stack((block['x'],-block['y'])).astype('f8')
    crown=block['radius']
    canopy=block['code']<ground.UNDER
    host=cKDTree(guide[:-len(a['lanes'][0]['xy'])]).query(roots)[0]
    keep=host>np.where(canopy,4.5,3.5+crown)
    if enabled:
        ids=np.flatnonzero((roots[:,0]>-2900)&(roots[:,0]<-2000)&(roots[:,1]<-11000)&(roots[:,1]>-11700))
        shape=sh.points(roots[ids])
        radius=crown[ids]
        stems=canopy[ids]
        lane=sh.LineString(a['lanes'][0]['xy'])
        near=sh.distance(shape,lane)
        good=near>np.where(stems,np.maximum(4.9,radius*.68+2.7),3.4+radius)
        good&=sh.distance(shape,polygons(a,'turning')[0])>1.+radius*.72
        for f in ['tracks','drives']:
            lines=sh.MultiLineString([q['xy'] for q in a[f]])
            good&=sh.distance(shape,lines)>(2.7 if f=='tracks' else 2.)+radius*.65
        for f in ['houses','barns','yards','fields']:
            good&=sh.distance(shape,sh.union_all(polygons(a,f)))>radius+(.4 if f=='fields' else 1.)
        for poly in polygons(a,'lawns'):
            good&=~sh.contains(poly,shape)
        for k in [14.,486.]:
            good&=sh.distance(shape,lane.interpolate(k))>np.where(stems,9.+radius,6.6+radius)
        # Keep the T and the farm approach visible through the curve.
        for k in [0.,510.]:
            good&=sh.distance(shape,lane.interpolate(k))>11.+radius*.65
        # Preserve the inside sight triangle to the advance warning sign.
        markers=np.loadtxt(out/'HymnalSites.txt')
        target=markers[markers[:,0]==7][0,1:3]*[1,-1]
        end=lane.project(sh.Point(target))
        sight=sh.union_all([sh.LineString((lane.interpolate(end-k),target))
                            for k in range(2,105,2)]).convex_hull
        good&=sh.distance(shape,sight)>radius+1.55
        cues=np.zeros(4,dtype=ground.ROW)
        for i,item in enumerate(sorted(a['tree_cues'],key=lambda item:item['row']['tree_id'])):
            ex,ny=item['xy']
            size=item['row']['crown_m']
            good&=sh.distance(shape,sh.Point(ex,ny))>size+radius*.55
            cues[i]=(ex,-ny,[19.,16.,13.,6.][i],size,43*i,tree.query([ex,-ny])[0],
                     [1,2,3,2][i],3,13*i,int((-ny%1000)//125)*8+int((ex%1000)//125))
        keep[ids]&=good
        if living:
            import living_landscape
            block=living_landscape.generate(a,data.ReadAsArray(),guide,points[:,:2],
                                            block[keep],cues,out,woodland=woodland)
        else:
            block=np.concatenate([block[keep],cues])
    else:
        block=block[keep]
    block=np.sort(block,order=['patch','code'])
    print('placements',len(block),'reviewed',len(review),'culled',int((~keep).sum()))
    (out/'Woods.bin').write_bytes(struct.pack('<8sI',b'SGWOODS1',len(block))+block.tobytes())
    if woodland:
        (out/'Woodland.bin').write_bytes(struct.pack('<8sI',b'LLWOODS1',len(block)))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for arg in ['package','world','out']:
        parser.add_argument(arg,type=Path)
    parser.add_argument('--off',action='store_true',help='Hold all sites on the same terrain grid')
    parser.add_argument('--shuffle',action='store_true',help='Reverse input features before sorting')
    parser.add_argument('--crown',action='store_true',help='Constrain the surveyed ridge in both meshes')
    parser.add_argument('--protect',action='store_true',help='Grade private approaches outside the seal')
    parser.add_argument('--edges',action='store_true',help='Constrain the two sealed lane edges')
    parser.add_argument('--living',action='store_true',help='Apply the opt-in Phase 3 landscape to Edges')
    parser.add_argument('--woodland',action='store_true',help='Add Living 02 woodland layers to Living 01')
    opts=parser.parse_args()
    build(opts.package,opts.world,opts.out,not opts.off,opts.shuffle,opts.crown,opts.protect,opts.edges,opts.living,
          opts.woodland)
