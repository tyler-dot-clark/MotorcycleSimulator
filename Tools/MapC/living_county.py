"""Access-first optional frontage sidecars. Run with QGIS Python, planar ESU metres."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import zlib

import numpy as np
from osgeo import ogr
from scipy.spatial import cKDTree
import shapely as sh
from shapely.affinity import rotate, scale
import living_drives as drives
import living_addresses as addresses
from expansion02 import check_region, r

WORLD = Path("Saved/SaddleGap01/Flint County/World")
CROP = {'Corn':1, 'Soy':2, 'Wheat':3, 'Hay':4, 'Graze':5, 'Melons':6}


def key(name):
    return int.from_bytes(hashlib.sha256(name.encode()).digest()[:4], 'little') & 0xffffff


def point(p):
    return np.asarray(p.coords[0][:2])


def survey(profile, world):
    ogr.UseExceptions()
    yard = profile/'Yard'
    roads, vertices, near = drives.terrain(yard)
    woods = np.fromfile(yard/'Woods.bin', r.woods.ROW, offset=12)
    canopy = woods[woods['height']>4.]
    trees = cKDTree(np.column_stack([canopy['x'],canopy['y']]))
    census = {}
    for k, road in roads.items():
        stations = np.arange(0.,road.length,20.)
        p = sh.get_coordinates(sh.line_interpolate_point(road, stations))
        census[k] = dict(length=round(road.length,2),axis=p.round(2).tolist(),
                         tree_counts=trees.query_ball_point(p,45,return_length=True).tolist())
    db = ogr.Open(str(world/'farms.gpkg'))
    def records(layer):
        for f in db.GetLayerByName(layer):
            yield f.items(),scale(sh.from_wkb(bytes(f.geometry().ExportToWkb())),1,-1,origin=(0,0))
    openings = {a['plot_id']:g.centroid for a,g in records('Openings')}
    fields = []
    network = sh.union_all(list(roads.values()))
    for a,g in records('Fields'):
        if g.distance(network)>130:
            continue
        uid = a['plot_id']
        fields.append((uid,a,g,openings.get(uid)))
    return yard,roads,vertices,near,trees,census,sorted(fields)


def generate(profile,base,out,world=WORLD,overrides=None):
    yard,roads,v,near,trees,census,fields = survey(profile,world)
    # Only omit incidental detail. Keep access, layout and identity fixed.
    overrides=overrides or {}
    if not set(overrides)<=({f[0] for f in fields}|{site['id'] for site in json.loads((base/'LivingDrives.json').read_text())['sites']}):
        raise ValueError('Unrecognized address in overrides')
    if out.resolve().is_relative_to(profile.resolve()):
        raise ValueError('Never change the ride')
    out.mkdir(parents=True,exist_ok=True)
    sites=json.loads((base/'LivingDrives.json').read_text())['sites']
    tri=[np.loadtxt(base/'LivingDrives.txt',ndmin=2)]
    parish=np.loadtxt(yard/'Parish.txt')
    homes={drives.address(row):row for row in parish[1:]}
    if (base/'Extras.json').exists():
        homes.update({uid:np.array(row) for uid,*row in json.loads((base/'Extras.json').read_text())})
    protected=drives.restrictions(yard)
    atlas=ogr.Open(str(addresses.ATLAS))
    protected.extend(g for _,g in addresses.records(atlas,'boathouse_hold'))
    for x,y,*_ in np.loadtxt(yard/'FarmSites.txt')[:,1:]:
        protected.append(sh.Point(x,y).buffer(22))
    for _,x,y,*_ in np.loadtxt(yard/'Pads.txt',ndmin=2):
        protected.append(sh.Point(x,y).buffer(60))
    protected += [drives.footprint(row).buffer(9) for row in homes.values()]
    protected += [drives.footprint(parish[0]).buffer(70)]
    for site in sites:
        if site['status']=='open':
            protected.append(sh.LineString(np.array(site['path'])[:,:2]).buffer(4.))
    for line in (yard/'Bridges.txt').read_text().splitlines():
        if not line.startswith('W'): continue
        _,k,a,b,*_=line.split()
        protected.append(roads[int(k)].interpolate(.5*(float(a)+float(b))).buffer(75))
    protected += [sh.Point(*map(float,line.split()[:2])).buffer(24)
                  for line in (yard/'Closures.txt').read_text().splitlines()]
    excludes = sh.STRtree(protected)
    corridor = sh.union_all([g.simplify(.15).buffer(11) for g in roads.values()])
    legacy=json.loads((yard/'LandAudit.json').read_text())['legacy']
    book,parts,rows,mask,occupy=[],[],[],[],[]
    def add(code,uid,xy,front,w=0.,d=0.):
        options=overrides.get(uid,{})
        if code in (5,7,8,9,10) and code in options.get('omit',[]):return
        parts.append([code,key(uid),*xy,*front,w,d])
    def samples(geom,step=2.):
        x,y,X,Y=geom.bounds
        pts=np.mgrid[np.floor(x/step):np.ceil(X/step),np.floor(y/step):np.ceil(Y/step)].reshape(2,-1).T
        return pts[sh.contains_xy(geom,*((pts+.5)*step).T)]
    def clear(geom,kind):
        cells=samples(geom)
        if len(cells):
            mask.append(np.column_stack([cells,np.full(len(cells),kind)]))
    def height(xy,margin=3.):
        f,_=near(sh.MultiPoint(xy).buffer(margin).bounds)
        return check_region.sample(v,f,np.array(xy))
    for site in sites:
        uid=site['id']
        x,y,z,dx,dy,w,d=homes[uid]
        if site['status']!='open' and not uid.startswith('parish:'):
            continue
        front=np.array([dx,dy])
        add(0,uid,[x,y],front,w,d)
        clear(drives.footprint(homes[uid]).buffer(3),7)
        if site['status']!='open':
            continue
        route=np.array(site['path'])[:,:2]
        clear(sh.LineString(route).buffer(3.7),8)
        delta=route[0]-route[min(14,len(route)-1)]
        delta/=np.linalg.norm(delta)
        side=np.array([-delta[1],delta[0]])
        center=route[0]-delta*6.6+side*3.05
        if min(g.distance(sh.Point(*center)) for g in roads.values())>5.:
            add(6,uid,center,delta)
        # A lean-to above the end court, facing the drive, open to the walk.
        if key(uid)%3==1 and site['length_m']>21 and site['crossfall_pct']<5:
            lateral=np.array([-dy,dx])
            turn=np.sign((route[-1]-[x,y])@lateral)*lateral
            p=route[-1]+turn*6.+front*.85
            block=drives.footprint([*p,0,*(-turn),7,6])
            if not corridor.intersects(block) and abs(height([p])[0]-z)<.65:
                # Form a small shared gravel apron, trimming the exact
                # triangles already occupied by the address court.
                turn_in=sh.LineString([route[-1],p-turn*2.45]).buffer(1.94,cap_style='flat')
                nearby=tri[0].reshape(-1,3,3)[:,:,:2]
                hit=nearby[np.linalg.norm(nearby.mean(1)-p,axis=1)<25]
                apron=turn_in.difference(sh.union_all(sh.polygons(hit)))
                faces,_=near(turn_in.bounds)
                fragments=sh.intersection(sh.polygons(v[faces,:2]),apron)
                fill=sh.get_parts(sh.constrained_delaunay_triangles(fragments))
                pts=sh.get_coordinates(fill).reshape(-1,4,2)[:,:3]
                edge=pts[:,1:]-pts[:,:1]
                area=edge[:,0,0]*edge[:,1,1]-edge[:,0,1]*edge[:,1,0]
                pts[area<0]=pts[area<0,::-1]
                pts=pts[abs(area)>2e-7].reshape(-1,2)
                if len(pts):
                    tri.append(np.column_stack([pts,check_region.sample(v,faces,pts)]).reshape(-1,9))
                clear(turn_in.buffer(1.5),8)
                add(3,uid,p,-turn)
                clear(block.buffer(1.4),7)
        for kind,shift in [(5,[-d*.5-4,w*.28]),(7,[-d*.5-6,-w*.31])]:
            if key(uid)%kind>1: continue
            p=np.array([x,y])+shift[0]*front+shift[1]*np.array([-dy,dx])
            if min(g.distance(sh.Point(*p)) for g in roads.values())>12 and abs(height([p])[0]-z)<1.3:
                add(kind,uid,p,front)
    for uid,a,poly,opening in fields:
        record=dict(id=uid,cover=a['cover'],status='hold',center=list(poly.centroid.coords[0]),reason='no eligible field entrance')
        book.append(record)
        if uid in legacy or poly.bounds[3]<6970:
            record.update(reason='original working land or reserved north',status='preserve')
            continue
        kind=CROP.get(a['cover'])
        if not kind or not poly.is_valid: continue
        options=[]
        for k,g in roads.items():
            if g.length<205 or g.distance(poly)>68 or k in (19,22,63,64,24,202,201,171): continue
            stations=np.arange(40.,g.length-36.,11.)
            ps=sh.line_interpolate_point(g,stations)
            gaps=sh.distance(poly,ps)
            for i in np.where((gaps>10)&(gaps<72))[0]:
                score=gaps[i]+(min(120.,ps[i].distance(opening))*.38 if opening else 0.)
                options.append((score,k,stations[i]))
        cropped=poly.buffer(-6).difference(corridor)
        for obs in excludes.query(poly):
            cropped=cropped.difference(protected[obs].buffer(6))
        if cropped.is_empty:continue
        for _,k,s in sorted(options)[:45]:
            road=roads[k]
            origin=point(road.interpolate(s))
            along=point(road.interpolate(s+1))-origin
            along/=np.linalg.norm(along)
            into=np.array([-along[1],along[0]])
            if into@(point(poly.centroid)-origin)<0:into*=-1
            inside=origin+np.arange(12.,90.,2.)[:,None]*into
            depths=np.where(sh.contains_xy(cropped,*inside.T))[0]
            if not len(depths):continue
            first=depths[0]
            end=inside[first]+into*(12 if key(uid)%4==0 or k in (66,68,71,5) else 3)
            if not cropped.contains(sh.Point(end)): continue
            axis=sh.LineString([origin,end])
            zone=axis.buffer(3.6)
            if excludes.query(zone,predicate='intersects').size or any(zone.intersects(b) for b in occupy):continue
            if any(line.intersects(zone) for j,line in roads.items() if j!=k):continue
            portion=next((piece for piece in sh.get_parts(cropped) if piece.contains(sh.Point(end))),None)
            if portion is None or portion.area<4200:continue
            if len(trees.query_ball_point(end,27))>16:continue
            if any(portion.intersection(b).area>1. for b in occupy):continue
            patch=axis.buffer(2.55,cap_style='flat').union(sh.Point(end).buffer(7.1,quad_segs=6))
            if excludes.query(patch,predicate='intersects').size: continue
            f,t=near(patch.bounds)
            try:
                pieces=drives.drape(patch,v,f,t,k)
                if isinstance(pieces,str): continue
                check=drives.profile(v,f,axis,5.1)
            except (ValueError,AssertionError,RuntimeError): continue
            if check['grade_pct']>16 or check['crossfall_pct']>9: continue
            # A single connected field with a real turning margin and room beside the gate.
            clear(patch.buffer(1.),8)
            tri.append(pieces[0])
            head=sh.Point(end).buffer(13)
            record.update(status='open',road=k,station=s,path=[origin.tolist(),end.tolist()],
                          width=5.1,access_grade=check['grade_pct'],crossfall=check['crossfall_pct'],
                          opening_offset=round(opening.distance(sh.Point(end)),1) if opening else None)
            record.pop('reason')
            if kind in (4,5) or key(uid)%4==0:
                add(9,uid,origin+into*9,-into,5.1,0)
            # Use some larger holdings for roadside farm buildings.
            if (key(uid)%4==0 or k in (66,68,71) or (k==5 and key(uid)%3==1)):
                for sign in (1,-1):
                    center=end+along*sign*12
                    house=drives.footprint([*center,0,*(-along*sign),18,12])
                    if not poly.contains(house.buffer(1)) or corridor.intersects(house):continue
                    if excludes.query(house.buffer(2),predicate='intersects').size:continue
                    try: z=height(sh.get_coordinates(house))
                    except (RuntimeError,ValueError,AssertionError):continue
                    if np.ptp(z)>1.26:continue
                    add(2 if k==5 else 1,uid,center,-along*sign)
                    head=head.union(house.buffer(6))
                    clear(house.buffer(3),7)
                    record['shed']=center.tolist()
                    silo=center+along*sign*12
                    if key(uid)%3!=2 and poly.contains(sh.Point(silo).buffer(5)) and not excludes.query(sh.Point(silo).buffer(6)).size:
                        add(4,uid,silo,-into)
                        head=head.union(sh.Point(silo).buffer(6))
                    break
            farm=portion.difference(head.union(patch.buffer(1.5))).simplify(.18)
            cover=samples(farm,10.)
            if not len(cover):break
            # Hold unworked forest islands. Never cut a belt of trees to reveal a crop.
            xy=(cover+.5)*10.
            blocks=trees.query_ball_point(xy,8,return_length=True)
            if np.any(blocks>1):
                farm=farm.difference(sh.union_all(sh.buffer(sh.points(xy[blocks>1]),10)))
            parts_here=[b for b in sh.get_parts(farm) if b.area>1200 and b.distance(head)<6.]
            if not parts_here:
                record.update(status='headland',reason='woodland reserve')
                break
            farm=max(parts_here,key=lambda b:b.area)
            occupy.extend([zone,portion])
            clear(farm,kind)
            record.update(area=round(farm.area),boundary=sh.get_coordinates(farm.exterior.simplify(1.)).round(1).tolist())
            yaw=(-float(a['row_dir_deg']))%180
            strip=rotate(farm.buffer(-2.),-yaw,origin=(0,0))
            record['yaw']=yaw
            if strip.is_empty:break
            angle=np.deg2rad(yaw)
            basis=np.array([[np.cos(angle),np.sin(angle)],[-np.sin(angle),np.cos(angle)]])
            l,b,h,t=strip.bounds
            step=6.4 if kind in (4,5) else 2.6
            xy=np.mgrid[l:h:4.5,b:t:step].reshape(2,-1).T
            xy=xy[sh.contains_xy(strip,*xy.T)]@basis
            if kind==4 and len(xy)>30:
                for p in xy[key(uid)%29::max(24,len(xy)//4)][:5]:
                    add(8,uid,p,basis[0])
            if kind!=5 and len(xy):
                rows.append(np.column_stack([xy,np.full(len(xy),kind*1000+yaw)]))
            break
    # A service mast belongs to the address. Its roadside transformer sits
    # on the same side of the lane. Avoid wires across a neighbour or a road.
    lines=[]
    occupied=[drives.footprint(row) for row in homes.values()]
    occupied += [drives.footprint([*p[2:4],0,*p[4:6],18,12]) for p in parts if p[0] in (1,2)]
    occupied += [sh.Point(*p[2:4]).buffer(5) for p in parts if p[0] in (3,4,9)]
    blocks=sh.STRtree(occupied)
    all_paths=sh.union_all([sh.LineString(np.array(a['path'])[:,:2]).buffer(a['width']*.5+1.5)
                            for a in sites+book if a['status']=='open'])
    main=sh.union_all(list(roads.values()))
    safety=sh.STRtree(drives.restrictions(yard))
    def service(uid,home,base,front,w,d):
        side=np.array([-front[1],front[0]])
        for sign in [1,-1]:
            tap=home+sign*side*(w*.45)+front*(d*.46+.35)
            pole=base+sign*side*6.2
            if safety.query(sh.Point(pole).buffer(2.2),predicate='intersects').size: continue
            reach=np.linalg.norm(pole-tap)
            if not 12<reach<52: continue
            wire=sh.LineString([pole,tap])
            if main.distance(wire)<6 or all_paths.distance(sh.Point(pole))<.75: continue
            if blocks.query(wire.buffer(.45).difference(sh.Point(tap).buffer(2.)),predicate='intersects').size: continue
            if trees.query_ball_point(pole,3) or any(wire.distance(q)<4 for q in lines):continue
            coords=np.linspace(pole,tap,13)
            if any(trees.query_ball_point(coords,2.6,return_length=True)):continue
            try: heights=height(coords)
            except (ValueError,RuntimeError,AssertionError):continue
            if min(np.linspace(heights[0]+8.3,heights[-1]+4.85,13)-heights)<4.25: continue
            add(10,uid,pole,(tap-pole)/reach,reach,0.)
            lines.append(wire)
            break
    for site in sites:
        if site['status']!='open' or key(site['id'])%5==2:continue
        uid=site['id']
        x,y,z,dx,dy,w,d=homes[uid]
        way=np.array(site['path'])[:,:2]
        inside=way[-1]-way[0]
        service(uid,np.array([x,y]),way[0]+inside*9/np.linalg.norm(inside),np.array([dx,dy]),w,d)
    for role,x,y,z,dx,dy in np.loadtxt(yard/'FarmSites.txt')[:2]:
        home=np.array([x,y])
        front=np.array([-dx,-dy])
        service('historic-'+str(int(role)),home,home+front*28,front,15.8 if role==1 else 20,8.7 if role==1 else 10.84)
    # Segmented windbreaks in the outer cultivated belt. Sample actual
    # margins in ESU, not the perimeter of the map or the clip window.
    south=np.percentile(np.vstack([u['axis'] for u in census.values()])[:,1],59)
    crowns=[]
    for rec in book:
        if 'boundary' not in rec or rec['center'][1]<south:continue
        uid=rec['id']
        rng=np.random.default_rng(key(uid))
        ring=sh.make_valid(sh.Polygon(rec['boundary'])).buffer(6).exterior
        for i in range(int(ring.length//9)):
            if (i//9+key(uid))%4 not in (0,1):continue
            pos=point(ring.interpolate(i*9+rng.uniform(-2,2)))+rng.uniform(-4.,4.,2)
            loc=sh.Point(pos)
            dist=main.distance(loc)
            if dist<64 or dist>365 or all_paths.distance(loc)<9: continue
            if excludes.query(loc.buffer(4),predicate='intersects').size or trees.query_ball_point(pos,5.):continue
            if blocks.query(loc.buffer(8),predicate='intersects').size:continue
            if any(b.distance(loc)<3.8 for b in crowns):continue
            try: height([pos])
            except (ValueError,RuntimeError,AssertionError): continue
            crowns.append(loc)
            add(11,uid+'-belt-'+str(i),pos,[1,0],dist,rng.uniform(8.5,17.5))
    for name,data in [('Parts',parts),('Drive',np.vstack(tri)),('Rows',np.vstack(rows)),('Cover',np.vstack(mask))]:
        np.asarray(data,dtype='<f4' if name!='Drive' else '<f8').tofile(out/(name+'.bin'))
    result=dict(profile=profile.name,roads=census,homes=sites,fields=book,objects=Counter(p[0] for p in parts),
                groups=sum(map(len,rows)),triangles=sum(map(len,tri)))
    (out/'Coverage.json').write_text(json.dumps(result,indent=1,default=float))
    manifest=[]
    for p in [yard/'Surface.bin',yard/'Parish.txt',yard/'Roads01.txt',*(out/(name+'.bin') for name in ('Parts','Drive','Rows','Cover'))]:
        manifest.append(f'{p.name} {zlib.crc32(p.read_bytes())}')
    (out/'County.txt').write_text('\n'.join(manifest)+'\n')
    print(result['objects'],result['groups'],result['triangles'],Counter(b['status'] for b in book),sum(b.get('area',0) for b in book))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('profile',type=Path)
    p.add_argument('base',type=Path)
    p.add_argument('out',type=Path)
    p.add_argument('--overrides',type=Path,help='Private optional omitted details keyed by property ID')
    args=p.parse_args()
    if args.overrides: args.overrides=json.loads(args.overrides.read_text())
    generate(**vars(args))
