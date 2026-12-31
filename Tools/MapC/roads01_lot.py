"""Drape a parish parking layout onto an accepted Expansion02 contact mesh.

Use the QGIS interpreter from the checkout root. The two arguments are a
verified district (e.g. Saved/Expansion02/Post3) and a NEW output directory.
No control files or road stations are edited. Local coordinates are metres
along the surveyed parking row, then toward the church. Output is ESU.
"""
import argparse
import json
import shutil
import struct
import zlib
from pathlib import Path

import numpy as np
import shapely as sh
from shapely import affinity

import expansion02 as x
import expansion_pages as pages
from expansion02 import check, check_region, old, r

WORLD = Path("Saved/SaddleGap01/Flint County")


def refine_edges(v, f, tags, addr, report, world=WORLD):
    """Cut the parking seal into its terrain planes before export and paging.

    Keep every untouched face index stable. Replace each cut receiver with
    its first child in place, append the others, reuse shared edge points.
    All coordinates here are ENU metres.
    """
    survey = r.woods.load_county(Path(world).resolve())
    sanctuary,green,parking,_ = x.neighborhood(survey)
    origin,land = x.sunday_lot(sanctuary,green,parking)
    mouth = np.array(report['parish']['mouth_esu'])*[1.,-1.]
    along = origin-mouth
    along /= np.linalg.norm(along)
    across = np.array([-along[1],along[0]])
    church, = np.unique(tags[(tags[:,3]==r.YARD) &
                              (np.linalg.norm(v[f[:,0],:2]-origin,axis=1)<10.),0])
    shoulder = np.unique(f[(tags[:,0]==church)&(tags[:,3]==r.SHOULDER)])
    shoulder = v[shoulder,:2]
    delta = shoulder-mouth
    # Tie into existing outside shoulder vertices, on the entrance side
    # only. The old circular tie added a gravel bulb across the street.
    sides = []
    for side in (-1,1):
        d = delta@along
        w = (delta@across)*side
        candidates = np.flatnonzero((d>0)&(d<5.)&(abs(w-5.)<.52))
        anchor = shoulder[candidates[np.argmax(d[candidates])]]
        target = mouth+along*6.+side*across*3.65
        knee = anchor+side*across*(3.65-(anchor-mouth)@across*side)
        curve = [(1-s)**2*anchor + 2*s*(1-s)*knee + s*s*target
                 for s in np.linspace(0,1,10)]
        sides.append([*curve,origin+side*across*3.65])
    drive = sh.Polygon([*sides[0],*reversed(sides[1]),mouth])
    lot = land.union(drive)
    check(lot.is_valid and lot.geom_type=='Polygon','Invalid church receiving area')
    lo,hi = np.asarray(lot.bounds).reshape(2,2)+[[-10.],[10.]]
    near = ((v[:,:2]>lo)&(v[:,:2]<hi)).all(1)
    eligible = (tags[:,3]==0) | ((tags[:,0]==church)&np.isin(tags[:,3],[r.YARD,r.APRON,r.BANK]))
    ids = np.flatnonzero(eligible & near[f].all(1))
    tri = sh.polygons(v[f[ids],:2])
    # Remove former whole-triangle selection. Do not extend pavement
    # ownership to other roads, shoulders, junctions or unrelated yards.
    yard = [church,0,2,r.YARD]
    old_yard = tags[ids,3]==r.YARD
    tags[ids[old_yard]] = 0
    inside = sh.covered_by(tri,lot)
    tags[ids[inside]] = yard
    cut = np.flatnonzero(~inside & sh.intersects(tri,lot))
    lookup = {tuple(v[j,:2].round(8)):j for j in np.unique(f[ids[cut]])}
    points, addresses, children, owners = [], [], [], []
    error = 0.
    for j in cut:
        row = ids[j]
        face = f[row].copy()
        xyz = v[face]
        uv = xyz[:,:2]-xyz[0,:2]
        inverse = np.linalg.inv(uv[1:])
        pieces = []
        for shape,tag in [(tri[j].intersection(lot),yard),
                          (tri[j].difference(lot),tags[row].copy())]:
            for part in sh.get_parts(shape):
                if part.area<1.e-12:
                    continue
                for polygon in sh.get_parts(sh.constrained_delaunay_triangles(part)):
                    xy = np.asarray(sh.orient_polygons(polygon).exterior.coords[:3])
                    indices = []
                    for p in xy:
                        key = tuple(p.round(8))
                        if key not in lookup:
                            uvp = (p-xyz[0,:2])@inverse
                            weights = np.r_[1.-uvp.sum(),uvp]
                            lookup[key] = len(v)+len(points)
                            points.append([*p,weights@xyz[:,2]])
                            addresses.append(weights@addr[face])
                        indices.append(lookup[key])
                    if len(set(indices))==3:
                        pieces.append((indices,tag,polygon.area))
        error = max(error,abs(sum(p[2] for p in pieces)-tri[j].area))
        check(pieces and error<1.e-7,'Parking split coverage error')
        f[row],tags[row] = pieces[0][:2]
        for child,owner,_ in pieces[1:]:
            children.append(child)
            owners.append(owner)
    check(len(children)>100,'Missing parking edge cuts')
    report['parish']['refined'] = dict(faces=len(children),points=len(points),
                                       max_area_error_m2=error,entry_width_m=7.3)
    return (np.vstack([v,points]),np.vstack([f,np.asarray(children,dtype=f.dtype)]),
            np.vstack([tags,np.asarray(owners,dtype=tags.dtype)]),np.vstack([addr,addresses]))


