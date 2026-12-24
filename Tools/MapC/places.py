"""Boathouse development proxies. Read the graded bake, never edit its contact mesh."""
import struct
from pathlib import Path

import numpy as np
import shapely as sh
from shapely import affinity

try:
    from . import access
except ImportError:
    import access


CARRY_EAST, CARRY_WEST, CARRY_NORTH = -6971., -6982., -7425.


def _sample(surface, en, *, terrain=False):
    """Top support in east/north metres. Optionally look below the timber."""
    with surface.open('rb') as f:
        magic, count, nv, nf = struct.unpack('<8sIII', f.read(20))
        if magic != b'SADDLE01':
            raise ValueError('Expected regional mesh')
        f.seek(count * 48, 1)
        points = np.fromfile(f, '<f8', nv * 3).reshape(nv, 3) * [1, -1, 1]
        ix = np.fromfile(f, '<u4', nf * 4).reshape(nf, 4)[:, :3]
    tris = points[ix]
    xy = tris[:, :, :2]
    near = ((xy.min(1) <= en.max(0)) & (xy.max(1) >= en.min(0))).all(1)
    tris = tris[near]
    i, j = sh.STRtree(sh.polygons(tris[:, :, :2])).query(sh.points(en), predicate='intersects')
    if np.unique(i).size != len(en):
        raise ValueError('Outside terrain support at '+str(en[np.setdiff1d(np.arange(len(en)), i)[:3]]))
    a, b, c = tris[j].transpose(1, 0, 2)
    norm = np.cross(b-a, c-a)
    h = a[:, 2] - ((en[i]-a[:, :2])*norm[:, :2]).sum(1) / norm[:, 2]
    # Preserve ambiguity checks within each layer. Only the two explicitly
    # tagged timber triangles may overlap the bed at different heights.
    metadata = surface.with_name('FaceInfo.bin')
    if (terrain or len(i)!=len(en)) and metadata.is_file():
        info = np.fromfile(metadata, '<u4').reshape(nf,4)
        deck = (info[near][j]==[0,0,6,3]).all(1)
        if deck.any():
            floor = np.full(len(en), -np.inf)
            np.maximum.at(floor, i[~deck], h[~deck])
            if (not np.isfinite(floor).all() or
                    np.any(abs(floor[i[~deck]]-h[~deck])>.003) or
                    np.any(floor[i[deck]]>h[deck]+1.e-6)):
                raise ValueError('Invalid ground below timber')
            mask = ~deck if terrain else deck | ~np.isin(i,i[deck])
            i,h = i[mask],h[mask]
    answer = np.full(len(en), -np.inf)
    np.maximum.at(answer, i, h)
    if not np.isfinite(answer).all() or np.max(np.abs(answer[i]-h)) > .003:
        raise ValueError('Ambiguous scenery support')
    return answer


def _rows(area, pitch, angle):
    """A few canopy ridges stand for several planting rows. Stop at working headlands."""
    center = area.centroid
    rotated = affinity.rotate(area, -angle, origin=center)
    x0, y0, x1, y1 = rotated.bounds
    for x in np.arange(x0+pitch/2, x1, pitch):
        cuts = rotated.intersection(sh.LineString([(x, y0-1), (x, y1+1)]))
        for part in sh.get_parts(cuts):
            if part.length > 3.:
                yield affinity.rotate(part, angle, origin=center).segmentize(5.)


