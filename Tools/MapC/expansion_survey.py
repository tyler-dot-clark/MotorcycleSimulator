"""Read-only Map C preflight and local atlas. Use QGIS Python from the checkout.

python -B Tools/MapC/network.py "Saved/SaddleGap01/Flint County" Saved/Expansion01/Survey
python -B Tools/MapC/expansion_survey.py --landing-log <Graphics B log> --hymnal-log <E log>
See --help to override the conventional source paths. Output is private planning data.
"""
import argparse
import base64
import csv
from collections import Counter, defaultdict
import hashlib
import json
from pathlib import Path
import re
import struct
import time
import zlib

import numpy as np
from osgeo import gdal, ogr
import network
import test_network
from network import rows, require

MIB = 1024**2
NO_RIDE = "No segment-specific rider sign-off inferred."
CONFLICTS = [
    "Keep Graphics B home above Groundwork and R2. Respect the Workshop apron, Boathouse split, working entrances and private gates beyond Farm Lane's public turn.",
    "Keep the drainage 11 carry, corrected landing setback, trail, waterfront, Paddles yard, field rows and road skin. A terrain sample or source axis cannot replace these overrides.",
    "Keep Hymnal E separate from home. Preserve Bellflower parent intervals and ride-quality edits. The 19.655 km study is distinct from the 16.737 km First Saturday control.",
    "Pilot slots 201/202 bind 256/257 only in MapC02. Keep county FC-0201 and FC-0202 separate. Never substitute a slot for a source identity.",
    "Keep eight R2 proposals, the two lost bridge ends and proposed crossings closed. Roadless areas, reserves, scenic clearings and the mill sightline take precedence over inferred development.",
]


def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def features(path, layer):
    db = ogr.Open(str(path), 0)
    table = db.GetLayerByName(layer)
    require(table is not None, layer)
    for f in table:
        yield dict(f.items()), f.geometry().Clone()


def points(g):
    return [[round(x, 1), round(y, 1)] for x, y, *_ in g.GetPoints()]


def cell(x, y):
    return network.key(network.cells(np.array([x, y])))


def tables(path, data):
    with path.open('w', newline='', encoding='utf8') as f:
        writer = csv.DictWriter(f, list(data[0]))
        writer.writeheader()
        for item in data:
            writer.writerow({k: json.dumps(v, ensure_ascii=False) if isinstance(v, (list, dict)) else v
                             for k, v in item.items()})


def terrain_image(z):
    """Native grid relief tint and hillshade, kept in-memory for offline HTML."""
    y, x = np.gradient(z, 10.)
    light = np.clip((x+y)*.47 + .91, .53, 1.14)
    color = np.stack([np.interp(z, [165, 245, 345, 515, 640], band) for band in
                      [[175, 208, 226, 194, 250], [200, 216, 212, 157, 237], [162, 172, 169, 115, 195]]], -1)
    rgb = np.clip(light[:, :, None] * color, 0, 255).astype('u1')
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data))
    h, w = z.shape
    png = (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
           + chunk(b'IDAT', zlib.compress(b''.join(b'\0'+line.tobytes() for line in rgb)))
           + chunk(b'IEND', b''))
    return base64.b64encode(png).decode('ascii')


