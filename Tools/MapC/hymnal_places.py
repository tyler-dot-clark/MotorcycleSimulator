"""Hymnal development scenery. Only call after the TR-07 access and contact bake."""
import json
from pathlib import Path

import numpy as np
import shapely as sh

if __package__:
    from . import places
else:
    import places


def _strips(lines):
    """Fit three parallel support probes every metre. Return XY samples left to right."""
    strips = {}
    for name, line, half_span in lines:
        stations = np.linspace(0., line.length, 1+int(np.ceil(line.length)))
        xy = sh.get_coordinates(sh.line_interpolate_point(line, stations))
        right = np.gradient(xy, axis=0)[:, ::-1] * [1., -1.]
        right *= half_span/np.linalg.norm(right, axis=1, keepdims=True)
        strips[name] = np.stack((xy-right, xy, xy+right), axis=1).reshape(-1, 2)
    return strips


def _support(xy, heights):
    """Static surface screen only. Gameplay checks still own grip, recovery and vehicle sweeps."""
    xyz = np.column_stack((xy, heights)).reshape(-1, 3, 3)

    def peak(axis):
        delta = np.diff(xyz, axis=axis)
        return float(np.max(abs(delta[..., 2])/np.linalg.norm(delta[..., :2], axis=2)))

    grade, cross = peak(0), peak(1)
    if not np.isfinite((grade, cross)).all() or max(grade, cross) > .25:
        raise ValueError(f'Unexpected private lane support (grade {grade:.1%}, cross {cross:.1%})')
    return dict(probes=len(xy), grade_pct=round(100*grade, 3), cross_pct=round(100*cross, 3))