def apply(package: Path, case: str, out: Path):
    """Write optional site and crop records in UE metres. Parcel geometry is the authority."""
    records = access.read(package, case)
    sites, links, patches, nodes = [
        {k: row['geom'] for k, row in records[table].items()}
        for table in ('buildings', 'links', 'patches', 'nodes')]
    pad = links['A4'].interpolate(-18).buffer(12)
    turns = ('STOP_C','STOP_D','STOP_Y','HAY_STOP')
    leave = sh.union_all([pad] + [nodes[k].buffer(8.) for k in turns] + [
        geom.buffer(access.WIDTH[access.ACCESS[key]]/2) for key, geom in sorted(links.items())])
    placements, gaps = [], {}
    for typ, (name, patch, tx) in enumerate((
            ('WEST_HOUSE', 'H1Y', -1.),
            ('EAST_HOUSE', 'H2Y', 1.),
            ('HAY_BARN', 'AGY', -1.)), 1):
        x, y = sites[name].coords[0]
        dx, dy = np.array(access.FOOTPRINT[records['buildings'][name]['kind']])*.5
        bounds = sh.box(x-dx,y-dy,x+dx,y+dy)
        if not patches[patch].covers(bounds) or leave.intersects(bounds):
            raise ValueError('Conflicting foundation '+name)
        gaps[name] = round(leave.distance(bounds), 3)
        placements.append((typ, x, y, tx, 0.))

    def post(typ, lane, station, offset, label):
        pos = lane.interpolate(station)
        u = np.subtract(lane.interpolate(min(station+1, lane.length)).coords[0],
                        lane.interpolate(max(station-1, 0)).coords[0])
        u /= np.linalg.norm(u)
        x, y = pos.x + offset*u[1], pos.y - offset*u[0]
        # The open rails extend away from the driveway. Their inner ends, gate
        # posts and signs must all sit outside the working path and turn pad.
        reach = 1.45 if typ in (4, 5) else .45
        dist = leave.distance(sh.Point(x, y))
        if dist <= reach:
            raise ValueError('Placement inside working corridor '+label)
        if typ in (8, 9):
            sign = np.sign(offset)
            wing = np.array([x, y]) + sign*2.76*np.array([u[1], -u[0]])
            rail = sh.LineString([(x, y), wing])
            if typ == 8:
                rail = rail.union(sh.LineString([(x, y), np.array([x, y])+u*2.96]))
            dist = rail.distance(leave)
            if dist <= reach:
                raise ValueError('Fence through access '+label)
        gaps[label] = round(dist-reach, 3)
        placements.append((typ, x, y, u[0], -u[1]))

    post(4, links['A1'], 11, 5., 'lane')
    post(5, links['A4'], links['A4'].length-36., 5., 'turn')
    for i, key in enumerate(('IN_W','IN_E')):
        post(6+i, links[key], 7., 3.2, key)
    for key in ('DRIVE_Y', 'HAY_GATE', 'ENTER_C', 'ENTER_D', 'C', 'D'):
        for sign in (-1, 1):
            post(8 if sign>0 else 9, links[key], {'C':12., 'D':22.}.get(key, 0.),
                 sign*3.8, key+str(sign))

    # Cross the small drainage on the reserved carry path. No road connection.
    placements.extend([(10, CARRY_EAST, CARRY_NORTH, -1., 0.), (11, CARRY_WEST, CARRY_NORTH, -1., 0.)])

    reserve = sh.union_all([leave.buffer(3.)]+[nodes[k].buffer(15.) for k in turns])
    rows = []
    index = 0
    for code, name, pitch, angle in ((1,'BEND',4.6,16.), (2,'POINT',3.2,-21.)):
        land = patches[name].buffer(-6.).difference(reserve)
        for row in _rows(land, pitch, angle):
            index += 1
            rows.extend((index, x, y, code) for x,y in row.coords)

    coords = np.array([p[1:3] for p in placements+rows])
    heights = _sample(out/'Surface.bin', coords)
    def write(file, entries, z):
        (out/file).write_bytes(''.join(
            f'{code} {x:.4f} {-y:.4f} {elev:.4f} '+' '.join(f'{v:.7g}' for v in rest)+'\n'
            for (code,x,y,*rest),elev in zip(entries,z,strict=True)).encode('ascii'))

    write('FarmSites.txt', placements, heights[:len(placements)])
    write('FieldRows.txt', rows, heights[len(placements):])
    return dict(gaps_m=gaps, ridges=index, vertices=len(rows))
