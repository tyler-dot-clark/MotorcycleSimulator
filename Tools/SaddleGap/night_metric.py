"""Compare co-located low/main/off helmet shots on visible lane triangles.
Use the isolated 1920x1080 manual R07/C1 night audit, default beam optics.
"""
import argparse
import csv
import re
import struct
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import binary_erosion

from crown_metric import basis


class Surface:
    def __init__(self, path, full_grid=False):
        self.stride = 1 if full_grid else 2
        with path.open('rb') as f:
            magic, ns, nv, nf = struct.unpack('<8sIII', f.read(20))
            if magic != b'SADDLE01':
                raise ValueError('Unrecognized surface')
            f.seek(ns * 48, 1)
            points = np.fromfile(f, '<f8', nv*3).reshape(nv,3)
            faces = np.fromfile(f, '<u4', nf*4).reshape(nf,4)
        self.lane = faces[:,3] == 1
        info = path.with_name("FaceInfo.bin")
        if info.exists():
            self.lane = np.isin(np.fromfile(info,"<u4").reshape(nf,4)[:,3],(1,5))
        self.tri = points[faces[:,:3]]
        self.lo = self.tri.min(1)
        self.hi = self.tri.max(1)

    def visible(self, eye, look, lamp, axis):
        # Keep black pixels. Only the clear central windscreen above the dash,
        # inboard of the mirrors. Real time UI is absent in these captures.
        rot = basis(*look[:3])
        focal = 960 / np.tan(np.radians(look[3]/2))
        # Optional native pixels for investigating sparse masks. Preserve
        # the same 4 px inset and default audit, including its coverage gate.
        stride = self.stride
        y,x = np.mgrid[120:540:stride,590:1330:stride]
        rays = rot[0]+((x+.5-960)/focal)[...,None]*rot[1]-((y+.5-540)/focal)[...,None]*rot[2]
        depths = np.full(y.shape, 80.)
        owner = np.full(y.shape,-1)
        ids = np.flatnonzero(((self.lo<eye+81)&(self.hi>eye-81)).all(axis=1))
        verts = self.tri[ids]-eye
        d,r,u = (verts@rot.T).T
        keep = ((d>0)&(d<80)).any(axis=0)
        for half in (370*d-focal*r,370*d+focal*r,420*d-focal*u,u):
            keep &= (half>=0).any(axis=0)
        for i in np.flatnonzero(keep):
            rect = np.s_[:,:]
            if d[:,i].min()>0:
                px = (370+focal*r[:,i]/d[:,i])/stride
                py = (420-focal*u[:,i]/d[:,i])/stride
                rect = np.s_[max(0,int(py.min())):int(py.max())+1,max(0,int(px.min())):int(px.max())+1]
            try:
                weights = rays[rect] @ np.linalg.inv(verts[i])
            except np.linalg.LinAlgError:
                continue
            hit = (weights>=0).all(-1)
            dist = 1./np.maximum(weights.sum(-1),1e-8)
            update = hit & (dist<depths[rect])
            depths[rect][update] = dist[update]
            owner[rect][update] = ids[i]
        ok = binary_erosion((owner>=0)&self.lane[owner],iterations=4//stride)
        vec = eye + depths[ok][:,None]*rays[ok] - lamp
        tri = self.tri[owner[ok]]
        n = np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0])
        n /= np.linalg.norm(n,axis=1)[:,None]
        cosine = (-n*vec).sum(1)/np.linalg.norm(vec,axis=1)
        fwd,right,up = basis(*axis)@vec.T
        down = -up/fwd
        side = abs(right/fwd)
        # Match the shipped angular distribution. Keep the central part of
        # each lobe, with positive geometric incidence on the receiving side.
        def smooth(a,b,v):
            t=np.clip((v-a)/(b-a),0,1)
            return t*t*(3-2*t)
        cut=np.tan(np.radians(1.2))
        width=.69+.31*smooth(.035,.15,down)
        across=side/np.tan(np.radians(32))
        low=smooth(cut-.007,cut+.009,down)*2**(-2.4*(across/width)**2)
        low*=np.minimum(1,.049/np.maximum(.025,down))*(1-smooth(.145,.31,down))*(1-smooth(.83,1.1,across))
        main=2**(-2.7*(side/np.tan(np.radians(9)))**2-((down-np.tan(np.radians(1)))/.039)**2)
        main*=1-smooth(.04,.105,down)
        return (y[ok],x[ok]), fwd, cosine, low, main


