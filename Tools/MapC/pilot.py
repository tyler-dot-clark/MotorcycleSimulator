"""A reversible, access-first regional bake. No writes to Groundwork or C1."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil

import numpy as np
from scipy.ndimage import gaussian_filter1d
from scipy.spatial import cKDTree
import shapely as sh

import access
import region as r
from region import check

# Source IDs stay out of byte fields. Only local slots enter the contact mesh.
PLACES = {'place:motor_works': 25, 'place:canoe_landing': 68}
TIE, DEAD, PATCH = 9001, 9002, 901
EAST, LANE = 201, 202
COVER = {'H1Y':1,'H2Y':1,'H1W':2,'GROVE':2,'BEND':3,'POINT':4,'AGP':5,'AGY':6}
GROUPS = [('A1','A2','A3','A4'), ('IN_W','DRIVE_W'), ('IN_E','DRIVE_E'),
          ('IN_Y','DRIVE_Y'), ('YARD_EXIT','HAY_GATE'), ('C','ENTER_C'), ('D','ENTER_D')]


def codebook(entries):
    slots, sources, labels = {}, set(), set()
    for slot, key, label in sorted(entries):
        check(type(slot) is int and 0 < slot <= 255 and slot not in slots, 'Invalid or duplicate contact slot')
        check(type(key) is int and 0 < key < 2**32-1 and key not in sources, 'Invalid or duplicate source')
        check(label.startswith('segment:') and label not in labels, 'Invalid or ambiguous segment')
        slots[slot] = (key, label)
        sources.add(key)
        labels.add(label)
    return slots


def attachments(ends, pads, anchors=PLACES):
    result = []
    for name, node in sorted(anchors.items()):
        incident = [k for k,a,b,_,_ in ends if node in (a,b)]
        check(len(incident)==1 and sum(p[0]==incident[0] for p in pads)==1, f'Ambiguous pad for {name}')
        result.append([name, incident[0], node])
    check(len(set(row[1] for row in result))==len(pads)==len(result), 'Unexpected site')
    return result


def tracks(records):
    result = []
    for ids in GROUPS:
        line = sh.LineString([p for i,k in enumerate(ids)
                              for p in list(records['links'][k]['geom'].coords)[int(i>0):]])
        n = int(np.ceil(line.length))
        xy = sh.get_coordinates(sh.line_interpolate_point(line, np.linspace(0.,line.length,n+1)))
        result.append((ids[0],xy,access.WIDTH[access.ACCESS[ids[0]]]/2))
    return result


def axis_for(xy, z, start=0.):
    t = np.gradient(xy, axis=0)
    t /= np.linalg.norm(t,axis=1)[:,None]
    d = np.r_[0.,np.cumsum(np.linalg.norm(np.diff(xy,axis=0),axis=1))]
    return np.column_stack([d+start,xy,z,t])


def split(meta, roads, axis, branch, tags, addr, faces, xyz):
    old = roads[62]['axis']
    j = np.argmin(np.linalg.norm(old[:,1:3]-branch[0,1:3],axis=1))
    station,x,y,z,tx,ty = old[j]
    check(15<j<len(old)-15 and np.linalg.norm([x-branch[0,1],y-branch[0,2]])<.002,'T is not a registered vertex')
    meta['Junctions'].append([PATCH,x,-y,z])
    row = next(row for row in meta['Roads'] if row[0]==62)
    edge = next(row for row in meta['Ends'] if row[0]==62)
    # Keep original stations on all existing roads. Leave the discarded
    # address interval empty and append the two new station ranges.
    east = old[j:].copy()
    offset = axis[-1,0]+10.-station
    east[:,0] += offset
    start = row[1]+j+1
    axis = np.delete(axis, np.s_[start:row[1]+row[2]], axis=0)
    for other in meta['Roads']:
        if other[1]>row[1]:
            other[1] -= len(east)-1
    row[2],row[4],row[5] = j+1,station,station-row[3]
    meta['Ends'].extend([[EAST,TIE,edge[2],PATCH,edge[4]],[LANE,TIE,DEAD,PATCH,0]])
    edge[2],edge[4] = TIE,PATCH
    branch[:,0] += east[-1,0]+10.
    for k,line,width,name in [(EAST,east,3.,row[-1]),(LANE,branch,2.5,'Farm Lane')]:
        a,b=line[0,0],line[-1,0]
        meta['Roads'].append([k,len(axis),len(line),a,b,b-a,width,name])
        axis=np.vstack([axis,line])
    meta['Limits'][0][1]=axis[-1,0]
    f=faces[tags[:,0]==62]
    ids=np.flatnonzero(tags[:,0]==62)
    tags[ids[addr[f,0].mean(1)>station],0]=EAST
    update=(addr[:,0]>station)&(addr[:,0]<=old[-1,0]+.001)
    addr[update,0]+=offset
    near=(np.linalg.norm(xyz[faces,:2].mean(1)-[x,y],axis=1)<6.5)&(tags[:,3]==r.LANE)
    tags[near]=[0,PATCH,1,r.PATCH]
    meta['Route'][0]=['MapC02']
    aliases={62:(62,'segment:boathouse.west'),EAST:(256,'segment:boathouse.east'),LANE:(257,'segment:fork')}
    book=codebook([(k,*aliases.get(k,(k,f'segment:FC-{k:04d}'))) for k,*_ in meta['Roads']])
    meta['SegmentKeys']=[[k,*pair] for k,pair in book.items()]
    meta['PlaceKeys']=attachments(meta['Ends'],meta['Pads'])
    return axis, np.r_[old[j], (old[j+1,3]-old[j-1,3])/(old[j+1,0]-old[j-1,0])]


def extra_posts(paths, records):
    # Continuous metre grid under all service routes. Include paired .5 m
    # lip samples at the formed edge to keep jagged triangles off the lane.
    posts=[]
    for key,xy,half in paths:
        tangent=axis_for(xy,np.zeros(len(xy)))[:,4:]
        side=tangent[:,::-1]*[-1,1]
        for d in np.arange(-14,15,1.):
            posts.append(xy+side*d)
        for d in (half,-half):
            posts.append(xy+side*d)
    for point,radius in [(paths[0][1][-19],22), *[(np.array(q['geom'].coords[0]),16)
                        for q in records['buildings'].values()],
                        *[(xy[-1],14) for _,xy,_ in paths[3:]]]:
        posts.append(np.mgrid[-radius:radius+1,-radius:radius+1].reshape(2,-1).T+point)
    posts.append(np.mgrid[-7027:-6870,-7430:-7419].reshape(2,-1).T)
    # Coalesce almost identical samples at forks before triangulation.
    posts=np.unique(np.round(np.vstack(posts)*5)/5,axis=0)
    return posts


def fade(d):
    t=np.clip(d,0.,1.)
    return t*t*(3.-2.*t)


def fit(c,limits,paths,records,points,faces,tags,addr,tie,branch,legacy_carry):
    x,y=points[:,:2].T
    center=points[faces,:2].mean(1)
    hard=np.zeros(len(x),bool)
    hard[np.unique(faces[np.isin(tags[:,3],[r.LANE,r.PATCH,r.YARD])])]=True
    ground=c.Ground()
    def heights(xy):
        return r.bake.elevations(ground,xy,limits)
    # Flatten foundations inside a feathered earthwork collar, away from roads.
    for k,row in sorted(records['buildings'].items()):
        p=np.array(row['geom'].coords[0])
        box=np.abs(points[:,:2]-p)-np.array(access.FOOTPRINT[row['kind']])*.5
        alpha=fade(1.-np.maximum(box[:,0],box[:,1])/5.)
        points[:,2]+=alpha*(heights(p[None,:])[0]-points[:,2])
    # Reserve pedestrian shore access, including the timber span. No route edge.
    carry=(abs(center[:,1]+7425.)<2.)&(center[:,0]<-6870.)&(center[:,0]>-7025.)
    if legacy_carry:  # Reproduce R7/B only, including the original channel-floor cut.
        mid=np.maximum(abs(x+6976.5)-5.6,abs(y+7425.)-2.)
        points[:,2]+=fade(1.-mid/5.)*(heights(np.array([[-6976.5,-7425.]]))[0]-points[:,2])
    base=points[:,2].copy()
    # The first few metres inherit the measured parent tangent and grade.
    road=paths[0][1]
    az=branch[:,3]
    grade=tie[6]
    pad=road[-19]
    sums=np.zeros(len(x));weight=sums.copy();strength=sums.copy()
    for index,(key,xy,half) in enumerate(paths):
        z=gaussian_filter1d(heights(xy),5.,mode='nearest')
        if not index:
            z=az
        else:
            # Fix each drive to its parent grade at the throat.
            parent=branch if index!=4 else yard
            i=np.argmin(np.linalg.norm(parent[:,1:3]-xy[0],axis=1))
            z+=fade(1.-np.arange(len(z))/15.)*(parent[i,3]-z[0])
        if index==3:
            yard=axis_for(xy,z)
        if index>=4:
            # Begin easing onto the equipment apron well before the gate.
            stop=np.linalg.norm(xy-xy[-1],axis=1)
            z+=fade((32.-stop)/24.)*(z[-1]-.012*stop-z)
        line=axis_for(xy,z)
        a=region_address(line,points[:,:2],26.)
        ids,s,d=a
        target=np.interp(s,line[:,0],z)-.014*np.minimum(abs(d),half+1)
        distance=abs(d)
        widths=half+np.zeros(len(ids))
        fc=np.flatnonzero((center>=xy.min(0)-16).all(1)&(center<=xy.max(0)+16).all(1))
        dist=cKDTree(xy).query(center[fc])[0]
        if not index:
            relative=points[ids,:2]-tie[1:3]
            along=relative@tie[4:6]
            forward=relative@[-tie[5],tie[4]]
            flare=4.*fade((10.-forward)/7.)
            widths+=flare
            apron=tie[3]+along*grade-.013*np.maximum(forward-3.,0.)
            target+=fade((16.-forward)/11.)*(apron-target)
            turn=np.linalg.norm(points[ids,:2]-pad,axis=1)
            widths=np.maximum(widths,12.-turn+distance)
            target+=fade((19.-turn)/7.)*(az[-19]-.012*((points[ids,:2]-pad)@branch[-19,4:])-.007*turn-target)
            apron_face=(center[fc]-tie[1:3])@[-tie[5],tie[4]]
            mouth=(apron_face>=2.98)&(dist<half+4.*fade((10.-apron_face)/7.))
            was_ground=~np.isin(tags[fc,3],[r.LANE,r.PATCH])
            mouth&=was_ground
            tags[fc[mouth & (apron_face<7.)]]=[0,PATCH,2,r.PATCH]
            tags[fc[mouth & (apron_face>=7.)]]=[LANE,0,2,r.LANE]
            tags[fc[mouth & (np.linalg.norm(center[fc]-xy[-1],axis=1)<7.)]]=[LANE,0,2,r.YARD]
            tags[fc[np.linalg.norm(center[fc]-pad,axis=1)<12.]]=[LANE,0,2,r.YARD]
            valid=(forward>3.01)&(distance<widths+2)
            addr[ids[valid]]=np.column_stack([branch[0,0]+s[valid],d[valid]])
        else:
            # Private tracks share loose grip but carry no public edge or reset right.
            free=~np.isin(tags[fc,3],[r.LANE,r.PATCH,r.YARD])
            inside=dist<half
            if index>=3:
                turn=np.linalg.norm(points[ids,:2]-xy[-1],axis=1)
                widths=np.maximum(widths,8.-turn+distance)
                target+=fade((12.-turn)/4.)*(z[-1]-.012*turn-target)
                inside|=np.linalg.norm(center[fc]-xy[-1],axis=1)<8.
            tags[fc[inside&free]]=[0,0,2,r.SHOULDER]
        alpha=fade(1.-(distance-widths-.5)/5.)
        if index:
            alpha*=fade((np.linalg.norm(points[ids,:2]-xy[0],axis=1)-3.)/6.)
        a=alpha/(.2+np.maximum(0.,distance-widths))**2
        sums[ids]+=a*target
        weight[ids]+=a
        strength[ids]=np.maximum(strength[ids],alpha)
    mask=(weight>0)&~hard
    points[mask,2]+=strength[mask]*(sums[mask]/weight[mask]-base[mask])
    # The yard's equipment circle and the barn share one apron. Do not
    # let the exit grade bleed up through the footings at the circle edge.
    barn=np.asarray(records['buildings']['HAY_BARN']['geom'].coords[0])
    court=paths[3][1][-1]
    level=heights(np.array([barn,court])).mean()
    reach=np.minimum(np.maximum(abs(x-barn[0])-6.,abs(y-barn[1])-11.5),
                     np.hypot(x-court[0],y-court[1])-8.)
    points[:,2]+=fade(1.-reach/16.)*(level-points[:,2])
    # A common compacted throat connects the two field tracks to the fork.
    end=road[-1]
    blend=fade((33.-np.hypot(x-end[0],y-end[1]))/28.)
    points[:,2]+=blend*(az[-1]-.012*((points[:,:2]-end)@branch[-1,4:])-points[:,2])
    points[hard,2]=base[hard]
    colors=np.zeros(len(points),np.uint8)
    for k,row in sorted(records['patches'].items()):
        colors[sh.contains_xy(row['geom'],x,y)]=COVER[k]
    colors[np.unique(faces[carry])]=7
    return colors


def region_address(axis,xy,limit):
    near=cKDTree(axis[:,1:3]).query(xy,distance_upper_bound=limit)[0]
    ids=np.flatnonzero(np.isfinite(near))
    s,d=r.address(axis,xy[ids]).T
    # Recover distance off an end even along the exact tangent.
    d=np.where((s<=axis[0,0]+1.e-6)|(s>=axis[-1,0]-1.e-6),np.copysign(near[ids],d),d)
    return ids,s,d


def timber_carry(points, faces, tags, colors):
    """Seat the 11 m pedestrian span on its two existing metre-grid landings."""
    from places import CARRY_EAST, CARRY_WEST, CARRY_NORTH
    x,y,z = points.T
    lateral = abs(y-CARRY_NORTH)
    distance = np.maximum(x-CARRY_EAST, CARRY_WEST-x)  # negative inside span
    banks = z[(distance == 0) & (lateral == 0)]
    check(len(banks)==2 and np.ptp(banks)<.10, 'Check drainage 11 bearings')
    top = round(float(max(banks))+.16, 4)
    local = (distance < 8.) & (lateral < 5.)
    check(not tags[local[faces].any(1), :3].any(), 'Carry touches another surface')
    # Blend up over eight metres, flat across both sills. Trim only high
    # shelves below the stringers. Never raise the channel bed.
    across = fade((5.-lateral)/3.)
    approach = distance >= 0.
    z[approach] += (across*fade(1.-distance/8.)*(top-z))[approach]
    z[~approach] -= (across*np.maximum(0.,z-(top-.63)))[~approach]
    check(np.count_nonzero((distance==0)&(lateral<=2.)&(abs(z-top)<1e-8))==10,
          'Missing level carry posts')
    # Four independent corners. The original terrain remains below them.
    # Material 6 distinguishes timber from both road and ground.
    deck = np.array([[end,CARRY_NORTH+d,top] for end in (CARRY_WEST,CARRY_EAST)
                     for d in (-1.85,1.85)])
    span = len(points)+np.array([[0,2,3],[0,3,1]])
    return (np.vstack([points,deck]), np.vstack([faces,span]),
            np.vstack([tags,[[0,0,6,r.APRON]]*2]), np.pad(colors,(0,4)))


def build(package, world, control, case, out, shuffled=False, id_fixture=False, legacy_carry=False):
    import landscape, places
    report=access.validate(package,world,case)
    records=access.read(package,case)
    if shuffled:
        records={k:dict(reversed(list(table.items()))) for k,table in records.items()}
    spec=json.loads(Path(__file__).with_name('motorworks.json').read_text())
    c=r.woods.load_county(world.resolve())
    roads,patches,meta=r.select_network(c,spec)
    strip,faces,tags,addr=r.corridor(c,roads,patches)
    limits,grid=r.bake.grid(c)
    meta['Grid']=[grid]
    axis=np.vstack([q['axis'] for q in roads.values()])
    meta['River']=r.channel(c,spec,axis[:,1:3])
    paths=tracks(records)
    points,joined,result,summary=r.stitch(c,axis[:,1:3],strip,faces,tags,spec['horizon_m'],limits,meta['Pads'],extra_posts(paths,records))
    addr=np.pad(addr,((0,len(points)-len(addr)),(0,0)))
    road=paths[0][1]
    raw=r.bake.elevations(c.Ground(),road,limits)
    z=gaussian_filter1d(raw,8.,mode='nearest')
    old=roads[62]['axis']
    j=np.argmin(np.linalg.norm(old[:,1:3]-road[0],axis=1))
    grade=(old[j+1,3]-old[j-1,3])/(old[j+1,0]-old[j-1,0])
    along=(road-road[0])@old[j,4:]
    start=old[j,3]+along*grade-.013*np.maximum(0.,np.arange(len(z))-3.)
    z+=fade((30.-np.arange(len(z)))/21.)*(start-z)
    level=z[-19]-.012*(np.arange(len(z))-len(z)+19)
    z+=fade((np.arange(len(z))-len(z)+95)/62.)*(level-z)
    branch=axis_for(road,z)
    axis,tie=split(meta,roads,axis,branch,result,addr,joined,points)
    if id_fixture:
        entries=[(k,{20:1,21:255}.get(k,key),name) for k,key,name in meta['SegmentKeys']]
        meta['SegmentKeys']=[[k,*v] for k,v in codebook(entries).items()]
    colors=fit(c,limits,paths,records,points,joined,result,addr,tie,branch,legacy_carry)
    if not legacy_carry:
        points,joined,result,colors=timber_carry(points,joined,result,colors)
        summary.update(vertices=len(points),triangles=len(joined),timber_carry=True)
    public=(result[:,0]==LANE)&(result[:,3]==r.LANE)
    delta=points[joined[public,1:]]-points[joined[public,0,None]]
    norm=np.cross(delta[:,0],delta[:,1])
    grades=np.linalg.norm(norm[:,:2],axis=1)/norm[:,2]
    print('Public lane slope percentiles',np.percentile(grades,[50,95,99,100]))
    check(np.all(np.isfinite(grades)) and max(grades)<.25,'Unstable riding surface')
    check(hashlib.sha256((control/'Woods.bin').read_bytes()).hexdigest()=='7e3c3ec9aaddaaa2b737e5bfc6f45222d17a7e0da3b3ec60e7d5126eaa230877','Expected C1 trees')
    out.mkdir(parents=True,exist_ok=False)
    r.export(out,meta,axis,points,joined,result,addr)
    colors.tofile(out/'Cover.bin')
    shutil.copyfile(control/'Woods.bin',out/'Woods.bin')
    trees=landscape.apply(package,case,out)
    places.apply(package,case,out)
    (out/'Access.json').write_text(json.dumps(report,indent=2,sort_keys=True),encoding='utf-8')
    summary.update(version=2,case=case,roads=[row[0] for row in meta['Roads']],
                   by_role=np.bincount(result[:,3]).tolist(),by_material=np.bincount(result[:,2]).tolist(),
                   public_max_slope=float(max(grades)),trees=trees['trees'],placements=trees['placements'],
                   sha256={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(out.iterdir())})
    (out/'Surface.json').write_text(json.dumps(summary,indent=2,sort_keys=True),encoding='utf-8')
    print('Built',out,summary['triangles'],'triangles',summary['trees'],'crowns')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for arg in ('package','world','control','output'):
        parser.add_argument(arg,type=Path)
    parser.add_argument('case',choices=access.CASES)
    parser.add_argument('--shuffle',action='store_true')
    parser.add_argument('--legacy-carry',action='store_true',help='Replay original R7 for comparison')
    parser.add_argument('--id-fixture',action='store_true',help='Development identity stress fixture only')
    args=parser.parse_args()
    build(args.package,args.world,args.control,args.case,args.output,args.shuffle,args.id_fixture,args.legacy_carry)
