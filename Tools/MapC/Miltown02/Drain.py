"""The entire box roof, from one portal lip to the other, must have positive soil cover."""
import numpy as np
from plan import unit,ortho,length,ramp
def roof_cover(stream,flow):
 a=flow[13];b=flow[-14]
 axis=unit((b-a)[None,:2])
 along=axis[0];cross=ortho(axis)[0]
 points=stream['v']
 d=points[:,:2]-a[:2]
 ix=np.flatnonzero(length(d)<43.)
 s=d[ix]@along;u=np.abs(d[ix]@cross)
 run=length(b[:2]-a[:2]);inside=np.minimum(s,run-s)
 # Keep both mouths exactly as constructed. Raise bank vertices beyond the
 # fine portal cuts to grade, then feather outside both exterior walls.
 water=np.interp(s,[0.,run],[a[2],b[2]])
 weight=ramp((4.7-u)/2.25)*ramp((inside-.55)/1.55)
 initial=points[ix,2].copy()
 points[ix,2]+=np.maximum(0.,water+1.07-initial)*weight
 altered=ix[np.abs(points[ix,2]-initial)>1.e-8]
 print('raised',len(altered),points[altered].min(0),points[altered].max(0),max(points[ix,2]-initial),flush=True)
 assert not np.isin(stream['f'][stream['t'][:,2]!=0],altered).any()
