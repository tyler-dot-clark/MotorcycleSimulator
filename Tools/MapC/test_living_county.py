"""Read-only coverage and access checks for one opt-in Living County bake."""
import argparse
from collections import Counter
import json
from pathlib import Path
import zlib

import numpy as np
from osgeo import ogr
import shapely as sh

from living_addresses import ATLAS, records
from living_county import drives, key, WORLD


def require(ok, label):
    if not ok:
        raise ValueError(label)


def compare_sites(data, baseline):
    before = json.loads((baseline/'Coverage.json').read_text())
    added={'26','27','28','29','75','77','78','156','163'} if '78' in data['roads'] and '78' not in before['roads'] else set()
    require(before['roads'].keys()|added==data['roads'].keys(), 'road identity changed')
    for kind in ('homes','fields'):
        old = {a['id']:a for a in before[kind]}
        new = {a['id']:a for a in data[kind]}
        require(old.keys()==new.keys() and len(new)==len(data[kind]),
                f"{kind} inventory changed {old.keys() ^ new.keys()}")
        moved = []
        for uid, site in new.items():
            previous = old[uid]
            require(site['status']==previous['status'], f"{uid} access changed to {site['status']}")
            anchor = 'home' if kind=='homes' else 'center'
            require(site[anchor][:2]==previous[anchor][:2], f'{uid} moved')
            if site['status']=='open' and (site['road']!=previous['road'] or
                                           abs(site['station']-previous['station'])>.01):
                moved.append(uid)
        print(kind,Counter(a['status'] for a in new.values()),'repositioned entrances',moved)


def check_returns(yard, sealed, addresses, meshes, access):
    """Inspect the triangles the game loads, including both outer wheel paths."""
    roads, vertices, near = drives.terrain(yard)
    peak, samples = 0., 0
    flares = []
    for a in addresses:
        uid, road, width = a['id'], a['road'], a['width']
        centre = sh.LineString(np.array(a['path'])[:,:2])
        anchor = sh.Point(centre.coords[0])
        require(roads[road].interpolate(a['station']).distance(anchor)<.001, f'{uid} anchor')
        length = min(centre.length,sealed[road]+5.)
        bounds = anchor.buffer(length+width).bounds
        found = access.query(sh.box(*bounds),predicate='intersects')
        shape = sh.union_all(access.geometries[found])
        faces,tags = near(shape.envelope.union(anchor.buffer(width)).bounds)
        paved = sh.union_all(sh.polygons(vertices[faces[drives.sealed_faces(tags)],:2]))
        require(shape.intersection(paved).area<1.e-5, f'{uid} gravel over public pavement')
        tie = paved.boundary.intersection(shape.buffer(.001)).length
        require(tie>width+.15, f'{uid} missing flare, {tie:.3f} m opening')
        flares.append(tie-width)
        z = meshes[found].mean(axis=1)
        peak = max(peak,abs(drives.check_region.sample(vertices,faces,z[:,:2])-z[:,2]).max())
        surface = paved.buffer(.0001).union(shape.buffer(.0001))
        points = sh.get_coordinates(sh.line_interpolate_point(centre,np.arange(0.,length,.2)))
        direction = np.gradient(points,axis=0)
        side = direction[:,::-1]*[-1.,1.]/np.linalg.norm(direction,axis=1)[:,None]
        for offset in (-.35,0.,.35):
            xy = points+side*width*offset
            require(sh.contains_xy(surface,*xy.T).all(), f'{uid} wheel path gap at offset {offset}')
            samples += len(xy)
    require(peak<.00002, f'unsupported gravel, max error {peak} m')
    print(samples,'tie probes, min added mouth span',round(min(flares),3),
          'm, peak centroid error',round(peak*1000.,5),'mm')


