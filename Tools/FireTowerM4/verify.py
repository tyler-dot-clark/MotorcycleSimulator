"""Offline M4 acceptance checks for the original WO-01 kit, independent of the builder math."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys

import numpy as np
from osgeo import gdal, ogr
from shapely.geometry import LineString, Point, shape
from shapely.ops import unary_union


TOOLS = Path(__file__).resolve().parent
REFERENCE = 'df933e61a624c1941d59eaab923a1b15b032bb5c99cf5b755e22c764c3faffcb'


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def read(file):
    return json.loads(file.read_bytes())


def digest(file):
    return hashlib.sha256(file.read_bytes()).hexdigest()


def hashes(folder):
    return {p.relative_to(folder).as_posix(): digest(p)
            for p in sorted(folder.rglob('*')) if p.is_file()}


def points(path, name):
    ds = ogr.Open(str(path), 0)
    layer = ds.GetLayerByName(name)
    require(layer.GetFeatureCount() == 1, f'Need one {name} feature')
    feature = layer.GetNextFeature()
    return np.array(feature.geometry().GetPoints())


def edit(src, folder, index, dx):
    # OGR updates spatial indexes and bounding boxes just as a saved GIS edit would.
    folder.mkdir()
    path = folder/src.name
    shutil.copyfile(src, path)
    ds = ogr.Open(str(path), 1)
    layer = ds.GetLayerByName('spur')
    feature = layer.GetNextFeature()
    geom = feature.geometry()
    x, y, _ = geom.GetPoint(index)
    geom.SetPoint_2D(index, x+dx, y)
    require(layer.SetFeature(feature) == 0, 'Could not save trial vertex')
    geom = feature = layer = ds = None
    expected = points(src, 'spur')
    expected[index, 0] += dx
    require(np.array_equal(points(path, 'spur'), expected), 'Unexpected vertex change')
    return path


def missing(src, folder, east, north):
    folder.mkdir()
    header = read(src)
    path = folder/src.name
    shutil.copyfile(src, path)
    require(header['file']=='Terrain.f32', 'Expected original Terrain.f32 fixture')
    data = np.fromfile(src.with_name(header['file']), '<f4').reshape(header['rows'], header['columns'])
    i = round((east-header['first_sample_east_m']) / header['east_step_m'])
    j = round((north-header['first_sample_north_m']) / header['north_step_m'])
    data[j, i] = header['no_data']
    data.tofile(folder/'Terrain.f32')
    return path


def terrain_check(src):
    header = read(src)
    crop = header['geotiff_subset_zero_based']
    source = gdal.Open(str(src.with_name('Elevation.tif')))
    expected = source.ReadAsArray(crop['first_column'],crop['first_row'],header['columns'],header['rows'])
    actual = np.fromfile(src.with_name(header['file']), '<f4').reshape(header['rows'], header['columns'])
    require(np.array_equal(actual, expected), 'Terrain.f32 differs from original Elevation.tif')
    return int(actual.size)


def parent_check(path, master):
    require(digest(master/'manifest.json') == REFERENCE, 'Use the approved M2/M3 master')
    ref = read(master/'manifest.json')
    for name, info in [('QT.route', ref['route']), *((k+'.cell', v) for k,v in ref['cells'].items())]:
        require(info['sha256'] == digest(master/name), f'Master changed at {name}')
    samples = np.fromfile(master/'QT.route', '<f8', count=5063*6, offset=104).reshape(-1, 6)
    locked = points(path, 'locked_qt')
    xyz = samples[:, 1:4]*[1, -1, 1] + [2780.6248500271722, -100.18731929617513, 259.11385546259595]
    require(np.allclose(locked, xyz, atol=1e-8, rtol=0), 'Saved locked_qt differs from QT.route')
    notch = samples[[1951, 2639], 3]
    require(np.allclose(notch, [80.268689, 86.841616], atol=1e-6, rtol=0), 'The Notch moved')
    return dict(samples=len(locked), max_error_m=float(np.abs(locked-xyz).max()),
                notch_local_z_m=notch.tolist(), master_sha256=REFERENCE)


def metadata():
    from build import recoverable
    allowed = {'QT', 'WO-01'}
    gravel = dict(road_id='WO-01', role='lane', material='gravel', recovery=True)
    # Malformed flags, a mismatched identity and a gravel shoulder carrying
    # an erroneously positive flag must all fail closed.
    cases = [({}, True), (dict(road_id='QT', material='asphalt'), True),
             (dict(road_id='QT', role='shoulder'), False), (dict(role='shoulder'), False),
             (dict(role='ditch'), False), (dict(role='tie_in'), False),
             (dict(role='turnaround'), False), (dict(role='transition'), False),
             (dict(recovery=False), False), (dict(recovery=1), False),
             (dict(material='grass'), False), (dict(road_id='unregistered'), False)]
    for change, expected in cases:
        require(recoverable(gravel | change, allowed_ids=allowed) is expected,
                f'Unsafe recovery metadata {change}')
    return len(cases)


def profiles(folder, road, dem, report):
    table = np.loadtxt(folder/'sections.csv', delimiter=',', skiprows=1, usecols=range(5))
    s, e, n, raw, z = table.T
    require(np.isfinite(table).all() and abs(s[0]) < 1e-6 and abs(s[-1]-road.length)<1e-5
            and np.all(np.diff(s)>0), 'Invalid station coverage')
    expected = np.array([road.interpolate(d).coords[0] for d in s])
    require(np.max(np.hypot(e-expected[:,0], n-expected[:,1])) < 1e-4, 'Section alignment drift')
    h = read(dem)
    heights = np.fromfile(dem.parent/h['file'], '<f4').reshape(h['rows'], h['columns'])
    x = (e-h['first_sample_east_m'])/h['east_step_m']
    y = (n-h['first_sample_north_m'])/h['north_step_m']
    i, j = np.floor(x).astype(int), np.floor(y).astype(int)
    interp = sum(heights[j+b, i+a]*(1-abs(x-i-a))*(1-abs(y-j-b))
                 for a in range(2) for b in range(2))
    require(max(abs(raw-interp)) < 1e-4, 'Raw sections do not sample the original ground')
    result = {}
    for name, values in [('raw',raw), ('proposed',z)]:
        result[name] = {}
        for w in (30,100):
            # For a piecewise linear profile one end of an extremal window
            # can always be placed on a sampled station.
            left = np.clip(np.r_[s,s-w],0,s[-1]-w)
            grade = 100*(np.interp(left+w,s,values)-np.interp(left,s,values))/w
            key = f'{w}m'
            row = report['grades'][name][key]
            a,b,g = row['start_m'],row['end_m'],row['grade_pct']
            actual = 100*(np.interp(b,s,values)-np.interp(a,s,values))/w
            require(abs(b-a-w)<1e-4 and a>=0 and b<=s[-1]+1e-4 and abs(actual-g)<1e-3
                    and abs(abs(g)-max(abs(grade)))<1e-3, f'Incorrect {name} grade at {w} m')
            result[name][key] = float(grade[np.argmax(abs(grade))])
    return result


def surfaces(folder, road, parent, preset):
    from build import recoverable
    pieces = read(folder/'surfaces.geojson')['features']
    polygons = []
    roles = set()
    for feature in pieces:
        props = feature['properties']
        poly = shape(feature['geometry'])
        require(poly.has_z and poly.is_valid and poly.area>0, 'Broken surface footprint')
        require(props['road_id']=='WO-01', 'Surface belongs to another road')
        role = props['role']
        if role in ('lane','shoulder'):
            require(props['material']=='gravel', 'Incorrect gravel surface')
        require(recoverable(props, allowed_ids={'WO-01','QT'}) == (role=='lane'),
                f'Wrong recovery eligibility for {role}')
        polygons.append(poly)
        roles.add(role)
    require({'lane','shoulder','ditch','tie_in','turnaround','transition'} <= roles,
            f'Missing civil surface role among {roles}')
    footprint = unary_union(polygons)
    outside = footprint.difference(Point(road.coords[0]).buffer(preset['envelope_radius_m'],256))
    clearance = outside.distance(parent)
    require(clearance>=5.35-1e-4, f'Protected QT envelope violated by footprint at {clearance} m')
    require(footprint.buffer(.001).covers(road), 'Road surface gaps along alignment')
    return dict(roles=sorted(roles), polygons=len(pieces), clearance_m=clearance)


def artifacts(folder, report, road, parent):
    """Check what a consumer reads, including the actual OBJ and raster."""
    ds = ogr.Open(str(folder/'study.gpkg'))
    layers = {layer.GetName(): layer.GetFeatureCount() for layer in ds}
    require(layers['sight']==2 and layers['locked_parent']==1 and layers['surfaces']>0,
            'Missing GIS outputs')
    for layer in ds:
        for feature in layer:
            geom = feature.GetGeometryRef()
            require(geom is not None and geom.IsValid(), 'Invalid exported geometry')
            if layer.GetName()=='locked_parent':
                require(np.array_equal(geom.GetPoints(),parent.coords), 'Locked GIS line changed')
    v,faces = [],[]
    with (folder/'surface.obj').open() as src:
        for row in src:
            if row.startswith('v '): v.append(row.split()[1:])
            if row.startswith('f '): faces.append(row.split()[1:])
    v = np.asarray(v,float)
    f = np.asarray(faces,int)-1
    require(np.isfinite(v).all() and f.min()==0 and f.max()==len(v)-1,
            'Bad surface vertex indices or heights')
    edges = np.vstack([f[:,[0,1]],f[:,[1,2]],f[:,[2,0]]])
    unique, counts = np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
    require(max(counts)==2 and len(v)-len(unique)+len(f)==1 and
            (np.unique(unique[counts==1],return_counts=True)[1]==2).all(),
            'Unexpected hole, seam or non-manifold edge in OBJ')
    a,b,c = v[f[:,0]],v[f[:,1]],v[f[:,2]]
    areas = np.cross(b-a,c-a)[:,2]*.5
    require(areas.min()>0 and abs(areas.sum()-report['earthworks']['area_m2'])<1e-4,
            'Fold or area mismatch in exported mesh')
    ground = gdal.Open(str(folder/'terrain.tif'))
    x0,px,_,y0,_,py = ground.GetGeoTransform()
    raw,old,new,delta = ground.ReadAsArray()
    require(np.isfinite([raw,old,new,delta]).all() and np.max(abs(new-old-delta))<.00005,
            'Invalid terrain differences')
    # All modified pixels must clear the protected band beyond the approved disk.
    from shapely import points as point_array, distance
    iy,ix = np.where(delta!=0)
    xy = point_array(x0+(ix+.5)*px,y0+(iy+.5)*py)
    far = distance(xy,Point(road.coords[0]))>report['junction']['radius_m']
    require(np.min(distance(xy[far],parent))>report['clearance']['protected_qt_half_m'],
            'A modified terrain pixel encroaches on QT')
    return dict(vertices=len(v),triangles=len(f),edges=len(unique),layers=layers,changed_pixels=len(ix))


def check_result(folder, path, terrain, preset):
    report = read(folder/'report.json')
    road = LineString(points(path,'spur'))
    parent = LineString(points(path,'locked_qt'))
    route = read(folder/'centerline.geojson')['features']
    curve = shape(route[0]['geometry'])
    samples = np.asarray(curve.coords)[:,:2]
    require(all(np.min(np.hypot(*(samples-v).T))<1e-8 for v in road.coords),
            'Missing saved sketch vertex')
    require(len(route)==1 and curve.has_z and curve.geom_type=='LineString', 'Expected one 3D road')
    require(abs(road.length-curve.length)<1e-5 and road.hausdorff_distance(curve)<1e-5
            and np.allclose(np.asarray(curve.coords)[[0,-1],:2], np.asarray(road.coords)[[0,-1]],
                            atol=1e-5, rtol=0), 'Generated road diverges from the saved XY')
    start = Point(road.coords[0])
    end = Point(road.coords[-1])
    require(end.distance(Point(3137,53))<1e-5 and end.distance(Point(report['end_en_m']))<1e-5,
            'Incorrect endpoint')
    require(report['road_id']=='WO-01' and abs(road.length-report['length_m'])<1e-5,
            'Incorrect identity or length')
    require(parent.distance(start)<1e-5 and abs(report['parent_s_m']-1317.85123365)<1e-4
            and abs(curve.coords[0][2]-309.987)<.001, 'Unexpected QT attachment')
    grid = LineString([(road.bounds[0]-1,0),(road.bounds[2]+1,0)])
    crossing = grid.intersection(road)
    station = road.project(crossing)
    require(crossing.geom_type=='Point' and len(report['crossing_m'])==1
            and abs(report['crossing_m'][0]-station)<1e-5, 'Incorrect tile crossing')
    files = hashes(folder)
    files.pop('manifest.json')
    require(files and read(folder/'manifest.json')['files']==files, 'Manifest mismatch')
    return dict(length_m=road.length, crossing_m=station, crossing_east_m=crossing.x,
                artifacts=artifacts(folder,report,road,parent),
                crossing_to_end_m=road.length-station, end_to_qt_m=end.distance(parent),
                grades_pct=profiles(folder, road, terrain, report),
                footprint=surfaces(folder, road, parent, read(preset)))


def run(args, audit):
    out = args.output
    def inputs():
        return dict(line=digest(args.line), terrain=digest(args.terrain),
                    original=digest(args.terrain.with_name('Elevation.tif')),
                    raw=digest(args.terrain.with_name(read(args.terrain)['file'])),
                    master=hashes(args.master), preset=digest(args.preset))

    def generate(name, path=args.line, dem=args.terrain, rejected=None, preset=args.preset):
        folder = out/name
        proc = subprocess.run([sys.executable,'-B',str(TOOLS/'build.py'),'--line',str(path),
                               '--terrain',str(dem),'--master',str(args.master),
                               '--preset',str(preset),'--output',str(folder)],
                              capture_output=True)
        (out/(name+'.log')).write_bytes(proc.stdout+b'\n'+proc.stderr)
        message = proc.stderr.decode(errors='replace').strip()
        if rejected:
            require(proc.returncode and not folder.exists() and 'Traceback' not in message
                    and 'WO-01' in message and all(t in message.lower() for t in rejected),
                    f'{name} rejection or corrective diagnostic missing. See {name}.log')
            audit['rejections'][name] = message
        else:
            require(proc.returncode==0, f'{name} failed. See {name}.log')
        print(name,'passed',flush=True)
        return folder

    audit['before'] = inputs()
    audit['qt'] = parent_check(args.line,args.master)
    audit['terrain_samples'] = terrain_check(args.terrain)
    audit['metadata_cases'] = metadata()
    a = generate('A')
    proof = hashes(a)
    b = generate('B')
    require(proof==hashes(b), 'Same inputs produced different bytes')
    audit['identical_files'] = len(proof)
    original = check_result(a,args.line,args.terrain,args.preset)
    audit['original'] = original
    require(abs(original['length_m']-619.936)<.001 and abs(original['crossing_m']-513.229)<.001,
            'Expected the unedited WO-01 sketch')
    changed = edit(args.line,out/'moved',161,-.2)
    parent_check(changed,args.master)
    test = generate('changed',path=changed)
    moved = check_result(test,changed,args.terrain,args.preset)
    audit['vertex_161_west_20cm'] = moved
    require(abs(moved['crossing_east_m']-original['crossing_east_m'])>.1
            and abs(moved['crossing_m']-original['crossing_m'])>.001
            and proof['surfaces.geojson']!=digest(test/'surfaces.geojson'),
            'Moving the saved vertex did not move the crossing and surface')
    audit['rejections'] = {}
    generate('bend',path=edit(args.line,out/'kink',159,3), rejected=['bend','station','open'])
    custom = read(args.preset)
    custom['overrides'][0]['enabled'] = True
    custom['clearings'][0]['enabled'] = False
    alt = out/'custom.json'
    alt.write_text(json.dumps(custom),encoding='utf-8')
    custom_folder = generate('override',preset=alt)
    options = read(custom_folder/'report.json')['roadside']
    require(sum(o.get('source')=='override' for o in options)==1
            and all(o['type']!='clearing' for o in options)
            and len(set(o['id'] for o in options))==len(options)
            and digest(custom_folder/'surface.obj')==proof['surface.obj'],
            'Override or clearing affected unrelated geometry')
    audit['override'] = 'One rail override, clearing disabled, identical OBJ'
    for name,e,n in [('center',3036,-164), ('blend',3020,-140)]:
        bad = missing(args.terrain,out/('nodata-'+name),e,n)
        generate(name,dem=bad,rejected=['missing','terrain','restore',' n '])
    audit['after'] = inputs()
    require(audit['before']==audit['after'] and hashes(a)==proof and hashes(b)==proof,
            'Inputs or earlier accepted outputs changed')
    audit['passed'] = True


if __name__=='__main__':
    ogr.UseExceptions()
    gdal.UseExceptions()
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ['line','terrain','master','output']:
        parser.add_argument('--'+key, type=Path, required=True)
    parser.add_argument('--preset',type=Path,default=TOOLS/'gravel_local.json')
    args = parser.parse_args()
    # Never generate inside the input data or the accepted M2/M3 fixture.
    for root in [args.line.parent,args.terrain.parent,args.master,TOOLS]:
        if args.output.resolve().is_relative_to(root.resolve()):
            parser.error(f'Select an empty new destination outside {root}')
    args.output.mkdir(parents=True,exist_ok=False)
    audit = {'passed': False}
    try:
        run(args,audit)
    except Exception as exc:
        audit['error'] = str(exc)
        raise
    finally:
        (args.output/'audit.json').write_text(json.dumps(audit,indent=2,allow_nan=False)+'\n',
                                               encoding='utf-8')
    print('Verification passed',args.output/'audit.json')
