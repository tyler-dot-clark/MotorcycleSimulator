"""Compare a raw road district and its widened counterpart with QGIS Python."""
import argparse
from pathlib import Path
import json
import zlib

import numpy as np
import expansion_boundary as src
import expansion_pages as pages
from expansion02_test import bridge_clearance
from region import check
from living_highway import highway_slots


def compare(a, b):
    control = a/'Yard'
    yard = b/'Yard'
    for row in src.rows(yard,'ExpansionInputs'):
        path = (b if row[0]=='Landing.bin' else yard)/row[0]
        check(zlib.crc32(path.read_bytes())==int(row[1]),'input '+row[0])
    for cell,n,size,digest in src.rows(yard,'Expansion'):
        raw=(yard/f'Expansion-{cell}.bin').read_bytes()
        check(len(raw)==int(size)==16+128*int(n) and zlib.crc32(raw)==int(digest),'page '+cell)
    topo = json.loads((yard/'ExpansionMapping.json').read_text())['roads']
    old = {str(k):v for k,v in pages.identities(control,pages.NETWORK)['roads'].items()}
    roads = {int(r[0]):r for r in src.rows(yard,'Roads')}
    circuit=78 in roads
    check(set(old)==set(topo) and len(old)==(46 if circuit else 37),'network size')
    northern = [75] if circuit else []
    names={f'FC-{k:04d}' for k in northern+[4,5,6,164]}
    check(highway_slots({'roads': old}, roads)==northern+[4,5,6,164], '155 corridor order')
    # Splitting a parent into an earlier and later slot must not reorder the route.
    split = dict(old)
    host = next(v for v in old.values() if v['slot']==5)
    split['early'] = dict(host,slot=501,parent_end_m=100.)
    split[next(k for k,v in old.items() if v is host)] = dict(host,parent_begin_m=100.)
    check(highway_slots({'roads': split},{**roads,501:roads[5]})==northern+[4,501,5,6,164], 'split order')
    total = 0.
    for k,item in topo.items():
        expect = dict(old[k])
        road = roads[item['slot']]
        if item['parent'] in names:
            expect.update(lanes=4,width_m=14.2)
            check(float(road[6])==7.1 and ' '.join(road[7:])=='Highway 155','width')
            total += float(road[5])
        check(item==expect,'identity '+k)
    check(total>5000,'incomplete corridor')
    print('corridor m',total)
    for name in ('Ends.txt','SegmentKeys.txt'):
        check((control/name).read_bytes()==(yard/name).read_bytes(),'changed '+name)
    # The generator stamps Surface and FaceInfo CRCs into the unchanged Landing skin.
    skins=[]
    for root in (a,b):
        data=(root/'Landing.bin').read_bytes()
        check(int.from_bytes(data[12:16],'little')==zlib.crc32((root/'Yard/FaceInfo.bin').read_bytes()),'skin binding')
        check(int.from_bytes(data[8:12],'little')==zlib.crc32((root/'Yard/Surface.bin').read_bytes()),'skin source')
        skins.append(data[:8]+data[16:])
    check(skins[0]==skins[1],'skin geometry changed')
    A = src.load(control)
    B = src.load(yard)
    check(np.array_equal(A[0],B[0]),'axis or grade changed')
    headers=[row for row in src.rows(yard,'Culverts') if row[0].startswith('W')]
    check([h[0] for h in headers]==(['W15','W20','W19','W03'] if circuit else ['W15']),'culverts')
    count=sum(int(h[-1]) for h in headers)
    check(int(headers[0][-2])+count==len(B[2]) and
          np.array_equal(A[2][-count:],B[2][-count:]),'culvert bed ownership')
    print(bridge_clearance(yard,B))
    # Count the actual triangles claiming each new corner. A return
    # missing from the contact mesh must fail even if visible in paint.
    record=json.loads((yard/'Surface.json').read_text())['returns']
    check(record['22']['arcs']==4 and record['22']['added_m2']>18,'Workshop wedge')
    def areas(mesh,original=False):
        _,v,f,t,_=mesh
        use=t[:,3]==5
        # The original junction also widens with its arms. Measure only
        # the new return faces, using persistent pre-split patch indices.
        if original:
            prev=np.flatnonzero(A[3][:,3]==5)
            check(np.array_equal(t[prev],A[3][prev]) and np.array_equal(f[prev],A[2][prev]),'junction identity')
            use[:]=False
            use[prev]=True
        p,q,r=v[f[use]].transpose(1,0,2)
        n=np.cross(q-p,r-p)
        check((n[:,2]>0).all(),'inverted patch')
        return np.bincount(t[use,1],n[:,2]/2)
    delta=areas(B)-areas(B,original=True)
    for key,info in record.items():
        check(abs(delta[int(key)]-info.get('added_m2',0.))<.001 and
              abs(info.get('excluded_m2',0.))<.001,'incomplete corner '+key)
    print('returns',sum(i.get('arcs',0) for i in record.values()),delta.sum())
    for source, data, half in [(control,A,3.55),(yard,B,7.1)]:
        axis,v,f,t,addr = data
        # Inspect actual signed edge offsets, surface identity and
        # crossfall. No use of the configured width to select faces.
        stations=[(4,85),(5,20),(5,480),(5,1560),(5,2473),(5,2502),(5,3550),(6,210),(164,90)]
        if circuit:
            stations += [(75,100),(4,675),(4,696),(4,717),(4,2649),(4,3290),(78,1983)]
        for k,st in stations:
            row=roads[k]
            faces=np.flatnonzero((t[:,0]==k)&np.isin(t[:,3],[1,2]))
            s=float(row[3])+st
            near=faces[np.abs(addr[f[faces,0],0]-s)<2.]
            check(len(near)>0,'missing cross section')
            radius=3.55 if k==78 else half
            for role,width in [(1,radius),(2,radius+1.55)]:
                sel=near[t[near,3]==role]
                off=addr[np.unique(f[sel]),1]
                check(len(sel) and np.all(t[sel,2]==1),'unsealed '+str((k,st,role)))
                check(max(abs(off.min()+width),abs(off.max()-width))<.01,'edge '+str((k,st,role,off)))
            verts=np.unique(f[near])
            section=addr[verts]
            station=section[np.argmin(np.abs(section[:,0]-s)),0]
            at=np.abs(section[:,0]-station)<.01
            if np.any(at):
                print(k,st,'offset / z',np.round(np.c_[section[at,1],v[verts[at],2]],4).tolist())
    def spans(path):
        lines=src.rows(path,'Bridges')
        result={}
        n=0
        while n<len(lines):
            key=lines[n][0]
            counts=list(map(int,lines[n][4:]))
            end=n+1+sum(counts)
            check(key not in result and end<=len(lines),'Duplicate or missing span')
            result[key]=lines[n:end]
            n=end
        return result
    before,after=spans(control),spans(yard)
    check(before.keys()==after.keys(),'Lost bridge')
    for key in before:
        if key not in ('W02','W04'):
            check(before[key]==after[key],key+' changed')
            continue
        for lines,width in [(before[key],11.06),(after[key],18.16)]:
            pairs=np.array(lines[1:1+int(lines[0][4])],float)
            check(np.max(abs(np.linalg.norm(pairs[:,:2]-pairs[:,3:5],axis=1)-width))<.01,key+' span width')
    print('OK')

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('control',type=Path)
    ap.add_argument('candidate',type=Path)
    args=ap.parse_args()
    compare(args.control,args.candidate)
