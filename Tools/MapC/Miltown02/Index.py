from plan import *
from Contact import page_jobs
axis,x,f1=ground.load(out)
t1=np.memmap(out/'FaceInfo.bin',dtype='<u4',mode='r').reshape(-1,4)
a1=np.memmap(out/'Address.bin',dtype='<f8',mode='r').reshape(-1,2)
manifest={int(k):(int(n),int(sz),int(crc)) for k,n,sz,crc in [r.split()for r in rows('Expansion')]}
changed=np.zeros(len(f1),bool)
changed[np.load('Cut.npz')['idx']]=True
changed[int(rows('Culverts')[0].split()[11]):]=True
delta=np.zeros(len(x),bool)
delta[:len(v)]=np.any(a1[:len(v)]!=addr,axis=1)
for start in range(0,len(f),200000):
 changed[start:start+200000]|=np.any(delta[f1[start:start+200000,:3]],axis=1)
seen=0
for key,n,p in page_jobs(x,f1,t1,a1,changed,manifest):
 (out/f'Expansion-{key}.bin').write_bytes(p)
 manifest[key]=n,len(p),zlib.crc32(p)
 seen+=1
 if seen%10==0:log('page',key,n)
write('Expansion',[f'{k} {n} {sz} {crc}'for k,(n,sz,crc)in sorted(manifest.items())])
log('pages',seen,len(manifest))