def layout():
    """Perpendicular modules. Keep a clear walk behind the sign posts."""
    stalls, stripes, signs, aisles = [], [], [], []

    def row(start, tail, direction, pattern, depth=5.6, baseline=True):
        head = tail + direction*depth
        u = start
        stripes.append((u, tail, u, head-.051*direction, .102))
        for kind in pattern:
            width = {'V':3.6, 'A':2.85, '/':1.85, 'P':2.80}[kind]
            end = u+width
            if kind == '/':
                aisles.append([(u,tail),(end,tail),(end,head),(u,head)])
                for v in np.arange(.22, depth-width, .75):
                    stripes.append((u+.09,tail+v*direction,end-.09,tail+(v+width)*direction,.095))
                stripes.append((u+.051,tail+.051,end-.051,tail+.051,.102))
            else:
                stalls.append(dict(center=((u+end)*.5,(tail+head)*.5), head=((u+end)*.5,head),
                                   width=width, depth=depth, kind=kind))
                if kind in 'AV':
                    signs.append(((u+end)*.5,head+.48,kind))
            stripes.append((end,tail,end,head-.051*direction,.102))
            u = end
        if baseline:
            stripes.append((start-.051,head,u+.051,head,.102))

    row(-3.45,5.6,1,'V/AA/APP')
    row(5.,-1.25,-1,'P'*8)
    row(30.5,8.8,1,'P'*10)
    row(30.5,21.6,1,'P'*10)
    row(30.5,32.8,-1,'P'*10,baseline=False)
    return stalls, stripes, signs, aisles


