"""QGIS Python. Independently verify the emitted panels and ledger for each candidate Yard.

Pass Post3/Yard and Ridge3/Yard as arguments. No files are written.
"""
from collections import Counter
import csv
import json
from pathlib import Path
import struct
import sys

import numpy as np

from roads01_signs import LOOP, survey


def require(ok, msg):
    if not ok:
        raise ValueError(msg)


def rows(path):
    with path.open(encoding='utf-8-sig', newline='') as src:
        return list(csv.DictReader(src))


def verify(yard):
    data=rows(yard/'RoadsSigns.csv')
    keys={row['slot']:row['parent'] for row in json.loads((yard/'ExpansionMapping.json').read_text())['roads'].values()}
    directions={row['leg'] for row in rows(LOOP/'directions.csv')}
    turns={(m['incoming'],m['outgoing'],int(m['node'][1:])) for m in rows(LOOP/'movements.csv')}
    with (yard/'Surface.bin').open('rb') as f:
        _,count,_,_=struct.unpack('<8sIII',f.read(20))
        axis=np.fromfile(f,'<f8',6*count).reshape(-1,6)

    def leg(i):
        return keys[abs(i)]+('F' if i>0 else 'R')

    axes={}
    for row in (yard/'Roads.txt').read_text().splitlines():
        i,offset,n=map(int,row.split()[:3])
        axes[i]=axis[offset:offset+n]
        axes[-i]=axes[i][::-1]
    required=set()
    nodes={}
    for row in (yard/'Ends.txt').read_text().splitlines():
        i,a,b,j,k=map(int,row.split())
        for inbound,node,patch in [(i,b,k),(-i,a,j)]:
            nodes[inbound]=node
            if patch and (leg(inbound) in directions or keys[i]=='segment:fork'):
                required.add(inbound)
    require({int(r['leg']) for r in data}==required,'Missing approach')
    panels=Counter()
    decisions={}
    for record in data:
        i=int(record['leg'])
        if record['status']=='through or terminal':
            continue
        x,y=float(record['east']),float(record['south'])
        mark=record['arrow']
        panels[(x,y,mark+record['legend'])]+=1
        if mark=='N':
            require(record['exit']=='0','Arrow into inactive road')
            continue
        o=int(record['exit'])
        node=nodes[i]
        require((i,o) not in decisions and nodes[-o]==node,'Repeat or disconnected movement')
        require((leg(i),leg(o),node) in turns or node==9001,'Illegal turn')
        decisions[i,o]=mark
        a,b=axes[i][-1,4:6]*np.sign(i),axes[o][0,4:6]*np.sign(o)
        delta=(np.degrees(np.arctan2(b[1],b[0])-np.arctan2(a[1],a[0]))+180)%360-180
        require(mark==('S' if abs(delta)<29 else 'R' if delta>0 else 'L'),'Turn arrow mismatch')
        for close in (yard/'Closures.txt').read_text().splitlines():
            require(np.linalg.norm(axes[o][-1,1:3]-np.array(close.split()[:2],float))>14,'Closed exit')
    # Owner's outbound, church and highway return. No hand-generated arrows.
    for i,o,mark in [(-19,20,'L'),(20,68,'L'),(69,-5,'L'),(69,23,'S'),(67,24,'R'),
                     (24,-169,'S'),(-165,-6,'R'),(-6,-5,'S'),(-5,18,'L'),(18,19,'L')]:
        require(decisions.get((i,o))==mark,f'Unmarked choice {i}->{o}')
    require(not any(-171 in move for move in decisions),'Marquee reverse indicated')
    if 78 in keys:
        # Includes the east and west junctions at each end of the gravel,
        # both turns between highways and the reverse approach from home.
        legends={(int(r['leg']),int(r['exit'])): r['legend'] for r in data if r['status']=='advance'}
        for pair,name in [((67,25),'Saddle Gap Rd'),((25,71),'Saddle Gap Rd'),
                          ((72,79),'Saddle Gap Rd'),((79,-163),'Laurel Branch Rd'),
                          ((-163,-28),'Highway 60'),((-28,-27),'Highway 155'),
                          ((-26,4),'Landing Rd'),((4,18),'Workshop Dr'),
                          ((-18,-4),'Highway 60'),((-4,26),'Laurel Branch Rd'),
                          ((27,28),'Shelter Rd'),((28,163),'Saddle Gap Rd'),
                          ((163,-79),'Saddle Gap Rd'),((-79,-72),'Church Ln')]:
            require(name in legends.get(pair,''),f'Missing connected guidance for {pair}')
    boards=[]
    for row in (yard/'RoadsSigns.txt').read_text().splitlines():
        position,*labels=row.split('|')
        x,y,_,u,v,width,font,ex,ey=map(float,position.split())
        require(abs((x-ex)*v-(y-ey)*u)<.0001 and (x-ex)*u+(y-ey)*v>12,'Facing away from rider')
        require(len(labels) in (1,2,3),'Unreadable assembly')
        require(1.8<=width<=4.4 and .12<font<=.4 and np.hypot(x-ex,y-ey)<50,'Outside runtime panel limits')
        require(all(np.hypot(x-a,y-b)>7 for a,b in boards),'Overlapping signs')
        boards.append((x,y))
        for label in labels:
            require(width>=font*.60*(len(label)-1)+(.21 if label[0]=='N' else .79),'Text overflow')
            panels[round(x,3),round(y,3),label]-=1
    require(not any(panels.values()),'Missing, extra or masked label')
    return len(required),len(boards),len(decisions)


def edit_check(yard,baseline):
    # Simulate a source name revision after the approved map bake, in memory.
    # Both blades should update, with no new positions or distant churn.
    class Renamed:
        def read_text(self):
            return (yard/'Roads.txt').read_text().replace('Blue Heron Lane','Gray Heron Lane')

    class EditedYard:
        def __truediv__(self,filename):
            return Renamed() if filename=='Roads.txt' else yard/filename

    changed,_=survey(EditedYard(),LOOP)
    require(len(changed)==len(baseline),'Road name edit changed sign count')
    count=0
    for (pos,legends),(newpos,newlegends) in zip(baseline,changed):
        require(pos==newpos,'Road name edit moved a panel')
        expected=[(d,name.replace('Blue Heron Ln','Gray Heron Ln'),o) for d,name,o in legends]
        require(expected==newlegends,'Road name edit affected another road')
        count+=legends!=newlegends
    require(count==2,'Road name edit must reach both approach blades')


def regenerate(yard):
    signs,coverage=survey(yard,LOOP)
    before=(yard/'RoadsSigns.txt').read_text().splitlines()
    regenerated=[' '.join(f'{v:.7f}' for v in pos)+'|'+'|'.join(t+name for t,name,_ in labels)
                 for pos,labels in signs]
    require(before==regenerated,'Sign regeneration changed')
    require(len(coverage)==len(rows(yard/'RoadsSigns.csv')),'Coverage count changed')
    edit_check(yard,signs)


if __name__=='__main__':
    if len(sys.argv)<2:
        raise SystemExit('Supply one or more candidate Yard directories')
    for folder in sys.argv[1:]:
        path=Path(folder)
        print(path, 'approaches boards movements', *verify(path))
        regenerate(path)