def profile_cells(source, net):
    """Time the actual source path and a simple placement proxy. No cache flush."""
    w = source/'World'
    z = gdal.Open(str(w/'Height.tif')).ReadAsArray()
    delta = gdal.Open(str(w/'Terrain-cm.tif'))
    stands = gdal.Open(str(w/'Stands.tif'))
    names = {int(r['code']): r['stand'] for r in rows(source/'Reports/stands.csv')}
    dtype = np.dtype([('x','<u2'), ('y','<u2'), ('kind','u1'), ('a','u1'), ('b','u1'), ('yaw','u1')])
    output = {}
    for row in rows(source/'Reports/cells.csv'):
        key = row['key']
        r, c = map(int, key.split('_'))
        start, cpu = time.perf_counter(), time.process_time()
        records = []
        for layer, count, highest in [('Canopy','stems',12), ('Understory','clumps',23)]:
            path = w/layer/(key+'.bin')
            raw = path.read_bytes() if path.exists() else b''
            require(len(raw) == int(row[count])*8, str(path))
            data = np.frombuffer(raw, dtype=dtype)
            require(((data['x'] < 10000) & (data['y'] < 10000) &
                     (data['kind'] >= 1) & (data['kind'] <= highest)).all(), key)
            records.append(data)
        base = z[100*r:100*r+101, 100*c:100*c+101]
        offset = delta.ReadAsArray(1000*c, 1000*r, 1001, 1001)
        stand = stands.GetRasterBand(1).ReadAsArray(200*c, 200*r, 200, 200)
        read = time.perf_counter()
        # Sample the corrected grid exactly at 10 m posts and interpolate a 1 m tile.
        t = np.arange(1001, dtype='f4')/10
        i = np.minimum(99,t.astype('i4'))
        b = (t-i).astype('f4')
        hx = base[:, i]*(1-b) + base[:, i+1]*b
        tile = hx[i,:]*(1-b[:,None])+hx[i+1,:]*b[:,None] + offset.astype('f4')*.01
        pose = np.zeros((sum(len(v) for v in records), 3), 'f4')
        k = 0
        for data in records:
            x, y = data['x']*.1, data['y']*.1
            u, v = x.astype('i4'), y.astype('i4')
            fx, fy = x-u, y-v
            pose[k:k+len(x),0] = x + float(row['west_m'])
            pose[k:k+len(x),1] = y - float(row['north_m'])
            pose[k:k+len(x),2] = ((1-fy)*((1-fx)*tile[v,u]+fx*tile[v,u+1])
                                 + fy*((1-fx)*tile[v+1,u]+fx*tile[v+1,u+1]))
            k += len(x)
        finish = time.perf_counter()
        require(np.isfinite(tile).all() and np.isfinite(pose).all(), key)
        output[key] = dict(stems=len(records[0]), clumps=len(records[1]),
                           relief=[round(float(tile.min()),1), round(float(tile.max()),1)],
                           stand=names[int(np.bincount(stand.ravel()).argmax())],
                           parts=net['grid'][key], sourceBytes=8*k,
                           readMS=round((read-start)*1000,3), buildMS=round((finish-read)*1000,3),
                           cpuMS=round((time.process_time()-cpu)*1000,3),
                           scratchArrays=tile.nbytes+offset.nbytes+base.nbytes+stand.nbytes+
                           hx.nbytes+pose.nbytes+8*k)
    expected = {'19_05':4462,'21_05':8367,'18_15':35861,'11_19':40419}
    require({k: output[k]['stems'] for k in expected} == expected, "Canopy recount")
    require(set(output) == set(net['grid']), 'Cell index mismatch')
    return output, terrain_image(z)


def cost_report(cells, source):
    # Scenarios for one possible per-tile payload. Shared meshes, contact BVH,
    # exceptional local content and renderer overhead deliberately excluded.
    groups = defaultdict(list)
    for key, d in cells.items():
        n = d['stems'] + d['clumps']
        kind = 'Open' if d['stems'] < 5000 else 'Mixed' if d['stems'] < 25000 else 'Dense'
        cold = [round(n*28/MIB/rate*1000+seek,3) for rate,seek in [(500,.5),(100,5)]]
        d.update(band=kind, diskB=n*28, uploadB=[n*48,n*96], cpuB=[n*28,n*(28+64)], coldReadModelMS=cold)
        groups[kind].append(d)
    result = []
    for name, group in sorted(groups.items()):
        item = dict(band=name, cells=len(group))
        for field in ('stems','clumps','sourceBytes','readMS','buildMS','cpuMS','scratchArrays','diskB','uploadB','cpuB','coldReadModelMS'):
            values = [d[field] for d in group]
            item[field] = np.round(np.percentile(values,[5,50,95],axis=0),3).tolist()
        result.append(item)
    manifest=(source/'Manifest.sha256').read_text(encoding='utf-8-sig')
    full = dict(cells=len(cells), retainedSourceBytes=sum((source/l.split("  ",1)[1]).stat().st_size for l in manifest.splitlines()),
                stems=sum(d['stems'] for d in cells.values()), clumps=sum(d['clumps'] for d in cells.values()),
                maxScratchArrays=max(d['scratchArrays'] for d in cells.values()))
    for field in ('readMS','buildMS','cpuMS','diskB','uploadB','cpuB','coldReadModelMS'):
        full[field] = np.round(np.sum([d[field] for d in cells.values()],axis=0),3).tolist()
    probes = {'Home':'19_05', 'Creek':'21_05','Dense':'11_19'}
    for label, name in [('Town','Miltown'),('Remote','Fire Tower')]:
        probes[label] = next(k for k,v in cells.items() if name in v['places'])
    probes['Open'] = min(cells, key=lambda k: cells[k]['stems'])
    probes['Field'] = min((k for k,v in cells.items() if v['stand']=='Old hay meadow'),
                          key=lambda k: cells[k]['stems'])
    probes['Wooded'] = '18_15'
    return dict(totals=full, samples=probes, p05_p50_p95=result)

