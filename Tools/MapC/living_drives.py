"""Private approaches over the unmodified Roads 01 surface (metres ESU).

Use the QGIS interpreter. No public graph edits. All output is relative to a
separate destination. Runtime must classify the same triangles as gravel.
"""
import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
import shapely as sh

from expansion02 import check, old, r, check_region


def address(row):
    return f'parish:{row[0]:.4f}:{row[1]:.4f}'


def footprint(row):
    x, y, _, dx, dy, w, d = row
    return sh.Polygon(np.array([[d,w],[d,-w],[-d,-w],[-d,w]]) @
                      np.array([[dx,dy],[-dy,dx]])*.5 + [x,y])


def terrain(yard):
    a, v, f, tags, _ = old.load(yard)
    a[:, 2] *= -1
    v[:, 1] *= -1
    # Coarse sorted triangle index for efficient local queries. Include
    # every face intersecting the site's bounds, including long banks.
    xy = v[f[:, 0], :2]
    lo, hi = xy.copy(), xy.copy()
    for j in [1, 2]:
        other = v[f[:, j], :2]
        np.minimum(lo, other, out=lo)
        np.maximum(hi, other, out=hi)
    order = np.argsort(lo[:, 0])
    mins = lo[order,0]
    span = np.max(hi[:,0]-lo[:,0])
    roads = {}
    for k, i, n, *details in old.rows(yard, 'Roads'):
        path = a[int(i):int(i)+int(n), 1:3]
        roads[int(k)] = sh.LineString(path)
    def near(bounds):
        x,y,X,Y = bounds
        sel = order[np.searchsorted(mins,x-span):
                    np.searchsorted(mins,X,side='right')]
        sel = sel[(hi[sel,0]>=x)&(hi[sel,1]>=y)&(lo[sel,1]<=Y)]
        return f[sel],tags[sel]
    return roads, v, near


def restrictions(yard):
    blocks = []
    for line in (yard/'RoadsSigns.txt').read_text().splitlines():
        x,y,_,_,_,w,*_ = map(float, line.split('|')[0].split())
        blocks.append(sh.Point(x,y).buffer(w*.5+.6))
    for code, *parts in old.rows(yard,'RoadsControls'):
        if code in ('STOP','YIELD'):
            blocks.append(sh.Point(*map(float,parts[:2])).buffer(1.1))
    for _,x,y,_ in old.rows(yard,'Junctions'):
        blocks.append(sh.Point(float(x),float(y)).buffer(15))
    water = np.loadtxt(yard/'Water.txt')
    for key in np.unique(water[:,0]):
        rows = water[water[:,0]==key]
        blocks.append(sh.LineString(rows[:,2:4]).buffer(rows[:,5].max()+1.))
    return blocks


def turnout_profile(yard):
    """A four-lane bake selects the access treatment for the whole district.

    Widths here only locate the turn radii. The final seam comes from the
    actual lane and sealed shoulder triangles, including their camber.
    """
    half = {int(row[0]):float(row[6]) for row in old.rows(yard,'Roads')}
    if max(half.values()) < 7.:
        return {}
    return {k:w+(1.55 if w>=7. else 0.) for k,w in half.items()}


def turnout(patch, street, station, axis, sealed, width, radius):
    """Open a tangent return either side of the private throat.

    Interpolate the approach centre at road-normal depths. A skew or a
    curved residential approach then keeps its offset through the flare.
    The inner end overlaps pavement temporarily for exact clipping.
    """
    base = np.asarray(axis.coords[0])
    tangent = (np.asarray(street.interpolate(station+1.).coords[0]) -
               np.asarray(street.interpolate(station-1.).coords[0]))
    tangent /= np.linalg.norm(tangent)
    normal = tangent[::-1]*[-1.,1.]
    points = sh.get_coordinates(axis)-base
    if points[1]@normal<0:
        normal *= -1.
    run = points@normal
    stop = int(np.argmax(run>=sealed+radius))
    if not stop:
        return patch
    theta = np.linspace(0.,np.pi*.5,13)
    depth = np.r_[sealed-.65,sealed+radius*(1.-np.cos(theta))]
    span = np.r_[width*.5+radius,width*.5+radius*(1.-np.sin(theta))]
    shift = np.interp(depth,run[:stop+1],points[:stop+1]@tangent)
    centre = base+depth[:,None]*normal+shift[:,None]*tangent
    edge = span[:,None]*tangent
    fan = sh.Polygon(np.vstack((centre+edge,(centre-edge)[::-1])))
    return patch.union(fan)


