"""Visual-only surveyed turning head. Run with QGIS Python after paddles.py.

python -B Tools/MapC/landing_skin.py KIT DECK NEW_FILE

ROADCUT1 stores parent face indices and barycentrics as on Hymnal Lane.
The Landing decoder reads the third corner value as metres of pavement
remaining, gravel wear (0..1), or metres into grass for finishes 4, 2, 0.
"""
import argparse
from pathlib import Path
import struct
import zlib

import numpy as np
import shapely as sh

import paddles
import road_skin
from region import check, LANE, SHOULDER, APRON, YARD
from waterfront import Terrain


def smooth(t):
    t = np.clip(t, 0., 1.)
    return t*t*(3.-2.*t)


def survey(kit, deck):
    """Tie the R2 public reservation to the terminal station, never the shop."""
    m = Terrain(deck/'Surface.bin')
    roads = paddles.survey(deck, m)
    plan, _, _, _ = paddles.read_study(kit, m, roads)
    axis, half = roads[63]
    pads = np.loadtxt(deck/'Pads.txt', ndmin=2)
    pad = pads[pads[:,0]==63]
    check(len(pad)==1 and np.allclose(pad[0,1:6],axis[-1,1:],atol=.001,rtol=0.),
          'Reconcile terminal axis and turning space')
    center, tangent, radius = axis[-1,1:3], axis[-1,4:], pad[0,6]
    frame = np.column_stack([tangent, tangent[::-1]*[-1,1]])
    check(abs(np.linalg.det(frame)-1.)<1.e-6 and 3*half < radius, 'Review terminal frame')
    check(plan['PAD'].hausdorff_distance(sh.Point(center).buffer(radius,quad_segs=96))<.01,
          'Reconcile GIS turning reservation')
    return m, center, frame, half, radius


def margin(center, frame, radius):
    """A few centimetres of edge loss and loose aggregate along the surveyed arc."""
    a = np.linspace(0, 2*np.pi, int(np.ceil(2*np.pi*radius/.16)), endpoint=False)
    rim = radius+.037*np.sin(15*a)+.034*np.cos(43*a+.3)+.023*np.sin(97*a)
    return sh.Polygon(center+np.column_stack([rim*np.cos(a),rim*np.sin(a)])@frame.T)


def refine(rows, mask):
    """Split large faces only. The children keep the parent's height basis."""
    tri = rows['corners'][mask].astype(float)
    a,b,c = tri.transpose(1,0,2)
    x,y,z = .5*(a+b),.5*(b+c),.5*(c+a)
    pieces = np.tile(rows[mask],4)
    pieces['corners'] = np.array([[a,x,z],[b,y,x],[c,z,y],[x,y,z]]).transpose(0,2,1,3).reshape(-1,3,3)
    return np.concatenate([rows[~mask],pieces])


def position(rows, m):
    tri = m.xyz[m.faces[rows['face'],:3],:2]
    return tri[:,:1]+rows['corners'][:,:,:2].astype(float)@(tri[:,1:]-tri[:,:1])


def wear(xy, radius, half, inset):
    """Broad overlapping arcs of compacted gravel, fading to a damp outside rim."""
    along, right = xy.transpose(2,0,1)
    r = np.hypot(along,right)
    a = np.arctan2(right,along)
    variation = .047*np.sin(1.57*along+.41*right)+.043*np.cos(right*1.91-along*.85)
    # Frequent turns use the far arc. At the throat, the arcs fan in towards
    # the surveyed lane rather than drawing a circular track across the seal.
    arc = r-radius*.60+.45*np.sin(3*a)+.76*np.sin(a+.74)
    track = np.exp(-((abs(arc)-.79)/.83)**2)
    sweep = np.exp(-(arc/3.)**2)*(.65+.35*np.cos(a))
    mouth = np.exp(-((abs(right)-half*.48)/1.45)**2)*smooth((2.-along)/4.)
    approach = smooth((-along-radius*.53)/(.42*radius))
    scatter = .43+.20*sweep+.15*track+.26*mouth+variation
    edge = smooth(inset/(1.42+.19*np.sin(7*a)))
    weight = (.03+variation*.27)*(1.-edge)+edge*scatter
    # Rejoin the unmodified dirt shoulder on the approach.
    return np.clip(weight+approach*smooth((half+.45-abs(right))/.26)*(.72-weight),0.,1.)


