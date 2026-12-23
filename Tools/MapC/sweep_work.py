"""Boathouse P7/R7. Offline low-speed articulated clearance study in east/north metres."""
import argparse
import json
import math
from pathlib import Path
import struct

import numpy as np
from osgeo import ogr
from PIL import Image, ImageDraw, ImageFont
import shapely as sh

try:
    from . import access
except ImportError:
    import access


check = access.check
LINKS = ('IN_Y', 'DRIVE_Y', 'YARD_EXIT', 'HAY_GATE')
# Provisional metres. Body lengths measured from respective axles.
WB, HITCH, DRAWBAR = 2.45, .9, 3.6
TRACTOR = (-.8, WB + .8, 2.4)
TOOL = (-1.45, 1.35, 3.)
TRACTOR_TRACK, TOOL_TRACK = 1.80, 2.
LOCK_DEG, MIN_RADIUS = 36., 6.2


def left(v):
    return v[..., ::-1]*[-1., 1.]


def unit(angle):
    return np.stack((np.cos(angle), np.sin(angle)), axis=-1)


def route(data):
    lines = [data['links'][k]['geom'] for k in LINKS]
    check(all(a.coords[-1] == b.coords[0] for a,b in zip(lines,lines[1:])), 'Disconnected')
    return np.vstack([np.array(lines[0].coords)] + [np.array(g.coords)[1:] for g in lines[1:]])


def rear_path(xy, step):
    """Straight segments and tangent arcs. Curvature jumps assume stopping to steer."""
    v = np.diff(xy, axis=0)
    headings = np.unwrap(np.arctan2(v[:, 1], v[:, 0]))
    turns = np.r_[0., np.diff(headings), 0.]
    trim = MIN_RADIUS*np.tan(abs(turns)*.5)
    trim[0] = trim[-1] = 11.  # Stage entirely on private ground, beyond both gates.
    parts = []
    for i, heading in enumerate(headings):
        length = np.linalg.norm(v[i]) - trim[i] - trim[i+1]
        check(length > 0., 'No room for tangent')
        parts.append((length,0.))
        angle = turns[i+1]
        if abs(angle) > 1.e-9:
            parts.append((abs(angle)*MIN_RADIUS, np.sign(angle)/MIN_RADIUS))
    ds, k = np.concatenate([np.tile((s/math.ceil(s/step),curvature),
                                     (math.ceil(s/step),1)) for s,curvature in parts]).T
    yaw = headings[0] + np.r_[0.,np.cumsum(ds*k)]
    delta = unit(yaw[:-1]+ds*k*.5)*(ds*np.sinc(ds*k/(2*np.pi)))[:,None]
    rear = xy[0]+trim[0]*unit(yaw[0])+np.vstack(([0.,0.],np.cumsum(delta,axis=0)))
    check(np.linalg.norm(rear[-1]+trim[-1]*unit(yaw[-1])-xy[-1]) < 1.e-6, 'Endpoint')
    inner_lock = np.degrees(np.arctan2(WB*abs(k),1.-.5*TRACTOR_TRACK*abs(k)))
    check(inner_lock.max() <= LOCK_DEG, 'Excessive inside steering')
    return rear, yaw, ds, k


def trace(xy, step):
    rear, yaw, ds, k = rear_path(xy, step)
    # Zero sideways velocity at the towed axle, including the backward hitch offset.
    tool = np.empty_like(yaw)
    tool[0] = yaw[0]
    for i, (s, curvature) in enumerate(zip(ds, k)):
        a = yaw[i]-tool[i]
        def rate(angle):
            return (math.sin(angle)-HITCH*curvature*math.cos(angle))/DRAWBAR
        r1 = rate(a)
        r2 = rate(a+s*.5*(curvature-r1))
        r3 = rate(a+s*.5*(curvature-r2))
        r4 = rate(a+s*(curvature-r3))
        tool[i+1] = tool[i]+s*(r1+2*r2+2*r3+r4)/6.
    h, u = unit(yaw),unit(tool)
    pin = rear-HITCH*h
    axle = pin-DRAWBAR*u
    slip = np.sum(np.diff(axle,axis=0)*left(unit((tool[1:]+tool[:-1])*.5)),axis=1)/ds
    check(abs(slip).max() < .001 and abs(yaw-tool).max() < np.pi/2, 'Invalid articulation')
    pairs = [(rear+WB*h,h,TRACTOR_TRACK),(rear,h,TRACTOR_TRACK),(axle,u,TOOL_TRACK)]
    wheels = np.stack([p+side*w*left(d) for p,d,w in pairs for side in (.5,-.5)],axis=1)
    return rear,yaw,ds,k,tool,pin,axle,wheels