def sealed_faces(tags):
    # MapCIndex maps asphalt, chip seal and flush concrete curbs to
    # firm contact. Keep all three exposed even across private openings.
    return (tags[:,3]==r.LANE) | ((tags[:,3]==r.SHOULDER) & np.isin(tags[:,2],[1,4,5]))


def drape(patch, vertices, faces, tags, road, sealed=False):
    """Clip a driveway to each support triangle, including the shoulder.
    Never paint over a travel lane. Require an actual shared tie edge.
    """
    mesh = sh.polygons(vertices[faces,:2])
    hits = np.flatnonzero(sh.intersects(mesh, patch))
    pieces = sh.intersection(mesh[hits],patch)
    areas = sh.area(pieces)
    if abs(areas.sum()-patch.area)>1.e-5:
        return 'support hole or overlapping layers'
    lanes = sealed_faces(tags[hits]) if sealed else tags[hits,3]==r.LANE
    if np.any(tags[hits[lanes],0]!=road):
        return 'second pavement'
    if areas[lanes].sum()<1.:
        return 'no pavement tie'
    if np.any(np.isin(tags[hits,3],[r.YARD,r.BANK,r.PATCH])):
        return 'existing apron, bank or junction'
    shapes = pieces[~lanes & (areas>1.e-9)]
    joined = sh.union_all(shapes)
    if joined.geom_type!='Polygon' or joined.interiors:
        return 'fragmented driveway'
    # Distinct clipped polygons share exact source seams even on cambers.
    tris = sh.get_parts(sh.constrained_delaunay_triangles(shapes))
    pts = sh.get_coordinates(tris).reshape(-1,4,2)[:,:3]
    s,t = (pts[:,1:]-pts[:,:1]).transpose(1,0,2)
    det = s[:,0]*t[:,1]-s[:,1]*t[:,0]
    pts[det<0] = pts[det<0,::-1]
    pts = pts[np.abs(det)>2.e-7].reshape(-1,2)
    height = check_region.sample(vertices,faces,pts)
    return np.column_stack([pts,height]).reshape(-1,9),joined


def sweep(start,normal,court,front,reach,radius=7.):
    """Straight bank crossing and contour traverse with tangent fillets."""
    corners = np.array([start,start+normal*reach,court+front*(radius+2),court])
    legs = np.diff(corners,axis=0)
    lengths = np.linalg.norm(legs,axis=1)
    if lengths.min()<1:
        return
    tangents = legs/lengths[:,None]
    angles = np.arctan2(tangents[:-1,0]*tangents[1:,1]-tangents[:-1,1]*tangents[1:,0],
                        (tangents[:-1]*tangents[1:]).sum(axis=1))
    trim = radius*np.tan(abs(angles)*.5)
    if min(lengths-np.r_[trim,0]-np.r_[0,trim])<.1:
        return
    path = [start]
    for i,angle in enumerate(angles):
        leg = tangents[i]
        radial = leg[::-1]*[1,-1]*np.sign(angle)*radius
        center = corners[i+1]-leg*trim[i]-radial
        turn = np.linspace(0,angle,max(2,int(abs(angle)*radius/.3)))[:,None]
        path.extend(center+np.cos(turn)*radial+np.sin(turn)*radial[::-1]*[-1,1])
    return np.vstack([path,court])


