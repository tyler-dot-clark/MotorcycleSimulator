"""Roads 01. Run with QGIS Python on a private copy of a MapC02 Yard.

All coordinates and signed offsets below use the baked east/south frame.
Profiles are paint decisions in the fictional county, not posted traffic law.
MUTCD 11th ed. 3A, 3B, Table 3B-1; ALDOT striping layout details.
"""
import argparse
import json
from pathlib import Path
import sqlite3
import struct
import zlib

import numpy as np
from scipy.spatial import cKDTree


WORLD = Path('Saved/SaddleGap01/Flint County/World/Roads.gpkg')
FOOT = .3048
DASH, PERIOD = 10*FOOT, 40*FOOT
MIN_RUN = 400*FOOT
# A conservative 55 mph screening floor even where the GIS design speed
# is lower. No measured traffic speed data or regulatory limit is implied.
SIGHT = {55: 900, 60: 1000, 65: 1100, 70: 1200}
# Exceptions keyed to authored identity. Current local fork is outside graded_lines.
LOCAL = {'segment:fork': dict(kind='Farm access', surface='Gravel', lanes=1,
                               shoulder='None', margin_m=0., direction='Two-way', speed_mph=None)}
# Name-level variations affect weathering only. A rename cannot grant passing.
AGE = {'Old Landing Road': .63, 'Mill Creek Road': .78, 'Landing Road': .70}


def require(valid, reason):
    if not valid:
        raise ValueError(reason)


def guide(road):
    if (road['lanes']==4 and road['kind']=='State highway' and road['direction']=='Two-way'
            and road['surface']=='Asphalt' and road['width_m']>=12):
        return 'four lane'
    if (road['lanes'] != 2 or road['direction'] != 'Two-way' or
            road['surface'] not in ('Asphalt', 'Chip seal') or
            road['kind'] not in ('State highway', 'County road') or road['width_m'] < 5.8):
        return 'unmarked'
    if road['surface'] == 'Chip seal':
        return 'narrow seal'
    return 'highway' if road['kind'] == 'State highway' else 'county'


def runs(mask):
    return np.flatnonzero(np.diff(np.r_[False, mask, False])).reshape(-1, 2)


def permissions(points, station, half, blocked, speed):
    """Check each direction independently. Further than the paved envelope
    is unknown and thus disqualifying, even if a current field appears empty.
    Both rays must stay on the sealed path. A 20 cm reserve covers crossfall.
    """
    result = np.zeros(len(points)-1, dtype=bool)
    limit = next((ft*FOOT for mph, ft in SIGHT.items() if speed and speed <= mph), None)
    if not limit or half < 3.2:
        return result
    distance = abs(station[1]-station[0])
    n = int(np.ceil(limit/distance))
    if len(points) <= n:
        return result
    allowed = np.ones(len(points)-n, dtype=bool)
    start = points[:-n]
    ray = points[n:]-start
    # Compare against every actual metre section, not the road endpoint grade.
    for j in range(n+1):
        mid = points[j:j+len(start)]
        delta = start + ray*(j/n) - mid
        allowed &= (~blocked[j:j+len(start)] &
                    (delta[:, 2] > -3.5*FOOT+.20) &
                    ((delta[:, 0]**2+delta[:, 1]**2) < (half-.95)**2))
    result[:len(allowed)-1] = allowed[:-1] & allowed[1:]
    for a, b in runs(result):
        if abs(station[b]-station[a]) < MIN_RUN:
            result[a:b] = False
    return result


def daylight(x, y, left, right, blocked, half, speed):
    # Screen centre and both lane-centre chords. Deliberately withhold
    # uncertain recommendations near public intersections, decks and drives.
    allowed = []
    for step in (1, -1):
        mask = np.ones(len(x)-1, dtype=bool)
        for points in (x, (left+x)/2, (right+x)/2):
            mask &= permissions(points[::step], y[::step], half, blocked[::step], speed)[::step]
        for a, b in runs(mask):
            if y[b]-y[a] < MIN_RUN:
                mask[a:b] = False
        allowed.append(mask)
    return allowed


