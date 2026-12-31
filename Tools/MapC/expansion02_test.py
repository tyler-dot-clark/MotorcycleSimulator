"""Scratch ownership, terrain, grip and access probes against an Expansion 02 or 03 Yard."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import tempfile

import numpy as np
import shapely as sh

import expansion02 as x
import expansion_pages as pages
from expansion02 import check, check_region, old, r


def local_surface(v, f, point, radius):
    box = (abs(v[:,:2]-point)<radius).all(1)
    return np.flatnonzero(box[f].all(1))


def move_trial(c, base, yard, data, report):
    """Displace a *derived* FC-0005 strip across the 19/20 cell line
    exactly as the earlier Expansion01 local-edit trial did at a fork.
    Exercise only the two affected planting cells. Never write the Yard."""
    axis,v,f,t,addr = data
    records = old.rows(yard,'Roads')
    rows = [[*map(int,row[:3]),*row[3:]] for row in records]
    meta = dict(Roads=rows,Closures=[list(map(float,row)) for row in old.rows(yard,'Closures')])
    _,i,n,*_ = next(row for row in rows if row[0]==5)
    segment = axis[i:i+n]
    index = np.flatnonzero(np.floor(segment[:,2]/1000)==-9)[0]
    seam = np.round(segment[index,2]/1000)*1000
    center = segment[index,1:3].copy()
    displacement = seam+3.-center[1]
    check(0<displacement<=4.,'Missing crossing')
    cells = ('19_06','20_06')

    class Area:
        def __getattr__(self, name):
            return getattr(c,name)

    source = Area()
    source.cells = {s:c.cells[s] for s in cells}
    local = local_surface(v,f,center,100.)
    original = axis.copy()
    positions = v.copy()
    travel = np.isin(t[:,3],[r.LANE,r.SHOULDER])
    distant = (abs(v[:,:2]-center)>100).any(1)
    expected = hashlib.sha256(v[distant].tobytes()).hexdigest()
    test = {}
    for label in ('edit','restored'):
        axis[:] = original
        v[:] = positions
        if label=='edit':
            for xy in (v[:,:2],segment[:,1:3]):
                delta = np.clip((78.-np.linalg.norm(xy-center,axis=1))/55.,0,1)
                xy[:,1] += displacement*delta*delta*(3.-2.*delta)
            active = original[i:i+n,2]!=segment[:,2]
            d = np.gradient(segment[:,1:3],axis=0)
            segment[active,4:] = d[active]/np.linalg.norm(d[active],axis=1)[:,None]
            check(segment[index,2]>seam>center[1], 'No cell change')
        tri = v[f[local]]
        det = np.linalg.det(tri[:,1:,:2]-tri[:,:1,:2])
        check(det.min()>0, 'Inverted edit')
        check(hashlib.sha256(v[distant].tobytes()).hexdigest()==expected,'Distant effect')
        road = local[travel[local]]
        check(np.all(t[road,0]==5) and set(t[road,2])=={1},'Wrong traction')
        probes = segment[index-50:index+51,1:4]
        z = check_region.sample(v, f[road], probes[:,:2])
        check(abs(probes[:,2]-z).max()<.001, 'Contact seam')
        metrics = {}
        with tempfile.TemporaryDirectory(dir=yard.parent) as tmp:
            x.woods(source,base,Path(tmp),axis,meta,report['new_segments'],{},v,f,t,metrics,[])
            cells_out = metrics['woods_cells']
            combined = np.fromfile(Path(tmp)/'Woods.bin',r.woods.ROW,offset=12)
            near = np.column_stack([combined['x'], -combined['y']])
            near = near[(abs(near-center)<70).all(1)]
            check(not sh.STRtree(sh.polygons(v[f[road],:2])).query(
                sh.points(near), predicate='within').size, 'Plant in edited road')
        changed = [s for s in cells if cells_out[s]!=report['woods_cells'][s]]
        check(bool(changed)==(label=='edit'),'Cell regeneration mismatch')
        test[label] = dict(affected=changed, station_local_m=float(segment[index,0]-segment[0,0]),
                           north_m=float(segment[index,2]), max_error_m=float(abs(probes[:,2]-z).max()))
    check(np.array_equal(axis,original) and np.array_equal(v,positions),'Restore failed')
    return dict(trial=test, distant_posts=int(distant.sum()), distant_sha256=expected,
                scope='Derived strip edit within 78 m. Two planting pages rebuilt. Original GIS read-only.')


def bridge_clearance(yard,data):
    """Detect a green soil sliver even if wheel contact chooses asphalt.
    Over two intersecting triangles the vertical separation is linear.
    Its minimum is at a vertex of their common planar polygon."""
    axis,v,f,t,_ = data
    stations = {int(k):axis[int(i):int(i)+int(n)] for k,i,n,*_ in old.rows(yard,'Roads')}
    result = {}
    spans = [('W14',69,867,890),('W04',5,2487,2517)]
    if 78 in stations:
        spans.extend([('W02',4,676,716),('W18',78,1955,2010)])
    for key,k,start,end in spans:
        path = stations[k]
        meter = path[:,0]-path[0,0]
        mid = path[np.searchsorted(meter,.5*(start+end)),1:3]
        idx = local_surface(v,f,mid,max(38.,(end-start)/2+16.))
        lane = v[f[idx[(t[idx,0]==k)&np.isin(t[idx,3],[r.LANE,r.SHOULDER])]]]
        bed = v[f[idx[np.isin(t[idx,3],[0,r.BANK])]]]
        soil = sh.polygons(bed[:,:,:2])
        travel = sh.polygons(lane[:,:,:2])
        i,j = sh.STRtree(soil).query(travel,predicate='intersects')
        overlap = sh.intersection(travel[i],soil[j])
        valid = sh.area(overlap)>1.e-9
        both = overlap[valid]
        check(len(both)>0,'Missing bed under span')
        xy,owners = sh.get_coordinates(both,return_index=True)
        centers = sh.get_coordinates(sh.centroid(both))
        at = np.vstack([xy,centers])
        lookup = np.r_[owners,np.arange(len(centers))]
        def height(triangles):
            a,b,c = triangles[lookup].transpose(1,0,2)
            normals = np.cross(b-a,c-a)
            check((normals[:,2]>0).all(),'Bad bed winding')
            return a[:,2]-((at-a[:,:2])*normals[:,:2]).sum(1)/normals[:,2]
        gap = height(lane[i[valid]])-height(bed[j[valid]])
        check(gap.min()>=-1.e-6 and gap[len(xy):].min()>1.e-5, 'Soil overlaps '+key+' deck')
        result[key] = dict(overlaps=len(both),min_separation_m=float(gap.min()),
                           min_center_separation_m=float(gap[len(xy):].min()))
    return result


def terminals(yard,data):
    """Evaluate flat support for a rider turn. This includes roll-off
    onto the shoulder or adjacent grass. Not a steering guarantee."""
    axis,v,f,t,addr = data
    ends = {int(row[0]):row for row in old.rows(yard,'Ends')}
    bars = np.loadtxt(yard/'Closures.txt')[:, :2]*[1,-1]
    theta = np.linspace(0,2*np.pi,241)
    result = {}
    for row in old.rows(yard,'Roads'):
        k,i,n = map(int,row[:3])
        section = axis[i:i+n]
        a,b = np.linalg.norm(section[[0,-1],None,1:3]-bars,axis=2).min(1)
        if min(a,b)>14:
            continue
        check(int(ends[k][3 if a<b else 4])==0,'Wrong cap')
        point = section[32 if a<b else -33,1:3]
        fidx = local_surface(v,f,point,15.)
        candidates = []
        for radius in (3.25,3.75):
            probes = point+np.column_stack((np.cos(theta),np.sin(theta)))*radius
            heights = check_region.sample(v,f[fidx],probes)
            delta = np.diff(heights)
            candidates.append(dict(radius_m=radius,relief_m=float(np.ptp(heights)),
                                   max_slope=float(abs(delta).max()/(radius*theta[1]))))
        result[k] = dict(esu=(point*[1,-1]).tolist(),turns=candidates)
    check(len(result)==len(bars),'Closure coverage')
    return result


def access(yard,axis,first_loop,r2,network):
    """Exercise source identity, actual arm lengths, and allowed movements.
    The signed Marquee lane is forward-only. Try county slot reuse in scratch."""
    graph = json.loads(network.read_text())
    mapping = pages.identities(yard,network)
    keys = {v['slot']:v for v in mapping['roads'].values()}
    check({keys[201]['parent'],keys[202]['parent']}=={'FC-0062','segment:fork'},'Pilot identity')
    leases = pages.Slots('MapC02')
    for slot in (201,202):
        pilot = leases.acquire(keys[slot]['key'],slot)
        name = 'FC-%04d'%slot
        check(graph['roads'][name]['name']=={201:'Dairy Road',202:'Creamery Ridge Road'}[slot],
              'Changed county identity')
        county = leases.acquire('segment:'+name)
        check(county.slot!=slot and leases.resolve(pilot)!=leases.resolve(county),'Slot alias')
        leases.release(pilot)
        leases.release(county)
        replacement = leases.acquire(county.key,slot)
        try:
            leases.resolve(pilot)
        except ValueError:
            pass
        else:
            raise ValueError('Stale slot accepted')
        leases.release(replacement)
    def table(path):
        with path.open(encoding='utf-8-sig') as h:
            return list(csv.DictReader(h))
    holds = sorted(row['id'] for row in table(r2/'Notes/Roads.csv') if row['id']!='TR-07')
    check(len(holds)==8 and all('TR-' not in v['key'] for v in keys.values()),'Working-land hold')
    for k,left,right,*_ in old.rows(yard,'Ends'):
        check(not {int(left),int(right)} & {110,111},'Old Stokes must stay disconnected')
    spans = {int(k):(int(i),int(n),float(length)) for k,i,n,_,_,length,*_ in old.rows(yard,'Roads')}
    trimmed = {}
    for x,y,*_ in old.rows(yard,'Closures'):
        d = np.linalg.norm(axis[:,1:3]-[float(x),-float(y)],axis=1)
        j = np.argmin(d)
        check(d[j]<1.e-5,'Unknown closure')
        k, = [k for k,(i,n,_) in spans.items() if i<=j<i+n]
        i,n,_ = spans[k]
        trimmed[k] = min(axis[j,0]-axis[i,0],axis[i+n-1,0]-axis[j,0])
    total = sum(s[2] for s in spans.values())
    permitted = {'W14':69,'W04':5}
    if 72 in spans:
        permitted['W15']=72
    if 78 in spans:
        permitted.update(W02=4,W03=4,W18=78,W19=79,W20=79)
        check(set(trimmed)=={29,65,70,75,77,156,164,170,172},'Review circuit closures')
    active = {}
    for k,(i,n,length) in spans.items():
        ref = keys[k]
        if ref['parent'].startswith('FC-') and k not in (62,201):
            original = graph['roads'][ref['parent']]['length_m']
            check((k in trimmed)==(length<original-.001),'Unmarked partial road')
            for crossing in graph['roads'][ref['parent']]['crossings']:
                detail = graph['crossings'][crossing]
                if detail['end_m']>=ref['parent_begin_m'] and detail['start_m']<=ref['parent_end_m']:
                    check(crossing not in active and k not in trimmed,'Duplicate or partial crossing')
                    active[crossing]=k
    check(active==permitted,'Open crossings differ from district contract')
    observed = {}
    for file,expected in [('Bridges',{'W14','W04','W18','W02'}),('Culverts',{'W03','W15','W19','W20'})]:
        if not expected.intersection(active):
            continue
        for row in old.rows(yard,file):
            if not row[0].startswith('W'):
                continue
            key = row[0]
            check(key in expected and key in active and key not in observed,'Unexpected crossing header '+key)
            observed[key]=int(row[1])
            record=graph['crossings'][key]
            offset=2 if file=='Bridges' else 3
            check(abs(float(row[offset])-record['start_m'])<.001 and
                  abs(float(row[offset+1])-record['end_m'])<.001,'Mismatched station '+key)
    check(active==observed,'Missing or misplaced crossing sidecar')
    turns = {(row['incoming'],row['outgoing']) for row in table(first_loop/'movements.csv')}
    rides = table(first_loop/'rides.csv')
    ids = {name:[row['leg'] for row in rides if row['ride']==name] for name in ('Old Mill Creek','First Saturday')}
    if 171 in keys:
        ids.update(post=['FC-%04d%s'%(abs(k),'R' if k<0 else 'F') for k in
                         [-19,20,68,69,23,66,67,24,-169,-168,-167,-166,-165,-6,-5,18,19]],
                   marquee=['FC-0165F','FC-0171F','FC-0167F'])
        check(graph['roads']['FC-0171']['direction']=='One-way' and
              not any('FC-0171R' in pair for pair in turns),'Marquee must be one-way')
    if 74 in keys:
        ids['neighborhood'] = ['FC-0067F','FC-0024F','FC-0074F','FC-0025R']
    if 72 in keys:
        ids['ridge'] = ['FC-0025F','FC-0071F','FC-0072F']
    if 78 in keys:
        home = [row for row in rides if row['ride']=='Saddle Gap from home']
        check([int(row['sequence']) for row in home]==list(range(1,20)) and
              home[0]['origin']==home[-1]['destination']=='N025','Circuit reference')
        ids['circuit'] = [row['leg'] for row in home]
        ids['reverse'] = [k[:-1]+('R' if k[-1]=='F' else 'F') for k in reversed(ids['circuit'])]
    lengths = {}
    for route,legs in ids.items():
        if route=='First Saturday' and 24 not in keys:
            continue
        check(legs and not (set(zip(legs,legs[1:]))-turns-{('FC-0063F','FC-0063R')}),'Invalid source turn')
        resolved = []
        for leg in legs:
            k = int(leg[3:-1])
            slots = ([62,201] if leg[-1]=='F' else [201,62]) if k==62 else [k]
            check(not set(slots).intersection(trimmed),'Incomplete route')
            resolved.extend(slots)
        lengths[route] = sum(spans[k][2] for k in resolved)
        if route in ('circuit','reverse'):
            check(abs(lengths[route]-41365.278)<.01,'Saddle Gap length')
    return dict(generated_m=total,to_bars_m=total-sum(trimmed.values()),partial_slots=sorted(trimmed),
                complete_only_m=total-sum(spans[k][2] for k in trimmed),itineraries_m=lengths,excluded=holds)


def test(yard,control,world,first_loop,r2,network):
    report = json.loads((yard/'Surface.json').read_text())
    for key,sha in report['sha256'].items():
        check(old.sha(yard/key)==sha,'Changed generated input '+key)
    data = old.load(yard)
    c = r.woods.load_county(world.resolve())
    routes = access(yard,data[0],first_loop,r2,network)
    decks = bridge_clearance(yard,data)
    turns = terminals(yard,data)
    boundary = move_trial(c,control/'Yard',yard,data,report)
    print(json.dumps(dict(boundary=boundary,turns=turns,access=routes,bridges=decks),indent=2))


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('yard',type=Path)
    parser.add_argument('--control',type=Path,default=Path('Saved/Expansion01/Ready'))
    parser.add_argument('--world',type=Path,default=Path('Saved/SaddleGap01/Flint County'))
    parser.add_argument('--first-loop',type=Path,default=Path('Saved/SaddleGap01/Overnight01/Brief/First-Loop'))
    parser.add_argument('--r2',type=Path,default=Path('Saved/Land02/Flint-County-Working-Land-R2'))
    parser.add_argument('--network',type=Path,default=pages.NETWORK)
    args=parser.parse_args()
    test(args.yard,args.control,args.world,args.first_loop,args.r2,args.network)