def context(world, r2, net, cells):
    features_out = defaultdict(list)
    for d in cells.values():
        d.update(places=[], channels=[], views=[], overrides=[], engine=[], evidence=[], blocked=[], proposed=[])
    for rec, geom in features(world/'Settlements.gpkg', 'destinations'):
        x, y = geom.GetPoint()[:2]
        cells[cell(x,y)]['places'].append(rec['name'])
        features_out['places'].append([rec['name'],x,y])
    for rec, geom in features(world/'water.gpkg','channels'):
        name = rec['waterway'] or f"Drainage {rec['water_id']}"
        features_out['water'].append([name,rec['rank'],points(geom.Simplify(2.0))])
        for k in {cell(x,y) for x,y,*_ in geom.GetPoints()}:
            cells[k]['channels'].append(name)
    for rec, geom in features(world/'Framing.gpkg','clearings'):
        features_out['views'].append([rec['name'],points(geom.GetGeometryRef(0))])
        for k in {cell(x,y) for x,y,*_ in geom.GetGeometryRef(0).GetPoints()}:
            cells[k]['views'].append(rec['name'])
    for rec, geom in features(world/'Settlements.gpkg','mill_view'):
        features_out['views'].append(['Mill sightline',points(geom)])
        for k in {cell(x,y) for x,y,*_ in geom.GetPoints()}:
            cells[k]['views'].append('Mill sightline')
    atlas = r2/'Atlas/Working-land.gpkg'
    for rec, geom in features(atlas, 'reserved'):
        for p in geom:
            features_out['reserves'].append([rec['name'],points(p.GetGeometryRef(0))])
    for rec, geom in features(atlas, 'entrances'):
        features_out['entrances'].append([rec['entry_id'],rec['depends'],rec['mode'],*geom.GetPoint()[:2]])
    for k, v in net['crossings'].items():
        x,y = v['east_m'],v['north_m']
        features_out['crossings'].append([k,v['road_id'],v['treatment'],x,y])
        cells[cell(x,y)]['blocked'].append(k+' '+v['treatment']+' unverified')
    for node in ('N110','N111'):
        x,y = net['nodes'][node]['xyz'][:2]
        features_out['stops'].append([node,x,y])
        cells[cell(x,y)]['blocked'].append(node+' · Old Stokes end closed')
    return features_out


