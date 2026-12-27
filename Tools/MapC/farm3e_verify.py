"""Audit native rider captures and the paired 120 Hz on-bike evidence.
Run from project root after the private Farm 3E runs. Requires NumPy and Pillow.
"""
import hashlib
import json
import re
import struct
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path("Saved/Land11/Yard07")
OUT = Path("Saved/FlintCounty3E")
RUNS = Path("Saved/SaddleGap01/Runs")


def run(tag):
    tag={"BarnB":"Barn2B","RideB":"Ride2B"}.get(tag,tag)
    folder, = RUNS.glob("*-FC3Rev"+tag)
    return folder


def evidence(tag):
    text=(run(tag)/'run.log').read_text(errors='replace',encoding='utf-8-sig')
    if 'FireTowerTest PASSED' not in text or 'Log file closed' not in text:
        raise ValueError("Incomplete run "+tag)
    return text


def mesh():
    with (ROOT/"Surface.bin").open("rb") as f:
        _,na,nv,nf=struct.unpack("<8sIII",f.read(20))
        axis=np.fromfile(f,"<f8",na*6).reshape(na,6)
        xyz=np.fromfile(f,"<f8",nv*3).reshape(nv,3)
        faces=np.fromfile(f,"<u4",nf*4).reshape(nf,4)
    tags=np.fromfile(ROOT/"FaceInfo.bin","<u4").reshape(nf,4)
    return axis,xyz,faces,tags


def seam():
    _,xyz,faces,tags=mesh()
    edges={}
    targets=[]
    for i in np.flatnonzero(tags[:,3]==5):
        f=faces[i,:3]
        for a,b in zip(f,np.roll(f,1)):
            key=tuple(sorted((a,b)))
            if key in edges and (edges[key]==2)!=(tags[i,2]==2):
                targets.append(key)
            edges[key]=tags[i,2]
    assert len(targets)==11
    return np.array(sorted(xyz[np.unique(targets)],key=lambda v:v[0]))


def screen(tag):
    # Unrolled 90 degree helmet, no head deflection, native aspect ratio.
    log=evidence(tag)
    curve=seam()
    eye,aim=re.search(r'Living view Saddle_C1_01.*?eye=(\S+) aim=(\S+)',log).groups()
    eye=np.fromstring(eye,sep=',')
    p,y,r=np.radians(np.fromstring(aim,sep=','))
    assert abs(r)<1e-5 and '90 deg FOV' in log
    f=np.array([np.cos(y)*np.cos(p),np.sin(y)*np.cos(p),np.sin(p)])
    right=np.array([-np.sin(y),np.cos(y),0])
    up=np.cross(f,right)
    q=curve-eye
    x=960+(q@right)*960/(q@f)
    v=540-(q@up)*960/(q@f)
    m=(curve[:,2]-eye[2])*960/((q@f)**2)
    source,=(run(tag)/'Saved/Screenshots').rglob('Saddle_C1_01*.png')
    img=np.asarray(Image.open(source),dtype=float)
    assert img.shape[:2]==(1080,1920)
    return x,v,m,img

def perceived(label):
    x,y,scale,img=screen(label)
    u=np.arange(641,1281,4)
    v=np.interp(u+.5,x[::-1],y[::-1])
    # Lateral screen sampling on the unobscured centre of the seam only.
    observed=[]
    for a,b in zip(u,v):
        center=round(b-.5)
        red=img[center-13:center+14,a-2:a+3,0].mean(axis=1)
        top,bottom=np.median(red[:5]),np.median(red[-5:])
        assert bottom-top>17, (a,b,top,bottom)
        # Strongest stable 50% colour crossing after horizontal microtexture rejection.
        profile=np.convolve(red,[.25,.5,.25],mode='valid')-(top+bottom)*.5
        cand=np.where((profile[:-1]<0)&(profile[1:]>=0))[0]
        assert len(cand)
        j=cand[np.argmax(np.diff(profile)[cand])]
        observed.append(center-12+j-profile[j]/(profile[j+1]-profile[j])+.5)
    offset=(np.array(observed)-v)/np.interp(u+.5,x[::-1],-scale[::-1])

    return dict(median=float(np.median(abs(offset))),max=float(max(abs(offset))),
                flags=u[abs(offset)>.30].tolist(),
                contact=np.column_stack((x,y)).round(3).tolist(),
                observed=np.column_stack((u+.5,observed)).round(3).tolist())


def compare(name):
    for v in "AB":
        evidence(name+v)
    a,b=[run(name+v)/'Saved' for v in 'AB']
    out={}
    for file in ('RideSteps_4.csv','FarmContact.csv'):
        raw=(a/file).read_bytes()
        assert raw==(b/file).read_bytes(),name+' wheel mismatch'
        out[file]=hashlib.sha256(raw).hexdigest()
    t=np.loadtxt(a/'FarmContact.csv',delimiter=',',skiprows=1).reshape(-1,2,13)
    x=np.loadtxt(a/'RideSteps_4.csv',delimiter=',',skiprows=1)
    assert len(t)==len(x) and (t[:,:,2]>=0).all()
    assert (np.abs(np.linalg.norm(t[:,:,4:7],axis=2)-1)<1e-7).all()
    assert (t[:,:,9]==t[:,:,7]-1).all()
    assert (x[:,16:20]==1).all()
    out['steps']=len(t)
    out['crossings']=[]
    for j in (0,1):
        events=np.flatnonzero(np.diff(t[:,j,7]))+1
        assert len(events)==2
        for i in events:
            r=t[i,j,:]
            out['crossings'].append(dict(step=int(i+1),wheel=['front','rear'][j],kind=int(r[7]),
                speed=x[i,6],throttle=r[10],brake=max(r[11:13]),face=int(r[2])))
            if name=='Glide':
                assert not r[10:13].any(), 'Missed coast'
    return out


if __name__=='__main__':
    measurements={v:perceived('Ride'+v) for v in 'AB'}
    results=dict(edge=measurements,wheels={name:compare(name) for name in ('Fast','Slow','Glide')})
    (OUT/'Contact.json').write_text(json.dumps(results,indent=1),encoding='utf-8')
    for v,s in measurements.items():
        print(v,s['median'],s['max'],s['flags'])
        assert s['median']<=.15 and not s['flags']
    print(sum(m['steps'] for m in results['wheels'].values()),'matched steps per variant')