def apply(package: Path, out: Path):
    """Sample the final riding mesh, including for each sign, gatepost and hay row."""
    source = package if (package/'Trial.json').exists() else package/'Hymnal'
    layers = json.loads((source/'Trial.json').read_text(encoding='utf-8'))['layers']

    def keyed(table, key='id'):
        result = {f['row'][key]: f for f in layers[table]}
        if len(result) != len(layers[table]):
            raise ValueError('Duplicate scenery key in '+table)
        return dict(sorted(result.items()))

    def polygon(feature):
        ring, *holes = feature['xy']
        return sh.Polygon(ring, holes)

    lane = sh.LineString(keyed('lanes')['TR-07']['xy'])
    turn = polygon(keyed('turning')['TR-07-TURN'])
    drives = {k: sh.LineString(f['xy']) for k, f in keyed('drives').items()}
    tracks = {k: sh.LineString(f['xy']) for k, f in keyed('tracks', 'link_id').items()}
    sites = {**keyed('houses'), **keyed('barns', 'site_id')}
    farm = 'H-C5759A9'
    # Half extents in metres of the reviewed proxy art, in drive-facing frames.
    models = {'HY1-1': (5.280, 6.276), 'HY2-1': (5.153, 5.699), 'HY3-1': (4.318, 8.212),
              'HY4-1': (4.502, 9.350), farm+'-SHED': (4.390, 11.092)}
    if sites.keys() != models.keys() or drives.keys() != set(models)-{farm+'-SHED'}:
        raise ValueError('Hymnal scenery needs all five admitted sites')

    # Include a margin beyond the graded lane, driveways and working paths.
    clear = sh.union_all([turn, lane.buffer(4.)] + [g.buffer(2.) for g in drives.values()]
                         + [g.buffer(2.3) for g in tracks.values()])
    gaps, anchors, placements, solids = {}, [], [], {}

    def place(code, label, p, u, shape):
        if shape.intersects(clear):
            raise ValueError('Hymnal scenery blocks access at '+label)
        gaps[label] = round(shape.distance(clear), 3)
        solids[label] = shape
        placements.append((code, *p, u[0], -u[1]))

    for index, (name, (x, y)) in enumerate(models.items(), 1):
        feature = sites[name]
        pad = polygon(feature)
        if name in drives:
            az = np.deg2rad(feature['row']['facing_deg'])
            u = -np.array([np.sin(az), np.cos(az)])
        else:
            u = np.subtract(pad.centroid.coords[0], tracks[farm+'-SHED-IN'].coords[-1])
            u /= np.linalg.norm(u)
        frame = np.array([u, [u[1], -u[0]]])
        xy = np.array(pad.exterior.coords) @ frame.T
        center = .5*(xy.max(0)+xy.min(0))
        local = sh.Polygon(xy-center)
        expected = sh.box(-x, -y, x, y)
        if index == 1:
            expected = expected.difference(sh.box(-x, -1.381, -2.680, y))
        if pad.interiors or sh.hausdorff_distance(local.boundary, expected.boundary, densify=.1) > .002:
            raise ValueError('Update building proxy for changed footprint '+name)
        # Include the bungalow porch and ranch step. Cottage porch fits its L.
        projection = {2: 1.85, 3: 1.16}.get(index, 0.)
        envelope = sh.box(-x-projection, -y, x, y)
        world = sh.Polygon((np.array(envelope.exterior.coords)+center) @ frame)
        place(index, name, center@frame, u, world.buffer(.2))
        # At most 75 cm between perimeter probes, plus a 1 m interior grid.
        x0, y0, x1, y1 = world.bounds
        grid = np.mgrid[x0:x1, y0:y1].reshape(2, -1).T
        anchors.append(np.vstack((sh.get_coordinates(world.exterior.segmentize(.75)),
                                  grid[sh.contains_xy(world, *grid.T)])))

    def post(code, label, line, station, offset, radius):
        p = line.interpolate(station).coords[0]
        u = np.subtract(line.interpolate(min(station+1., line.length)).coords[0],
                        line.interpolate(max(station-1., 0.)).coords[0])
        u /= np.linalg.norm(u)
        side = np.sign(offset)*np.array([u[1], -u[0]])
        pos = p+abs(offset)*side
        shape = sh.Point(pos)
        if code in (8, 9):
            shape = sh.LineString([pos, pos+2.76*side])
            if code == 8:
                shape = shape.union(sh.LineString([pos, pos+3.*u]))
        place(code, label, pos, u, shape.buffer(radius))

    post(6, 'blade', lane, 14., 5.4, 1.16)
    post(7, 'turn', lane, 486., 5.4, 1.25)
    for index, (key, drive) in enumerate(drives.items()):
        post(10+index, key+'-box', drive, 9., 3., .4)
    for side in (-1, 1):
        post(8 if side > 0 else 9, 'entry'+str(side), tracks[farm+'-L00'], 12., side*4.35, .18)

    gates = keyed('gates', 'gate_id')
    fields = keyed('fields', 'field_id')
    nodes = keyed('nodes', 'node_id')
    stops = [sh.Point(v['xy']) for v in nodes.values() if v['row']['kind'] == 'stop']
    reserve = sh.union_all([clear.buffer(3.)]+[p.buffer(15.) for p in stops])
    rows, index, widths, hay = [], 0, {}, {}
    if set(fields) != {farm+'-A', farm+'-B'} or set(gates) != {farm+'-GA', farm+'-GB'}:
        raise ValueError('Unexpected Hymnal hay fields or gates')
    for key, field in fields.items():
        gate_id = field['row']['gate_id']
        gate = gates[gate_id]
        route = tracks[key+'-IN']
        land, gap = polygon(field), sh.Point(gate['xy'])
        start, end = sh.Point(route.coords[0]), sh.Point(route.coords[-1])
        if (field['row']['kind'] != 'hay' or gate['row']['field_id'] != key or gap.distance(route) > .001
                or gap.distance(land.boundary) > .001 or land.covers(start) or not land.contains(end)):
            raise ValueError('Detached Hymnal field gate '+gate_id)
        width = float(gate['row']['width_m'])
        if not 6. <= width <= 10.:
            raise ValueError('Check working opening '+gate_id)
        widths[gate_id] = width
        for side in (-1, 1):
            # Grass gap and open field entrance. No perimeter fence or steel leaf.
            post(14 if gate['row']['form'] == 'grass gap' else 15, gate_id+str(side), route,
                 route.project(gap), side*(width/2+.12), .12)
        opening = solids[gate_id+'-1'].distance(solids[gate_id+'1'])
        if opening < width-.001:
            raise ValueError('Narrowed field opening '+gate_id)
        # Drying hay is oriented counter-clockwise from east. _rows starts on +Y.
        # Allow 1 m for the outer apron of each windrow beyond an 8 m headland.
        inner = land.buffer(-9.).difference(reserve.buffer(1.))
        before = index
        cuts = list(places._rows(inner, 4.6, field['row']['rows_deg']-90.))
        for cut in cuts:
            index += 1
            rows.extend((index, x, y, 1) for x, y in cut.segmentize(2.5).coords)
        if before == index:
            raise ValueError('No usable hay rows for '+key)
        lines = sh.MultiLineString(cuts)
        margin = lines.distance(land.boundary)-.92
        access = lines.distance(clear)-.92
        stop = lines.distance(end)-.92
        if margin < 8. or access < 3. or stop < 15.:
            raise ValueError('Hay intrudes on access '+key)
        hay[key] = dict(rows=len(cuts), headland_m=round(margin, 3),
                        working_clearance_m=round(access, 3), stop_radius_m=round(stop, 3))

    strips = _strips([(k, g, 1.2) for k, g in drives.items()]+[(k, g, 1.5) for k, g in tracks.items()])
    groups = [placements, rows, *anchors, *strips.values()]
    lengths = [len(a) for a in groups]
    xy = np.vstack([np.array([p[1:3] for p in placements+rows]), *anchors, *strips.values()])
    samples = np.split(places._sample(out/'Surface.bin', xy), np.cumsum(lengths[:-1]))
    support = {}
    for (name, points), z in zip(strips.items(), samples[2+len(anchors):], strict=True):
        support[name] = _support(points, z)
    ranges = {}
    for i, (key, heights) in enumerate(zip(models, samples[2:2+len(anchors)], strict=True)):
        variation = np.ptp(np.append(heights, samples[0][i]))
        if variation > .6 or samples[0][i]-min(heights) > .46:
            raise ValueError('Regrade foundation at '+key)
        ranges[key] = round(float(variation), 3)
    for name, items, heights in zip(('HymnalSites', 'HymnalRows'), (placements, rows), samples[:2], strict=True):
        (out/(name+'.txt')).write_bytes(''.join(
            f'{code} {x:.4f} {-y:.4f} {z:.4f} '+' '.join(f'{v:.8g}' for v in rest)+'\n'
            for (code, x, y, *rest), z in zip(items, heights, strict=True)).encode('ascii'))
    return dict(gaps_m=gaps, pad_ranges_m=ranges, openings_m=widths, ridges=index, vertices=len(rows),
                field_checks=hay, support=support)
