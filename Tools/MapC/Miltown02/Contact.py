"""Patch complete contact cells while preserving every control outside the output folder."""
import struct,zlib,hashlib
from pathlib import Path
import numpy as np
def page_jobs(xy,f,t,addr,new_faces,catalog):
    # Constants taken from the verified 24 km Yard. One micron tolerance includes boundary neighbors.
    owners={}
    for start in range(0,len(f),200000):
        part=f[start:start+200000,:3]
        bounds=xy[part,:2]
        lo=((np.min(bounds,axis=1)+12000-1e-6)//1000).clip(0,23).astype(np.int16)
        hi=((np.max(bounds,axis=1)+12000+1e-6)//1000).clip(0,23).astype(np.int16)
        assert np.max(hi-lo)<=1
        for dx,dy in [(0,0),(1,0),(0,1),(1,1)]:
            ids=np.flatnonzero(((lo[:,0]+dx)<=hi[:,0])&((lo[:,1]+dy)<=hi[:,1]))
            keys=(lo[ids,0]+dx)+100*(lo[ids,1]+dy)
            order=np.argsort(keys,kind='stable')
            vals,i,n=np.unique(keys[order],return_index=True,return_counts=True)
            for k,b,count in zip(vals,i,n):
                if int(k) not in (1905,1906):owners.setdefault(int(k),[]).append(start+ids[order[b:b+count]])
                elif int(k) not in (1905,1906):raise ValueError(('unknown cell',k))
    assert set(owners)>=set(catalog)
    for key,blocks in sorted(owners.items()):
        idx=np.sort(np.concatenate(blocks))
        if key in catalog and len(idx)==catalog[key][0] and not np.any(new_faces[idx]):continue
        refs=f[idx,:3]
        material=t[idx,2]
        role=t[idx,3]
        record=np.empty(len(idx),dtype=[('i','<u4'),('xyz','<f8',9),('addr','<f8',6),('tag','<u4')])
        record['i']=idx
        record['xyz']=xy[refs].reshape(-1,9)
        record['addr']=addr[refs].reshape(-1,6)
        record['tag']=np.where(np.isin(material,[1,4,5,6]),1,np.where(np.isin(material,[2,3]),2,np.where(role==4,3,0)))
        raw=struct.pack('<8sII',b'EXPAND01',key,len(idx))+record.tobytes()
        assert len(raw)==16+128*len(idx)
        yield key,len(idx),raw
def crc(path):return zlib.crc32(path.read_bytes())
def publish(root,prior,overlay):
    """Update CRCs in overlay only. Feed root unchanged for complete private clone updates."""
    active=root/'Profile/Yard'
    fallback=prior/'Profile/Yard'
    out=overlay/'Profile/Yard'
    out.mkdir(exist_ok=True,parents=True)
    def get(path):
        for base in (overlay,root,prior):
            p=base/path
            if p.exists():return p
        raise FileNotFoundError(path)
    landing=bytearray(get('Profile/Landing.bin').read_bytes())
    struct.pack_into('<II',landing,8,crc(get('Profile/Yard/Surface.bin')),crc(get('Profile/Yard/FaceInfo.bin')))
    (out.parent/'Landing.bin').write_bytes(landing)
    for manifest in ['Profile/Yard/ExpansionInputs.txt','Profile/Yard/Roads01.txt','County/County.txt']:
        lines=get(manifest).read_text().splitlines()
        buf=[]
        for row in lines:
            name,previous=row.split()
            item='Profile/Landing.bin' if name=='Landing.bin' else 'County/'+name if manifest.startswith('County/') and name in ('Parts.bin','Drive.bin','Rows.bin','Cover.bin') else 'Profile/Yard/'+name
            buf.append(f'{name} {crc(get(item))}\n')
        target=overlay/manifest
        target.parent.mkdir(exist_ok=True,parents=True)
        target.write_text(''.join(buf),encoding='ascii',newline='\n')