def rectangles(p, d, body):
    back, front, width = body
    return np.stack([p + x*d + y*width*left(d)
                     for x,y in ((back,.5),(front,.5),(front,-.5),(back,-.5))],axis=-2)


def envelope(boxes):
    # Adjacent-pose hulls fill the intervals, including moving rear corners.
    pairs = np.concatenate((boxes[:-1],boxes[1:]),axis=1)
    return sh.union_all(sh.convex_hull(sh.multipoints(pairs)))


def ground(folder):
    """Union the existing private loose triangles, never grant access by proximity."""
    with (folder/'Surface.bin').open('rb') as f:
        magic,na,nv,nf = struct.unpack('<8sIII',f.read(20))
        check(magic == b'SADDLE01','Unexpected surface')
        f.seek(48*na,1)
        v = np.fromfile(f,'<f8',nv*3).reshape(nv,3)[:,:2]*[1.,-1.]
        faces = np.fromfile(f,'<u4',nf*4).reshape(nf,4)[:,:3]
    tags = np.fromfile(folder/'FaceInfo.bin','<u4').reshape(nf,4)
    tri = v[faces[np.all(tags == [0,0,2,2],axis=1)]]
    check(len(tri) > 0, 'Missing work tracks')
    return sh.coverage_union_all(sh.polygons(tri))


def obstacles(folder, data, world):
    # Match FarmMarker and the FieldRows canopy in BoathousePlaces.inl.
    gate,posts = [],[]
    sites = np.loadtxt(folder/'FarmSites.txt')
    check(sites.shape == (21,6), 'Unexpected site register')
    barn = data['buildings']['HAY_BARN']['geom']
    dx,dy = np.array(access.FOOTPRINT['barn'])/2
    fixed = sh.box(barn.x-dx,barn.y-dy,barn.x+dx,barn.y+dy)
    for kind,x,y,_,tx,ty in sites:
        if kind == 3:
            check((x,-y) == barn.coords[0] and (tx,ty) == (-1.,0.),'Barn changed')
        if kind not in (8,9):
            continue
        t = np.array([tx,-ty])
        r = -left(t)
        def box(a,b,l,w):
            return sh.Polygon(rectangles(np.array([x,-y])+a*t+b*r,t,(-l/2,l/2,w)))
        sign = 1 if kind == 8 else -1
        posts += [box(0,0,.242,.242),box(0,sign*2.76,.175,.175),box(0,sign*1.38,.098,2.76)]
        if sign > 0:
            gate += [box(1.48,.12,2.96,.083),box(2.94,.12,.08,.08)]
    check(len(gate) == 12 and len(posts) == 36 and (sites[:,0]==3).sum()==1,'Lost farm site')
    crops = []
    rows = np.loadtxt(folder/'FieldRows.txt')
    for row in np.split(rows,np.flatnonzero(np.diff(rows[:,0]))+1):
        coords = row[:,1:3]*[1,-1]
        lateral = left(coords[1]-coords[0])
        lateral *= (1.09 if row[0,4]==2 else 1.55)/np.linalg.norm(lateral)
        crops.append(sh.Polygon(np.vstack((coords+lateral,coords[::-1]-lateral))))
    db = ogr.Open(str(world/'World/water.gpkg'),0)
    banks = [row['geom'].buffer(row['bank_half_width_m'],quad_segs=64)
             for row in access.records(db.GetLayerByName('channels'))]
    result = dict(barn=fixed,gate=sh.union_all(gate),posts=sh.union_all(posts),
                  drainage=sh.GeometryCollection(banks),crop_edge=sh.GeometryCollection(crops),
                  crop_boundary=sh.union_all([data['patches'][k]['geom'] for k in ('BEND','POINT')]))
    check(all(g.is_valid and not g.is_empty for g in result.values()), 'Invalid obstacle')
    return result


def clearances(swept, solids):
    values = {}
    for key, shape in solids.items():
        check(not swept.intersects(shape), 'Blocked by '+key)
        values[key] = sh.shortest_line(swept,shape)
    return values


