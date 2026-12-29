"""Check source-only plan clearances and the private pilot against its real TIN.

This is an offline proxy test. Require separate importer and live collision probes.
"""
import argparse
import json
from pathlib import Path

import numpy as np
import shapely as sh

from living_power import World, block, crc, lc, left
from test_living_power import curves, decode, require
from ranch_fit import PILOT, reflected, shapes, porch_depth


def plan(a):
    b = shapes(a)
    lo, hi = reflected(a['bounds'])
    require(np.all(b[:,3:]>0) and lo[2]==0 and np.all(hi>lo), 'box or pivot')
    p = {k: reflected(v) for k,v in a['anchors_m'].items()}
    d, l, s = a['d']/2, a['w']/2, a['sign']
    require(np.allclose(p['front_threshold'], [-d,s*a['entry'],.38]) and
            np.allclose(p['side_threshold'], [0.,s*l,.38]), 'threshold')
    bay = a['pw']
    require(np.allclose(p['drive'], [-d,s*(l+(bay/2 if bay else 2.65)),.12 if bay else 0.]),'parking side')
    mast = p['service']
    rear = next(r for r in a['rooms'] if r['side']==1)
    jamb = (rear['w']-rear['opening'][0])/2
    meter_gap = jamb - (s*mast[1]+l) - .157
    require(np.isclose(mast[0],d+rear['ext']+.125) and meter_gap>.07 and
            np.all(lo<=mast) and np.all(mast<=hi), 'service or window conflict')
    # A 1.4 m wide passage, including the side stair pinch point. Test
    # passage all the way through a carport but only to a closed garage.
    lane = p['drive'][1]
    end = d if a['parking'] in ('Open bay','Drive only') else -d-.05
    approach = sh.box(-d-4.,lane-.7,end,lane+.7)
    hit = sh.box(*(b[:,:2]-b[:,3:5]/2).T, *(b[:,:2]+b[:,3:5]/2).T)
    require(not sh.intersects(hit,approach).any(), 'blocked vehicle passage')
    if a['parking']=='Open bay':
        require(len(b[np.isclose(b[:,3],.078)])==3,'missing open bay posts')
    elif bay:
        require(sh.intersects(hit,sh.Point(-d+.2,lane)).any(), 'missing garage')
    steps = sh.Point(-d-porch_depth(a)-.53,s*a['entry'])
    require(sh.intersects(hit,steps).any(),'missing front step')
    return {'parking':a['parking'],'meter_jamb_m':meter_gap,'proxies':len(b)}


def roof(a, x, y):
    """Envelope upper bound in local metres, includes ridge caps and flues."""
    d,l = a['d']/2,a['w']/2
    y = y*a['sign']
    u,v = d+.75-abs(x),np.minimum(l+.69+y,l+a['pw']+.69-y)
    h = np.minimum(u,v)*.33 if a['roof']=='hip' else u*.372
    z = np.where((u>=0)&(v>=0),3.3+h,0.)
    for r in a['rooms']:
        if not r['ext']:
            continue
        k = r['w']/2+.335
        depth = r['side']*x-d
        width = k-abs(y-r['x'])
        yes = (depth<=r['ext']+.62)&(depth>=-k*1.32-.77)&(width>=-.1)
        z = np.maximum(z,np.where(yes,3.27+.409*width,0.))
    porch = (x>=-d-porch_depth(a)-.5)&(x<=-d)&(abs(y-a['pc'])<a['porch']/2+.3)
    z = np.maximum(z,np.where(porch,3.3,0.))
    if a['index']%3:
        stack = (abs(x-.85)<.45)&(abs(y-l*.52*(-1 if a['index']%2 else 1))<.5)
        z = np.maximum(z,np.where(stack,5.76,0.))
    for offset in (-1.9,1.33):
        vent = (abs(x-.53*d)<.11)&(abs(y-offset)<.11)
        z = np.maximum(z,np.where(vent,4.83,0.))
    return z


