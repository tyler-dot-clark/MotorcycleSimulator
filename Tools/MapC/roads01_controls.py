"""Reviewed side-road controls on the directed Map C graph. Units are metres."""
import csv
import json
import numpy as np
import shapely as sh
import struct

# Source key and incoming direction, verified node, priority corridor.
# District design decisions only. A speed field never grants priority.
STOP = {
    'FC-0018R': (8, 'Highway 155'), 'FC-0069F': (9, 'Highway 155'),
    'FC-0023R': (9, 'Highway 155'), 'FC-0165R': (10, 'Highway 155'),
    'FC-0019R': (24, 'Landing Road'), 'boathouse.eastF': (24, 'Landing Road'),
    'FC-0068R': (26, 'Landing Road'), 'FC-0021R': (27, 'Landing Road'),
    'FC-0073R': (71, 'Mill Creek Road'), 'FC-0024R': (31, 'Mill Creek Road'),
    'FC-0074F': (33, 'Mill Creek Road'), 'FC-0073F': (32, 'Old Post Road'),
    'FC-0074R': (32, 'Old Post Road'), 'FC-0171F': (139, 'Old Post Road'),
    # Stop the incoming minor arms, including a return from a closed stub.
    # Highway 60 yields to four-lane 155 at its western end.
    'FC-0026R': (7, 'Highway 155'), 'FC-0077F': (34, 'Highway 60'),
    'FC-0028R': (36, 'Highway 60'), 'FC-0029R': (36, 'Highway 60'),
    'FC-0163R': (37, 'Laurel Branch Road'), 'FC-0156R': (37, 'Laurel Branch Road')
}
YIELD = {'FC-0064R': (29, 'Canoe Approach')}


def drape(polygon, xyz, receivers):
    """Each marking is cut at receiver triangles, including the junction apron."""
    parts = sh.intersection(receivers, polygon)
    if abs(sh.area(parts).sum() - polygon.area) > .00001:
        raise ValueError('Control line crosses a gap, gravel or another road')
    for i in np.flatnonzero(sh.area(parts) > .0000002):
        xy = np.asarray(parts[i].exterior.coords)[:-1]
        v = xyz[i]
        plane = np.linalg.solve(np.column_stack([v[:, :2] - v[0, :2], np.ones(3)]), v[:, 2])
        pts = np.column_stack([xy, (xy-v[0, :2]) @ plane[:2] + plane[2]])
        for j in range(1,len(pts)-1):
            tri = pts[[0,j,j+1]]
            area = np.linalg.det(tri[1:,:2] - tri[0,:2])
            if abs(area) > 2e-7:
                yield 'P ' + ' '.join(f'{v:.7f}' for v in (tri if area>0 else tri[::-1]).ravel())