def landing(kit, deck, setback=0., paths=()):
    m, center, frame, half, radius = survey(kit,deck)
    rim = margin(center,frame,radius)
    distance = np.linalg.norm(m.xyz[:,:2]-center,axis=1)
    ids = np.flatnonzero(distance[m.faces[:,:3]].min(1)<radius+1.4)
    tags = m.tags[ids]
    check(np.all(((tags[:,0]==63)&np.isin(tags[:,3],[LANE,SHOULDER,APRON,YARD])) |
                 (tags==0).all(1)), 'Unexpected feature in the public turn')
    tri = m.xyz[m.faces[ids,:3],:2]
    lane = tags[:,3]==LANE
    if setback:
        # The last lane faces retain route ownership but now carry pad gravel.
        end = ((tri-center)@frame)[:,:,0].mean(1)>-setback
        check(np.all(tags[lane,2]==np.where(end[lane],2,1)), 'Review terminal station')
        lane &= ~end
    check(lane.any() and (tags[lane,2]==1).all(), 'Review approach material')
    seal = sh.union_all(sh.polygons(tri[lane]))
    rows = road_skin.cuts(tri,ids,seal,rim)
    # Keep the actual bitumen and 18 cm shoulder. Only the worn perimeter
    # spans a mix of two traction classes on the original coarse triangles.
    rows['finish'][m.tags[rows['face'],3]==SHOULDER] = 2
    source = m.tags[rows['face']]
    if setback:
        rows['finish'][(source[:,3]==LANE)&(source[:,2]==2)] = 2
    check(np.array_equal(rows['finish']==4,(source[:,3]==LANE)&(source[:,2]==1)),'Seal mismatch')
    # Sample wear over long diagonals. Resolve crumbling paint-free bitumen
    # separately over the last metre rather than densifying the entire turn.
    for level in range(4):
        p = (position(rows,m)-center)@frame
        lip = (rows['finish']==4)&(p[:,:,0].max(1)>-setback-.92)
        broad = (rows['finish']!=4)&(np.linalg.norm(np.roll(p,1,1)-p,axis=2).max(1)>.86)
        rows = refine(rows,lip | (broad & (level<2)))
    rows = rows[np.argsort(rows['face'],kind='stable')]
    pts = position(rows,m)
    local = (pts-center)@frame
    d = sh.distance(sh.points(pts),rim.boundary)
    loose = rows['finish']==2
    d[loose] = wear(local[loose],radius,half,d[loose])
    # A pedestrian tie wears through the grassy perimeter on both sides.
    # Fade back into the existing gravel and walking surface within a metre.
    if paths:
        near = (rows['finish']!=4) & (np.abs(np.linalg.norm(local,axis=2)-radius).min(1)<1.5)
        for path,half_width in paths:
            distance = sh.distance(sh.points(pts[near]),path)
            weight = smooth((half_width+.48-distance)/.86)
            weight *= smooth(1.-abs(np.linalg.norm(local[near],axis=2)-radius)/1.35)
            target = np.where(loose[near,None],.56,1.)
            d[near] = np.maximum(d[near],weight*target)
    sealed = rows['finish']==4
    along, right = local[sealed].transpose(2,0,1)
    chip = .08*np.sin(right*5.9)+.046*np.sin(right*16.+along*3.1)
    retreat = .13+chip+.19*smooth((abs(right)-half+.48)/.48)
    d[sealed] = np.maximum(0.,-along-setback-retreat)
    rows['corners'][:,:,2] = d
    print('Landing cuts',len(rows),'finish 0/2/4',np.bincount(rows['finish'])[::2])
    return rows


def bake(kit, deck, setback=0., paths=()):
    rows = landing(kit,deck,setback,paths)
    hashes = [zlib.crc32((deck/k).read_bytes()) for k in ('Surface.bin','FaceInfo.bin')]
    return struct.pack('<8s4I',b'ROADCUT1',*hashes,len(rows),zlib.crc32(rows))+rows.tobytes()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('kit','deck','out'):
        parser.add_argument(key,type=Path)
    args = parser.parse_args()
    payload = bake(args.kit,args.deck)
    with args.out.open('xb') as stream:
        stream.write(payload)