def site_check(w, a, site, nodes, edges, home, old):
    c = np.asarray(site['center'])
    forward = np.asarray(site['forward'])
    basis = np.array([forward,left(forward)])
    seed = lc.key(site['id'])
    require(np.allclose(site['boxes'],shapes(a)) and seed==site['seed'],'proxy mismatch')
    require(np.linalg.norm(c[:2]-site['origin'])<10, 'outside pilot offset limit')
    def xy(p):
        return (p-c[:2]) @ basis.T
    for k,anchor in [('entry','front_threshold'),('service','service'),('drive','drive')]:
        delta = site[k]-c
        require(np.allclose(np.r_[delta[:2]@basis.T,delta[2]],reflected(a['anchors_m'][anchor])), 'wrong anchor')
    lo,hi = np.asarray(site['bounds'])[:,:2]
    hull = sh.transform(sh.box(*lo,*hi),lambda v:v@basis+c[:2])
    road = min(hull.distance(axis)-w.width[k] for k,axis in w.roads.items())
    require(road>10, 'setback')
    # Confirm no intersection with a road surface, shoulder or bank, nor a
    # depression >5 cm on a 3 m transect through any sampled foundation.
    gravel = np.array(site['gravel']).reshape(-1,3,3)
    paved = sh.union_all(sh.polygons(gravel[:,:,:2]))
    work = hull.union(paved)
    # Use serialized triangles from both inventories. Test a continuous
    # one-metre corridor around the court turn and into the parking opening.
    near = old[np.linalg.norm(old.mean(1)-c[:2],axis=1)<30.]
    existing = sh.union_all(sh.polygons(near))
    require(existing.intersection(paved).area<.001, 'overlapping gravel skins')
    court = np.array(home['path'][-1][:2])
    drive = np.array(site['drive'][:2])
    lane = sh.LineString([court,drive-2.6*forward,drive]).buffer(.5,cap_style='flat')
    require(lane.difference(existing.union(paved)).area<.001, 'missing drive connection')
    b = np.array(site['boxes'])
    solid = sh.box(*(b[:,:2]-b[:,3:5]/2).T,*(b[:,:2]+b[:,3:5]/2).T)
    require(not sh.intersects(solid,sh.transform(lane,xy).buffer(-.001)).any(),'drive crosses structure')
    faces,roles = w.near(work.bounds)
    hits = sh.intersects(sh.polygons(w.v[faces,:2]),work)
    require(not set(roles[hits,3]).intersection([lc.r.LANE,lc.r.SHOULDER,lc.r.BANK,lc.r.PATCH,lc.r.YARD]),'road overlap')
    grid = np.stack(np.meshgrid(*[np.linspace(a,b,25) for a,b in zip(lo,hi)]),-1).reshape(-1,2)
    samples = grid@basis+c[:2]
    z = w.height(samples)
    trough = max(0.,*((np.minimum(w.height(samples+1.5*e),w.height(samples-1.5*e))-z).max() for e in basis))
    require(trough<.05 and z.min()>c[2] and z.max()-c[2]<.19,'drain or foundation')
    require(site['stats']['nearest_crown_m']>0 and site['stats']['bay_lip_max_m']<.03,'bay or vegetation')
    extras = {}
    for k,_,x,y,dx,dy,width,depth in w.parts[w.parts[:,1]==seed]:
        if k in (5,7):
            dims = (2.72,.94) if k==5 else (5.2,3.6)
            gap = block(np.array([x,y]),np.array([dx,dy]),*dims).distance(hull)
            require(gap>.3,'tank or clothesline')
            extras['tank_m' if k==5 else 'garden_m'] = gap
    key = 'M'+str(seed)
    mast = np.array(site['service'])
    nodes = dict(nodes)
    nodes[key] = nodes[key].copy()
    nodes[key][2:5] = mast
    nodes[key][5] = 0.
    drop, = [edge for edge in edges if edge[1]==key]
    if 'sag' in site:
        drop = (*drop[:3],site['sag'])
    (_,path), = curves(nodes,[drop])
    points = np.linspace(path[:-1],path[1:],251,axis=1).reshape(-1,3)
    ground = points[:,2]-w.height(points[:,:2])
    traffic = np.zeros(len(points),bool)
    for index in w.surface,w.traffic:
        traffic[index.query(sh.points(points[:,:2]),predicate='intersects')[0]]=True
    traffic |= sh.intersects_xy(paved,*points[:,:2].T)
    roof_gap = points[:,2]-c[2]-roof(a,*xy(points[:,:2]).T)
    line = sh.LineString(path[:,:2])
    trees = w.canopy[w.trees.query_ball_point(c[:2],line.length+30)]
    near = sh.distance(sh.points(trees[:,:2]),line)
    overhead = dict(roof_m=roof_gap.min(), ground_m=ground.min(),
                    high_traffic_m=ground[traffic].min() if traffic.any() else None,
                    tree_m=(near-trees[:,3]).min(), trunk_m=near.min())
    print(site['id'],round(road,2),trough,extras,overhead,flush=True)
    require(roof_gap.min()>.1 and ground.min()>4.2 and np.all(ground[traffic]>5.5),'wire clearance')
    require(overhead['tree_m']>0.,'drop crosses tree')
    return dict(road_m=road, trough_m=trough, **extras, wire=overhead)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ['roads','county','power','approved','out']:
        parser.add_argument(key,type=Path)
    args = parser.parse_args()
    assets = {}
    report = {'source':{},'pilot':{}}
    for folder in json.loads(args.approved.read_text(encoding='utf-8-sig')):
        a = json.loads((Path(folder)/'asset.json').read_text())
        name = a['id']+'-'+a['revision']
        require(name==Path(folder).name and name not in assets,'wrong approved folder')
        assets[name] = a
        report['source'][name] = plan(a)
    print(len(assets),'source plans OK',flush=True)
    w = World(args.roads,args.county)
    homes = {h['id']:h for h in json.loads((args.county/'Coverage.json').read_text())['homes']}
    old = np.fromfile(args.county/'Drive.bin','<f8').reshape(-1,3,3)[:,:,:2]
    power = decode(args.power.read_bytes(),crc(args.county/'County.txt'))
    pilot = args.out/'Pilot.json'
    require(crc(pilot)==int(pilot.with_suffix('.crc').read_text()),'stale pilot')
    sites = json.loads(pilot.read_text())['sites']
    require([(s['id'],s['asset'],s['revision']) for s in sites]==[v[:3] for v in PILOT], 'pilot selection')
    for site in sites:
        key = site['asset']+'-'+site['revision']
        report['pilot'][key] = site_check(w,assets[key],site,*power,homes[site['id']],old)
    (args.out/'Fit.json').write_text(json.dumps(report,allow_nan=False,indent=2))


if __name__=='__main__':
    main()