def paint(st, rows, mask, offset, width, ink, broken=False, receivers=None):
    """Cut at parent station dash boundaries before interpolating each quad.
    ESU increases to the right; A->B is forward. Normals must face upward.
    """
    ids = np.flatnonzero(mask)
    if not len(ids):
        return np.empty((0,13),dtype='<f4')
    s, t = st[ids], st[ids+1]
    if broken:
        require(np.all(t-s < PERIOD-DASH), 'Unexpected station density')
        mark = np.floor(s/PERIOD)*PERIOD
        mark = np.where(s >= mark+DASH, mark+PERIOD, mark)
        s, t = np.maximum(mark, s), np.minimum(mark+DASH, t)
        valid = (t-s) > .002
        ids, s, t = ids[valid], s[valid], t[valid]
    if receivers is not None:
        # At the crown runoff the two triangles of a half-section no
        # longer share one plane. Split the mid-lane stripe at the diagonal
        # and sample both receivers, whichever way it was triangulated.
        mid = (st[ids]+st[ids+1])*.5
        slope = rows[:,2 if offset>0 else 0,2]-rows[:,1,2]
        cut = (abs(np.diff(slope)[ids])>.0005)&(s+.004<mid)&(mid<t-.004)
        second = t[cut]
        t[cut] = mid[cut]
        ids,s,t = np.r_[ids,ids[cut]],np.r_[s,mid[cut]],np.r_[t,second]
    frac = lambda val: ((val-st[ids])/(st[ids+1]-st[ids]))[:, None]
    def point(lateral, u):
        curve = rows[:, 1] + abs(lateral)*(rows[:, 2 if lateral>0 else 0]-rows[:, 1])
        return curve[ids] + u*(curve[ids+1]-curve[ids])
    lo, hi = offset-width/2, offset+width/2
    p, q = frac(s), frac(t)
    tint = ink*(.91+.046*np.sin(s*.21)+.034*np.cos(s*1.93))
    corners = np.stack([point(lo,p),point(lo,q),point(hi,q),point(hi,p)],axis=1)
    if receivers is not None:
        tri = receivers[ids]
        edges = tri[:,:,1:]-tri[:,:,:1]
        delta = corners[:,None,:,:2]-tri[:,:,:1,:2]
        uv = delta@np.linalg.inv(edges[:,:,:,:2])
        depth = np.minimum(uv.min(axis=-1),1.-uv.sum(axis=-1))
        require(depth.max(axis=1).min()>-.001,'Missing divider support')
        z = (uv@edges[:,:,:,2:]).squeeze(-1)+tri[:,:,:1,2]
        corners[:,:,2] = np.take_along_axis(z,depth.argmax(axis=1,keepdims=True),axis=1)[:,0]
    return np.column_stack((corners.reshape(-1,12),tint)).astype('<f4')


def read(yard, gpkg):
    mapping=json.loads((yard/'ExpansionMapping.json').read_text())['roads']
    refs={val['slot']:val for val in mapping.values()}
    with sqlite3.connect(gpkg.resolve().as_uri()+'?mode=ro',uri=True) as db:
        db.row_factory=sqlite3.Row
        source={r['road_id']:dict(r) for r in db.execute(
            'SELECT road_id,kind,surface,width_m,lanes,shoulder,margin_m,direction,speed_mph FROM graded_lines')}
    roads=[]
    for line in (yard/'Roads.txt').read_text().splitlines():
        k,index,n,start,end,length,half,name=line.split(' ',7)
        key=refs[int(k)]
        parent=key['parent']
        data=dict(source[parent] if parent in source else LOCAL[parent])
        data.setdefault('width_m',float(half)*2)
        if 'lanes' in key or 'width_m' in key:
            require(key.get('lanes')==4 and data['lanes']==2 and
                    abs(key.get('width_m',0.)-2*data['width_m'])<.01,
                    'Unreviewed section override '+parent)
            data.update(lanes=key['lanes'],width_m=key['width_m'])
            require(guide(data)=='four lane','Invalid widened road '+parent)
        require(abs(data['width_m']-float(half)*2)<.01 and abs(float(start)-key['local_begin_m'])<.01
                and abs(float(length)-(key['parent_end_m']-key['parent_begin_m']))<.01, 'Stale road mapping '+k)
        roads.append((int(index), int(n), {**data,**key,'name':name}))
    require(len(roads)==len(refs),'Incomplete segment inventory')
    return roads