def plan(yard, world):
    survey = r.woods.load_county(world.resolve())
    sanctuary, green, parking, _ = x.neighborhood(survey)
    origin, land = x.sunday_lot(sanctuary, green, parking)
    along = parking.mean(0)-origin
    along /= np.linalg.norm(along)
    inward = np.array([-along[1], along[0]])
    if (np.array(sanctuary.centroid.coords[0])-origin) @ inward < 0:
        inward *= -1
    basis = np.column_stack([along,inward])

    def local(enu):
        return (enu-origin) @ basis

    def export(uv):
        return ((np.asarray(uv) @ basis.T+origin)*[1.,-1.]).round(6).tolist()

    report = json.loads((yard/'Surface.json').read_text())
    mouth = local(np.array(report['parish']['mouth_esu'])*[1.,-1.])
    check(mouth[0]<-10 and abs(mouth[1])<5, 'Review the lot entry geometry')
    _,v,f,t,_ = old.load(yard)
    church, = [int(s.split()[0]) for s in (yard/'Roads.txt').read_text().splitlines()
               if s.endswith(' Church Lane')]
    pads = np.flatnonzero((t[:,0]==church)&(t[:,3]==r.YARD))
    border = np.flatnonzero((t[:,0]==church)&(t[:,3]==r.SHOULDER))
    local_pad = local(v[f[pads],:2].mean(1))
    check(np.all(t[pads,2]==2) and np.max(abs(local_pad))<85,'Unexpected church footprint')
    # Keep the far side of the public lane intact. Match the driveway
    # through the existing narrow shoulder all the way to sealed pavement.
    pts = local(v[f[border],:2].mean(1))
    normal = np.array([-mouth[1],mouth[0]])/np.linalg.norm(mouth)
    tie_half = 5. if 'refined' in report['parish'] else 3.65
    tie = border[(abs(pts @ normal)<tie_half)&(pts[:,0]>mouth[0])&(pts[:,0]<mouth[0]+6.)]
    check(8<=len(tie)<=22,'Review shoulder connection')
    # Snap the contractor's end joint to the dominant terrain grid axis.
    # The existing mesh is the indivisible unit of tyre support.
    major = np.argmax(abs(inward))
    axis = np.eye(2)[major]*np.sign(inward[major])
    end = (origin+basis@np.array([45.,38.]))@axis
    sealed = ((v[f[pads],:2].mean(1) @ axis < round(end)) &
              (local_pad[:,0] > mouth[0]))
    firm = np.r_[pads[sealed],tie]
    overflow = pads[~sealed & (local_pad[:,0]>0)]
    check(len(overflow)>300,'Missing overflow')
    skin = np.fromfile(yard.parent/'Landing.bin','<u4',offset=24).reshape(-1,11)
    check(not np.intersect1d(skin[:,0],firm).size,'Legacy material over church seal')
    t[firm,2] = 1
    xyz = v[f[firm]]
    triangles = sh.polygons(local(xyz[:,:,:2]))
    tree = sh.STRtree(triangles)
    stalls, stripes, signs, aisles = layout()
    records = []

    # Each fragment inherits its source face plane, including driveway grades.
    # This avoids both coarse height interpolation and a second collision plane.
    def drape(lines, meshes, code):
        points = []
        index = sh.STRtree(meshes)
        for start, finish, width in lines:
            stripe=sh.LineString([start,finish]).buffer(width/2,cap_style='flat')
            owners_near = np.sort(index.query(stripe))
            parts = sh.intersection(meshes[owners_near],stripe)
            check(abs(sh.area(parts).sum()-stripe.area)<.00001,'Stripe extends outside its surface')
            for polygon in parts[sh.area(parts)>.0000002]:
                ring = np.asarray(polygon.exterior.coords)[:-1]
                for j in range(1,len(ring)-1):
                    points.extend([ring[0],ring[j],ring[j+1]])
        xy = np.array(points)@basis.T + origin
        z = check_region.sample(v,f[firm if code=='P' else foot_faces],xy)
        for tri in np.column_stack([xy*[1.,-1.],z]).reshape(-1,3,3):
            a,b = tri[1:,:2]-tri[0,:2]
            area = a[0]*b[1]-a[1]*b[0]
            if abs(area)>2e-7:
                records.append((code,*(tri if area>0 else tri[::-1]).ravel()))

    drape([((a,b),(c,d),w) for a,b,c,d,w in stripes],triangles,'P')
    # Flush walk to the existing church steps. No roadway or contact tag
    # is extended beyond the parking footprint.
    door = local(np.array(sanctuary.centroid.coords[0]))
    # Match ExpansionParish::Sanctuary's final step at D+4.34 m. Reach
    # 0.09 m beneath the tread so the 8 mm walk joins without a grass seam.
    building=np.loadtxt(yard/'Parish.txt',ndmin=2)[0]
    at=local((building[:2]+building[3:5]*(building[6]*.47+4.44))*[1.,-1.])
    walk = [(9.,13.1),(at[0],13.1),tuple(at)]
    check(abs(at[0]-door[0])<2. and at[1]>17.,'Check church stair access')
    near_walk = (abs(v[:,:2]-origin)<32.).all(1)
    foot_faces = np.flatnonzero(near_walk[f].all(1))
    drape([((9.,13.1),(at[0]-.95,13.1),1.9),((at[0],14.05),walk[-1],1.9)],
          sh.polygons(local(v[f[foot_faces],:2])),'W')
    for u,vv,kind in signs:
        px,py = export((u,vv))
        z, = check_region.sample(v,f[firm],np.array([[px,-py]]))
        records.append((kind,px,py,z,inward[0],-inward[1]))
    # Demand firm support throughout every stall, each aisle and the test ride.
    slope = np.linalg.norm(np.linalg.solve(xyz[:,1:,:2]-xyz[:,:1,:2],
                              xyz[:,1:,2:]-xyz[:,:1,2:]),axis=1).ravel()
    access = []
    for spot in stalls:
        u,vv = spot['center']
        w,h = spot['width']/2,spot['depth']/2
        footprint = sh.box(u-w,vv-h,u+w,vv+h)
        check(land.contains(affinity.affine_transform(footprint,[*basis.ravel(),*origin])),
              'Stall outside approved lot')
        cover = tree.query(footprint,predicate='intersects')
        check(abs(sh.area(sh.intersection(triangles[cover],footprint)).sum()-footprint.area)<1e-5,
              'Unsealed stall')
        if spot['kind']!='P':
            access.extend(cover)
        spot.update(center=export(spot['center']),head=export(spot['head']))
    for aisle in aisles:
        access.extend(tree.query(sh.Polygon(aisle),predicate='intersects'))
    grade = float(slope[access].max())
    check(grade<=1/48,'Review access grade')
    route = [mouth,(-8.,0.),(1.,1.5),(11.,2.1),(14.,2.7)]
    # Target the actual last regular stall on the front row.
    target = local(np.array(stalls[5]['center'])*[1,-1])
    route += [(target[0],4.),target]
    sample = sh.LineString(route)
    traces = np.linspace(0,sample.length,int(sample.length/.05)+1)
    probes = sh.get_coordinates(sh.line_interpolate_point(sample,traces))
    lane = np.flatnonzero((t[:,0]==church)&(t[:,3]==r.LANE))
    heights = check_region.sample(v,f[np.r_[firm,lane]],probes@basis.T+origin)
    step = float(abs(np.diff(heights)).max())
    check(step<.012,'Review parking step')
    plan_data = dict(stalls=stalls,aisles=[export(a) for a in aisles],route=export(route),
                     walk=export(walk),church=export(local(np.asarray(sanctuary.exterior.coords))),
                     joint=export([[u,(round(end)-origin@axis-u*(along@axis))/(inward@axis)] for u in [22.,68.]]),
                     footprint=export(local(np.array(land.exterior.coords))),
                     sealed_faces=len(firm),tie_faces=len(tie),max_access_grade=grade,max_step=step,
                     painted=len(stalls),accessible=len(signs),van=1,probes=len(heights),
                     paved_m2=float(sh.area(triangles).sum()),overflow_m2=float(sh.area(sh.polygons(v[f[overflow],:2])).sum()))
    return t,firm,records,plan_data


