from fit import *
up=np.array([0.,0.,1.])
def quad(dst,a,b,c,d):
 dst.append([a,b,c])
 dst.append([a,c,d])
def prism(dst,a,b,w,h):
 delta=b-a
 n=np.cross(up,delta)
 n=n/np.linalg.norm(n)*w*.5
 p=[a-n,b-n,b+n,a+n]
 q=[x+up*h for x in p]
 for i in range(4):
  j=(i+1)%4
  quad(dst,p[i],p[j],q[j],q[i])
 quad(dst,*p[::-1]);quad(dst,*q)
def bridge():
 # Independent channel bed in Surface, matching raised span co-located in tire geometry.
 r=roads[7]
 s=np.arange(516.,570.)
 offsets=np.array([-5.53,-5.1,-3.55,0.,3.55,5.1,5.53])
 n=len(offsets)
 def points(s,u):
  a=r.at(s)
  z=a[:,3]-.035*np.minimum(1.55,np.maximum(0.,np.abs(u)-3.55))
  return np.c_[a[:,1:3]+ortho(a[:,4:])*np.atleast_1d(u)[:,None],z]
 ss=np.repeat(s,n);u=np.tile(offsets,len(s))
 xyz=points(ss,u);ad=np.c_[ss+r.begin,u]
 faces=[];tags=[]
 for i in range(len(s)-1):
  for a in range(n-1):
   k=i*n+a
   faces.extend([[k,k+n,k+n+1],[k,k+n+1,k+1]])
   tags.extend([[7,0,1,1 if a in (2,3) else 2]]*2)
 sections=xyz.reshape(-1,n,3)[:,[-1,0]]
 fascia=[];soffit=[];rail=[];seats=[];water=[]
 # Continuous water ribbon with monotone width and explicit separation through pier-free opening.
 # Short rolling edge approximation at turns.
 norm=ortho(unit(gaussian_filter1d(np.gradient(ch,axis=0),sigma=2.,axis=0)))
 pairs=np.stack([np.c_[ch+norm*o,cw] for o in (-12.92,0.,12.92)],axis=1)
 for a,b in zip(pairs,pairs[1:]):
  for i in range(2):
   quad(water,a[i],b[i],b[i+1],a[i+1])
 for tr in water:
  if np.cross(tr[1]-tr[0],tr[2]-tr[0])[2]<0:tr.reverse()
 for a,b in zip(sections,sections[1:]):
  quad(fascia,a[0],b[0],b[0]-.29*up,a[0]-.29*up)
  quad(fascia,b[1],a[1],a[1]-.29*up,b[1]-.29*up)
  quad(soffit,a[1]-.29*up,a[0]-.29*up,b[0]-.29*up,b[1]-.29*up)
  for w in (.089,.297,.5,.703,.911):
   x=mix(a[0],a[1],w);y=mix(b[0],b[1],w)
   prism(soffit,x-up*1.04,y-up*1.04,.20,.78)
   prism(fascia,x-up*1.04,y-up*1.04,.39,.072)
 # Calibrated square posts, parapet and founded seats. Keep end boards on the shoulder line.
 for side in (-1,1):
  x=np.linspace(512.76,572.73,41)
  lateral=side*(5.07+np.maximum(0.,np.abs(x-542.5)-26.5)*.24)
  pts=points(x,lateral)
  for i,(a,b)in enumerate(zip(pts,pts[1:])):
   prism(rail,a+up*.69,b+up*.69,.215,.14)
   prism(rail,a+up*.35,b+up*.35,.11,.085)
   if i%2==0:
    d=(b-a)*.087
    prism(seats,a-d-up*.13,a+d-up*.13,.26,.89)
  prism(seats,pts[-1]-.14*np.array([1.,0.,0.])-up*.13,pts[-1]+.14*np.array([1.,0.,0.])-up*.13,.26,.89)
 for i in [0,-1]:
  a,b=sections[i]; prism(seats,a-3.*up,b-3.*up,.32,2.98)
 groups=[sections,water,fascia,soffit,rail,seats]
 lines=rows('Bridges')+['W05 7 516 569 '+' '.join(str(len(group))for group in groups)]
 for group in groups:
  for tri in group:
   lines.append(nums(np.array(tri).ravel()))
 write('Bridges',lines)
 return xyz,ad,np.array(faces),np.array(tags)
def box():
 i=13;o=len(flow)-14
 b=flow[i:o+1,:]
 right=ortho(unit(np.gradient(flow[:,:2],axis=0)))[i:o+1]*1.632
 verts=np.concatenate([b.copy(),b.copy()]);n=len(b)
 verts[:n,:2]+=right;verts[n:,:2]-=right
 verts[:,2]-=.27
 edges=np.arange(n-1)
 faces=np.concatenate([np.c_[edges,edges+n+1,edges+1],np.c_[edges,edges+n,edges+n+1]])
 assert np.all(np.diff(flow[:,2])<=0.)
 return verts,np.tile([roads[75].begin+1443.5281,0.],(len(verts),1)),faces,np.zeros((len(faces),4),int),i,o
def drains(oldstart,newstart,first,i,o):
 buf=[]
 for q in rows('Culverts'):
  if q.startswith('W'):
   w=q.split();w[11]=str(int(w[11])+newstart-oldstart);q=' '.join(w)
  buf.append(q)
 buf.append(f'W16 75 1443.5281 1435.0 1452.0 {len(flow)} 1.632 0.27 0.56 {i} {o} {first} {2*(o-i)}')
 buf.extend(nums(p)for p in flow)
 write('Culverts',buf)
