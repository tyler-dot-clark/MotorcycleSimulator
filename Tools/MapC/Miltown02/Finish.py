"""Generate a coherent shared material field over access aprons from the FINAL mesh."""
import numpy as np,shapely as sh,struct,zlib,os,hashlib,json,sys
from pathlib import Path
from scipy.spatial import cKDTree
root=Path(os.environ.get('ROAD_OUTPUT','Payload'))
yard=root/'Profile/Yard'
def produce():
 with (yard/'Surface.bin').open('rb') as f:
  magic,na,nv,nf=struct.unpack('<8sIII',f.read(20))
  assert magic==b'SADDLE01'
  f.seek(48*na,1)
  v=np.fromfile(f,'<f8',nv*3).reshape(-1,3)[:,:2]
  tri=np.fromfile(f,'<u4',nf*4).reshape(-1,4)[:,:3]
 tags=np.memmap(yard/'FaceInfo.bin',dtype='<u4',mode='r',shape=(nf,4))
 # Roads ending in a shared forecourt. Include adjoining walk and entrance corners.
 # Select on the graph, never the triangle nearest a particular screenshot.
 selected=np.isin(tags[:,0],[98,104])
 assert selected.any()
 near=cKDTree(v[np.unique(tri[selected])])
 # Only yard and road surfaces tied to these corridors. The extra distance covers
 # the delivery sweep, visitor bypass, the toe of the drive and grass lip.
 lo,hi=near.mins-35.,near.maxes+35.
 inside=np.flatnonzero(((v>=lo)&(v<=hi)).all(1))
 dist=near.query(v[inside])[0]
 valid=np.zeros(nv,bool);valid[inside[dist<=27]]=True
 local=valid[tri].any(1)
 t=tri[local];m=tags[local,2];road=tags[local,0]
 # A class 3 strip on a road specified with no shoulder is bare verge,
 # rather than a separate gravel lane. Fade through both rows of the
 # margin and onto the turf using a single shared mask.
 earth=np.unique(t[m==3])
 m=np.where(m==3,0,m)
 edges=np.concatenate([t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]])
 edges.sort(axis=1)
 u,ix=np.unique(edges,axis=0,return_inverse=True)
 a,b=np.zeros(len(u),np.int32),np.full(len(u),99,np.int32)
 np.maximum.at(a,ix.ravel(),np.tile(m,3).astype(int))
 np.minimum.at(b,ix.ravel(),np.tile(m,3).astype(int))
 # No internal boundary between the aisle and its apron, even at a change of
 # graph ownership or vertex draw order. Separate gravel & asphalt at a real tie.
 turf=u[(b==0)&np.isin(a,[1,2])]
 joint=u[(b==1)&(a==2)]
 assert len(joint) and len(turf)
 def distances(edges,p):
  tree=sh.STRtree(sh.linestrings(v[edges]))
  ids,d=tree.query_nearest(sh.points(p),all_matches=False,return_distance=True)
  z=np.zeros(len(p));z[ids[0]]=d;return z
 q=np.zeros(nv,bool);q[t[np.isin(m,[1,2])].flatten()]=True
 ids=inside[dist<=24]
 p=v[ids]
 signed=distances(turf,p)*np.where(q[ids],1.,-1.)
 weight=np.clip((24-near.query(p)[0])/6.,0.,1.)
 seal=distances(joint,p)
 # The 0.55 m dusty band falls on the grass boundary only. Do not use
 # a nearest-vertex fade around the triangles on the interior of the yard.
 shade=np.clip(1.-np.abs(signed)/.6,0.,1.)
 edge_row=np.isin(ids,earth)
 shade[edge_row]=1.
 assert np.all(shade[np.isin(ids,t[np.isin(road,[98,104]) & (tags[local,2]==3)])]==1)
 assert len(earth)>0 and np.any(signed[edge_row]<-.08)
 wear=np.exp(-np.square((signed-1.06)/.49))*.59
 data=np.rec.fromarrays([ids,np.clip(signed,-2.,2.),shade,np.minimum(seal,4),wear,weight],dtype='<u4,<f4,<f4,<f4,<f4,<f4')
 assert np.isfinite(data.view('<f4').reshape(-1,6)[:,1:]).all()
 assert np.isin(np.unique(tri[selected]),ids).all()
 z=data.tobytes()
 buf=struct.pack('<8sIII',b'MILLUV01',len(ids),nv,zlib.crc32(z))+z
 (yard/'MillFinish.bin').write_bytes(buf)
 report=dict(earth_blend_vertices=int(edge_row.sum()),sha256=hashlib.sha256(buf).hexdigest(),vertices=len(ids),grass_edges=len(turf),seal_joints=len(joint),covered_faces=int(selected.sum()),one_field_per_id=len(np.unique(ids))==len(ids))
 print(report)
 Path('Finish.json').write_text(json.dumps(report,indent=1))
if __name__=='__main__':produce()
