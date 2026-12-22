"""Render local survey evidence without an editor or network access."""
import json
import base64
import io
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

def relief(z,res):
    # Blend a hypsometric wash with oblique relief, soft curvature and thin 5 m contours.
    dy,dx = np.gradient(z,res)
    light = np.clip((.6*dx+.75*dy+.55)/np.sqrt(1+dx*dx+dy*dy),0,1)
    ambient = np.clip((gaussian_filter(z,5/res)-z)*.04,-.07,.08)
    contour = np.abs((z+2.5)%5-2.5)/np.maximum(.025,np.hypot(dx,dy)*res)
    shade = (1+(light-.52)*.58-ambient-.15*np.exp(-contour**2))[...,None]
    ramp = np.array([[101,143,123],[143,170,140],[190,200,158],[221,210,168],[239,225,190]])
    colors = np.dstack([np.interp(z,np.linspace(z.min(),z.max(),5),v) for v in ramp.T])
    img = Image.fromarray((colors*shade).clip(0,255).astype('uint8'))
    buf = io.BytesIO()
    img.save(buf,format='PNG')
    return 'data:image/png;base64,'+base64.b64encode(buf.getvalue()).decode()


def render(out,co,parent,scene,objects,r):
    x,y,old,new=scene
    res=x[1]-x[0]
    def rounded(v,d=3):
        return np.round(v,d).tolist()
    def delta_map():
        d=new-old
        color=np.where((d>0)[:,:,None],[32,133,162],[196,78,30])
        img=Image.fromarray(np.dstack((color,228*np.clip(abs(d)/1.05,0,1)**.55)).astype('uint8'))
        buf=io.BytesIO()
        img.save(buf,format='PNG')
        return 'data:image/png;base64,'+base64.b64encode(buf.getvalue()).decode()
    # Preserve original station knots in the linked map, section and profile views.
    sec=[rounded(co.section(i)) for i in range(co.n)]
    cap=r['earthworks']['max_fill']['row']
    extreme=np.column_stack((co.dist[cap],co.raw[cap],co.points[cap,:,2],co.before[cap]))
    from shapely.geometry import box
    qt=parent.line.intersection(box(x[0],y[-1],x[-1],y[0]))
    roads = [rounded(g.coords) for g in getattr(qt,'geoms',[qt]) if g.geom_type=='LineString']
    extras = []
    for g,v in objects:
        if g.geom_type=='LineString':
            extras.append([v['type'],rounded(np.asarray(g.coords)[:,:2])])
        elif g.geom_type=='Polygon':
            extras.append([v['type'],rounded(g.exterior.coords)])
    canopy = [rounded(row) for row in (co.points[:,2,:2],co.points[:,3,:2],co.points[:,-1,:2])]
    payload = dict(before=relief(old,res),after=relief(new,res),delta=delta_map(),
        bounds=[x[0]-res/2,y[0]+res/2,len(x)*res,len(y)*res],qt=roads,r=r,extras=extras,
        profile=rounded(np.column_stack((co.s,co.center,co.raw[:co.n,0],co.z)),5),
        bands=canopy,sections=sec,cap=rounded(extreme),capLine=rounded(co.points[cap,:,:2]))
    template=Path(__file__).with_name('review.html').read_text(encoding='utf8')
    text=json.dumps(payload,separators=(',',':'),allow_nan=False).replace('<',r'\u003c')
    (out/'Review.html').write_bytes(template.replace('__DATA__',text).encode())