def verify(profile, out, baseline=None):
    ogr.UseExceptions()
    yard = profile/'Yard'
    def check_crc(path, expected):
        require(zlib.crc32(path.read_bytes()) == int(expected), str(path))
    for line in (yard/'ExpansionInputs.txt').read_text().splitlines():
        file, crc = line.split()
        check_crc((profile if file == 'Landing.bin' else yard)/file, crc)
    manifest = (out/'County.txt').read_text().splitlines()
    files = ['Surface.bin','Parish.txt','Roads01.txt','Parts.bin','Drive.bin','Rows.bin','Cover.bin']
    require(len(manifest)==len(files), 'manifest size')
    for i,line in enumerate(manifest):
        file,crc = line.split()
        require(file==files[i], file)
        check_crc((yard if i<3 else out)/file, crc)

    data = json.loads((out/'Coverage.json').read_text())
    require(data['profile']==profile.name, 'profile mismatch')
    if baseline:
        compare_sites(data,baseline)
    parts = np.fromfile(out/'Parts.bin','<f4').reshape(-1,8)
    meshes = np.fromfile(out/'Drive.bin','<f8').reshape(-1,3,3)
    rows = np.fromfile(out/'Rows.bin','<f4').reshape(-1,3)
    cover = np.fromfile(out/'Cover.bin','<f4').reshape(-1,3)
    require(all(np.isfinite(v).all() for v in (parts,meshes,rows,cover)), 'non-finite data')
    require(len(meshes)==data['triangles'] and len(rows)==data['groups'], 'truncated data')
    require(len(set(map(tuple,rows)))==len(rows), 'duplicate drill')
    require(Counter(str(int(p)) for p in parts[:,0])==data['objects'], 'part counts')
    addresses = [a for a in data['homes']+data['fields'] if a['status']=='open']
    require(len({key(a['id']) for a in addresses})==len(addresses), 'repeated owner')
    require({key(a['id']) for a in data['homes']}==set(parts[parts[:,0]==0,1]), 'home inventory')
    edges = meshes[:,1:,:2]-meshes[:,:1,:2]
    det = edges[:,0,0]*edges[:,1,1]-edges[:,0,1]*edges[:,1,0]
    require(np.all(det>0), 'reversed gravel support triangle')
    access = sh.STRtree(sh.polygons(meshes[:,:,:2]))
    sealed = drives.turnout_profile(yard)
    if sealed:
        check_returns(yard,sealed,addresses,meshes,access)
    probes = []
    for a in addresses:
        centre = sh.LineString(np.array(a['path'])[:,:2])
        start = max(7., a['width'], sealed.get(a['road'],0.)+.3)
        samples = sh.line_interpolate_point(centre,np.arange(start,centre.length,.5))
        probes.extend(samples)
        if 'shed' in a:
            end, shed = np.array(a['path'][-1]), np.array(a['shed'])
            delta = end-shed
            probes.append(sh.Point(shed+delta*5.54/np.linalg.norm(delta)))
    hits = access.query(probes,predicate='intersects')[0]
    missing = [v for v in set(range(len(probes)))-set(hits)
               if access.geometries[access.nearest(probes[v])].distance(probes[v])>.01]
    require(not missing, f'gravel gap at {len(missing)} probes, first indices {missing[:6]}')
    posts = []
    for code,seed,x,y,dx,dy,w,d in parts:
        if code==3:
            gate = sh.Point(x+dx*2.59,y+dy*2.59)
            require(access.query(gate,predicate='intersects').size, 'garage apron gap')
        if code in (0,4,5,6,7,8,10,11):
            require(not access.query(sh.Point(x,y),predicate='intersects').size, 'obstructed drive')
        if code==9 and sealed:
            # The in-game fence starts 3.85 m to either side of the opening.
            for side in (-3.85,3.85):
                post = sh.Point(x-dy*side,y+dx*side)
                posts.append(access.geometries[access.nearest(post)].distance(post))
    if posts:
        require(min(posts)>1., 'gatepost crowds a flared entrance')
        print(len(posts),'gatepost locations, minimum setback',round(min(posts),3),'m')
    safety = sh.STRtree(drives.restrictions(yard))
    for x,y in parts[parts[:,0]==10,2:4]:
        require(not safety.query(sh.Point(x,y).buffer(2.),predicate='intersects').size, 'utility setback')
    db = ogr.Open(str(ATLAS))
    plots = [g for _,g in records(db,'boathouse_hold')]
    water = ogr.Open(str(WORLD/'water.gpkg'))
    plots.extend(g.buffer(float(a['outer_half_width_m'])) for a,g in records(water,'channels'))
    plots.extend(sh.LineString(np.array(a['path'])[:,:2]).buffer(.5*a['width'],cap_style='flat') for a in addresses)
    for test in [(cover[cover[:,2]<=6,:2]+.5)*2,rows[:,:2]]:
        index=sh.STRtree(sh.points(test))
        for area in plots:
            require(not index.query(area,predicate='contains').size, 'planting inside a protected opening')
    print(len(addresses),'connected sites,',len(probes),'drive probes,',len(rows),'groups,',
          len(meshes),'triangles,',len(parts),'parts')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('profile',type=Path)
    parser.add_argument('out',type=Path)
    parser.add_argument('--baseline',type=Path,help='Compare approved coverage, including holds')
    verify(**vars(parser.parse_args()))
