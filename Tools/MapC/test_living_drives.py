"""Check ESU tie-ins, support, coverage and locality. Run via QGIS Python."""
import argparse
import hashlib
import json
from pathlib import Path
from unittest.mock import patch

import numpy as np
import shapely as sh

import living_drives as drives
from living_drives import r, check, check_region


def verify(profile,out):
    report = json.loads((out/'LivingDrives.json').read_text())
    rows = np.loadtxt(profile/'Yard'/'Parish.txt')
    sites = {d['id']: d for d in report['sites']}
    check({drives.address(row) for row in rows[1:]}.issubset(sites),'Missing residence')
    check(all(sites[drives.address(row)]['status']=='open' for row in rows[1:]),
          'Original Parish house left disconnected')
    check(len(sites)==len(report['sites']),'Duplicate site')
    if (out/'Extras.json').exists():
        extras = json.loads((out/'Extras.json').read_text())
        check(all(sites[k]['status']=='open' and sites[k]['home']==home[:3] for k,*home in extras),
              'Missing or held additional residence')
        check(len(sites)==len(rows)-1+len(extras),'Unexpected household')
    roads,vertices,near = drives.terrain(profile/'Yard')
    sealed = drives.turnout_profile(profile/'Yard')
    tris = np.loadtxt(out/'LivingDrives.txt').reshape(-1,3,3)
    check(len(tris)==report['triangles'],'Unexpected triangle count')
    used,peak,accepted = 0,0,0
    for site in sites.values():
        if site['status']=='hold':
            check(bool(site['reason']),'Missing hold reason')
            continue
        first,count = site['first'],site['count']
        check(first==used and count>0,'Fragment span')
        used += count
        accepted += 1
        part = tris[first:used]
        polys = sh.polygons(part[:,:,:2])
        shape = sh.union_all(polys)
        check(abs(sh.area(polys).sum()-site['area_m2'])<.0001,'Fragment area')
        check(shape.area>site['area_m2']-.0001,'Overlap')
        check(sh.is_ccw(sh.get_exterior_ring(polys)).all(),'Winding')
        path = np.array(site['path'])
        check(sh.LineString(path[:,:2]).is_simple,'Self-crossing drive')
        for x,y,_,_,_,w in drives.old.rows(profile/'Yard','Closures'):
            check(shape.distance(sh.Point(float(x),float(y)))>float(w)*.5+3.,
                  'Drive crowds an existing closure')
        street = roads[site['road']]
        check(street.interpolate(site['station']).distance(sh.Point(*path[0,:2]))<.0001,'Approach anchor')
        check(site['grade_pct']<=18 and site['running_pct']<=14 and site['radius_m']>=5 and
              site['crossfall_pct']<=10 and site['width']>=3.3,'Limits exceeded')
        faces,tags = near(sh.LineString(path[:,:2]).buffer(9).bounds)
        mask = drives.sealed_faces(tags) if sealed else tags[:,3]==r.LANE
        lane = sh.union_all(sh.polygons(vertices[faces[mask],:2]))
        check(shape.intersection(lane).area<.00001,'Reclassified travel lane')
        check(sh.contains_xy(lane.buffer(.00001).union(shape.buffer(.00001)),*path[:,:2].T).all(),'Disconnected path')
        check(shape.contains(sh.Point(path[-1,:2])),'Unsupported end')
        for probes in (part.reshape(-1,3),part.mean(1),path):
            actual = check_region.sample(vertices,faces,probes[:,:2])
            peak = max(peak,abs(actual-probes[:,2]).max())
    check(used==len(tris) and accepted>0,'Orphans or empty access')
    check(peak<.00002,'Drape error')
    check(abs(sh.union_all(sh.polygons(tris[:,:,:2])).area-sum(s.get('area_m2',0) for s in sites.values()))<.001,'Duplicate openings')
    print(profile.name, accepted,'open of',len(sites),len(tris),'triangles',round(peak*1000,5),'mm max error',flush=True)


def digests(report):
    return {site['id']:hashlib.sha256(json.dumps({k:v for k,v in site.items() if k!='first'},
                                       sort_keys=True).encode()).hexdigest() for site in report['sites']}


def locality(profile,out):
    initial = json.loads((out/'LivingDrives.json').read_text())
    homes = [d for d in initial['sites'] if d['status']=='open']
    west,north,_,_,size = map(float,(profile/'Yard/Grid.txt').read_text().split())
    def edge(home):
        distance = (np.array(home['path'][0][:2])-[west,-north])%size
        return float(np.minimum(distance,size-distance).min())
    change = min(homes,key=edge)
    key = change['id']
    before = digests(initial)
    extras = json.loads((out/'Extras.json').read_text()) if (out/'Extras.json').exists() else []
    edited = drives.generate(profile,out/'Changed',extras,overrides={key:-3.})
    check([k for k,v in digests(edited).items() if before[k]!=v]==[key],'Distant drive changed')
    check(next(s for s in edited['sites'] if s['id']==key)['status']=='open','Edited drive held')
    # Read the original parish in reverse after the sanctuary. Do not
    # rewrite, re-order or update the protected input on disk.
    original = np.loadtxt
    def shuffle(path,*args,**kwargs):
        table = original(path,*args,**kwargs)
        if Path(path).name=='Parish.txt':
            table[1:] = table[:0:-1].copy()
        return table
    with patch.object(np,'loadtxt',shuffle):
        restored = drives.generate(profile,out/'Restored',reversed(extras))
    check(initial==restored and (out/'Restored/LivingDrives.txt').read_bytes()==
          (out/'LivingDrives.txt').read_bytes(),'Restoration failed')
    print('Local edit restored after reordering',key,change['path'][0][:2],edge(change),'m from boundary')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('profile',type=Path)
    parser.add_argument('out',type=Path)
    parser.add_argument('--locality',action='store_true')
    args=parser.parse_args()
    verify(args.profile,args.out)
    if args.locality:
        locality(args.profile,args.out)