def candidate(xy, front, width, depth, street, offset, bend, side, drive_width, contour=0):
    right = np.array([-front[1],front[0]])
    face = xy+front*(depth*.5)
    court = face+front*4.8+right*side*min(2.7,width*.2)
    station = street.project(sh.Point(court))+offset
    if not 16 < station < street.length-16:
        return
    start = np.asarray(street.interpolate(station).coords[0])
    tangent = np.asarray(street.interpolate(station+1).coords[0])-start
    normal = np.array([-tangent[1],tangent[0]])
    if normal@(court-start)<0:
        normal *= -1
    length = np.linalg.norm(court-start)
    if length < 8 or normal@(court-start)<(min(13., length*.3) if contour else length*.72):
        return
    # Smooth cubic tapers in perpendicular to the road, then straightens
    # toward the house. Vary the arc in deeper yards only.
    if contour>1:
        path = sweep(start,normal,court,front,contour)
        if path is None:
            return
    else:
        u = np.linspace(0.,1.,max(6,int(length/(.35 if contour else 3))))[:,None]
        reach = min(length*.36,normal@(court-start)*.80) if contour else length*.36
        setback = min(19.,length*.32) if contour else length*.32
        path = ((1-u)**3*start+3*u*(1-u)**2*(start+normal*reach)
                +3*u*u*(1-u)*(court+front*setback)+u**3*court)
        path += (np.sin(u*np.pi)**2)*bend*right
    axis = sh.LineString(path)
    if not axis.is_simple:
        return
    corridor = axis.buffer(drive_width*.5,cap_style='flat',join_style='mitre')
    court_box = sh.Polygon(court+np.array([[2,2.6],[2,-2.6],[-2,-2.6],[-2,2.6]]) @
                           np.array([front,right]))
    walk = sh.LineString([court, face+front*1.5]).buffer(.62,cap_style='flat')
    patch = sh.union_all([corridor,court_box,walk])
    return station,axis,patch


def frontage_options(street,xy,side):
    """Widen the frontage search on steep lots and near road ends.
    Face the road at the public tie, then curve along the contour to
    the private court. No modification of the original vertical profile.
    """
    step = street.project(sh.Point(xy))
    for distance in (19,28,36,46,58,72,88,104,120,*range(145,521,25)):
        for sign in (side,-side):
            offset = distance*sign
            if not 13 < step+offset < street.length-13:
                continue
            for reach in ((1,16,21) if distance<=120 else (32,)):
                yield offset,0.,side,reach


def profile(vertices,faces,axis,width):
    dist = np.linspace(0,axis.length,int(np.ceil(axis.length/.4))+1)
    route = sh.get_coordinates(sh.line_interpolate_point(axis,dist))
    tangent = np.gradient(route,axis=0)
    tangent /= np.linalg.norm(tangent,axis=1)[:,None]
    side = tangent[:,::-1]*[-1,1]
    xy = np.vstack([route,route+side*width*.46,route-side*width*.46])
    z = check_region.sample(vertices,faces,xy).reshape(3,-1)
    grade = abs(np.diff(z,axis=1)/np.diff(dist)).max()
    cross = abs(z[1]-z[2]).max()/(width*.92)
    step = min(len(dist)-1,round(5/(dist[1]-dist[0])))
    running = abs((z[:,step:]-z[:,:-step])/(dist[step:]-dist[:-step])).max()
    turn = np.linalg.norm(np.diff(tangent,axis=0),axis=1)/np.diff(dist)
    return dict(running_pct=round(float(running*100),3),grade_pct=round(float(grade*100),3),
                crossfall_pct=round(float(cross*100),3),
                radius_m=round(float(1./max(turn.max(),.0001)),2),
                length_m=round(axis.length,3),
                path=np.column_stack([route,z[0]]).round(5).tolist())