def source_roads(source, net, cells, r2):
    result, paths = {}, {}
    max_error = 0.
    for rec, geom in features(source/'World/Roads.gpkg','graded_lines'):
        name = rec['road_id']
        road = net['roads'][name]
        route = np.array(geom.GetPoints())
        cm = route * [100,-100,100]
        max_error = max(max_error, np.abs(cm.astype('f4')-cm).max()/100)
        paths[name] = points(geom.Simplify(.4))
        stop = [x for x in (road['from_node'],road['to_node']) if x in ('N110','N111')]
        result[name] = dict(source='Groundwork', name=road['name'], surface=road['surface'],
                            shoulder=road['shoulder'], district=road['district'], length=round(road['length_m'],3),
                            direction=road['direction'], access=road['kind']+' · rights unknown',
                            cells=[v[0] for v in road['visits']], generated=[], overrides=[], engine=[],
                            rider=NO_RIDE, blocked=stop+road['crossings'], dependencies=[], routes=[])
    require(max_error<=.00062501, 'Unexpected float32 cm precision')
    deps=rows(r2/'Notes/Dependencies.csv')
    for rec, geom in features(r2/'Atlas/Working-land.gpkg', 'lanes'):
        k=rec['id']
        paths[k] = points(geom)
        visit = sorted({cell(x,y) for x,y in paths[k]})
        blocked = [] if k=='TR-07' else ['Proposal on hold']
        for c in visit:
            cells[c]['proposed'].append(k)
            if blocked:
                cells[c]['blocked'].append(k+' held')
        result[k]=dict(source='R2 proposal',name=rec['name'],surface='Gravel' if k=='TR-07' else 'Unverified',
                       shoulder='Unknown',district=rec['start_id'],length=rec['length_m'],direction='Study',
                       access=rec['purpose'],cells=visit,generated=[],overrides=[],engine=[],rider=NO_RIDE,
                       blocked=blocked,dependencies=[v['site'] for v in deps if v['road']==k],routes=[])
    corners=np.array([[e*12000,n*12000,z] for e in (-1,1) for n in (-1,1)
                      for z in (123.76543,678.13579)])
    require(np.allclose(corners*[100,-100,100]/[100,-100,100],corners,atol=1e-9,rtol=0)
            and set(map(network.key,network.cells(corners[:,:2])))=={'00_00','00_23','23_00','23_23'},
            'Far corner or sign error')
    return result, paths, round(float(max_error)*1000,6)


def active_axes(root, label, log, roads, paths, cells, context):
    """Show only measured pilot centerlines. Keep road slots scoped to the profile."""
    meta=json.loads((root/'Surface.json').read_bytes())
    for name, h in meta['sha256'].items():
        require(digest(root/name)==h, f'Stale {label} {name}')
    with (root/'Surface.bin').open('rb') as f:
        magic, count, nv, nf = struct.unpack('<8sIII',f.read(20))
        require(magic==b'SADDLE01',label)
        axis=np.fromfile(f,'<f8',count=6*count).reshape(count,6)
    landing = label in ('B','Trial')
    trace=log.read_text(encoding='utf8',errors='replace') if log else ''
    load=f"Saddle MapC0{2 if landing else 3}"
    if trace:
        expected=str(root.resolve()).replace('\\','/').lower()
        require(expected in trace.replace('\\','/').lower() and
                re.search(load+rf' .*axis={count} vertices={nv} faces={nf}\b',trace), f'Mismatched saved {label} log')
    for raw, faces, size in re.findall(r'MapC contact load id=(\d+) generation=1 faces=(\d+) bytes=(\d+)',trace):
        key=f'{int(raw)//100:02}_{int(raw)%100:02}'
        cells[key]['engine'].append(f'{label} contact page · {faces} faces, {size} B')
    for line in (root/'Closures.txt').read_text().splitlines():
        x,y,*_ = map(float,line.split())
        context['stops'].append([label+' limit',x,-y])
        cells[cell(x,-y)]['blocked'].append(label+' clipped arm')
    keys={v[0]:v[1:] for v in (l.split() for l in (root/'SegmentKeys.txt').read_text().splitlines())}
    if landing:
        lineage=json.loads((root/'Access.json').read_bytes())['lineage']
        require(keys['201'][0]=='256' and keys['202'][0]=='257','Unexpected pilot identity')
    else:
        intervals={v[0]:v[1:] for v in (l.split() for l in (root/'Intervals.txt').read_text().splitlines())}
    total=0
    for line in (root/'Roads.txt').read_text().splitlines():
        slot,start,n,_,_,length,_,name=line.split(maxsplit=7)
        source,stable=keys[slot]
        coords=axis[int(start):int(start)+int(n),1:3]*[1,-1]
        visit=sorted(set(map(network.key,network.cells(coords))))
        total+=float(length)
        if label=='Trial' and slot not in ('68','69','70'):
            continue
        if landing and stable in lineage:
            edge=lineage[stable]
            rid=edge['route'].split(':')[1]
            a,b=edge['start_m'],edge['end_m']
        elif landing:
            rid=f'FC-{int(source):04}'
            a=roads[rid]['length']-float(length) if rid=='FC-0018' else 0.
            b=a+float(length)
        else:
            rid,a,b=intervals[slot]
        if rid=='fork':
            roads[rid]=dict(source='MapC02',name=name,surface='Gravel',shoulder='Local',
                            district='Boathouse',length=round(float(length),3),direction='Two-way',
                            access='Public court before private working gates',cells=visit,
                            generated=[],overrides=[],engine=[],rider='Farm Lane ride · owner feedback. Exact coverage unknown.',
                            blocked=['Private tracks beyond court'],dependencies=[],routes=[])
            paths[rid]=np.round(coords,1).tolist()
        road=roads[rid]
        require(abs(float(b)-float(a)-float(length))<.01, f'Parent length {rid}')
        entry=f'{label} · {stable} · slot {slot} → {source} · {float(a):.2f}–{float(b):.2f} m'
        road['generated'].append(entry)
        context['active'].append([rid,label,np.round(coords,1).tolist()])
        override={'FC-0062':'Boathouse split','fork':'Farm Lane court','FC-0063':'Landing setback and trail',
                  'FC-0064':'Yard and waterfront','FC-0172':'Bellflower split','TR-07':'Hymnal only'}
        if rid in override:
            if override[rid] not in road['overrides']:
                road['overrides'].append(override[rid])
            for c in visit:
                cells[c]['overrides'].append(override[rid])
        if rid=='TR-07':
            road['rider']='Hymnal ride-quality review · Docs/HYMNAL_RIDE_QUALITY.md. Exact coverage unknown.'
            road['access']='Separate Hymnal comparison only'
        if trace and landing and f'Farm3E verge road={slot} owner={stable} ' in trace:
            road['engine'].append(label+' verge binding '+stable)
        elif trace:
            road['engine'].append(label+' surface loaded · no per-segment proof')
        for c in visit:
            cells[c]['evidence'].append(f'{label} axis {rid}')
    for page, size in re.findall(r'Expansion active id=(\d+) generation=1 bytes=(\d+)',trace):
        key = f'{int(page)//100:02}_{int(page)%100:02}'
        cells[key]['engine'].append(f'{label} streamed contact page · {size} bytes')
    return dict(axisM=round(total,3),vertices=nv,faces=nf,surface=digest(root/'Surface.bin'),
                log=digest(log) if log else None,source=digest(root/'Surface.json'))


