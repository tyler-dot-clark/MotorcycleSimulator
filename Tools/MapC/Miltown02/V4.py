from plan import *
from scipy.ndimage import gaussian_filter1d
source=dict(np.load('Fit.npz'))
verts=source['v'];z=verts[:,2];before=z.copy()
pts=verts[:,:2]*[1,-1]
faces=source['f'];patch=source['t'];q=pts[faces].mean(1);tr=cKDTree(q)
from Court import refine
refine(verts[:,:2],z,faces,patch)
def rail():
 # Make a shallow ledge beneath the seven overlook posts and short return.
 ix=np.where((abs(pts[:,0]+6216)<11)&(abs(pts[:,1]-215)<5))[0]
 x,y=pts[ix].T
 zs=np.array([206.053,206.005,205.96,205.916,205.872,205.827,205.783])
 dist=sh.distance(sh.LineString([(-6222,215.22),(-6210,215.22),(-6210,213.68)]),sh.points(pts[ix]))
 target=np.interp(x,np.arange(-6222,-6209,2),zs)+.009+.034*ramp((-x-6220)/1.95)
 w=ramp((3.6-dist)/2.93)
 z[ix]=mix(z[ix],target,w)
def porch():
 # Tread 4 is Z207.134. Set its apron to Z207.002 for a 132 mm rise.
 c=math.cos(math.radians(16.9994068158));s=math.sin(math.radians(16.9994068158))
 ix=np.where((abs(pts[:,0]+6264)<12)&(abs(pts[:,1]-153)<13))[0]
 x,y=((pts[ix]-[-6285.,147.])@np.array([[c,-s],[s,c]])).T
 d=np.hypot(np.maximum(0.,abs(x-22.083)-.78),np.maximum(abs(y)-4.04,0.))
 w=ramp((3.76-d)/3.48)
 z[ix]=mix(z[ix],207.002,w)
def placegrade():
 # Tie the counter walk to the apron and soften the staff cart lead at the back of M03.
 for center,radius,ys,zs in [(-6264.,2.3,[157,158,160,164,166],[207.002,206.990,206.930,206.82,206.78]),(-6179.,2.47,[223,227,236,244,249,253],[205.14,205.175,205.36,205.56,205.70,205.711])]:
  ix=np.where((abs(pts[:,0]-center)<radius+4.)&(pts[:,1]>ys[0]-1.)&(pts[:,1]<ys[-1]+1.))[0]
  x,y=pts[ix].T
  dx=x-center if center<-6200 else x-center+np.clip(y-245,0,8)*.49
  dz=np.interp(y,ys,zs)
  w=ramp((radius-abs(dx))/(radius-.73))*ramp(y-ys[0]+1.)*ramp(ys[-1]+1-y)
  z[ix]=mix(z[ix],dz,w)
rail();porch();placegrade()
# Leave a 139 mm step to the shop threshold at the end of the shallow shop ramp.
e,n=pts.T
d=np.hypot(np.maximum(0.,abs(e+6845.192)-.93),np.maximum(0.,abs(n-23.25)-.44))
z[:]=mix(z,226.649,ramp((4.10-d)/3.7))
d=abs(z-before);ids=d>.00001
print('vertical changes',ids.sum(),pts[ids].min(0),pts[ids].max(0),d.max())
np.savez('Fit4.npz',**source)