def generate(source, destination, world=WORLD):
    source, destination = Path(source).resolve(),Path(destination).resolve()
    check(not destination.exists() and not destination.is_relative_to(source), 'Fresh output required')
    yard, out = source/'Yard',destination/'Yard'
    metadata = json.loads((yard/'Surface.json').read_text())
    check(metadata['case']=='expansion02' and metadata['skin_sha256']==old.sha(source/'Landing.bin'),
          'Check district and skin')
    for name,digest in metadata['sha256'].items():
        check((yard/name).resolve().is_relative_to(yard) and old.sha(yard/name)==digest,
              'Changed control '+name)
    tags,firm,records,data = plan(yard,Path(world))
    shutil.copytree(yard,out)
    shutil.copyfile(source/'Stations.csv',destination/'Stations.csv')
    return _install(destination, source/'Landing.bin', metadata, tags, firm, records, data, paged=True)


def dress_new_profile(destination):
    # Called by the circuit baker once, after widening, before page export.
    destination = destination.resolve()
    yard = destination/'Yard'
    check(destination.is_relative_to(Path('Saved/Expansion03').resolve()) and
          not any((yard/name).exists() for name in ('Expansion.txt','RoadsLot.txt','Roads01.txt')),
          'Expected fresh, unpaged circuit')
    metadata = json.loads((yard/'Surface.json').read_text())
    check(metadata.get('highway155')==[75,4,5,6,164] and
          metadata['skin_sha256']==old.sha(destination/'Landing.bin'), 'Check circuit and skin')
    return _install(destination, destination/'Landing.bin', metadata, *plan(yard,WORLD), paged=False)