def plan(profile_root,extra=(),overrides=None,surface=None):
    """extra entries are id, east, south, z, front E/S, full width and depth.
    overrides maps id to a signed mouth offset in m along the public road.
    """
    yard = Path(profile_root)/'Yard'
    rows = np.loadtxt(yard/'Parish.txt')
    sites = {address(row):row for row in rows[1:]}
    for uid,*data in extra:
        check(uid not in sites and len(data)==7,'Duplicate or malformed house')
        sites[uid] = np.array(data,dtype=float)
    roads,v,near = surface if surface is not None else terrain(yard)
    sealed = turnout_profile(yard)
    obstacles = restrictions(yard)+[footprint(rows[0])]
    obstacles += [sh.Point(float(x),float(y)).buffer(float(w)*.5+3.)
                  for x,y,_,_,_,w in old.rows(yard,'Closures')]
    obstacles += [footprint(row) for row in sites.values()]
    blocked = sh.STRtree(obstacles)
    placed, results, triangles = [], [], []
    first = 0
    for uid,row in sorted(sites.items()):
        marker = sh.Point(*row[:2])
        front = row[3:5]
        check(abs(np.linalg.norm(front)-1)<1.e-5,'Invalid front vector')
        seed = int.from_bytes(hashlib.sha256(uid.encode()).digest()[:4],'little')
        side = [-1,1][seed%2]
        width = [3.35,3.6,3.8][(seed//2)%3]
        site = dict(id=uid,home=row[:3].tolist(),status='hold',reason='no nearby road')
        results.append(site)
        options = sorted((road.distance(marker),k) for k,road in roads.items())
        for distance,k in options[:3]:
            if distance>options[0][0]+25 or distance>180:
                break
            bend = min(8.,max(0.,distance-30)*.14)*side
            choices = [(side*2,bend,side),(0,0,-side),(-7,0,side),(7,0,-side),
                       (-15,0,-side),(15,0,side),(-24,0,side),(24,0,-side)]
            if uid in (overrides or {}):
                choices = [(overrides[uid],0,side)]
            choices = [(*args,0) for args in choices]
            if uid.startswith('parish:') and uid not in (overrides or {}):
                choices.extend(frontage_options(roads[k],row[:2],side))
            for offset,sway,direction,contour in choices:
                attempt = candidate(row[:2],front,*row[5:],roads[k],offset,sway,direction,width,contour)
                if not attempt:
                    if 'grade_pct' not in site:
                        site.update(reason='junction, setback or turning angle')
                    continue
                station,axis,patch = attempt
                if sealed:
                    patch = turnout(patch,roads[k],station,axis,sealed[k],width,1.35)
                if blocked.query(patch,predicate='intersects').size or any(patch.intersects(prior) for prior in placed):
                    site.update(reason='occupied or reserved corridor')
                    continue
                faces,tags = near(patch.buffer(.3).bounds)
                if any(line.intersects(patch) for j,line in roads.items() if j!=k):
                    site.update(reason='second road')
                    continue
                if contour>1:
                    # Cull steep cuts on the first straight section before
                    # sampling a potentially long hillside driveway.
                    tie = sh.LineString([axis.coords[0],axis.interpolate(min(12.,contour*.5))])
                    nearby,_ = near(tie.buffer(width).bounds)
                    ramp = profile(v,nearby,tie,width)
                    if ramp['grade_pct']>18 or ramp['running_pct']>14 or ramp['crossfall_pct']>10:
                        continue
                measures = profile(v,faces,axis,width)
                if measures['grade_pct']>18 or measures['running_pct']>14 or measures['crossfall_pct']>10 or measures['radius_m']<5.:
                    if measures['grade_pct']<site.get('grade_pct',float('inf')):
                        site.update(reason='grade or radius',grade_pct=measures['grade_pct'],
                                    running_pct=measures['running_pct'])
                    continue
                draped = drape(patch,v,faces,tags,k,bool(sealed))
                if isinstance(draped,str):
                    site.update(reason=draped)
                    continue
                fragments,poly = draped
                placed.append(patch)
                triangles.append(fragments)
                site.pop('reason',None)
                site.update(status='open',road=k,station=round(station,4),width=width,
                            first=first,count=len(fragments),area_m2=round(poly.area,6),**measures)
                first+=len(fragments)
                break
            if site['status']=='open' or 'grade_pct' in site:
                break
        if site['status']=='hold' and 'grade_pct' in site:
            site.update(reason='grade or radius')
    return dict(version=1,sites=results,triangles=first), np.vstack(triangles) if triangles else np.empty((0,9))


def generate(profile_root,out,extra=(),overrides=None):
    out = Path(out)
    check(not out.resolve().is_relative_to(Path(profile_root).resolve()),'Use separate output')
    report,triangles = plan(profile_root,extra,overrides)
    out.mkdir(exist_ok=True,parents=True)
    np.savetxt(out/'LivingDrives.txt',triangles,fmt='%.8f')
    (out/'LivingDrives.json').write_text(json.dumps(report,indent=1)+'\n')
    return report


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('profile',type=Path)
    parser.add_argument('out',type=Path)
    args=parser.parse_args()
    result=generate(args.profile,args.out)
    for site in result['sites']:
        print(site['id'],site['status'],site.get('road',''),site.get('reason',''),site.get('grade_pct',''),site.get('count',''))
    print('Triangles',result['triangles'])
