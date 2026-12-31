"""Screen optional R2 homes against the active Roads 01 district.

QGIS Python, run at project root. Use existing road frontages, proposed
R2 house envelopes and stable lot ids. R2 study lots are not surveys.
"""
import argparse
import json
from pathlib import Path

import numpy as np
from osgeo import ogr
import shapely as sh
from scipy.spatial import cKDTree

import living_drives as d
from living_drives import check, check_region, r


ATLAS = Path('Saved/Land02/Flint-County-Working-Land-R2/Atlas/Working-land.gpkg')
WORLD = Path('Saved/SaddleGap01/Flint County/World')


def records(db,layer):
    for feature in db.GetLayerByName(layer):
        poly = sh.from_wkb(bytes(feature.geometry().ExportToWkb()))
        yield feature.items(),sh.transform(poly,lambda xy: xy*[1,-1])


def body(house, street, surface):
    """Fit the existing modular kit to the source outline, preserving yaw."""
    _,v,near = surface
    shape = house.minimum_rotated_rectangle
    xy = np.asarray(shape.centroid.coords[0])
    edges = np.diff(sh.get_coordinates(shape),axis=0)
    size = np.linalg.norm(edges,axis=1)
    normals = edges/size[:,None]
    toward = np.asarray(street.interpolate(street.project(shape.centroid)).coords[0])-xy
    i = np.argmax(normals@toward)
    direction = normals[i]
    if direction@toward < np.linalg.norm(toward)*.85:
        return
    faces,_ = near(shape.buffer(1).bounds)
    z = check_region.sample(v,faces,np.vstack([xy,sh.get_coordinates(shape)[:-1]]))
    if np.ptp(z)>.95:
        return
    return [*xy,float(z.max()),*direction,size[(i+1)%4],size[i]]


def candidates(profile,baseline=None):
    ogr.UseExceptions()
    yard = Path(profile)/'Yard'
    db = ogr.Open(str(ATLAS),0)
    settlements = ogr.Open(str(WORLD/'Settlements.gpkg'),0)
    water = ogr.Open(str(WORLD/'water.gpkg'),0)
    check(all([db,settlements,water]),'Need Working Land R2 and Groundwork')
    surface = d.terrain(yard)
    roads = surface[0]
    original,_ = d.plan(profile,surface=surface)
    blocked = [geom for layer in ('holdings','reserved','boathouse_hold','sites','lanes')
               for _,geom in records(db,layer)]
    blocked += [geom.buffer(float(attrs['outer_half_width_m'])+3.)
                for attrs,geom in records(water,'channels')]
    blocked += [geom.buffer(14.) for _,geom in records(settlements,'structures')]
    blocked += [geom for _,geom in records(settlements,'land_use')]
    blocked += [sh.Point(float(x),float(y)).buffer(40.) for x,y,*_ in d.old.rows(yard,'Closures')]
    blocked += [sh.LineString(s['path']).buffer(8.) for s in original['sites'] if s['status']=='open']
    blocked += [sh.Point(x[1:3]).buffer(45.) for x in np.loadtxt(yard/'FarmSites.txt')]
    index = sh.STRtree(blocked)
    woods = np.fromfile(yard/'Woods.bin',r.woods.ROW,offset=12)
    stems = woods[woods['code']<r.woods.UNDER]
    trees = cKDTree(np.column_stack((stems['x'],stems['y'])))
    lots = {a['id']:a for a,_ in records(db,'lots')}
    entries = {a['id']:g for a,g in records(db,'drives')}
    approved = None
    if baseline:
        approved = {uid for uid,*_ in json.loads((baseline/'Extras.json').read_text())}
    eligible = {}
    audit = {}
    for record,home in sorted(records(db,'houses'),key=lambda p:p[0]['id']):
        key = record['id']
        if approved is not None and 'r2:'+key not in approved:
            continue
        source = lots[key]['road_id']
        if not source.startswith('FC-'):
            continue
        k = int(source[3:])
        if k not in roads or home.distance(roads[k])>130.:
            continue
        # The pilot farm lane has a distinct identity from raw GIS slots.
        if k in (201,202):
            continue
        uid = 'r2:'+key
        def skip(message):
            audit[uid]=message
        zone = sh.union_all([home.buffer(6.),entries[key].buffer(3.)])
        if index.query(zone,predicate='intersects').size:
            skip('holding, structure, closure, reservation, water or prior access')
            continue
        if len(trees.query_ball_point(home.centroid.coords[0],17.))>8:
            skip('dense stand')
            continue
        if entries[key].distance(roads[k])>6.:
            skip('missing active entrance')
            continue
        row = body(home,roads[k],surface)
        if row is None:
            skip('pad or orientation')
            continue
        eligible[uid] = (k,[uid,*map(float,row)])
    original_open = {s['id'] for s in original['sites'] if s['status']=='open'}
    # Preserve existing drives and household clearances before admitting
    # infill. No isolated addresses and no re-hosting an unreachable lot.
    accepted = []
    trial,_ = d.plan(profile,[row for _,row in eligible.values()],surface=surface)
    sites = {s['id']:s for s in trial['sites']}
    for uid,(k,row) in eligible.items():
        site = sites[uid]
        if site['status']!='open' or site['road']!=k:
            audit[uid] = site.get('reason','wrong frontage')
            continue
        path = sh.LineString(site['path'])
        if index.query(path.buffer(3.),predicate='intersects').size:
            audit[uid]='conflicting drive'
            continue
        accepted.append(row)
        audit[uid]='open'
    final,_ = d.plan(profile,accepted,surface=surface)
    active = {s['id'] for s in final['sites'] if s['status']=='open'}
    check(active==original_open|{row[0] for row in accepted},'Review competing or unsupported opening')
    if approved is not None:
        check({r[0] for r in accepted}==approved,'Lost prior home: '+str(approved-{r[0] for r in accepted}))
    return accepted,audit


def additional(profile):
    return candidates(profile)[0]


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('profile',type=Path)
    parser.add_argument('out',type=Path)
    parser.add_argument('--baseline',type=Path,help='Re-evaluate only homes approved in this drive bake')
    args = parser.parse_args()
    rows,audit = candidates(args.profile,args.baseline)
    report = d.generate(args.profile,args.out,rows)
    (args.out/'Extras.json').write_text(json.dumps(rows,indent=1)+'\n')
    (args.out/'AddressAudit.json').write_text(json.dumps(audit,indent=1)+'\n')
    print(len(rows),report['triangles'],audit)
