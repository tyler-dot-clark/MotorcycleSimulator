"""Physical roadside directionals for a selected Map C bake. All positions in ESU metres."""
import csv
import json
import math
from pathlib import Path
import struct

import numpy as np
import shapely as sh
from scipy.spatial import cKDTree

LOOP = Path(__file__).resolve().parents[2]/'Saved/SaddleGap01/Overnight01/Brief/First-Loop'
# Supplementary local guidance keyed to *source* movements. The road name
# comes from the bake and the other exit must really lead to the named road.
VIA = {
    ('FC-0019R','FC-0020F'): 'Old Landing Rd',
    ('FC-0019R','FC-0018R'): 'Highway 155',
    ('FC-0069F','FC-0023F'): 'Church Ln',
    ('FC-0069F','FC-0005R'): 'Landing Rd',
    ('FC-0069F','FC-0006F'): 'Old Post Rd',
    ('FC-0023R','FC-0005R'): 'Landing Rd',
    ('FC-0023R','FC-0006F'): 'Old Post Rd',
    ('FC-0024R','FC-0067R'): 'Highway 155',
    ('FC-0073R','FC-0066R'): 'Highway 155',
    ('FC-0066F','FC-0067F'): 'Church Ln',
    ('FC-0006R','FC-0005R'): 'Landing Rd',
    ('FC-0068R','FC-0020R'): 'Workshop Dr',
    ('FC-0068R','FC-0061F'): 'Canoe Approach',
    ('FC-0024F','FC-0073R'): 'Mill Creek Rd',
    ('FC-0074F','FC-0025R'): 'Church Ln',
}
# Name the next *connected* corridor when the rider cannot see it yet.
# No more boards on the ridge itself. The two through joins change name.
CIRCUIT_VIA = {
    ('FC-0067F','FC-0025F'): 'Saddle Gap Rd',
    ('FC-0025F','FC-0071F'): 'Saddle Gap Rd',
    ('FC-0079F','FC-0163R'): 'Laurel Branch Rd',
    ('FC-0163R','FC-0028R'): 'Highway 60',
    ('FC-0028R','FC-0027R'): 'Highway 155',
    ('FC-0026R','FC-0004F'): 'Landing Rd',
    ('FC-0004F','FC-0018F'): 'Workshop Dr',
    ('FC-0018R','FC-0004R'): 'Highway 60',
    ('FC-0004R','FC-0026F'): 'Laurel Branch Rd',
    ('FC-0027F','FC-0028F'): 'Shelter Rd',
    ('FC-0028F','FC-0163F'): 'Saddle Gap Rd',
    ('FC-0079R','FC-0072R'): 'Church Ln',
}
PLACE = {'FC-0024F': 'Church Ln / First Baptist', 'FC-0019F': 'Workshop Dr / Motor Works', 'FC-0022F': 'Canoe Landing', 'FC-0063F': 'Canoe Landing'}


def short(name):
    return name.replace(' Road',' Rd').replace(' Lane',' Ln').replace(' Drive',' Dr')


def arrow(a, b):
    # +Y is south, hence positive cross product is a rider's RIGHT.
    angle = math.degrees(math.atan2(a[0]*b[1]-a[1]*b[0], a @ b))
    return 'S' if abs(angle)<29 else ('L' if angle<0 else 'R')


