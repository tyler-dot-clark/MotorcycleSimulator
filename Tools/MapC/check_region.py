"""Verify a baked region directly from disk, independently of the ride controller."""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import numpy as np
import shapely as sh
from scipy.spatial import cKDTree

from region import LANE, PATCH, SHOULDER, YARD, VERGE, bake, woods, check, source_lines


def sample(vertices, faces, xy):
    """Barycentric heights. A tie on a shared edge must agree to a micron."""
    xyz = vertices[faces]
    tree = sh.STRtree(sh.polygons(xyz[:, :, :2]))
    p, f = tree.query(sh.points(xy))
    a, b, c = xyz[f].transpose(1, 0, 2)
    du = b-a
    dv = c-a
    dx, dy = (xy[p]-a[:, :2]).T
    det = du[:, 0]*dv[:, 1] - du[:, 1]*dv[:, 0]
    u = (dx*dv[:, 1]-dy*dv[:, 0])/det
    v = (dy*du[:, 0]-dx*du[:, 1])/det
    keep = (u >= -1.e-8) & (v >= -1.e-8) & (u+v <= 1+1.e-8)
    counts = np.bincount(p[keep], minlength=len(xy))
    check(counts.min() > 0, f'Missing {np.sum(counts==0)} contacts near {xy[counts==0][:2]}')
    sure = (u > 1.e-8) & (v > 1.e-8) & (u+v < 1-1.e-8)
    check(np.bincount(p[sure], minlength=len(xy)).max() <= 1, 'Multiple interior contacts')
    z = a[:, 2]+du[:, 2]*u+dv[:, 2]*v
    height = np.empty(len(xy))
    height[p[keep]] = z[keep]
    check(np.max(abs(z[keep]-height[p[keep]])) < 1.e-6, 'Open height seam')
    return height