def generate(yard, roads):
    with (yard/'RoadsSigns.csv').open(encoding='utf8') as f:
        moves = list(csv.DictReader(f))
    by_id = {r['slot']:r for r in roads}
    revised=any(r['lanes']==4 for r in roads)
    with (yard/'Surface.bin').open('rb') as f:
        _,ns,nv,nf=struct.unpack('<8sIII', f.read(20))
        axis=np.fromfile(f,'<f8',ns*6).reshape(-1,6)
        vertices=np.fromfile(f,'<f8',nv*3).reshape(-1,3)
        geom=np.fromfile(f,'<u4',nf*4).reshape(-1,4)[:,:3]
    tags=np.fromfile(yard/'FaceInfo.bin','<u4').reshape(nf,4)
    hard=sh.STRtree(sh.polygons(vertices[geom[np.isin(tags[:,3],[1,2,5,6])],:2]))
    held=[np.array([float(m['east']),float(m['south'])]) for m in moves if m['east']]
    records=[]
    report={}
    lines = (yard/'Roads.txt').read_text().splitlines()
    branches = {}
    ends = {int(w[0]): list(map(int,w[1:3])) for w in
            (line.split() for line in (yard/'Ends.txt').read_text().splitlines())}
    for row in lines:
        k,start,n,_,_,_,half,_=row.split(' ',7)
        for node in ends[int(k)]:
            branches.setdefault(node,[]).append((int(k),axis[int(start):int(start)+int(n),1:3],float(half)))
    for row in lines:
        k,start,n,_,_,_,half,_=row.split(' ',7)
        k,half=int(k),float(half)
        r=by_id[k]
        for direction in (1,-1):
            leg=direction*k
            key=r['key'].removeprefix('segment:')+('F' if direction>0 else 'R')
            if key not in STOP and key not in YIELD:
                continue
            give=key in YIELD
            node,priority=(YIELD if give else STOP)[key]
            turns=[m for m in moves if int(m['leg'])==leg and m['status']=='advance']
            if not turns or any(int(m['node'])!=node for m in turns) or not any(
                    by_id[abs(int(m['exit']))]['name']==priority for m in turns):
                raise ValueError('Recheck control and priority at '+key)
            junction=int(turns[0]['junction'])
            path=axis[int(start):int(start)+int(n)][::direction]
            width=half
            if revised and r['lanes']==1:
                # A shared drive's nominal section is not its stopping width.
                # Inspect the final sealed lane before its junction patch so
                # a corner radius never grants permission to block a turn.
                lane=geom[(tags[:,0]==k)&(tags[:,3]==1)]
                xy=vertices[np.unique(lane),:2]
                t=path[-1,4:6]*direction
                delta=xy-path[-1,1:3]
                station=-(delta@t)
                edge=delta[station<station.min()+.5]@np.array([-t[1],t[0]])
                width=min(3.15,max(half,float(edge.max())))
            eye=path[-36,1:3]
            # Keep support clear of the radiused mouth, shoulder and adjacent posts.
            for setback,margin in ((d,m) for d in range(7,17) for m in (2.35, 1.9, 2.95, 3.65)):
                p=path[-1-setback]
                t=direction*p[4:6]
                right=np.array([-t[1],t[0]])
                center=p[1:3]+right*(width+margin)
                if len(hard.query(sh.Point(center),predicate='dwithin',distance=.92)):
                    continue
                if any(np.linalg.norm(center-other)<4 for other in held):
                    continue
                break
            else:
                raise ValueError('No safe post at '+key)
            held.append(center)
            face=center-eye
            face/=np.linalg.norm(face)
            kind='YIELD' if give else 'STOP'
            records.append(kind+' '+' '.join(f'{v:.7f}' for v in [*center,*face,*eye]))
            report[leg]=dict(control=kind,priority=priority,post_m=round(float(p[0]-r['local_begin_m']),3),
                             east=float(center[0]),south=float(center[1]),line='unpainted')
            if r['surface'] not in ('Asphalt','Chip seal'):
                continue
            # At skewed intersections the right end of a transverse line can
            # otherwise extend into through traffic. Screen the full bar against
            # the surveyed travel corridors, including the width of the paint.
            shared=revised and r['lanes']==1
            left=.08 if shared else .20
            end=width-(.18 if shared else .34)
            for step in range(6,17):
                point=path[-1-step]
                t=direction*point[4:6]
                right=np.array([-t[1],t[0]])
                base=point[1:3]
                samples=base+np.linspace(left,end,12)[:,None]*right
                gap=min(float(np.linalg.norm(other[None,:,:]-samples[:,None,:],axis=2).min())-w-
                        (by_id[slot]['margin_m'] if by_id[slot]['lanes']==4 else 0.)
                        for slot,other,w in branches[node] if slot!=k)
                if gap>=1.68:
                    break
            else:
                raise ValueError('Unresolved crossing conflict at '+key)
            report[leg]['line_m']=round(float(point[0]-r['local_begin_m']),3)
            report[leg]['cross_clearance_m']=round(gap,3)
            def mark(x,y):
                return base+t*x+right*y
            if give:
                count=5
                step=(end-left)/count
                stripes=[sh.Polygon([mark(.20,c-.17),mark(.20,c+.17),mark(-.31,c)])
                         for c in left+(np.arange(count)+.5)*step]
            else:
                stripes=[sh.Polygon([mark(x,y) for x,y in ((-.21,left),(.21,left),(.21,end),(-.21,end))])]
                report[leg].update(span_m=round(end-left,3),depth_m=.42,approach_half_m=round(width,3))
            idx=np.flatnonzero(((tags[:,1]==junction)&(tags[:,3]==5) |
                               (tags[:,0]==k)&(tags[:,3]==1)) & np.isin(tags[:,2],[1,4]))
            xyz=vertices[geom[idx]]
            xyz=xyz[np.linalg.norm(xyz[:,0,:2]-base,axis=1)<22]
            receivers=sh.polygons(xyz[:,:,:2])
            for stripe in stripes:
                records.extend(drape(stripe,xyz,receivers))
            report[leg]['line']='five triangles' if give else 'bar'
    (yard/'RoadsControls.txt').write_text('\n'.join(records)+'\n',encoding='ascii')
    return report