def survey(yard, loop):
    def rows(name):
        with (loop/(name+'.csv')).open(encoding='utf-8-sig', newline='') as src:
            return list(csv.DictReader(src))
    def table(name):
        return [line.split() for line in (yard/(name+'.txt')).read_text().splitlines() if line.strip()]
    directions = {r['leg'] for r in rows('directions')}
    moves = {(int(r['node'][1:]),r['incoming'],r['outgoing']) for r in rows('movements')}
    mapping = {m['slot']:m for m in json.loads((yard/'ExpansionMapping.json').read_text())['roads'].values()}
    via = {**VIA, **CIRCUIT_VIA} if 78 in mapping else VIA
    ends = {int(k):tuple(map(int,rest)) for k,*rest in table('Ends')}
    closures = np.array([r[:2] for r in table('Closures')],float).reshape(-1,2)
    with (yard/'Surface.bin').open('rb') as f:
        magic,ns,nv,nf=struct.unpack('<8sIII', f.read(20))
        if magic!=b'SADDLE01':
            raise ValueError('Unexpected Map C surface')
        axis=np.fromfile(f,'<f8',ns*6).reshape(-1,6)
        vertices=np.fromfile(f,'<f8',nv*3).reshape(-1,3)
        geom=np.fromfile(f,'<u4',nf*4).reshape(-1,4)
    role=np.fromfile(yard/'FaceInfo.bin','<u4').reshape(nf,4)[:,3]
    # Hard pavement, shoulders, junctions and yards. APPROACH soil outside the
    # shoulder is allowed, but the supports may not obstruct parking or drives.
    pavement=sh.STRtree(sh.polygons(vertices[geom[np.isin(role,[1,2,5,6]),:3],:2]))
    entrances=[]
    for apron in json.loads((yard/'Access.json').read_text())['aprons'].values():
        if 'gate' in apron and 'junction' in apron:
            entrances.append(sh.LineString(np.array([apron['gate'],apron['junction']])*[1,-1]).buffer(4.5))
    homes=[sh.Point(float(x),float(y)).buffer(math.hypot(float(w),float(h))/2+1)
           for x,y,_,_,_,w,h in table('Parish')]
    reserved=sh.STRtree(entrances+homes)
    woods=np.fromfile(yard/'Woods.bin',dtype='6f4,4u1',offset=12)
    trees=cKDTree(woods['f0'][(woods['f1'][:,0]<32)|(woods['f0'][:,2]>1.4),:2])
    roads={}
    closed=set()
    for code,start,count,_,_,_,half,*name in table('Roads'):
        k=int(code)
        for sign,suffix in [(1,'F'),(-1,'R')]:
            leg=mapping[k]['parent']+suffix
            if leg not in directions and mapping[k]['parent']!='segment:fork':
                continue
            path=axis[int(start):int(start)+int(count)][::sign]
            a,b,j,l=ends[k]
            if sign<0:
                a,b,j,l=b,a,l,j
            roads[sign*k]=(leg,a,b,l,' '.join(name),path,float(half))
            if len(closures) and np.min(np.linalg.norm(closures-path[-1,1:3],axis=1))<15:
                closed.add(sign*k)
    exits={}
    for i,(key,_,end,patch,*_) in roads.items():
        if not patch:
            continue
        exits[i]=[o for o,(other,start,*_) in roads.items() if start==end and o!=-i
                  and ((end,key,other) in moves or (key==other and key in ('FC-0062F','FC-0062R'))
                       or 'segment:fork' in (key[:-1],other[:-1]))]
    def leads_to(leg,name):
        seen=set()
        while leg not in seen:
            seen.add(leg)
            options=[x for x in exits.get(leg,[]) if x not in closed]
            if any(short(roads[x][4])==name for x in options):
                return True
            leg=next((x for x in options if roads[x][4]==roads[leg][4]),None)
            if leg is None:
                return False
        return False
    signs=[]
    coverage=[]
    for i,arms in sorted(exits.items()):
        key,_,node,patch,name,path,half=roads[i]
        # Sight along the outside right lane of a four-lane road. On a
        # bend use the local sight-point tangent, not the panel tangent.
        four=mapping[abs(i)].get('lanes')==4
        def view(index, across):
            if not four:
                return path[index,1:3]+across*half*.4
            tx,ty=path[index,4:6]*np.sign(i)
            return path[index,1:3]+np.array([-ty,tx])*half*.75
        forward=path[-1,4:6]*np.sign(i)
        record=dict(approach=mapping[abs(i)]['key'],leg=i,road=name,node=node,junction=patch,
                    blocked=' '.join(str(x) for x in arms if x in closed))
        lines=[]
        for o in arms:
            if o in closed:
                continue
            out,_,_,_,dest,op,_=roads[o]
            label=short(dest)
            supplement=via.get((key,out))
            if supplement and leads_to(o,supplement):
                label=('Hwy 155' if dest=='Highway 155' else label)+' / '+supplement
            if out in PLACE:
                label=PLACE[out]
            turn=arrow(forward,op[0,4:6]*np.sign(o))
            lines.append((turn,label,o))
        # Return arms from closed stubs still get directions, never advertise
        # an outbound closure. Use an identifying blade at non-decisions.
        if not lines or (len(lines)==1 and roads[lines[0][2]][4]==name):
            sides=[short(roads[o][4]) for o in arms if o in closed and roads[o][4]!=name]
            if not sides:
                coverage.append(dict(record,status='through or terminal',legend='',station_m='',parent_m=''))
                continue
            lines=[('N',sides[0],0)]
        if len(lines)>3:
            raise ValueError(f'Inspect complex junction {patch}')
        lines.sort(key=lambda x:'SLRN'.index(x[0]))
        blade=lines[0][0]=='N'
        letter=.25 if blade else (.35 if half>=3.5 else .31)
        width=max(2.0, max(len(x[1]) for x in lines)*letter*.60+(.26 if blade else .81))
        if width>4.35:
            letter*=(4.35-.81)/(width-.81)
            width=4.35
        setback=16 if blade else (65 if half>=3.5 else 50 if half>=3. else 33)
        # Reviewed church frontage. Keep the steeple and the public turn-in
        # in view, with the onward choice visible before arriving at the lot.
        if key == 'FC-0024F':
            setback=63
        # Optimize the 30 m view to the panel and edge separation. No
        # vegetation edits needed to move a post through an existing trunk.
        # After entry to a two-way highway, reassure the rider on each
        # carriageway well beyond the advance panels and intersection.
        if name=='Highway 155' and len(path)>480:
            for n in range(143,260,4):
                ref=path[n]
                vector=np.sign(i)*ref[4:6]
                across=np.array([-vector[1],vector[0]])
                at=ref[1:3]+across*(half+3.85)
                start=view(n-30,across)
                normal=at-start
                normal/=np.linalg.norm(normal)
                if normal@vector<.92 or trees.query(at)[0]<1.65:
                    continue
                blade_span=sh.LineString([at-1.27*across,at+1.27*across])
                if len(pavement.query(blade_span,predicate='dwithin',distance=.38)) or len(reserved.query(blade_span,predicate='intersects')):
                    continue
                s=ref[0]-mapping[abs(i)]['local_begin_m']
                signs.append(([*at,ref[3],*normal,2.54,.30,*start],[('N',name,0)]))
                coverage.append(dict(record,status='reassurance',station_m=round(s,3),
                                     parent_m=round(s+mapping[abs(i)]['parent_begin_m'],3),
                                     legend=name,arrow='N',exit=0,east=round(at[0],3),south=round(at[1],3)))
                break
        options=[]
        for delta in [0,4,-4,8,-8,12,-12,17,-17,23,28,33,-23,-28]:
            d=setback+delta
            if d<12 or d+38>=len(path):
                continue
            p=path[-d-1]
            along=np.sign(i)*p[4:6]
            r=np.array([-along[1],along[0]])
            eye=view(-d-31,r)
            center=p[1:3]+r*(half+width*.5+(2.45 if half>=3.5 else 1.68))
            tangent=center-eye
            tangent/=np.linalg.norm(tangent)
            if tangent @ along < .81:
                continue
            side=np.array([-tangent[1],tangent[0]])*width*.5
            panel=sh.LineString([center-side,center+side])
            if len(pavement.query(panel,predicate='dwithin',distance=.38)) or len(reserved.query(panel,predicate='intersects')):
                continue
            if any(np.linalg.norm(center-other[:2])<8. for other,_ in signs):
                continue
            corridor=np.linspace(eye,center,19)
            dist=trees.query(corridor)[0]
            score=abs(delta)*.1+2*np.sum(np.maximum(0,2-dist))
            options.append((score,p,center,tangent,eye))
        if not options:
            raise ValueError(f'No clear sign position for leg {i} at junction {patch}')
        _,p,center,tangent,eye=min(options,key=lambda e:e[0])
        pos=[*center,p[3],*tangent,width,letter,*eye]
        signs.append((pos,lines))
        local=p[0]-mapping[abs(i)]['local_begin_m']
        parent=local+mapping[abs(i)]['parent_begin_m']
        for turn,label,to in lines:
            coverage.append(dict(record,status='identity only' if blade else 'advance',
                                 station_m=round(local,3),parent_m=round(parent,3),legend=label,
                                 arrow=turn,exit=to,east=round(center[0],3),south=round(center[1],3)))
    return signs,coverage


def generate(yard,loop=LOOP):
    yard=Path(yard)
    signs,coverage=survey(yard,Path(loop))
    with (yard/'RoadsSigns.txt').open('w',encoding='ascii',newline='\n') as dest:
        for pos,lines in signs:
            dest.write(' '.join(f'{v:.7f}' for v in pos)+'|'+'|'.join(t+label for t,label,_ in lines)+'\n')
    with (yard/'RoadsSigns.csv').open('w',encoding='utf-8',newline='') as dest:
        writer=csv.DictWriter(dest,fieldnames=list(dict.fromkeys(k for row in coverage for k in row)))
        writer.writeheader()
        writer.writerows(coverage)
    return dict(boards=len(signs),legends=sum(len(rows) for _,rows in signs),approaches=len({row['leg'] for row in coverage}))