def generate(yard, gpkg=WORLD):
    yard=Path(yard)
    roads=read(yard,Path(gpkg))
    with (yard/'Surface.bin').open('rb') as f:
        magic,ns,nv,nf=struct.unpack('<8sIII',f.read(20))
        require(magic==b'SADDLE01','Unrecognized surface')
        axis=np.fromfile(f,'<f8',ns*6).reshape(-1,6)
        vertices=np.fromfile(f,'<f8',nv*3).reshape(-1,3)
        faces=np.fromfile(f,'<u4').reshape(nf,4)[:, :3]
    tags=np.fromfile(yard/'FaceInfo.bin','<u4').reshape(nf,4)
    addr=np.fromfile(yard/'Address.bin','<f8').reshape(nv,2)
    # Private entrances and apron boundaries are real faces, including those
    # cut into the earlier neighborhood. Only interrupt the affected edge.
    private=(tags[:,0]==0)&(tags[:,1]==0)&np.isin(tags[:,3],[2,6])
    drives=cKDTree(vertices[np.unique(faces[private]),:2])
    decks=[]
    for line in (yard/'Bridges.txt').read_text().splitlines():
        if line.startswith('W'):
            key,slot,a,b,*_=line.split()
            decks.append((int(slot),float(a),float(b)))
    lane=np.flatnonzero(tags[:,3]==1)
    blocks=[]
    coverage=[]
    for index,n,r in roads:
        k=r['slot']
        style=guide(r)
        entry=dict(r,style=style,quads=0,directions=[])
        coverage.append(entry)
        if style=='unmarked':
            entry['reason']='local, access, unsealed, narrow or one-way road'
            continue
        ax=axis[index:index+n]
        half=r['width_m']/2
        idx=lane[tags[lane,0]==k]
        require(len(idx) and np.all(np.isin(tags[idx,2],[1,4])), 'Invalid surface '+str(k))
        vid=np.unique(faces[idx])
        loc=np.interp(addr[vid,0],ax[:,0],np.arange(n))
        j=loc.round().astype(int)
        require(np.max(abs(loc-j))<.1,'Non-stationed pavement needs direct triangle clipping')
        # At each station, use real left, crown and right vertices, not
        # nominal axis elevations. Break across every missing longitudinal span.
        j0,j1=int(j.min()),int(j.max())
        grid=np.full((j1-j0+1,3),-1,dtype=int)
        grid[j-j0,1+np.rint(addr[vid,1]/half).astype(int)]=vid
        require((grid>=0).all() and len(vid)==grid.size,'Unresolved lane section '+str(k))
        rows=vertices[grid]
        four=style=='four lane'
        # Highway 60's flared western end follows a compound grade at
        # four-lane 155. Sample its solid stripes on the receiver triangles.
        flare = r['parent']=='FC-0026' and np.max(np.ptp(rows[:,:,2],axis=1))>=.001
        if not four and not flare:
            require(np.max(np.ptp(rows[:,:,2],axis=1))<.001,'Non-planar crown needs triangle cuts')
        stations=ax[j0:j1+1,0]-r['local_begin_m']+r['parent_begin_m']
        # Lane-only strips stop at the edge of the junction patch.
        strips=np.searchsorted(ax[:,0],addr[faces[idx],0].mean(axis=1))-1-j0
        spans=np.bincount(strips,minlength=len(rows)-1)
        require(np.all(spans==4),'Unresolved lane topology '+str(k))
        center=rows[:,1]
        gap=abs(stations[-1]-stations[0])
        near=np.minimum(stations-stations[0],stations[-1]-stations)
        blocked=near<38.
        for slot,a,b in decks:
            if slot==k:
                blocked |= (stations>a-30)&(stations<b+30)
        gaps=[]
        for edge in (0,2):
            d=drives.query(rows[:,edge,:2],distance_upper_bound=20.)[0]
            blocked |= d<18.
            gaps.append((d[:-1]<1.5)|(d[1:]<1.5))
        if four:
            # Each stripe stays on its own half of the crown. Preserve the
            # parent's dash phase through page boundaries and junction gaps.
            front=back=np.zeros(len(stations)-1,dtype=bool)
        else:
            front,back=daylight(center,stations,rows[:,0],rows[:,2],blocked,half,r['speed_mph'])
        first=len(blocks)
        width=.14 if four or style=='highway' else .105
        age=AGE.get(r['name'],.91 if four or style=='highway' else .57)
        for side,passed,other,hole in ((1,front,back,gaps[1]),(-1,back,front,gaps[0])):
            track=side*(width+.113)*.5/half
            cells=None
            if four or flare:
                arm=addr[faces[idx],1].mean(axis=1)*side>0
                require(np.all(np.bincount(strips[arm],minlength=len(spans))==2),'Missing highway half-section')
                cells=vertices[faces[idx[arm][np.argsort(strips[arm])]]].reshape(-1,2,3,3)
            receivers=cells if flare else None
            blocks.append(paint(stations,rows,~passed,track,width/half,-age,receivers=receivers))
            blocks.append(paint(stations,rows,passed&~other,track,width/half,-age,True,receivers))
            if four:
                blocks.append(paint(stations,rows,~passed,side*.5,width/half,age,True,cells))
            if style!='narrow seal':
                blocks.append(paint(stations,rows,~hole,side*(half-.21)/half,width/half,age,receivers=receivers))
            entry['directions'].append(dict(direction='forward' if side==1 else 'reverse',
                passing_parent_m=[[round(stations[a],3),round(stations[b],3)] for a,b in runs(passed)],
                edge_m=round(float(np.diff(stations)[~hole].sum()),2) if style!='narrow seal' else 0,
                withheld_m=round(float(np.diff(stations)[~passed].sum()),2)))
        blocks.append(paint(stations,rows,front&back,0,width/half,-age,True))
        data=np.vstack(blocks[first:])
        require(np.isfinite(data).all() and len(data),'Invalid paint strip')
        entry.update(quads=len(data), crc32=zlib.crc32(data),painted_span_m=round(float(gap),2))
    packed=np.vstack(blocks)
    with (yard/'RoadsPaint.bin').open('wb') as out:
        out.write(b'ROADS01P')
        packed.tofile(out)
    result=dict(roads=coverage,quads=len(packed),yellow=int((packed[:,12]<0).sum()),white=int((packed[:,12]>0).sum()))
    (yard/'PaintCoverage.json').write_text(json.dumps(result,indent=2,sort_keys=True)+'\n',encoding='utf8')
    return result


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('yard',type=Path)
    parser.add_argument('--gpkg',type=Path,default=WORLD)
    args=parser.parse_args()
    report=generate(args.yard,args.gpkg)
    print(len(report['roads']),'roads',report['yellow'],'yellow',report['white'],'white')
