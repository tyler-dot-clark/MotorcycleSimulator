"""Exercise the exported bake with independent addresses and pavement comparisons."""
from pathlib import Path
import argparse
import hashlib
import json
import struct

import numpy as np
import pilot
import places
from pilot import check, r


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def manifest(path):
    return {f.name:digest(f) for f in path.iterdir() if f.is_file()}


def rejected(fn,*args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError(f'Accepted invalid {fn.__name__}: {args}')


def identities():
    book=[(3,1,'segment:a'),(255,255,'segment:b'),(2,256,'segment:c'),(1,257,'segment:d')]
    check(pilot.codebook(book)==pilot.codebook(reversed(book)), 'order')
    for slot in (0,-1,1,256,257,True):
        rejected(pilot.codebook,book+[(slot,42,'segment:new')])
    for source in (0,-1,1,255,256,257,2**32-1,2**32,True):
        rejected(pilot.codebook,book+[(4,source,'segment:new')])
    for label in ('segment:d','place:a'):
        rejected(pilot.codebook,book+[(4,42,label)])
    edges=[[19,24,25,22,0],[63,29,68,26,0]]
    pads=[[19],[63]]
    original=pilot.attachments(edges,pads)
    check(original==pilot.attachments(edges[::-1],pads[::-1]),'place order')
    rejected(pilot.attachments,edges[:1],pads)
    rejected(pilot.attachments,edges+[[99,25,901,0,0]],pads)
    rejected(pilot.attachments,edges,pads+pads[:1])
    rejected(pilot.attachments,edges,pads,{'place:a':25,'place:b':25})


def read(path):
    with (path/'Surface.bin').open('rb') as f:
        magic,na,nv,nf=struct.unpack('<8sIII',f.read(20))
        check(magic==b'SADDLE01','header')
        a=np.fromfile(f,'<f8',na*6).reshape(-1,6)
        v=np.fromfile(f,'<f8',nv*3).reshape(-1,3)
        faces=np.fromfile(f,'<u4',nf*4).reshape(-1,4)[:,:3]
        check(not f.read(),'length')
    tags=np.fromfile(path/'FaceInfo.bin','<u4').reshape(nf,4)
    addr=np.fromfile(path/'Address.bin','<f8').reshape(nv,2)
    roads={}
    for row in (path/'Roads.txt').read_text().splitlines():
        k,i,n=map(int,row.split()[:3])
        axis=a[i:i+n]
        roads[k]=axis
        station=addr[faces[(tags[:,0]==k)&(tags[:,3]==r.LANE)],0]
        check(station.min()>=axis[0,0]-.001 and station.max()<=axis[-1,0]+.001,f'station outside {k}')
    check(set(tags[:,0])==set(roads)|{0},'unknown slot')
    return roads,v,faces,tags


def fitted(package,folder,case):
    paths=pilot.tracks(pilot.access.read(package,case))
    probes=[]
    for key,xy,half in paths:
        # Include exact link ends and a pair of wheel-sized offset corridors.
        tangent=pilot.axis_for(xy,np.zeros(len(xy)))[:,4:]
        side=tangent[:,::-1]*[-1,1]
        probes.append(np.array([xy+side*d for d in (0.,half-.35,.35-half)]))
    heights=places._sample(folder/'Surface.bin',np.vstack([p.reshape(-1,2) for p in probes]))
    rows={}
    for q,(key,xy,half) in zip(probes,paths):
        size=3*len(xy)
        z,heights=heights[:size].reshape(3,-1),heights[size:]
        slope=np.diff(z[0])/np.linalg.norm(np.diff(xy,axis=0),axis=1)
        grade=np.abs(slope)
        delta=np.abs(np.diff(slope))
        across=abs(z[1]-z[2])/(2*half-.70)
        rows[key]=[round(float(100*g),3) for g in (grade.max(),across.max(),delta.max())]
        check(grade.max()<.12 and across.max()<.08 and delta.max()<.10,f'check fitted profile {key}: {rows[key]}')
    return rows


def validate(package,control,path,case):
    current=manifest(path)
    summary=json.loads((path/'Surface.json').read_text())
    check(summary['case']==case and summary['version']==2,'wrong bake')
    check(summary['sha256']=={k:v for k,v in current.items() if k!='Surface.json'},'manifest')
    old,ov,of,ot=read(control)
    roads,v,f,tags=read(path)
    for k,axis in old.items():
        actual=roads[k]
        if k==62:
            actual=np.vstack([actual,roads[pilot.EAST][1:]])
        check(np.array_equal(actual[:,1:],axis[:,1:]),f'changed axis {k}')
    def pavement(points,faces,info):
        keep=(info[:,3]==r.LANE)|(info[:,3]==r.PATCH)|(info[:,3]==r.YARD)
        if info is tags:
            keep&=(info[:,0]!=pilot.LANE)&~((info[:,1]==pilot.PATCH)&(info[:,2]==2))
        return points[faces[keep]]
    original=pavement(ov,of,ot)
    same=pavement(v,f,tags)
    check(np.array_equal(original,same),'legacy top changed')
    for name in ('Pads','Closures','River','Banks','Rails'):
        check(current[name+'.txt']==digest(control/(name+'.txt')),name)
    ids=(tags[:,3]==r.SHOULDER)&(tags[:,0]==0)&(tags[:,2]==2)
    check(ids.sum()>500 and len(roads)==len(old)+2,'private tags / public graph')
    for row,span in zip((path/'FarmSites.txt').read_text().splitlines(),[(14,17),(12,21),(11,22)]):
        _,x,y,z,*_=map(float,row.split())
        inside=(abs(v[:,0]-x)<=span[0]/2)&(abs(v[:,1]-y)<=span[1]/2)
        check(abs(v[inside,2]-z).max()<.025,'footing')
    return dict(original_faces=len(same),tops=hashlib.sha256(same.tobytes()).hexdigest(),
                private_faces=int(ids.sum()),grade_crossfall_change_pct=fitted(package,path,case))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('package','control','proposal','revision','repeat','shuffle','wide'):
        parser.add_argument(name,type=Path)
    a=parser.parse_args()
    identities()
    base=manifest(a.revision)
    check(base==manifest(a.repeat)==manifest(a.shuffle),'nondeterministic bake')
    check({k for k,v in manifest(a.wide).items() if v!=base[k]}=={'SegmentKeys.txt','Surface.json'},'fixture drift')
    keys=[(int(k),int(i),name) for k,i,name in (l.split() for l in (a.wide/'SegmentKeys.txt').read_text().splitlines())]
    check({1,255,256,257}<={v[0] for v in pilot.codebook(keys).values()},'wide identities missing')
    for key in ('PlaceKeys.txt','SegmentKeys.txt','FieldRows.txt','Ends.txt'):
        check(base[key]==digest(a.proposal/key),key)
    print(json.dumps({k:validate(a.package,a.control,getattr(a,k),k) for k in ('proposal','revision')},indent=2))


if __name__=='__main__':
    main()
