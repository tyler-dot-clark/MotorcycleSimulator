"""Derive a separate LandingFields01 Yard and matching road skin from Yard07."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import zlib

import numpy as np
import shapely as sh

import landing_skin
import paddles
from landing_skin import smooth
from region import check, LANE


def terminus(mesh, center, frame, radius):
    """Use the nearest complete cross section, never split a contact triangle."""
    lane = np.flatnonzero((mesh.tags[:,0]==63) & (mesh.tags[:,3]==LANE))
    check(np.all(mesh.tags[lane,2]==1), 'Expected original sealed FC-0063')
    xy = mesh.xyz[mesh.faces[lane,:3],:2]
    back = -((xy-center)@frame)[:,:,0]
    station = back.flat[np.argmin(abs(back-radius))]
    end = back.mean(1)<station
    check(abs(station-radius)<.5 and end.any() and (~end).any() and
          back[end].max()-back[~end].min()<.01, 'Check turning head cross section')
    setback = .5*(back[end].max()+back[~end].min())
    mesh.tags[lane[end],2] = 2
    print('Gravel replaces asphalt on',end.sum(),'faces. Setback (m)',setback)
    return setback


def approach(plan, center, radius):
    """Keep the shop walk up to the first approach, then land on the pad."""
    walk = plan['WALK']
    pad = plan['PAD']
    entry = walk.intersection(sh.Point(center).buffer(2*radius).boundary)
    check(entry.geom_type=='Point', 'Review approach to the public turn')
    # Follow the incoming bearing briefly, then aim inward. Pin the final
    # point inside the pad so the path cannot stop short of its worn edge.
    start = walk.project(entry)
    p = np.array([walk.interpolate(start-i).coords[0] for i in (7.,3.,0.)])
    bend = p[-1]+(p[-1]-p[-2])*1.5
    p = np.vstack([p,bend,center+.52*(bend-center)])
    for _ in range(2):
        a,b = p[:-1],p[1:]
        p = np.vstack([p[0],np.stack([.75*a+.25*b,.25*a+.75*b],axis=1).reshape(-1,2),p[-1]])
    line = sh.LineString(p)
    check(line.crosses(pad) and line.intersection(pad.boundary).geom_type=='Point' and
          line.distance(plan['SIGN'])>2. and line.distance(plan['FC-0063'])>3.,
          'Check the footpath tie, sign and approach clearance')
    return line


def footpaths(out, mesh, center, radius, plan, widths):
    buf = bytearray((out/'Living.bin').read_bytes())
    xy = mesh.xyz[:,:2]
    color = np.frombuffer(buf,'u1',4*len(xy),offset=16).reshape(-1,4)
    cover = np.fromfile(out/'Cover.bin','u1')
    r = np.linalg.norm(xy-center,axis=1)
    mask = (r>radius-.4) & (r<radius+18.)
    mask[mesh.faces[(mesh.tags[:,2]!=0)&(mesh.tags[:,3]!=landing_skin.YARD),:3]] = False
    ids = np.flatnonzero(mask)
    q = xy[ids]
    x,y = (q-center).T
    grain = .56*np.sin(1.43*x+.78*y)+.44*np.cos(2.1*y-.54*x)
    tie = smooth((radius+18.-r[ids])/6.)
    # Two independent paths terminate at the gravel. No perimeter walk.
    shop = approach(plan,center,radius)
    walk = paddles.distance(shop,q)
    carry = paddles.distance(plan['CARRY'],q)
    racks = paddles.distance(plan['R1'].union(plan['R2']),q)
    wear = np.maximum.reduce([smooth((1.85+.18*grain-carry)/.88),
                              smooth((1.35+.14*grain-walk)/.84),
                              .82*smooth((1.75+.21*grain-racks)/1.32)])
    clear = (carry<2.) | (walk<widths['WALK']*.5) | (racks<1.5)
    footprint = (carry<3.1) | (walk<2.) | (racks<2.1)
    old = np.zeros(len(q),dtype=bool)
    for key in ('WALK','ISSUE'):
        old |= paddles.distance(plan[key],q)<widths[key]*.5+.6
    footprint |= old
    # Remove the old planting exclusion as well as the bright ring.
    # Keep the new route clear of roadside growth up to the gravel.
    change = footprint & (tie>.5)
    cover[ids[change]] = np.where(clear[change],7,0)
    check(not np.any((cover[ids]==7)&old&~clear&(tie==1.)), 'Perimeter walk remains')
    for distance in (walk,carry):
        core = (distance<.65)&(tie==1.)
        check(core.any() and (cover[ids[core]]==7).all(), 'Blocked path to gravel')
    cover.tofile(out/'Cover.bin')
    turf = np.median(color[ids[(cover[ids]==0)&~footprint]],axis=0)
    earth = np.array([49.,34.,21.,222.])
    paint = turf+(earth-turf)*wear[:,None]
    paint[:,:3] *= (1.+.12*grain)[:,None]
    w = (tie*footprint)[:,None]
    color[ids] = np.rint(color[ids]*(1.-w)+paint*w)
    (out/'Living.bin').write_bytes(buf)
    return [(shop,.94),(plan['CARRY'],1.45)]


def build(kit, base, dest):
    mesh,center,frame,_,radius = landing_skin.survey(kit,base)
    plan,widths,_,_ = paddles.read_study(kit,mesh,paddles.survey(base,mesh))
    setback = terminus(mesh,center,frame,radius)
    check(not dest.exists(), 'Use a new output directory')
    check(not dest.resolve().is_relative_to(base.resolve()), 'Keep the output outside the source yard')
    out = shutil.copytree(base,dest/'Yard')
    mesh.tags.tofile(out/'FaceInfo.bin')
    paths = footpaths(out,mesh,center,radius,plan,widths)
    manifest = out/'Surface.json'
    data = json.loads(manifest.read_text())
    data['by_material'] = np.bincount(mesh.tags[:,2]).tolist()
    data['landing_setback_m'] = setback
    for key in ('Living.bin','FaceInfo.bin','Cover.bin'):
        data['sha256'][key] = hashlib.sha256((out/key).read_bytes()).hexdigest()
    manifest.write_text(json.dumps(data,indent=2,sort_keys=True)+'\n')
    skin = dest/'Landing.bin'
    skin.write_bytes(landing_skin.bake(kit,out,setback,paths))
    for path in (skin,out/'Living.bin',out/'FaceInfo.bin',out/'Cover.bin'):
        print(path.name,format(zlib.crc32(path.read_bytes()),'08x'))


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('kit','base','dest'):
        parser.add_argument(name,type=Path)
    args = parser.parse_args()
    build(args.kit,args.base,args.dest)