def excursions(center, paths):
    # Extend tangent beyond staging to avoid a false end-of-path excursion.
    delta = np.diff(center, axis=0)[[0,-1]]
    before,after = 8*delta/np.linalg.norm(delta,axis=1)[:,None]
    axis = sh.LineString(np.vstack((center[0]-before,center,center[-1]+after)))
    points = sh.points(paths.reshape(-1,2))
    worst = points[np.argmax(sh.distance(points,axis))]
    return sh.shortest_line(worst,axis)


def measure(xy, step, surface, solids):
    rear,yaw,ds,k,tool,pin,axle,wheels = trace(xy,step)
    tractor = rectangles(rear,unit(yaw),TRACTOR)
    cart = rectangles(axle,unit(tool),TOOL)
    check(not sh.intersects(sh.polygons(tractor),sh.polygons(cart)).any(),'Self overlap')
    parts = dict(tractor=envelope(tractor), implement=envelope(cart),
                 tongue=envelope(rectangles(axle,unit(tool),(0,DRAWBAR,.18))),
                 coupling=envelope(rectangles(rear,unit(yaw),(-HITCH,0,.18))))
    swept = sh.union_all(list(parts.values()))
    gaps = clearances(swept,solids)
    tracks = sh.linestrings(wheels.transpose(1,0,2))
    path = sh.multilinestrings(tracks)
    check(surface.covers(path),'Wheel center off loose track')
    gaps['wheel_edge'] = sh.shortest_line(path,surface.boundary)

    # Extend beyond the straight-track width, so a straight, rigid width check
    # and the tractor alone both miss the obstruction on the inside of the turn.
    cut = excursions(rear,axle)
    tail = excursions(axle,cart[:,[0,3]])
    width_only = sh.LineString(rear).buffer(TOOL[2]/2)
    spill = parts['implement'].difference(width_only.union(parts['tractor']))
    region = spill.intersection(sh.Point(cut.coords[0]).buffer(5.))
    probe = sh.maximum_inscribed_circle(region,tolerance=.01)
    check(probe.length > .12,'No inside-cut fixture')
    block = sh.Point(probe.coords[0]).buffer(.12)
    check(block.disjoint(parts['tractor']) and block.disjoint(width_only),'Bad fixture')
    try:
        clearances(swept,{'inside post':block})
    except ValueError as exc:
        check(str(exc) == 'Blocked by inside post','Unexpected rejection')
    else:
        raise AssertionError('Accepted blocked turn')

    metrics = {key:line.length for key,line in gaps.items()}
    metrics.update(inside_cut=cut.length, tail_extra=tail.length-TOOL[2]/2)
    info = dict(length_m=ds.sum(), limits_m=metrics, closest_en={key:list(line.coords) for key,line in gaps.items()},
                articulation_deg=np.degrees(abs(yaw-tool)).max(),
                inner_lock_deg=math.degrees(math.atan2(WB,MIN_RADIUS-TRACTOR_TRACK*.5)),
                blocked_rejected_en=probe.coords[0])
    samples = np.column_stack((np.r_[0.,np.cumsum(ds)],rear,yaw,np.r_[k,0.],pin,axle,tool,wheels.reshape(len(rear),12)))
    return info, samples, parts, tracks, block, gaps


