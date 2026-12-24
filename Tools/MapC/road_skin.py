"""Render-only cuts on an immutable contact deck. QGIS Python with Shapely 2.1+.

python -B Tools/MapC/road_skin.py <R2> <Woodland> <new file>
All plan coordinates below are east/south metres. No surface file is edited.
"""
import argparse
from pathlib import Path
import struct
import zlib

import numpy as np
import shapely as sh

import hymnal
from region import check
from test_hymnal import read


def outline(axis, half, origin, forward, host_half, mouth, taper, pad):
    """Swept pavement with a flared tie, mitered edges and offset turning head."""
    line = sh.LineString(axis)
    # Sample the flare more closely than the survey stations.
    early = sh.get_coordinates(sh.line_interpolate_point(line, np.arange(0., host_half+taper+1., .1)))
    xy = np.vstack((early, axis[np.cumsum(np.r_[0, np.linalg.norm(np.diff(axis, axis=0), axis=1)]) >
                                 (host_half+taper+1.)]))
    normals = np.diff(xy, axis=0)[:, ::-1]*[1., -1.]
    normals /= np.linalg.norm(normals, axis=1, keepdims=True)
    m = (normals[:-1]+normals[1:])*.5
    m = np.vstack((normals[0], m/np.sum(m*m, axis=1, keepdims=True), normals[-1]))
    sides = []
    for side in (-1, 1):
        # Evaluate flare width in the host frame at the edge, as in fit().
        pt = xy
        for _ in range(6):
            width = half+(mouth-half)*hymnal.fade((host_half+taper-(pt-origin)@forward)/taper)
            pt = xy+side*width[:, None]*m
        sides.append(pt)
    ribbon = sh.Polygon(np.vstack((sides[0], sides[1][::-1])))
    check(ribbon.is_valid and pad.is_valid and ribbon.intersects(pad), 'Invalid or detached turn')
    return ribbon.union(pad), ribbon


def shoulder(seal, width):
    # Centimetre-scale variation in the outer gravel edge, stationary in world space.
    ring = sh.get_coordinates(seal.buffer(width).exterior.segmentize(.17))
    x, y = ring.T
    warp = .043*np.sin(3*x+2*y)+.019*np.cos(8*y-5*x)
    shape = sh.Polygon(ring+np.column_stack((warp, .051*np.cos(2*x-3*y))))
    return shape.buffer(0).union(seal)


def cuts(tris, ids, seal, verge):
    """Partition each source face in its own plane. Return parent and barycentrics."""
    originals = sh.polygons(tris)
    outside = sh.difference(originals, seal)
    groups = [(4, sh.intersection(originals, seal)), (2, sh.intersection(outside, verge)),
              (0, sh.difference(outside, verge))]
    chunks = []
    for material, region in groups:
        parts, parent = sh.get_parts(region, return_index=True)
        valid = sh.area(parts) > 1.e-11
        pieces, index = sh.get_parts(sh.constrained_delaunay_triangles(parts[valid]), return_index=True)
        owner = parent[valid][index]
        positive = sh.area(pieces) > 1.e-11
        pieces, owner = pieces[positive], owner[positive]
        if not len(owner):
            continue
        verts = sh.get_coordinates(sh.orient_polygons(pieces)).reshape(-1, 4, 2)[:, :3]
        # Invert each parent basis. Never interpolate across the source diagonal.
        parent_xy = tris[owner]
        basis = parent_xy[:, 1:]-parent_xy[:, :1]
        uv = (verts-parent_xy[:, :1])@np.linalg.inv(basis)
        check(uv.min() > -1.e-5 and uv.sum(2).max() < 1.00001, 'Cut escaped source plane')
        uv = np.clip(uv, 0., 1.)
        uv /= np.maximum(1., uv.sum(2, keepdims=True))
        locations = sh.points(verts)
        distance = sh.distance(locations, seal.boundary)
        if material == 0:
            # Continue the clay through the turf along the outside of the
            # graded verge, including where it runs into a wider turn.
            distance = np.minimum(distance, .12+sh.distance(locations, verge.boundary))
        result = np.empty(len(owner), dtype=[('face','<u4'), ('finish','<u4'), ('corners','<f4',(3,3))])
        result['face'], result['finish'] = ids[owner], material
        result['corners'] = np.dstack((uv, distance))
        chunks.append(result)
    data = np.concatenate(chunks)
    data = data[np.argsort(data['face'], kind='stable')]
    uv = data['corners'][:, :, :2].astype(float)
    fractions = np.linalg.det(uv[:, 1:]-uv[:, :1])
    check(fractions.min() >= -1.e-6, 'Inverted winding')
    data = data[fractions > 0]
    faces, starts = np.unique(data['face'], return_index=True)
    residual = abs(np.add.reduceat(fractions[fractions > 0], starts)-1.)
    check(np.array_equal(faces, ids) and residual.max() < 2.e-5, 'Incomplete coverage')
    print(len(ids), 'parents', len(data), 'pieces, worst fractional error', residual.max())
    return data


def hymnal_skin(src, deck):
    a, xyz, faces, tags = read(deck)
    rows = [row.split() for row in (deck/'Roads.txt').read_text().splitlines()]
    host, _, branch = rows
    start = int(branch[1])
    axis = a[start:, 1:3]
    center = hymnal.TURN*[1., -1.]
    plan = hymnal.plan(src/'Hymnal', False)
    check(np.allclose(axis, np.asarray(plan['lanes'][0]['xy'])*[1., -1.], rtol=0., atol=.001), 'Wrong alignment')
    reservation = hymnal.polygons(plan, 'turning')[0]
    throat = sh.Polygon(sh.get_coordinates(reservation)*[1., -1.]).buffer(-.55)
    pad = throat.union(sh.Point(center).buffer(hymnal.RADIUS, quad_segs=48))
    forward = a[int(host[2])-1, [5,4]]*[-1.,1.]
    seal, ribbon = outline(axis, float(branch[6]), axis[0], forward, float(host[6]), 6., 7., pad)
    # The graded shoulder follows the lane only. Beyond the wider pad
    # the contact deck is turf, so carry a worn soil margin there.
    verge = shoulder(ribbon, .65)
    # The existing host lane and concrete curbs already have constrained edges.
    # Use their actual contact boundary at the mouth. Do not paint across them.
    xy = xyz[faces, :2]
    mid = xy.mean(1)
    along = (mid-axis[0])@forward
    across = abs((mid-axis[0])@(forward[::-1]*[1., -1.]))
    tie = (along > 2.95) & (along < 17.) & (across < 8.)
    tip = np.linalg.norm(mid-center, axis=1) < 27.
    host_face = (tags[:,0] < 3) & np.isin(tags[:,2], [4,5]) & (along < 3.)
    ids = np.flatnonzero((tie | tip) & ~host_face & (tags[:,2] != 5))
    use = sh.intersects(sh.polygons(xy[ids]), seal.buffer(1.05)) | np.isin(tags[ids,2], [2,4])
    ids = ids[use]
    return cuts(xy[ids], ids, seal, verge)


def bake(src, deck):
    data = hymnal_skin(src, deck)
    checks = [zlib.crc32((deck/name).read_bytes()) for name in ('Surface.bin','FaceInfo.bin')]
    return struct.pack('<8s4I', b'ROADCUT1', *checks, len(data), zlib.crc32(data))+data.tobytes()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('package', 'deck', 'out'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    payload = bake(args.package, args.deck)
    with args.out.open('xb') as stream:
        stream.write(payload)