def validate(source, out):
    summary = json.loads((out/'Surface.json').read_text(encoding='ascii'))
    check(summary['version']==1, 'Unknown region version')
    for name, digest in summary['sha256'].items():
        check(hashlib.sha256((out/name).read_bytes()).hexdigest()==digest, f'Stale file {name}')
    with (out/'Surface.bin').open('rb') as f:
        magic, ns, nv, nf = struct.unpack('<8sIII', f.read(20))
        check(magic==b'SADDLE01', 'Bad surface header')
        axis = np.fromfile(f, '<f8', count=6*ns).reshape(ns, 6)
        vertices = np.fromfile(f, '<f8', count=3*nv).reshape(nv, 3)
        geometry = np.fromfile(f, '<u4').reshape(nf, 4)
    check(np.all(np.diff(axis[:, 0]) > 0), 'Non-increasing station')
    info = np.fromfile(out/'FaceInfo.bin', '<u4').reshape(nf, 4)
    addr = np.fromfile(out/'Address.bin', '<f8').reshape(nv, 2)
    faces = geometry[:, :3]
    roles = info[:, 3]
    check(faces.max()<nv and np.isfinite(addr).all(), 'Invalid face address')
    check(np.array_equal(np.isin(roles, [LANE,PATCH]), geometry[:, 3]==LANE), 'Missing travel eligibility')
    check(np.array_equal(np.isin(roles, [SHOULDER,YARD]), geometry[:, 3]==SHOULDER), 'Bad off-road role')
    outside = bake.open_edges(faces)
    v = vertices[faces]
    n = np.cross(v[:, 1]-v[:, 0], v[:, 2]-v[:, 0])
    check(n[:, 2].min()>0, 'Reversed face')
    low, high = vertices[:, :2].min(0), vertices[:, :2].max(0)
    perimeter = vertices[outside, :2]
    check(np.all(((perimeter==low).all(1) | (perimeter==high).all(1)).any(1)), 'Open interior seam')
    check(abs(n[:, 2].sum()*.5 - np.prod(high-low)) < 1.e-5, 'Bad area')
    check(nv-nf/2-len(outside)/2 == 1, 'Disconnected ground')
    # Recover source global IDs from geometry instead of trusting generated metadata.
    travel = np.isin(roles, [LANE, PATCH])
    ids = np.unique(faces[travel])
    error, src = cKDTree(source.V).query(vertices[ids]*[1,-1,1])
    check(error.max()<1.e-9 and len(np.unique(src))==len(ids), 'Source top changed')
    remap = np.full(nv, -1)
    remap[ids] = src
    tops = remap[faces[travel][:, [0,2,1]]]
    mapped = {tuple(map(int, tri)): i for i, tri in enumerate(tops)}
    check(len(mapped)==len(tops), 'Duplicate top')
    # A road whose two ends belong to the selected neighborhood must be complete.
    roads = source_lines(source)
    extent = {}
    for line in (out/'Roads.txt').read_text().splitlines():
        fields = line.split()
        k = int(fields[0])
        full = len(roads[k]['axis'])
        extent[k] = int(fields[2])
        check(extent[k] <= full, 'Overlong road')
        check(np.all(info[(info[:,0]==k) & (roles==LANE), 2] == roads[k]['material']), 'Wrong lane material')
    check(sorted(summary['roads']) == sorted(extent), 'Unlisted roads')
    nodes = {n for k, length in extent.items() if length == len(roads[k]['axis']) for n in roads[k]['nodes']}
    for k, road in roads.items():
        if any(n in nodes for n in road['nodes']):
            check(k in extent, f'Missing outgoing road {k}')
        if all(n in nodes for n in road['nodes']):
            check(extent[k] == len(road['axis']), f'Missing part of road {k}')
    matched = 0
    for part, row in source.parts.items():
        j = part.startswith('J')
        k = int(part[1:] if j else part[3:])
        if (j and part not in summary['junctions']) or (not j and k not in summary['roads']):
            continue
        start, count = int(row['first_triangle']), int(row['triangle_count'])
        source_tri = source.F[start:start+count]
        hit = [mapped[tuple(t)] for t in source_tri if tuple(t) in mapped]
        check(len(hit)>0 and np.all(info[travel][hit, int(j)]==k), f'Wrong owner for {part}')
        if j or extent[k] == len(roads[k]['axis']):
            check(len(hit)==count, f'Incomplete source part {part}')
        matched += len(hit)
    check(matched==len(mapped), 'Unauthored travel triangle')
    # Match each p-l strip against its own source segment and its actual lip.
    verge_ids, xyz, successors, water, finish = source.apron()
    index = {int(k):i for i, k in enumerate(verge_ids)}
    shoulders = faces[roles==SHOULDER][:, [0,2,1]]
    first = remap[shoulders[:, 0]]
    strip = np.array([index[int(k)] for k in first])
    check(np.all(water[strip]==0), 'Unsupported bridge')
    check(np.array_equal(VERGE[finish[strip]], info[roles==SHOULDER, 2]), 'Wrong shoulder material')
    first_triangle = remap[shoulders[:, 2]] < 0
    check(np.all(np.bincount(strip[first_triangle])<=1), 'Duplicate shoulder triangle')
    check(np.max(abs(vertices[shoulders[first_triangle, 1]]*[1,-1,1]-xyz[strip[first_triangle], 1]))<1.e-8, 'Broken lip')
    check(np.max(abs(vertices[shoulders[~first_triangle, 1]]*[1,-1,1]-xyz[successors[strip[~first_triangle]], 1]))<1.e-8, 'Broken lip successor')
    lip = cKDTree(vertices)
    lip_ids = np.unique(np.r_[strip, successors[strip]])
    check(lip.query(xyz[lip_ids, 1]*[1,-1,1])[0].max() < 1.e-8, 'Shoulder lip changed')
    check(np.array_equal(np.sort(strip[first_triangle]), np.sort(strip[~first_triangle])), 'Unpaired shoulder segments')
    lanes = faces[travel]
    h = sample(vertices, lanes, axis[:, 1:3])
    max_err = np.max(abs(h-axis[:, 3]))
    check(max_err <= .002, f'Height differs from design by {max_err} m')
    cross = []
    cells = set()
    span = 0
    for line in (out/'Roads.txt').read_text().splitlines():
        fields = line.split()
        k, offset, count = map(int, fields[:3])
        start, end, length, width = map(float, fields[3:7])
        pts = axis[offset:offset+count]
        check(abs(pts[0,0]-start)+abs(pts[-1,0]-end)+abs(end-start-length)<1.e-8,'Station mismatch')
        lane_vertices = np.unique(faces[(info[:, 0]==k)&(roles==LANE)])
        s = addr[lane_vertices, 0]
        check(s.min()>=start-1.e-6 and s.max()<=end+1.e-6, 'Shared mouth mapped to wrong road')
        center = pts[2:-2, 1:3]
        delta = pts[2:-2, [5,4]]*[-.4*width, .4*width]
        cross.extend([center+delta, center-delta])
        span += count
    check(span==len(axis), 'Incomplete road list')
    offsets = np.vstack(cross)
    sample(vertices, lanes, offsets)
    west, north, _, _, size = np.loadtxt(out/'Grid.txt')
    for x, y in vertices[ids, :2]:
        cells.add((int((y+north)//size), int((x-west)//size)))
    print('Travel by cell', sorted(cells))
    print('Matched source top faces', matched, 'unchanged lip posts', len(lip_ids))
    print('Centerline probes', ns, 'worst mm', round(max_err*1000,5), 'offset probes', len(offsets))
    for row in (out/'Pads.txt').read_text().splitlines():
        road, x, y, z, tx, ty, radius = map(float, row.split())
        theta = np.linspace(0., 2*np.pi, 361)
        ring = np.column_stack((x+radius*.7*np.cos(theta), y+radius*.7*np.sin(theta)))
        supported = np.isin(roles,[LANE, SHOULDER, YARD])
        zs = sample(vertices, faces[supported], ring)
        print('Pad', int(road), 'turn diameter', round(1.4*radius,2), 'm, rise', round(np.ptp(zs),3))
    print('Verified connected regional geometry and material metadata')


if __name__=='__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('source', type=Path)
    p.add_argument('output', type=Path)
    args = p.parse_args()
    validate(woods.load_county(args.source.resolve()), args.output)
