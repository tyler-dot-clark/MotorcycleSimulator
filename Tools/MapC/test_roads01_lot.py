"""QGIS Python. Verify the lot against both independent Expansion 02 controls."""
import argparse
import json
import struct
import zlib
from pathlib import Path

import numpy as np
import shapely as sh

import roads01_lot as lot
from roads01_lot import pages, check, check_region, old


def verify(source, candidate):
    yard, out = source/'Yard',candidate/'Yard'
    manifest = json.loads((out/'Surface.json').read_text())
    control = json.loads((yard/'Surface.json').read_text())
    for key in ('Surface.bin','Address.bin','Roads.txt','Parish.txt','Woods.bin','Cover.bin'):
        check(old.sha(out/key)==control['sha256'][key], 'Unexpected geometry or scenery edits')
    for key in ('FaceInfo.bin','RoadsLot.txt'):
        check(manifest['sha256'][key]==old.sha(out/key),'Stale manifest entry')
    check(old.sha(source/'Stations.csv')==old.sha(candidate/'Stations.csv'),'Altered ride')
    check(old.sha(candidate/'Landing.bin')==manifest['skin_sha256'],'Mismatched road skin')
    skin = (candidate/'Landing.bin').read_bytes()
    check(struct.unpack_from('<I',skin,12)[0]==zlib.crc32((out/'FaceInfo.bin').read_bytes()),
          'Skin face mismatch')
    data = json.loads((candidate/'Lot.json').read_text())
    expected,firm,records,result = lot.plan(yard,lot.WORLD)
    check(data==result,'Deterministic shape')
    lines = (out/'RoadsLot.txt').read_text().splitlines()
    check(lines==[code+' '+' '.join(f'{v:.7f}' for v in points) for code,*points in records],
          'Non-deterministic draping')
    check(data['accessible']>=3 and data['van']>=1 and data['painted']==len(data['stalls']),
          'Missing parking category')
    for stall in data['stalls']:
        check(stall['width'] >= (3.36 if stall['kind']=='V' else 2.44),'Narrow stall')
    for ring in data['aisles']:
        check(sh.Polygon(ring).area>1.53*5.6,'Narrow aisle')
    _,v,f,t,_ = old.load(out)
    check(np.array_equal(t,expected),'Unexpected tag change')
    if 'refined' in manifest['parish']:
        church, = [int(row.split()[0]) for row in (out/'Roads.txt').read_text().splitlines()
                   if row.endswith(' Church Lane')]
        receivers = f[(t[:,0]==church)&(t[:,3]==lot.r.YARD)]
        pad = sh.union_all(sh.polygons(v[receivers,:2]))
        footprint = sh.Polygon(np.asarray(data['footprint'])*[1.,-1.])
        check(pad.geom_type=='Polygon' and footprint.difference(pad).area<.001,'Incomplete lot footprint')
        mouth = np.asarray(manifest['parish']['mouth_esu'])*[1.,-1.]
        first = np.asarray(data['route'][1])*[1.,-1.]
        check(np.min((v[receivers,:2]-mouth)@(first-mouth))>0,'Lot pad crossed Church Lane')
        check(data['painted']==44 and data['accessible']==4,'Missing church parking spaces')
    before=np.fromfile(yard/'FaceInfo.bin','<u4').reshape(-1,4)
    delta=np.flatnonzero((before!=t).any(1))
    check(np.array_equal(np.sort(firm),delta) and np.all(t[delta,2]==1),'Contact mismatch')
    check(np.all(t[:,[0,1,3]]==before[:,[0,1,3]]),'Ownership changed')
    # Check actual page records, including pages carrying a seam copy.
    covered=set()
    for line in (out/'Expansion.txt').read_text().splitlines():
        cell,n,size,crc=map(int,line.split())
        payload=(out/f'Expansion-{cell}.bin').read_bytes()
        check(len(payload)==size and zlib.crc32(payload)==crc,'Page CRC')
        rows=np.frombuffer(payload,'<u4',offset=16).reshape(n,32)
        mask=np.isin(rows[:,0],delta)
        if mask.any():
            check(np.all(rows[mask,-1]==1),'Wrong grip')
            covered.update(map(int,rows[mask,0]))
    check(covered==set(map(int,delta)),'Missing streaming page')
    paint=np.array([[float(token) for token in row.split()[1:]] for row in lines
                    if row.startswith('P ')]).reshape(-1,3,3)
    check(np.all(sh.is_ccw(sh.linearrings(paint[:,:,:2]))),'Inverted paint')
    # Match centroids and corners against the same authoritative faces.
    pts=np.concatenate([paint.reshape(-1,3),paint.mean(1)])
    height=check_region.sample(v,f[firm],pts[:,:2]*[1.,-1.])
    err=np.max(abs(height-pts[:,2]))
    check(err<.0001,'Undraped paint')
    print(candidate.name,'passed',len(delta),'contact faces',len(paint),'paint triangles',
          'drape error m',float(err),'stall count',len(data['stalls']))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('control',type=Path)
    parser.add_argument('candidate',type=Path)
    opts=parser.parse_args()
    verify(opts.control,opts.candidate)
