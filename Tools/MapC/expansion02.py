"""Opt-in district baker, read-only Groundwork and approved Expansion 01 control.

Use QGIS Python from the root. Only write a fresh destination. Distances are
metres ENU in memory and ESU on disk. Retain pilot identities, not raw slots.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import shutil
import struct
import zlib

import numpy as np
from scipy.spatial import cKDTree
import shapely as sh

import bridges
import check_region
import expansion_boundary as old
import region as r
from region import check

CREEK = [69, 5, 18]
SATURDAY = CREEK + [23, 66, 67, 24, 73, 25, 74]
POST = SATURDAY + [169, 168, 167, 166, 165, 6, 171]
OPTIONS = dict(creek=CREEK, saturday=SATURDAY, post=POST, ridge=POST+[71, 72])
OPTIONS['circuit'] = OPTIONS['ridge'] + [79, 163, 28, 27, 78, 26, 4]
# Stored parent metres, before any district clipping or highway widening.
CIRCUIT_WATER = {
    (4, 'W02'): ('girder', 676., 696.6637, 716.),
    (4, 'W03'): ('box', 2643., 2648.7868, 2654.),
    (78, 'W18'): ('girder', 1955., 1983.1496, 2010.),
    (79, 'W19'): ('arch', 8621., 8625.9992, 8631.),
    (79, 'W20'): ('box', 390., 396.1481, 402.),
}


def mobilize(c, package, roads, patches):
    """Apply only the scheduled bridge openings. Discard temporary outer
    construction strips at the excavation stage, leaving the proof lips."""
    lip, points, nxt, water, material = c.apron()
    decks = {}
    for record, outline, channel in bridges.crossing_sources(c, package, circuit=78 in roads):
        k = int(record['road_id'][3:])
        check(k in roads and roads[k]['lo'] == 0, 'Need both complete crossing roads')
        full = dict(roads[k], axis=roads[k]['full'])
        deck = bridges.pavement(c, full, (lip, points, nxt, water, material), record, outline)
        mesh = bridges.channel_mesh(c.Ground(), channel, record, deck)
        decks[k] = (record, {**deck, **mesh})
        links = water == int(record['key'][1:])
        padded = np.flatnonzero(links & np.isin(np.arange(len(water)), nxt[links]))
        repair = deck['shoulder'].reshape(-1, 3)
        err, idx = cKDTree(repair[:, :2]).query(points[padded, 1, :2])
        check(err.max() == 0, 'Unmatched shoulder')
        points[padded, 1, 2] = repair[idx, 2]
        normal = points[padded, 1] - points[padded, 0]
        normal /= np.linalg.norm(normal[:, :2], axis=1)[:, None]
        points[padded, 2:] = points[padded, 1:2] + normal[:, None]*np.linspace(.14, .56, 4)[None, :, None]
        water[links] = 0

    class Profile:
        def __getattr__(self, key):
            return getattr(c, key)

        def apron(self):
            return lip, points, nxt, water, material

    return decks, r.corridor(Profile(), roads, patches)


def routes(base, roads, source, axis, addr, fresh):
    meta = {k:old.rows(base, k) for k in ('Roads', 'Ends', 'SegmentKeys', 'Limits', 'Junctions', 'Route')}
    current = {int(row[0]): row for row in meta['Roads']}
    new = [k for k, road in roads.items() if k not in current or
           (k in (18, 69, 70, 65) and len(road['axis']) > int(current[k][2]))]
    intact = []
    offset = 0
    for k, row in current.items():
        if k not in new:
            i, n = map(int, row[1:3])
            intact.append(axis[i:i+n])
            row[1] = offset
            offset += n
    points = np.vstack(intact)
    meta['Roads'] = [row for row in meta['Roads'] if int(row[0]) not in new]
    meta['Ends'] = [row for row in meta['Ends'] if int(row[0]) not in new]
    begin = fresh[:, 0].copy()
    prior = addr[:, 0].copy()
    for k in new:
        road = roads[k]
        a = road['axis'].copy()
        shift = points[-1, 0]+10. - a[0, 0]
        fresh[(begin >= a[0, 0]-.001) & (begin <= a[-1, 0]+.001), 0] += shift
        a[:, 0] += shift
        if k in current:
            _, i, n = map(int, current[k][:3])
            original = axis[i:i+n]
            err, rows = cKDTree(a[:, 1:3]).query(original[:, 1:3])
            check(err.max() < 1.e-8 and np.all(np.diff(rows) == 1), 'Control does not follow selected source')
            sel = (prior >= original[0, 0]-.001) & (prior <= original[-1, 0]+.001)
            addr[sel, 0] += a[rows[0], 0] - original[0, 0]
        else:
            check(k not in (201, 202), 'Assign an independent contact slot before admitting Dairy or Creamery')
            meta['SegmentKeys'].append([k, k, 'segment:'+road['key']])
        meta['Roads'].append([k, len(points), len(a), a[0,0], a[-1,0], np.ptp(a[:,0]), road['width']/2, road['name']])
        meta['Ends'].append(next(row for row in source['Ends'] if row[0] == k))
        points = np.vstack([points, a])
    known = {int(row[0]) for row in meta['Junctions']}
    junctions = [row for row in source['Junctions'] if row[0] not in known]
    meta['Junctions'].extend(junctions)
    meta['Closures'] = source['Closures']
    meta['Limits'][0][1] = points[-1, 0]
    return points, meta, new, [row[0] for row in junctions]


def fan(faces, cut, permitted):
    """No terrain pinches across the boundary of a cut."""
    for _ in range(12):
        i, n = np.unique(r.bake.open_edges(faces[cut])[:, 0], return_counts=True)
        if n.max() == 1:
            return
        cut |= permitted & np.isin(faces, i[n>1]).any(1)
    raise ValueError('Branching cavity')


def extend(c, control, axis, corridor, new, patches):
    old_axis, v, f, tags, addr = control
    strip, source, kinds, fresh = corridor
    selected = np.isin(kinds[:, 0], new) | np.isin(kinds[:, 1], patches)
    dist, local = cKDTree(v[:, :2]).query(strip[:, :2])
    added = selected & (dist[source] > 1.e-7).any(1)
    ids = np.unique(source[added])
    weld = ids[dist[ids] <= 1.e-7]
    check(len(weld) >= 26 and np.array_equal(strip[weld], v[local[weld]]), 'Unmatched cap')
    extra = np.setdiff1d(ids, weld)
    local[extra] = len(v)+np.arange(len(extra))
    # Keep the entire accepted footprint and its near ground, except where
    # the new road is entering. Leave all authored triangles untouched.
    turf = np.isin(tags[:, 3], [0, r.BANK])
    far = cKDTree(old_axis[:, 1:3]).query(v[:, :2], distance_upper_bound=480.)[0]
    near = cKDTree(strip[ids, :2]).query(v[:, :2], distance_upper_bound=22.)[0]
    cut = turf & ((~np.isfinite(far) | np.isfinite(near))[f].any(1))
    fan(f, cut, turf)
    joined = np.vstack((f[~cut], local[source[added]]))
    info = np.vstack((tags[~cut], kinds[added]))
    active, remap = np.unique(joined.ravel(), return_inverse=True)
    posts = np.vstack([v, strip[extra]])[active]
    address = np.vstack([addr, fresh[extra]])[active]
    print('Stitch', len(active), len(joined), 'weld', len(weld), flush=True)
    # The approved canoe carry already has lower terrain. Keep that deck
    # separate while constructing the new ground and restore its face order.
    carry = info[:, 2] == 6
    original = remap.reshape(-1, 3)
    indices, joined = np.unique(original[~carry].ravel(), return_inverse=True)
    density = axis[:, 1:3]
    if 24 in new:
        sanctuary, green, parking, _ = neighborhood(c)
        _, land = sunday_lot(sanctuary, green, parking)
        # Refine the complete yard edge, including the side parking rows.
        rim = np.asarray(sh.segmentize(land.exterior, 4.).coords)
        density = np.vstack([density, parking, parking.mean(0), rim])
    xyz, faces, out, summary = r.stitch(c, density, posts[indices], joined.reshape(-1, 3),
                                        info[~carry], 1600., r.bake.grid(c)[0], [])
    mapping = np.r_[indices, len(posts)+np.arange(len(xyz)-len(indices))]
    xyz = np.vstack([posts, xyz[len(indices):]])
    faces = np.vstack([original, mapping[faces[(~carry).sum():]]])
    out = np.vstack([info, out[(~carry).sum():]])
    check(np.array_equal(xyz[faces[:sum(~cut)]], v[f[~cut]]), 'Control face moved')
    summary.update(shared_posts=len(weld), removed_terrain=int(cut.sum()), retained_faces=int((~cut).sum()))
    return xyz, faces, out, np.pad(address, ((0,len(xyz)-len(address)), (0,0))), np.r_[active,
           len(v)+len(extra)+np.arange(len(xyz)-len(posts))], cut, summary


def gate(c, roads):
    """Keep unsolved crossings, disconnected road sets and access holds
    out of generated trials even for a custom selection of roads."""
    visited = {19}
    while True:
        nodes = {n for k in visited for n in roads[k]['nodes']}
        more = {k for k,road in roads.items() if nodes.intersection(road['nodes'])}
        if more == visited:
            break
        visited = more
    check(visited==set(roads), 'Disconnected district')
    check(not nodes.intersection({110,111}), 'Old Stokes ends are closed')
    # Preserve Bellflower's accepted split and Hymnal trial separately.
    check(172 not in roads or roads[172]['hi']<280., 'Bellflower requires its accepted split')
    check(not {201,202}.intersection(roads), 'Pilot slots already occupied')
    expected = {(69,'W14'): ('girder', 867., 878.3565, 890.),
                (5,'W04'): ('girder', 2487., 2501.6945, 2517.)}
    if 72 in roads:
        expected[72,'W15'] = ('box', 3845., 3855.7055, 3868.)
    if 78 in roads:
        check(set(OPTIONS['circuit']).issubset(roads), 'Require complete Saddle Gap circuit')
        expected.update(CIRCUIT_WATER)
    schedule = bridges.rows(c.REPORT/'crossings.csv')
    check(len({row['key'] for row in schedule}) == len(schedule), 'Duplicate crossing key')
    for cross in schedule:
        k = int(cross['road_id'][3:])
        if k not in roads:
            continue
        road = roads[k]
        if float(cross['start_m'])>road['hi'] or float(cross['end_m'])<road['lo']:
            continue
        spec = expected.pop((k, cross['key']), None)
        check(spec == (cross['style'], float(cross['start_m']), float(cross['station_m']), float(cross['end_m']))
              and cross['treatment'] == ('bridge' if cross['style'] == 'girder' else 'culvert'),
              'Unsupported, duplicate or mismatched crossing '+cross['key'])
        check(len(road['axis'])==len(road['full']), 'No closure on a crossing')
    check(not expected, f'Missing crossing records {list(expected)}')


def geometry(c, package, base, selection):
    spec = json.loads(Path(__file__).with_name('motorworks.json').read_text())
    spec['roads'] += [68, *selection]
    roads, patches, source = r.select_network(c, spec)
    gate(c, roads)
    decks, corridor = mobilize(c, package, roads, patches)
    control = old.load(base)
    axis, meta, new, junctions = routes(base, roads, source, control[0], control[-1], corridor[-1])
    print('Extending', new, 'junctions', junctions, flush=True)
    surface = extend(c, control, axis, corridor, new, junctions)
    return axis, meta, new, decks, surface


def excavate(surface, decks):
    """Replace only the underlying construction surface with the wet and dry
    channel. The original lane and lip triangles remain a distinct upper sheet.
    Each bank meets one shared ground ring and the two approach cross-sections.
    """
    v, f, tags, a, active, cut, summary = surface
    summary['crossings'] = {}
    for k, (rec, d) in decks.items():
        center = np.array([rec['east_m'], rec['north_m']])
        wide_channel = k in (4,78)
        nearby = (np.abs(v[:, :2]-center)<(50. if wide_channel else 30.)).all(1)
        idx = np.flatnonzero(nearby[f].all(1))
        road = tags[idx, 0] == k
        roles = tags[idx, 3]
        station = d['axis'][cKDTree(d['axis'][:,1:3]).query(v[f[idx], :2].mean(1))[1], 0]
        opening = (station >= rec['start_m']-2.1) & (station <= rec['end_m']+2.1)
        block = np.zeros(len(f), bool)
        block[idx] = np.isin(roles, [0, r.BANK]) | (road & opening)
        fan(f, block, np.isin(tags[:,3], [0, r.BANK]))
        hole, edges = r.footprint(v, f[block])
        check(not hole.interiors, 'Island in bridge excavation')
        keep = block & np.isin(tags[:,3], [r.LANE, r.SHOULDER])
        check(np.all(tags[keep,0] == k), 'Road conflict')
        # Reuse the surveyed proof from the channel floor up to both banks.
        sections = d['sections']
        lateral = np.linalg.norm(sections[0,:,:2]-d['flow'][0,:2], axis=1)
        band = sections[:, lateral <= (13.0001 if wide_channel else 9.0001), :]
        posts = band.reshape(-1, 3)
        source = np.arange(len(posts)).reshape(band.shape[:2])
        left, right = source[:-1,:-1].ravel(), source[1:,:-1].ravel()
        bed = np.vstack([np.column_stack([left, right, right+1]), np.column_stack([left, right+1, left+1])])
        foot, _ = r.footprint(posts, bed)
        check(hole.contains(foot), 'Insufficient bank around crossing')
        gap = hole.difference(foot)
        # Keep individual bank and approach posts as constraints. No deletion
        # of road-edge vertices, no snap to an approximate intersection.
        rim = edges[:, 0]
        lookup = {tuple(v[i, :2]):i for i in rim}
        lookup.update({tuple(p[:2]):len(v)+i for i,p in enumerate(posts)})
        bank = np.array([[lookup[tuple(p)] for p in sh.orient_polygons(q).exterior.coords[:-1]]
                         for q in sh.get_parts(sh.constrained_delaunay_triangles(gap))])
        soil = np.vstack([bed+len(v), bank])
        v = np.vstack([v, posts])
        u, w = (v[soil[:, 1:]]-v[soil[:, :1]]).transpose(1,0,2)
        n = np.cross(u,w)[:, 2]
        check(n.min() > 0 and abs(n.sum()/2-hole.area)<1.e-5, 'Open channel boundary')
        check(set(map(tuple,r.bake.open_edges(soil))) == set(map(tuple,edges)), 'Channel edge mismatch')
        remove = block & ~keep
        check(not np.any(remove[:summary['retained_faces']]), 'Displaced approved surface')
        f = np.vstack([f[~remove], soil])
        tags = np.vstack([tags[~remove], np.zeros((len(soil),4), int)])
        active = np.r_[active, int(active.max())+1+np.arange(len(posts))]
        a = np.vstack([a, np.zeros((len(posts),2))])
        summary['crossings'][rec['key']] = dict(top=int(keep.sum()), bed=len(bed), apron=len(bank))
    used, remap = np.unique(f.ravel(), return_inverse=True)
    return v[used], remap.reshape(-1, 3), tags, a[used], active[used], cut, summary


def qualify_banks(v, f, tags, report):
    """Trim a local bank triangulation only if all three vertices also
    belong to the bridge road *and* travel fully covers its footprint.
    The open channel remains a second layer. Never change the upper mesh.
    """
    removed = np.zeros(len(f),bool)
    details = {}
    for k,key in ((69,'W14'), (5,'W04'), (4,'W02'), (78,'W18')):
        if key not in report['crossings']:
            continue
        travel = (tags[:,0]==k) & np.isin(tags[:,3],[r.LANE,r.SHOULDER])
        ids = np.unique(f[travel])
        same = np.zeros(len(v),bool)
        same[ids] = True
        duplicate = (tags[:,3]==0) & same[f].all(1)
        if duplicate.any():
            region = np.unique(f[duplicate])
            check(not np.any(duplicate[:report['retained_faces']]),'Control overlap')
            top = f[travel & np.isin(f,region).any(1)]
            coverage = sh.union_all(sh.polygons(v[top,:2]))
            gaps = sh.difference(sh.polygons(v[f[duplicate],:2]),coverage)
            check(sh.area(gaps).max()<1.e-7, 'Uncovered bank triangle')
            removed |= duplicate
        details[key] = int(duplicate.sum())
    report['covered_bank_faces_removed'] = details
    print('Removed redundant bank faces',details,flush=True)
    return f[~removed],tags[~removed]


def culvert(c, geometry, out, exclusions):
    """Keep the contact beds together as a terminal block after all excavations."""
    spans = set(geometry[-1]['crossings'])
    circuit = spans == {'W14', 'W04', 'W02', 'W18'}
    check(circuit or spans == {'W14', 'W04'}, 'Incomplete crossing set')
    # Dimensions above the water line. W03 needs a low highway box under
    # the added shoulder crossfall. W19 has a segmented arch inside its roof.
    sites = [('W15', 72, 'box', 3855.7055, 1.)]
    if circuit:
        sites += [('W20', 79, 'box', 396.1481, 1.), ('W19', 79, 'arch', 8625.9992, 1.),
                  ('W03', 4, 'box', 2648.7868, .86)]
    bores = []
    for spec in sites:
        geometry = excavate_drain(c, geometry, exclusions, bores, *spec)
    v,f,t,a,active,cut,report = geometry
    first = len(f)
    with (out/'Culverts.txt').open('x',encoding='ascii') as h:
        for header, flow, bore in bores:
            print(*header,first,len(bore),file=h)
            np.savetxt(h,flow*[1,-1,1],fmt='%.9f')
            first += len(bore)
    f = np.vstack([f, *(bore for _,_,bore in bores)])
    t = np.vstack([t,np.zeros((len(f)-len(t),4),int)])
    used,remap = np.unique(f.ravel(),return_inverse=True)
    return v[used],remap.reshape(-1,3),t,a[used],active[used],cut,report


def excavate_drain(c, geometry, exclusions, bores, name, road_id, style, station, roof):
    """Excavate two keyed portals. The road, its margins and intervening
    ground remain the upper layer. Append the clear bore below it, last."""
    v,f,t,a,active,cut,report = geometry
    record, = [p for p in bridges.rows(c.REPORT/'crossings.csv') if p['key'] == name]
    check(record['style']==style and record['treatment']=='culvert' and
          record['road_id']==f'FC-{road_id:04}' and float(record['station_m'])==station and
          float(record['start_m'])<station<float(record['end_m']) and
          float(record['top_reserve_m'])==.56, 'Crossing mismatch '+name)
    db = c.ogr.Open(str(c.WORLD/'water.gpkg'))
    channel = next(feature for feature in db.GetLayerByName('channels')
                   if feature['water_id']==int(record['water_id']))
    centerline = np.array(channel.geometry().GetPoints())
    s = bridges.chain(centerline)
    inlet, outlet = float(record['inlet_m']),float(record['outlet_m'])
    query = np.arange(inlet-6,outlet+6.1,.5)
    i,j = np.searchsorted(query,[inlet,outlet])
    flow = bridges.at(s, centerline,query)
    width = float(record['wet_half_width_m'])
    depth = float(channel['depth_m'])
    check(width==channel['wet_half_width_m'] and np.max(np.diff(flow[:,2]))<=0, 'Channel mismatch')
    tangent = np.gradient(flow[:,:2],axis=0)
    tangent /= np.linalg.norm(tangent,axis=1)[:,None]
    side = np.column_stack([-tangent[:,1],tangent[:,0],np.zeros(len(flow))])
    floor = flow[:,None,:]+side[:,None,:]*np.array([-width,width])[None,:,None]-[0,0,depth]
    clear = sh.LineString(flow[:,:2]).buffer(width+1.2)
    exclusions.append(clear)
    ids = np.arange(len(flow)*2).reshape(-1,2)+len(v)
    v = np.vstack([v,floor.reshape(-1,3)])
    def strip(start,end):
        l,r0 = ids[start:end].T
        return np.vstack([np.column_stack([l,l+2,r0+2]),np.column_stack([l,r0+2,r0])])
    for p,q,sign in ((i,0,-1),(j,len(flow)-1,1)):
        portal = flow[p]
        # Excavate only terrain outside the source road's margins.
        extent = sh.LineString(flow[min(p,q):max(p,q)+1,:2]).buffer(width+1.05)
        in_range = sh.contains_xy(extent, v[:,0],v[:,1])
        block = np.isin(t[:,3], [0,r.APRON,r.BANK]) & in_range[f].any(1)
        fan(f,block,np.isin(t[:,3], [0,r.APRON,r.BANK]))
        hole,edges = r.footprint(v,f[block])
        check(not hole.interiors, 'Split portal')
        # Close the terrain at the top of each concrete headwall. At the
        # wall sides it descends to the exact invert-width bottom corners.
        lip = portal+np.array([0.,0.,roof])+side[p]*np.array([[-width-.18],[width+.18]])
        # A 2 cm ear outside the structural box prevents a zero-width land
        # triangle at the two ends of the same XY edge.
        lip[:,:2] -= .02*sign*tangent[p]
        rim = np.r_[ids[p:q:sign,0],ids[q,0],ids[q:p:-sign,1],ids[p,1],len(v)+1,len(v)]
        v = np.vstack([v,lip])
        aperture = sh.Polygon(v[rim,:2])
        check(aperture.is_valid and hole.contains(aperture), 'Invalid portal boundary')
        annulus = hole.difference(aperture)
        mapping = {tuple(v[k,:2]):k for k in np.r_[edges[:,0],rim]}
        outer = np.array([[mapping[tuple(pt)] for pt in sh.orient_polygons(poly).exterior.coords[:-1]]
                          for poly in sh.get_parts(sh.constrained_delaunay_triangles(annulus))])
        bed = strip(min(p,q),max(p,q))
        # Vertical closure is in the runtime headwall. Do not fill the
        # mouth with a slope or seal off the actual opening.
        soil = np.vstack([outer,bed])
        check(not np.any(block[:report['retained_faces']]),'Protected corridor')
        f = np.vstack([f[~block],soil])
        t = np.vstack([t[~block],np.zeros((len(soil),4),int)])
    # A cover check of every section across both outer walls and the center.
    # Reject insufficient soil beneath the road, never move lane or margins.
    inside = np.flatnonzero((np.abs(v[:,:2]-flow[i:j].mean(0)[:2])<36.).all(1))
    near = np.isin(f,inside).all(1)
    travel = f[near & np.isin(t[:,3],[r.LANE,r.SHOULDER])]
    top = f[near]
    top = top[~np.isin(top,ids).any(1)]
    road = sh.union_all(sh.polygons(v[travel,:2]))
    q = np.arange(inlet+.05, outlet-.04,.05)
    lines = bridges.at(query,flow,q)
    n = bridges.at(query,side,q)
    spots = lines[:,None,:]+n[:,None,:]*np.linspace(-width-.18,width+.18,15)[None,:,None]
    xy = spots[:,:,:2].reshape(-1,2)
    paved = sh.contains_xy(road,*xy.T)
    check(paved.any(), 'No lane above culvert')
    z = check_region.sample(v,top,xy)
    check(np.all(t[near & np.isin(t[:,3],[r.LANE,r.SHOULDER]),0]==road_id), 'Mismatched culvert road')
    cover = z-spots[:,:,2].ravel()-roof
    print(name,style,'minimum cover road, earth',cover[paved].min(),cover.min(),flush=True)
    # W03 carries an additional 0.03905 m crossfall at final width.
    reserve = float(record['top_reserve_m']) + (.04 if name=='W03' else 0.)
    check(cover[paved].min()>=reserve, 'Insufficient road cover '+name)
    check(cover.min()>=-.001,'Exposed roof '+name)
    bore = strip(i,j)
    header = [name,road_id,record['station_m'],record['start_m'],record['end_m'],
              len(flow),width,depth,record['top_reserve_m'],i,j]
    bores.append((header,flow,bore))
    metrics = dict(key=name,style=style,roof_m=roof,min_road_cover_m=float(cover[paved].min()),
                   min_cover_m=float(cover.min()),samples=len(q)*15)
    report.setdefault('culverts',[]).append(metrics)
    if name=='W15':
        report['culvert'] = metrics
    a = np.vstack([a,np.zeros((len(v)-len(a),2))])
    active = np.r_[active,int(active.max())+1+np.arange(len(v)-len(active))]
    return v,f,t,a,active,cut,report


def sidecar(out, decks):
    with (out/'Bridges.txt').open('x', encoding='ascii') as h:
        for k, (rec, d) in decks.items():
            fields = [d[name] for name in ('edges','water','fascia','soffit','protection','seats')]
            print(rec['key'], k, rec['start_m'], rec['end_m'], *map(len, fields), file=h)
            for block in fields:
                esu = block*[1,-1,1]
                if esu.shape[1] == 3:
                    esu = esu[:, [0,2,1]]
                np.savetxt(h, esu.reshape(len(block), -1), fmt='%.9f')


def woods(c, base, out, axis, meta, new, decks, v, f, t, report, clear):
    """Keep the old canopy where still closest. Bake only cells near new
    axes. Use a local spatial index for exact shoulder-edge exclusions."""
    source = np.fromfile(base/'Woods.bin', r.woods.ROW, offset=12)
    original = cKDTree(old.load(base)[0][:, 1:3]*[1,-1])
    routes = np.vstack([axis[i:i+n,1:3]*[1,-1] for k,i,n,*_ in meta['Roads'] if k in new])
    expanded = cKDTree(routes)
    ground = c.Ground()
    max_view = 460.
    travel = np.isin(t[:,3], [r.LANE, r.PATCH, r.SHOULDER, r.YARD])
    edge = sh.STRtree(sh.polygons(v[f[travel], :2]*[1,-1]))
    for _, d in decks.values():
        clear.append(sh.MultiPoint(d['water'][:,:,:2].reshape(-1,2)).convex_hull.buffer(1.3))
    no_plant = sh.union_all(clear)
    sh.prepare(no_plant)

    def keep(rows, prior):
        xy = np.column_stack([rows['x'], rows['y']]).astype(float)
        d = expanded.query(xy, distance_upper_bound=max_view)[0]
        changed = np.isfinite(d) & (original.query(xy)[0] > d+4.)
        authored = rows['stand'] >= 64
        pick = (~changed | authored) if prior else changed
        near = pick & (d < 40.)
        if prior:
            near |= pick & (d < 120.) & (rows['code'] < r.woods.UNDER)
        where = np.flatnonzero(near)
        code = rows['code'][where]
        radius = np.where(np.isin(code-r.woods.UNDER,[1,11,12,18,21,23]),.6,1.)*rows['radius'][where]
        danger = edge.query(sh.points(xy[where]), predicate='dwithin',
                            distance=np.where(code < r.woods.UNDER,.55,radius+.08))[0]
        pick[where[danger]] = False
        pick &= ~sh.contains_xy(no_plant, xy[:,0], -xy[:,1])
        for x,y,_,_,_,width in meta['Closures']:
            pick &= ~np.isfinite(d) | (((xy-[x,y])**2).sum(1) > (width*.5+2.)**2)
        check(not np.any(prior & authored & ~pick), 'Authored planting lost')
        if not prior:
            # No scattered boulders in the Mill Creek lowlands.
            pick &= rows['code'] != r.woods.UNDER+16
        return rows[pick]

    blocks = [keep(source, True)]
    cells = {}
    folder = out/'District'
    folder.mkdir()
    for key in sorted(c.cells):
        chunks = list(r.woods.bake_cell(c, ground, key, expanded, 1.7, max_view))
        if chunks:
            block = np.sort(keep(np.concatenate(chunks), False), order=['patch','code'])
            if len(block):
                page = int(key.replace('_', ''))
                data = block.tobytes()
                cells[key] = dict(page=page, rows=len(block), sha256=hashlib.sha256(data).hexdigest())
                (folder/f'{page}.bin').write_bytes(data)
                (folder/f'{page}.crc').write_text(str(zlib.crc32(data)), encoding='ascii')
                blocks.append(block)
    records = np.concatenate(blocks)
    report.update(woods_cells=cells, retained_placements=len(blocks[0]), placements=len(records),
                  trees=int((records['code']<r.woods.UNDER).sum()))
    (out/'Woodland.bin').write_bytes(struct.pack('<8sI', b'LLWOODS1', len(records)))
    (out/'Woods.bin').write_bytes(struct.pack('<8sI', b'SGWOODS1', len(records))+records.tobytes())


def neighborhood(c):
    db = c.ogr.Open(str(c.WORLD/'Settlements.gpkg'))
    def items(layer, predicate):
        return [sh.from_wkb(bytes(f.geometry().ExportToWkb())) for f in db.GetLayerByName(layer)
                if predicate(f)]
    sanctuary, = items('structures', lambda f:f['name']=='Sanctuary')
    green, = items('land_use', lambda f:f['name']=='Sanctuary green')
    lots = items('small_props', lambda f:f['name']=='Church parking')
    parking = np.array([list(p.centroid.coords)[0] for p in lots])
    houses = items('structures', lambda f:f['kind']=='House')
    return sanctuary,green,parking,houses


def sunday_lot(sanctuary, green, parking):
    """Keep the surveyed parking row and fit double-loaded gravel aisles
    across the entrance and beside the sanctuary, leaving the lawn open."""
    home = np.array(sanctuary.centroid.coords[0])
    origin = parking[np.argmin(np.linalg.norm(parking-home,axis=1))]
    along = parking.mean(0)-origin
    along /= np.linalg.norm(along)
    inward = np.array([-along[1], along[0]])
    if inward @ (home-origin) < 0:
        inward *= -1
    def area(a,b,c,d):
        return sh.Polygon([origin+u*along+v*inward for u,v in [(a,b),(c,b),(c,d),(a,d)]])
    front = area(-6.,-5.,68.,17.)
    side = area(22.,10.,68.,54.)
    apron = front.union(side).buffer(3.).buffer(-6.).buffer(3.)
    # The last surveyed spaces touch the green boundary. Retain those
    # existing spaces, with the extension confined to the church property.
    original = sh.MultiPoint(parking).convex_hull.buffer(8.)
    yard = original.union(apron.intersection(green.buffer(-1.)))
    check(yard.geom_type=='Polygon' and yard.distance(sanctuary)>5., 'Check church setbacks')
    check(yard.area>=2800. and yard.contains(sh.MultiPoint(parking)), 'Review Sunday lot')
    return origin, yard


def parish(c, out, axis, meta, v, f, tags, report):
    """Honor the actual sanctuary and adjacent house footprints. Face the
    sanctuary's short end toward the lot. Approach from Church Lane rather
    than through the two houses between Porch Row and the parking yard."""
    sanctuary,green,parking,houses = neighborhood(c)
    closest, land = sunday_lot(sanctuary,green,parking)
    access = {int(k):axis[int(i):int(i)+int(n),1:3] for k,i,n,*_ in meta['Roads']
              if int(k) in (23,24,25,66,67,73,74,165,166,167,168,169,172)}
    street = cKDTree(np.vstack(list(access.values())))
    approach = access[24]
    mouth = approach[cKDTree(approach).query(closest)[1]]
    lane = sh.LineString([mouth,closest])
    lots = land.union(lane.buffer(3.65)).union(sh.Point(mouth).buffer(6.2))
    check(not lots.intersects(sanctuary), 'Parking overlaps sanctuary')
    lo,hi = np.asarray(lots.bounds).reshape(2,2)+np.array([[-12.],[12.]])
    near = ((v[:, :2] > lo) & (v[:, :2] < hi)).all(1)
    idx = np.flatnonzero(near[f].all(1))
    inside = sh.contains_xy(lots,*v[f[idx],:2].mean(1).T)
    yard = idx[inside & np.isin(tags[idx,3], [0,r.APRON,r.BANK])]
    check(len(yard)>300, 'Insufficient parking detail')
    tags[yard] = [24,0,2,r.YARD]
    clear = [green, lots.buffer(1.)]
    records = []
    for footprint in [sanctuary,*houses]:
        xy = np.array(footprint.centroid.coords[0])
        distance,j = street.query(xy)
        if distance>75:
            continue
        edges = np.diff(np.asarray(footprint.exterior.coords),axis=0)
        check(len(edges)==4,'Unexpected building outline')
        dims = np.linalg.norm(edges,axis=1)
        toward = (closest if footprint is sanctuary else street.data[j])-xy
        if footprint is sanctuary:
            fronts = np.nonzero(dims > dims.mean())[0]
            i = fronts[np.argmax(edges[fronts] @ toward)]
        else:
            i = np.argmax(edges @ toward / dims)
        direction = edges[i]/dims[i]
        vertices = np.vstack([xy, np.asarray(footprint.exterior.coords)[:-1]])
        local = (np.abs(v[:,:2]-xy)<40).all(1)
        heights = check_region.sample(v, f[local[f].all(1)], vertices)
        clear.append(footprint.buffer(2.))
        check(not lots.intersects(footprint), 'House in parking')
        records.append([xy[0],-xy[1],heights.max(),direction[0],-direction[1],dims[(i+1)%4],dims[i]])
    check(len(records)>1,'Missing church neighborhood')
    np.savetxt(out/'Parish.txt',records,fmt='%.8f')
    center = parking.mean(0)
    theta = np.linspace(0,np.pi*2,241)
    turn = center+5*np.stack([np.cos(theta),np.sin(theta)],axis=1)
    entry = np.linspace(mouth,closest,201)
    support = idx[np.isin(tags[idx,3], [r.LANE,r.SHOULDER,r.YARD,r.PATCH])]
    z = check_region.sample(v,f[support],np.vstack([turn,entry]))
    jump = max(abs(np.diff(z[:len(turn)])).max(), abs(np.diff(z[len(turn):])).max())
    check(jump<.04, 'Parking discontinuity')
    # Test the entire interior against the actual classified support.
    posts = np.mgrid[lo[0]:hi[0]:1.,lo[1]:hi[1]:1.].reshape(2,-1).T
    probes = posts[sh.contains_xy(land.buffer(-1.5),*posts.T)]
    heights = check_region.sample(v,f[yard],probes)
    check(len(heights)>2100 and np.isfinite(heights).all(), 'Unsupported church parking')
    report['parish'] = dict(houses=len(records)-1, turn_m=5., samples=len(z), max_step_m=jump,
                            parking_area_m2=land.area, interior_samples=len(heights),
                            mouth_esu=(mouth*[1,-1]).tolist(), parking_esu=(center*[1,-1]).tolist())
    print('Parish',report['parish'],flush=True)
    return clear


def verify(yard, report):
    axis, v, f, tags, _ = old.load(yard)
    travel = f[np.isin(tags[:,3], [r.LANE,r.PATCH,r.SHOULDER,r.YARD])]
    report['contact'] = {}
    with (yard.parent/'Stations.csv').open('w', newline='') as h:
        write = csv.writer(h)
        write.writerow(['road', 'station_m', 'east_m', 'south_m', 'center_z_m', 'left_z_m', 'right_z_m'])
        for k, i, n, begin, end, length, half, *_ in old.rows(yard,'Roads'):
            a = axis[int(i):int(i)+int(n)].copy()
            a[:,0] -= a[0,0]
            spans = np.arange(.1, float(length)-.1, .25)
            x,y,z,tx,ty = [np.interp(spans, a[:,0], col) for col in a.T[1:]]
            center = np.column_stack([x,y])
            delta = np.column_stack([ty,-tx]) * (.85*float(half))
            bounds = ((v[:,:2] > center.min(0)-10)&(v[:,:2] < center.max(0)+10)).all(1)
            # Farm Lane is an authored strip with outside tire tracks on
            # packed soil. Include retained ground there, never under a span.
            choices = f if int(k)==202 else travel
            nearby = choices[bounds[choices].all(1)]
            hts = check_region.sample(v, nearby, np.vstack([center,center-delta,center+delta])).reshape(3,-1)
            err = float(abs(hts[0]-z).max())
            step = float(abs(np.diff(hts,axis=1)).max())
            report['contact'][k] = dict(probes=3*len(spans), max_axis_error_m=err, max_step_m=step)
            print(k, 'center err', round(err,4), 'max step', round(step,4), flush=True)
            if int(k) in report['new_segments']:
                check(err < .05 and step < .1, 'Contact anomaly FC-'+k)
            write.writerows([k, *['%.7f'%val for val in row]] for row in zip(spans,x,-y,*hts))


def build(world, source, dest, package, selection):
    base, out = source/'Yard', dest/'Yard'
    check(not dest.exists() and all(not dest.resolve().is_relative_to(p.resolve())
          for p in (world, source, package)), 'Supply a fresh external destination')
    before = json.loads((base/'Surface.json').read_text())
    for name, digest in before['sha256'].items():
        check((base/name).resolve().is_relative_to(base.resolve()) and old.sha(base/name)==digest,
              'Control digest mismatch '+name)
    c = r.woods.load_county(world.resolve())
    axis, meta, new, decks, surface = geometry(c, package, base, selection)
    v, f, t, a, active, cut, report = excavate(surface, decks)
    print('Excavated',report['crossings'],flush=True)
    out.mkdir(parents=True)
    regenerated = {'Surface.bin', 'Address.bin', 'FaceInfo.bin', 'Living.bin', 'Cover.bin', 'Woods.bin', 'Woodland.bin'}
    regenerated.update(k+'.txt' for k in meta)
    for name in before['sha256']:
        if name not in regenerated:
            (out/name).parent.mkdir(exist_ok=True)
            shutil.copyfile(base/name, out/name)
    sidecar(out, decks)
    clear = []
    if 24 in new:
        clear = parish(c, out, axis, meta, v, f, t, report)
    f,t = qualify_banks(v, f, t, report)
    if 72 in selection:
        v,f,t,a,active,cut,report = culvert(c,(v,f,t,a,active,cut,report),out,clear)
    r.export(out, meta, axis, v, f, t, a)
    old.materials(base, out, active, cut)
    woods(c, base, out, axis, meta, new, decks, v, f, t, report, clear)
    print('Forest',report['placements'], flush=True)
    paths = [dest/'Landing.bin', *sorted(out.iterdir())]
    crc = {p.name:'%08x'%zlib.crc32(p.read_bytes()) for p in paths if p.is_file()}
    extra = [p.name for p in out.iterdir() if p.is_file() and p.name not in before['sha256']]
    report.update(version=2, case='expansion02', new_segments=new, roads=[int(row[0]) for row in meta['Roads']],
                  by_material=np.bincount(t[:,2]).tolist(), by_role=np.bincount(t[:,3]).tolist(),
                  vertices=len(v),triangles=len(f), crc32=crc, control_sha256=old.sha(base/'Surface.json'),
                  skin_sha256=old.sha(dest/'Landing.bin'), sha256={name:old.sha(out/name)
                  for name in [*before['sha256'],*extra]})
    (dest/'Geometry.json').write_text(json.dumps(report,sort_keys=True))
    verify(out, report)
    (out/'Surface.json').write_text(json.dumps(report, sort_keys=True, indent=2)+'\n')
    print('Passed', len(v), len(f), report['roads'])


def refresh_banks(prior, dest):
    """Upgrade an existing trial Yard without re-running district terrain
    or vegetation. Copy only verified bake inputs, never old contact pages.
    Old and new assemblies keep the same vertex order and all road faces.
    """
    base,out = prior/'Yard',dest/'Yard'
    check(not dest.exists() and not dest.resolve().is_relative_to(prior.resolve()),'Use a fresh destination')
    report = json.loads((base/'Surface.json').read_text())
    check(report['case']=='expansion02' and 'covered_bank_faces_removed' not in report,'Require original district bake')
    for key,sha in report['sha256'].items():
        check((base/key).resolve().is_relative_to(base.resolve()) and old.sha(base/key)==sha,'Changed input '+key)
    check(old.sha(prior/'Landing.bin')==report['skin_sha256'],'Skin mismatch')
    axis,v,f,t,a = old.load(base)
    f,t = qualify_banks(v,f,t,report)
    check(sum(report['covered_bank_faces_removed'].values())>0,'No repair necessary')
    out.mkdir(parents=True)
    for key in report['sha256']:
        if key not in ('Surface.bin','FaceInfo.bin','Address.bin','Culverts.txt'):
            (out/key).parent.mkdir(exist_ok=True)
            shutil.copyfile(base/key,out/key)
    if (base/'Culverts.txt').is_file():
        text = (base/'Culverts.txt').read_text().splitlines()
        row = text[0].split()
        check(int(row[-2])+int(row[-1])==report['triangles'],'Unexpected culvert bed address')
        row[-2] = str(len(f)-int(row[-1]))
        text[0] = ' '.join(row)
        (out/'Culverts.txt').write_text('\n'.join(text)+'\n',encoding='ascii')
    (out/'District').mkdir()
    for detail in report['woods_cells'].values():
        name = str(detail['page'])
        payload = (base/'District'/(name+'.bin')).read_bytes()
        check(hashlib.sha256(payload).hexdigest()==detail['sha256'],'Changed woods cell')
        (out/'District'/(name+'.bin')).write_bytes(payload)
        (out/'District'/(name+'.crc')).write_text(str(zlib.crc32(payload)),encoding='ascii')
    r.export(out, {}, axis, v, f, t, a)
    skin = bytearray((prior/'Landing.bin').read_bytes())
    occupied = np.frombuffer(skin,'<u4',offset=24).reshape(-1,11)[:,0]
    check(occupied.max()<report['retained_faces'],'Skin references changed faces')
    struct.pack_into('<II',skin,8,*[zlib.crc32((out/k).read_bytes()) for k in ('Surface.bin','FaceInfo.bin')])
    (dest/'Landing.bin').write_bytes(skin)
    report.update(triangles=len(f),by_role=np.bincount(t[:,3]).tolist(),by_material=np.bincount(t[:,2]).tolist(),
                  skin_sha256=old.sha(dest/'Landing.bin'),sha256={key:old.sha(out/key) for key in report['sha256']})
    for name in report['crc32']:
        p = dest/name if name=='Landing.bin' else out/name
        report['crc32'][name] = '%08x'%zlib.crc32(p.read_bytes())
    verify(out,report)
    check(old.sha(dest/'Stations.csv')==old.sha(prior/'Stations.csv'),'Travel changed')
    (out/'Surface.json').write_text(json.dumps(report,sort_keys=True,indent=2)+'\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('destination',type=Path)
    parser.add_argument('--source',type=Path,default=Path('Saved/Expansion01/Ready'))
    parser.add_argument('--package',type=Path,default=Path('Saved/Land02/Flint-County-Working-Land-R2'))
    parser.add_argument('--world',type=Path,default=Path('Saved/SaddleGap01/Flint County'))
    parser.add_argument('--district',choices=OPTIONS.keys(),default='creek')
    parser.add_argument('--roads',type=int,nargs='+',help='Complete connected extra roads beyond Old Mill')
    parser.add_argument('--refresh-banks',type=Path,help='Upgrade the bank collar of an earlier trial')
    args = parser.parse_args()
    if args.refresh_banks:
        refresh_banks(args.refresh_banks,args.destination)
    else:
        build(args.world,args.source,args.destination,args.package,OPTIONS[args.district]+(args.roads or []))