def _install(destination, skin_source, metadata, tags, firm, records, data, *, paged):
    out = destination/'Yard'
    tags.astype('<u4').tofile(out/'FaceInfo.bin')
    skin = bytearray(skin_source.read_bytes())
    struct.pack_into('<I',skin,12,zlib.crc32((out/'FaceInfo.bin').read_bytes()))
    (destination/'Landing.bin').write_bytes(skin)
    # Record indices and triangle positions are unchanged. Refresh just the
    # matching kind words in every affected page, including cross-cell copies.
    changed = set()
    manifest = []
    for line in ((out/'Expansion.txt').read_text().splitlines() if paged else ()):
        cell,n,size,crc = map(int,line.split())
        page = out/f'Expansion-{cell}.bin'
        raw = bytearray(page.read_bytes())
        check(len(raw)==size==16+n*128 and pages.HEADER.unpack_from(raw)==(pages.MAGIC,cell,n)
              and zlib.crc32(raw)==crc,'Contact page integrity')
        rows = np.frombuffer(raw,'<u4',offset=16).reshape(-1,32)
        selected = np.flatnonzero(np.isin(rows[:,0],firm))
        if len(selected):
            check(np.all(rows[selected,-1]==2), 'Expected loose control')
            rows[selected,-1]=1
            changed.update(map(int,rows[selected,0]))
            page.write_bytes(raw)
            crc=zlib.crc32(raw)
        manifest.append(f'{cell} {n} {size} {crc}\n')
    if paged:
        check(changed==set(map(int,firm)),'Missing contact ownership')
        (out/'Expansion.txt').write_text(''.join(manifest),encoding='ascii')
    with (out/'RoadsLot.txt').open('x',encoding='ascii') as stream:
        for code,*vals in records:
            stream.write(code+' '+' '.join(f'{value:.7f}' for value in vals)+'\n')
    for name in ['FaceInfo.bin','RoadsLot.txt','Landing.bin']:
        path = destination/name if name=='Landing.bin' else out/name
        metadata['crc32'][name]='%08x'%zlib.crc32(path.read_bytes())
        if name=='Landing.bin':
            metadata['skin_sha256']=old.sha(path)
        else:
            metadata['sha256'][name]=old.sha(path)
    metadata['by_material']=np.bincount(tags[:,2]).tolist()
    metadata['roads01_lot']=dict(control=old.sha(out/'Surface.json'),
                                 painted=data['painted'],accessible=data['accessible'])
    (out/'Surface.json').write_text(json.dumps(metadata,sort_keys=True,indent=2)+'\n')
    if paged:
        with (out/'ExpansionInputs.txt').open('w',encoding='ascii') as stream:
            for name,digest in pages.fingerprints(out).items():
                stream.write(f'{name} {digest}\n')
    (destination/'Lot.json').write_text(json.dumps(data,indent=2)+'\n')
    draw(data,destination/'Lot.svg')
    print('Roads01 lot',data['painted'],'stalls',data['accessible'],'accessible',
          data['sealed_faces'],'faces',data['max_step'],'m max step')
    return data