def draw(file, title, solids, private, parts, tracks, block, gaps):
    """North-up detail, identical extent in both directions."""
    image = Image.new('RGB',(2400,1330),'#183433')
    d = ImageDraw.Draw(image)
    def label(x,y,text,size=31,color='#f5f4e8'):
        try:
            font = ImageFont.truetype('segoeuib.ttf',size)
        except OSError:
            font = ImageFont.load_default(size=size)
        d.text((x,y),text,font=font,fill=color)
    def points(line):
        return [(round(18.75*(x+6204)),round(180-18.75*(y+6587))) for x,y in line.coords]
    def fill(shape,color):
        for piece in sh.get_parts(shape.intersection(sh.box(-6204,-6641,-6076,-6587))):
            if piece.geom_type == 'Polygon':
                d.polygon(points(piece.exterior),fill=color)
                for hole in piece.interiors:
                    d.polygon(points(hole),fill='#183433')
    fill(private,'#b6ae92')
    fill(solids['barn'],'#914a34')
    for key in ('gate','posts'):
        fill(solids[key],'#ffe6ab')
    for key,part in parts.items():
        fill(part,'#d78e42')
    for key,color in [('implement','#ffce81'),('tractor','#bdf1e8')]:
        d.line(points(parts[key].exterior),fill=color,width=5)
    for i,line in enumerate(tracks):
        d.line(points(line),fill='#213336' if i < 4 else '#ffffff',width=3)
    for key in ('barn','gate','posts'):
        d.line(points(gaps[key]),fill='#fffce0',width=5)
    x,y = points(block.centroid)[0]
    d.ellipse((x-13,y-13,x+13,y+13),fill='#d33224',outline='#ffffff',width=3)
    label(56,24,title,54)
    label(58,106,'BOATHOUSE  /  PRIVATE EQUIPMENT  /  PLAN STUDY',29,'#9fcdbe')
    label(1870,107,'NORTH UP      10 m',27)
    d.line([(2162,127),(2350,127)],fill='#fffce0',width=6)
    label(1003,357,'HAY BARN',31)
    label(1003,410,'11 x 22 m',28)
    label(1003,455,f"{gaps['barn'].length:.2f} m clear",27)
    label(1537,404,'YARD GATE')
    label(431,807,'HAY GATE')
    label(58,1219,'Tan  /  loose track       Amber  /  full sweep       Pale green  /  tractor outline       Cream  /  implement outline',32)
    label(58,1271,'Dark  /  tractor wheels       White  /  implement wheels       Red  /  injected obstruction only',31,'#b7dcd0')
    image.resize((1800,998),Image.Resampling.LANCZOS).save(file)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('package',type=Path,help='Original Boathouse package')
    parser.add_argument('world',type=Path,help='Groundwork root containing World')
    parser.add_argument('bakes',type=Path,help='Directory containing P7 and R7')
    parser.add_argument('out',type=Path)
    args = parser.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    report = {}
    for name,case in (('P7','proposal'),('R7','revision')):
        folder = args.bakes/name
        data = access.read(args.package,case)
        check(json.loads((folder/'Surface.json').read_text())['case'] == case,'Wrong exported layout')
        solids = obstacles(folder,data,args.world)
        surface = ground(folder)
        course = route(data)
        check(len(course)==7 and np.allclose(course[3],[-6143.,-6629.],rtol=0.),'Review steering line')
        for direction,xy in [('hay',course),('yard',course[::-1])]:
            key = name+'-'+direction
            nominal = trace(xy,.05)[-1]
            lost = sh.multilinestrings(sh.linestrings(nominal.transpose(1,0,2))).difference(surface)
            # Swing wide through the exit. Adjust the driver path, never the map.
            driven = xy.copy()
            driven[3] += [.10,-.56]
            coarse = measure(driven,.1,surface,solids)[0]['limits_m']
            info,samples,parts,tracks,fixture,gaps = measure(driven,.05,surface,solids)
            end = -1 if direction=='hay' else 0
            hay = data['patches']['AGP']['geom']
            check(hay.contains(sh.MultiPoint(samples[end,10:].reshape(-1,2))),'Equipment fails to reach hay')
            fine = info['limits_m']
            info['uncorrected_total_wheel_m_off_track'] = lost.length
            info['step_delta_m'] = max(abs(fine[k]-v) for k,v in coarse.items())
            check(info['step_delta_m'] < .002,'Refine sample interval')
            check(fine['wheel_edge'] > .125, 'Insufficient wheel margin')
            report[key] = info
            title = 'To hay  /  westbound' if direction=='hay' else 'To yard  /  eastbound'
            draw(args.out/(key+'.png'),name+'    '+title,solids,surface,parts,tracks,fixture,gaps)
            names = 'front_left front_right rear_left rear_right implement_left implement_right'
            header = 's_m,rear_e,rear_n,yaw_rad,curvature_per_m,pin_e,pin_n,axle_e,axle_n,tool_rad,'
            header += ','.join(n+'_'+axis for n in names.split() for axis in ('e','n'))
            np.savetxt(args.out/(key+'.csv'),samples,delimiter=',',fmt='%.7f',comments='',header=header)
            (args.out/(key+'.json')).write_text(json.dumps({k:sh.geometry.mapping(p) for k,p in parts.items()}))
            print(key, {k:round(v,4) for k,v in fine.items()},info['step_delta_m'],lost.length)
    (args.out/'summary.json').write_text(json.dumps(report,indent=2,allow_nan=False)+'\n')


if __name__ == '__main__':
    main()
