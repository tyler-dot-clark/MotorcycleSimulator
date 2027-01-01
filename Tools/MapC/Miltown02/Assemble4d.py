from cross import *
def build(streamname="Fit4c.npz"):
 path=out/'Surface.bin'
 newax=init()
 stream=np.load(streamname)
 x=stream['v'];a=stream['a'];m=stream['f'];tag=stream['t']
 tag[(tag[:,2]==5) & (tag[:,3]==2),2]=1
 n=len(stream['b'])
 log('loaded counts',len(x),len(m))
 ids=np.r_[stream['b'],np.arange(len(v),len(v)+len(x)-n)]
 m=ids[m]
 bv,ba,bf,bt=bridge()
 cv,ca,cf,ct,i,o=box()
 xyz=np.concatenate([v,x[n:],bv,cv]).astype('<f8',copy=False)
 ad=np.concatenate([addr,a[n:],ba,ca]).astype('<f8',copy=False)
 keep=(ad[:len(v),0]>=ax[55245,0])&(ad[:len(v),0]<=ax[55435,0])
 ad[np.flatnonzero(keep),0]+=roads[75].begin+roads[75].seam-ax[55245,0]
 endpts=np.array([k for k in cut['idx']],dtype=int)
 def makeface(q,t):
  role=np.where(t[:,3]==5,1,np.where(t[:,3]==6,2,t[:,3]))
  return np.c_[q,role].astype('<u4')
 # Keep original face ids for Landing and local Valley material overrides.
 first=int(rows('Culverts')[0].split()[11])
 skip=len(endpts)
 newm=makeface(m,tag)
 faces=np.concatenate([f[:first],newm[skip:],makeface(bf+len(xyz)-len(cv)-len(bv),bt),f[first:],makeface(cf+len(xyz)-len(cv),ct)])
 tags=np.concatenate([t[:first],tag[skip:],bt,t[first:],ct]).astype('<u4')
 faces[endpts]=newm[:skip]
 tags[endpts]=tag[:skip]
 drains(first,len(faces)-len(cf)-len(f)+first,len(faces)-len(cf),i,o)
 for start in range(0,len(faces),300000):
  pts=xyz[faces[start:start+300000,:3],:2]
  aa=outer(pts[:,1]-pts[:,0],pts[:,2]-pts[:,0])
  assert aa.min()>0,(start,aa.min(),pts[aa.argmin()])
 log('updated',len(newax),len(xyz),len(faces))
 with path.open('wb')as d:
  d.write(struct.pack('<8sIII',b'SADDLE01',len(newax),len(xyz),len(faces)))
  newax.astype('<f8').tofile(d);xyz.tofile(d);faces.tofile(d)
 tags.tofile(out/'FaceInfo.bin');ad.tofile(out/'Address.bin')
 new=len(xyz)-len(v)
 cv=np.fromfile(src/'Cover.bin',dtype='u1')
 assert len(cv)==len(v)
 np.r_[cv,np.zeros(new,'u1')].tofile(out/'Cover.bin')
 buf=(src/'Living.bin').read_bytes()
 with (out/'Living.bin').open('wb')as d:
  d.write(buf[:8]+struct.pack('<I',len(xyz))+buf[12:16+4*len(v)])
  d.write(bytes(new*4));d.write(buf[16+4*len(v):])
 # Surface integrity is a precondition to releasing the physical closure.
 stamp={'vertices':len(xyz),'faces':len(faces),'axis_samples':len(newax),'first_added_vertex':len(v),'first_appended_face':first,'last_mill_face':len(faces)-len(cf)-len(f)+first-1,'culvert_faces':len(cf),'mapped_vertices':n,'MiltownAxes':len(roads)}
 Path('Mesh.json').write_text(json.dumps(stamp,indent=1))
 log('mesh saved')
if __name__=='__main__':build()