def draw(data,path):
    """Metric overhead, rotated with the original parking row."""
    row = np.array([i['center'] for i in data['stalls'] if i['kind']=='V'])[0]
    front = np.array(data['stalls'][0]['head'])-row
    front /= np.linalg.norm(front)
    right = np.array([front[1],-front[0]])
    def uv(p):
        d = np.array(p)-row
        return 366+8*(d@right),416-8*(d@front)
    def pts(seq):
        return ' '.join('%.2f,%.2f'%uv(p) for p in seq)
    a,b=data['joint']
    # Order the two clipped far corners with the actual surveyed edge.
    edge=[p for p in data['footprint'] if p[1]<a[1]-.001]
    if uv(edge[0])[0]<uv(edge[-1])[0]:
        edge.reverse()
    entry=uv(data['route'][0])
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1024 620" font-family="Segoe UI, sans-serif" fill="#fdf9ec">',
             '<rect width="1024" height="620" fill="#213f38"/>',
             '<text x="27" y="31" font-size="21">MILL CREEK FIRST BAPTIST</text>',
             f'<text x="27" y="68" font-size="16">{data["painted"]} marked spaces</text>',
             f'<text x="27" y="92" font-size="16">{data["accessible"]} accessible, including {data["van"]} van</text>',
             f'<polygon points="{pts(data["footprint"])}" fill="#565f64"/>',
             f'<polygon points="{pts([a,b,*edge])}" fill="#977957"/>',
             f'<polygon points="{pts(data["church"])}" fill="#b4c5b2" stroke="#16302b" stroke-width="3"/>',
             f'<path d="M {entry[0]+5:.1f} 328 L {entry[0]-2:.1f} 549" stroke="#565f64" stroke-width="32" />',
             f'<polyline points="{pts(data["route"][:3])}" stroke="#565f64" stroke-width="58.4" fill="none"/>',
             f'<polyline points="{pts(data["walk"])}" stroke="#d9d2bf" stroke-width="15" fill="none"/>',
             '<path d="M310 287 h49 v35 h-49 z" fill="#d9d2bf"/>',
             '<path d="M314 309 h41 M314 314 h41 M314 319 h41" stroke="#786f65" stroke-width="1.8"/>',
             '<text x="289" y="203"  fill="#16302b" font-size="16">Sanctuary</text>',
             '<text x="111" y="402" font-size="16">Church Lane</text>']
    for a in data['aisles']:
        parts.append(f'<polygon points="{pts(a)}" stroke="white" fill="#285590"/>')
        for frac in np.arange(.1,.9,.16):
            seq=[np.array(a[i])*(1-k)+np.array(a[j])*k for i,j,k in [(0,3,frac),(1,2,frac+.1)]]
            parts.append(f'<polyline points="{pts(seq)}" stroke="white"/>')
    for stall in data['stalls']:
        center = np.array(stall['center'])
        d = np.array(stall['head'])-center
        w = right*stall['width']/2
        seq = [center-w-d,center-w+d,center+w+d,center+w-d]
        fill = '#176b87' if stall['kind'] in 'AV' else 'none'
        parts.append(f'<polyline points="{pts(seq)}" stroke="white" fill="{fill}" />')
        if fill!='none':
            a,b = uv(center)
            parts.append(f'<text x="{a:.1f}" y="{b+4:.1f}" font-size="14" text-anchor="middle">{stall["kind"]}</text>')
    parts.extend([f'<polyline points="{pts(data["route"])}" stroke="#ffcf70" stroke-width="4" fill="none"/>',
                  '<text x="616" y="114" font-size="17">Unmarked gravel overflow</text>',
                  '<text x="41" y="581" font-size="16">Gold shows entry and parking. Exit via the same apron. A = accessible, V = van.</text>',
                  '<path d="M838 573h80" stroke="white" stroke-width="3"/><text x="929" y="578">10 m</text></svg>'])
    path.write_text('\n'.join(parts),encoding='ascii')


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source',type=Path)
    parser.add_argument('destination',type=Path)
    parser.add_argument('--world',type=Path,default=WORLD)
    options=parser.parse_args()
    generate(options.source,options.destination,options.world)