def read_log(folder):
    log=(folder/'run.log').read_text(errors='replace')
    files={p.stem:p for p in (folder/'Saved'/'Screenshots').rglob('Night_*.png')}
    for line in log.splitlines():
        if 'Night image ' not in line:
            continue
        name,*tokens=line.split('Night image ')[1].split()
        fields=dict(t.split('=',1) for t in tokens)
        coords=[np.fromstring(fields[k],sep=',') for k in ('eye','look','lamp','axis')]
        yield fields, coords, files[name]


def luma(path, pixels):
    with Image.open(path) as im:
        if im.size != (1920,1080):
            raise ValueError('Require 1080p')
        return np.asarray(im.convert('RGB'))[pixels] @ np.array([.2126,.7152,.0722])


def compare(folder, surface, expected, stations=()):
    images = list(read_log(folder))
    if len(images) != 3*expected:
        raise ValueError('Missing night samples')
    if set(stations)-{float(img[0]['s']) for img in images[::3]}:
        raise ValueError('Requested station missing')
    for i in range(0,len(images),3):
        fields, coords, _ = images[i]
        if stations and float(fields['s']) not in stations:
            continue
        group = images[i:i+3]
        if [int(g[0]['mode']) for g in group] != [2,1,0]:
            raise ValueError('Require main, dipped and disabled')
        for data, camera, path in group:
            if float(data['hour']) != 22 or any(not np.allclose(a,b,rtol=0,atol=.0001)
                                                for a,b in zip(coords,camera)):
                raise ValueError(f'Lighting or camera mismatch {path}')
        px, fwd, cosine, low, main = surface.visible(*coords)
        hi, lo, off = [luma(p,px) for _,_,p in group]
        for band, start, end, core in [('near',6,11,low>.07), ('middle',12,19,low>.15), ('far',23,38,main>.2)]:
            mask = (fwd>=start)&(fwd<end)&(cosine>.006)&core
            row = dict(station=fields['s'], direction=fields['dir'], band=band, samples=int(mask.sum()))
            if row['samples'] < 80:
                row['result']='NO COVERAGE'
            else:
                for which, v in [('off',off),('low',lo),('high',hi)]:
                    row[which]=round(v[mask].mean(),3)
                    row[which+'_black']=round((v[mask]<8).mean(),4)
                row['low_gain']=round(row['low']-row['off'],3)
                row['high_gain']=round(row['high']-row['low'],3)
                good = row['off_black']>.7 and row['high_black']<.2
                if band=='far':
                    good &= row['high_gain']>=12
                else:
                    good &= row['low_gain']>=15 and row['low_black']<.2 and row['high']-row['off']>=15
                row['result']='PASS' if good else 'FAIL'
            yield row


def moving(folder,surface):
    images=list(read_log(folder))
    if len(images)!=46:
        raise ValueError('Incomplete powered R07 survey')
    for fields,coords,path in images:
        if fields['mode']!='2' or float(fields['hour'])!=22:
            raise ValueError('Require fixed 22:00 high beam')
        px,fwd,cosine,low,_=surface.visible(*coords)
        mask=(fwd>=6)&(fwd<=15)&(low>.1)&(cosine>.01)
        row=dict(station=fields['s'],speed=fields['speed'],samples=int(mask.sum()),band='approach')
        if mask.sum()<200:
            row['result']='NO COVERAGE'
        else:
            y=luma(path,px)[mask]
            row.update(high=round(y.mean(),3),high_black=round((y<8).mean(),4))
            row['result']='PASS' if row['high']>18 and row['high_black']<.2 else 'FAIL'
        yield row


if __name__ == '__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('surface',type=Path)
    parser.add_argument('folder',type=Path)
    parser.add_argument('output',type=Path)
    parser.add_argument('--poses',type=int,default=8)
    parser.add_argument('--stations', type=float, nargs='+',default=[])
    parser.add_argument('--moving',action='store_true')
    parser.add_argument('--full-grid',action='store_true',help='Supplemental native pixel check for a sparse band')
    opts=parser.parse_args()
    road=Surface(opts.surface,opts.full_grid)
    rows=list(moving(opts.folder,road) if opts.moving else compare(opts.folder,road,opts.poses,opts.stations))
    with opts.output.open('w', newline='') as out:
        writer=csv.DictWriter(out,fieldnames=list(dict.fromkeys(k for r in rows for k in r)))
        writer.writeheader()
        writer.writerows(rows)
    failures=[r for r in rows if r['result']!='PASS']
    for row in failures:
        print(row['station'],row['band'],row['samples'],row['result'])
    print(len(rows)-len(failures),'of',len(rows),'bands passed')
    raise SystemExit(int(bool(failures) or not rows))
