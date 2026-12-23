"""Acceptance against real Groundwork, both stored pilots, off and shuffled builds."""
import argparse
import json
from pathlib import Path
import struct

import numpy as np
import hymnal as h
from region import check, woods


def read(path):
    with (path/'Surface.bin').open('rb') as f:
        magic,n,v,t=struct.unpack('<8sIII',f.read(20))
        check(magic==b'SADDLE01','bad signature')
        axis=np.fromfile(f,'<f8',n*6).reshape(-1,6)
        xyz=np.fromfile(f,'<f8',v*3).reshape(-1,3)
        faces=np.fromfile(f,'<u4',t*4).reshape(-1,4)[:,:3]
    return axis,xyz,faces,np.fromfile(path/'FaceInfo.bin','<u4').reshape(-1,4)


def book(path):
    return [(int(slot),int(key),label) for slot,key,label in
            (row.split() for row in (path/'SegmentKeys.txt').read_text().splitlines())]


def identities(world,original,path):
    roads=h.r.source_lines(woods.load_county(world.resolve()))
    entries=book(path)
    h.codebook(entries)
    check(entries==[(1,172,'segment:FC-0172.west'),(2,1000172,'segment:FC-0172.east'),
                    (3,1000007,'segment:TR-07')], 'Identity drift')
    for bad in [(1,70,'segment:duplicate'),(0,71,'segment:zero'),(256,72,'segment:wide'),
                (4,172,'segment:alias'),(4,999,'segment:TR-07')]:
        try:
            h.codebook(entries+[bad])
        except ValueError:
            continue
        raise AssertionError(bad)
    for case in ['P7','R7']:
        pilot=original/case
        old=book(pilot)
        check(len((pilot/'PlaceKeys.txt').read_text().splitlines())==2 and
              len((pilot/'FarmSites.txt').read_text().splitlines())==21,'pilot contracts')
        merged=h.codebook(old+[(k,i,'segment:'+roads[i]['key']) for k,i in [(1,201),(2,202)]])
        check([merged[k][0] for k in (201,202,1,2)]==[256,257,201,202],'source alias')
    return roads[172]


def cell(xy):
    return np.floor((xy+12000)/1000).astype(int)@[1,100]


def audit(a):
    src=a.package/'Hymnal'
    trial=h.plan(src,False)
    enabled=h.access(trial,True)
    disabled=h.access(trial,False)
    check(all(enabled.values()) and not any(disabled.values()),'hold test')
    for path,table in [(a.on,enabled),(a.off,disabled)]:
        check(json.loads((path/'Access.json').read_text())==table,'wrong graph')
        check((path/'HymnalSites.txt').exists()==any(table.values()),'presence')
        check(np.max(np.fromfile(path/'Cover.bin','u1'))<=7,'cover leak')
    for suffix in ['A','B']:
        fixture=dict(trial,tracks=[q for q in trial['tracks'] if q['row']['link_id']!='H-C5759A9-'+suffix+'-IN'])
        blocked=h.access(fixture,True)
        check([k for k in blocked if not blocked[k]]==['H-C5759A9-'+suffix],'isolation')
        check(h.access(trial,True)==enabled,'restore')
    manifest=lambda d: {f.name:h.digest(f) for f in d.iterdir()}
    check(manifest(a.on)==manifest(a.shuffle),'order dependence')
    host=identities(a.world,a.pilots,a.on)
    axis,v,f,t=read(a.on)
    off,u,g,b=read(a.off)
    check(np.array_equal(f,g) and np.array_equal(u[:,:2],v[:,:2]),'topology')
    check(np.array_equal(off[:,1:4]*[1,-1,1],host['axis'][35:-35,1:4]),'off host')
    check(np.array_equal(np.vstack((axis[:246],axis[247:595]))[:,1:],off[:,1:]),'split drift')
    check(np.max(abs(axis[595:,1:3]*[1,-1]-trial['lanes'][0]['xy']))<1.e-8,'alignment')
    # Slot/interval remapping on the east half changes identity, not surfaces.
    paved=b[:,3]==1
    check(np.array_equal(u[f[paved]],v[f[paved]]) and np.array_equal(b[paved,2],t[paved,2]),'pavement')
    check(not np.any((t[:,0]==0)&(t[:,3]==1)),'private reset')
    roads=(t[:,3]==1)|(t[:,3]==5)|(t[:,3]==6)
    n=np.cross(v[f[:,1]]-v[f[:,0]],v[f[:,2]]-v[f[:,0]])
    grade=np.linalg.norm(n[:,:2],axis=1)/n[:,2]
    check(n[:,2].min()>0 and grade[roads].max()<.06,'normal spike')
    edges=h.r.bake.open_edges(f)
    border=v[edges,:2]
    check(((border==v[:,:2].min(0)).all(1)|(border==v[:,:2].max(0)).all(1)).any(1).all(),'interior hole')
    changed=np.unique(np.r_[np.flatnonzero(v[:,2]!=u[:,2]),f[(t[:,2:]!=b[:,2:]).any(1)].ravel()])
    shape=set(cell(v[changed,:2]))
    cover=lambda d: np.fromfile(d/'Cover.bin','u1')
    paint=set(cell(v[cover(a.on)!=cover(a.off),:2]))
    plants=lambda d: np.fromfile(d/'Woods.bin',woods.ROW,offset=12)
    left,right=plants(a.on),plants(a.off)
    delta=np.setxor1d(left,right)
    foliage=set(cell(np.column_stack((delta['x'],delta['y']))))
    check(shape|paint|foliage <= {2209,2309},'escaped window')
    print('Held four houses and farm. Each field leg isolated and restored. Both legacy registries distinct.')
    print('Reordered files identical',len(manifest(a.on)),'source tops',paved.sum(),'unchanged')
    print('Changed cells (surface, cover, vegetation)',sorted(shape),sorted(paint),sorted(foliage))
    print('Max public slope %',grade[roads].max()*100,'cut/fill m',min(v[:,2]-u[:,2]),max(v[:,2]-u[:,2]))


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    for name in ['package','world','pilots','on','off','shuffle']:
        parser.add_argument(name,type=Path)
    audit(parser.parse_args())