def routes_and_access(first, r2, roads, context, checks):
    routes=defaultdict(list)
    for rec in rows(first/'rides.csv'):
        routes[rec['ride']].append(rec['road_id']+rec['leg'][-1])
    trial='First Saturday · R2 study'
    for rec in rows(r2/'Notes/First-Saturday.csv'):
        routes[trial].append(rec['segment']+('F' if rec['way']=='forward' else 'R'))
    checks['rides_m'][trial]=float(rec['stop_km'])*1000
    traces=[]
    for leg,g in features(r2/'Atlas/Working-land.gpkg','ride'):
        traces.append(points(g.Simplify(.4)))
    require(len(traces)==len(routes[trial]), 'R2 route geometry')
    context['study']=traces
    for name, route in routes.items():
        for key in route:
            entry=roads[key[:-1]]
            if name not in entry['routes']:
                entry['routes'].append(name)
    return routes

def generate(args):
    gdal.UseExceptions()
    ogr.UseExceptions()
    out=args.out
    net=json.loads((out/'network.json').read_bytes())
    require(network.check_manifest(args.source.resolve())==net['source'], 'Groundwork hash')
    test_network.fixtures()
    test_network.coverage(net)
    checks=test_network.compare(net,args.first)
    for line in (args.r2/'Notes/Groundwork-inputs.sha256').read_text(encoding='utf-8-sig').splitlines():
        sha,name=line.split('  ',1)
        require(digest(args.source/name)==sha,name)
    manifest = (args.r2/'Manifest.sha256').read_text(encoding='utf-8-sig')
    for name in ['Atlas/Working-land.gpkg','Notes/Dependencies.csv','Notes/First-Saturday.csv',
                 'Notes/Groundwork-inputs.sha256']:
        require(f'{digest(args.r2/name)}  {name}' in manifest,name)
    cells,image=profile_cells(args.source,net)
    features_out=context(args.source/'World', args.r2,net,cells)
    roads,paths,precision=source_roads(args.source,net,cells,args.r2)
    profiles={'B':active_axes(args.landing,'B',args.landing_log,roads,paths,cells,features_out),
              'E':active_axes(args.hymnal,'E',args.hymnal_log,roads,paths,cells,features_out)}
    require(roads['FC-0201']['name']=='Dairy Road' and roads['FC-0202']['name']=='Creamery Ridge Road' and
            not roads['FC-0201']['generated'] and not roads['FC-0202']['generated'], 'Slot overlap')
    if args.candidate:
        trial=json.loads((args.candidate/'Surface.json').read_bytes())
        require(trial['control_sha256']==profiles['B']['source'], 'Wrong control')
        profiles['Trial']=active_axes(args.candidate,'Trial',args.candidate_log,roads,paths,cells,features_out)
        require(profiles['Trial']['axisM']>profiles['B']['axisM'], 'Truncated candidate')
    routes=routes_and_access(args.first,args.r2,roads,features_out,checks)
    require(len(roads)==212 and all(paths[k] for k in roads),'Missing road')
    require(sum(bool(roads[k]['blocked']) for k in roads if k.startswith('TR-'))==8,'Hold count')
    cost=cost_report(cells,args.source)
    for k, d in cells.items():
        d.update(source='Groundwork',generated=d['evidence'],rider=NO_RIDE,
                 access='Access unresolved outside generated pilot limits')
        del d['evidence']
    if args.extension_feedback and args.candidate:
        roads['FC-0068']['rider']=args.extension_feedback
    tables(out/'Cells.csv',[dict(id=k,**d) for k,d in cells.items()])
    tables(out/'Roads.csv',[dict(id=k,**d) for k,d in roads.items()])
    checks.update(net['source'],index=digest(out/'network.json'),r2=digest(args.r2/'Manifest.sha256'),
                  profiles=profiles,maxAxisRoundTripMM=precision,triangles=net['audit']['triangles'],
                  segments=len(net['roads']),nodes=len(net['nodes']),cells=len(cells),
                  patches=len(net['parts'])-len(net['roads']), totalM=round(sum(v['length_m'] for v in net['roads'].values()),3))
    payload=dict(cells=cells,roads=roads,paths=paths,layers=features_out,routes=routes,checks=checks,
                 conflicts=CONFLICTS,cost=cost)
    text=json.dumps(payload,separators=(',',':'),ensure_ascii=False,allow_nan=False)
    (out/'Coverage.json').write_text(text,encoding='utf8')
    template=Path(__file__).with_suffix('.html')
    view=template.read_text(encoding='utf8').replace('@@RELIEF@@',image).replace('@@DATA@@',text.replace('<',r'\u003c'))
    (out/'Review.html').write_text(view,encoding='utf8')
    print(json.dumps(dict(checks=checks,totals=cost['totals'],samples=cost['samples']),indent=2))


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--source',type=Path,default='Saved/SaddleGap01/Flint County')
    cli.add_argument('--first',type=Path,default='Saved/SaddleGap01/Overnight01/Brief/First-Loop')
    cli.add_argument('--r2',type=Path,default='Saved/Land02/Flint-County-Working-Land-R2')
    cli.add_argument('--landing',type=Path,default='Saved/LandingCorn01/Joined/Yard')
    cli.add_argument('--hymnal',type=Path,default='Saved/Land05/Woodland')
    cli.add_argument('--candidate',type=Path)
    cli.add_argument('--extension-feedback', help='Explicit FC-0068 owner feedback only')
    cli.add_argument('--candidate-log',type=Path)
    cli.add_argument('--landing-log',type=Path)
    cli.add_argument('--hymnal-log',type=Path)
    cli.add_argument('--out',type=Path,default='Saved/Expansion01/Survey')
    generate(cli.parse_args())
