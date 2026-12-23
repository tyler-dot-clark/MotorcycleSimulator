"""Read-back acceptance checks for the FC-0079 development corridor (offline)."""
import argparse
import json
from pathlib import Path
import struct
import sys

import numpy as np
from scipy.spatial import cKDTree


def check(ok, detail):
    if not ok:
        raise ValueError(detail)


def read_surface(folder):
    with (folder/'Surface.bin').open('rb') as f:
        magic, ns, nv, nf = struct.unpack('<8sIII', f.read(20))
        check(magic == b'SADDLE01', 'Wrong cache version')
        axis = np.fromfile(f, '<f8', ns*6).reshape(ns, 6)
        xyz = np.fromfile(f, '<f8', nv*3).reshape(nv, 3)
        faces = np.fromfile(f, '<u4', nf*4).reshape(nf, 4)
        check(not f.read(1) and faces[:, :3].max() < nv and faces[:, 3].max() <= 4, 'Invalid indices')
    addr = np.fromfile(folder/'Address.bin', '<f8').reshape(nv, 2)
    return axis, xyz, faces, addr


def check_sources(c, axis, xyz, faces, addr, first, last):
    # Reconstruct each lane triangle's *global* indices from baked XYZ, independent
    # of the importer's vertex selection and renumbering.
    raw, triangles, global_ids = c.part_geometry('FC-0079')
    lane = faces[faces[:, 3] == 1][:, [0, 2, 1]]
    ids = np.unique(lane)
    enu = xyz*[1, -1, 1]
    distance, local = cKDTree(raw).query(enu[ids])
    check(distance.max() == 0, 'Gravel vertex differs from source')
    recovered = local[np.searchsorted(ids, lane)]
    check(np.array_equal(recovered, triangles[np.isin(triangles, local).all(axis=1)]), 'Retriangulated lane')
    idx, rows, *_ = c.apron()
    expected = rows[np.isin(idx, global_ids[local])].reshape(-1, 3)
    actual = enu[np.unique(faces[np.isin(faces[:, 3], [2, 3]), :3])]
    check(len(actual) == len(expected) == (last-first+1)*12 and cKDTree(actual).query(expected)[0].max() == 0,
          'Verge or apron differs from the supplied profile')
    by_station = ids[np.lexsort((addr[ids, 1], addr[ids, 0]))].reshape(-1, 3)
    check(np.array_equal(xyz[by_station[:, 1]], axis[first:last+1, 1:4]), 'Axis differs from gravel')
    check(np.max(np.abs(addr[by_station, 1]-[-2.1, 0., 2.1])) < 1.e-8, 'Incorrect lateral coordinates')
    check(np.all(addr[by_station, 0] == axis[first:last+1, 0, None]), 'Station mismatch')
    check(len(lane) == (last-first)*4, 'Incomplete strip')


def check_seams(xyz, faces, intervals):
    # Evaluate both adjacent planes on each welded edge. Tests the exported
    # geometry in double precision, not Unreal's runtime sampling or suspension.
    p = xyz[faces[:, :3]]
    normals = np.cross(p[:, 1]-p[:, 0], p[:, 2]-p[:, 0])
    check(np.all(normals[:, 2] > 0), 'Folded triangle')
    check(abs(normals[:, 2].sum()/2-np.prod(np.ptp(xyz[:, :2], axis=0))) < 1.e-5, 'Coverage error')
    grade = -normals[:, :2]/normals[:, 2, None]
    normals /= np.linalg.norm(normals, axis=1)[:, None]
    edges = np.vstack((faces[:, :2], faces[:, 1:3], faces[:, [2, 0]]))
    keys = (edges[:, 0].astype(np.int64) << 32) + edges[:, 1]
    reverse = (edges[:, 1].astype(np.int64) << 32) + edges[:, 0]
    order = np.argsort(keys)
    check(np.all(np.diff(keys[order]) > 0), 'Non-manifold directed edge')
    neighbor = order[np.searchsorted(keys[order], reverse).clip(max=len(order)-1)]
    paired = keys[neighbor] == reverse
    border = xyz[edges[~paired], :2]
    outside = ((border == xyz[:, :2].min(axis=0)).all(axis=1) |
               (border == xyz[:, :2].max(axis=0)).all(axis=1))
    check(outside.any(axis=1).all(), 'Unpaired interior edge')
    kinds = np.tile(faces[:, 3], 3)
    report = {}
    for label, a, b in [('gravel_earth', 1, [2]), ('lip_apron', 2, [3]), ('bank', 3, [0, 4])]:
        ix = np.flatnonzero(paired & (kinds == a) & np.isin(kinds[neighbor], b))
        check(len(ix) == 2*intervals+(16 if a == 3 else 0), 'Missing '+label+' edges')
        left, right = ix % len(faces), neighbor[ix] % len(faces)
        angles = np.degrees(np.arccos(np.sum(normals[left]*normals[right], axis=1).clip(-1, 1)))
        ends = xyz[edges[ix], :2]
        peak = 0.
        for t in (.17, .51, .86):
            q = ends[:, 0]*(1-t)+ends[:, 1]*t
            def height(ids):
                return p[ids, 0, 2]+np.sum((q-p[ids, 0, :2])*grade[ids], axis=1)
            peak = max(peak, np.max(np.abs(height(left)-height(right)))*1000.)
        check(peak < 2., label+' height gap above tolerance')
        report[label] = dict(edges=len(ix), peak_gap_mm=peak, max_normal_degrees=angles.max())
    report['max_gravel_gradient_pct'] = 100*np.linalg.norm(grade[faces[:, 3] == 1], axis=1).max()
    return report


def check_visits(axis, folder):
    spans = [line.split() for line in (folder/'Visits.txt').read_text().splitlines()]
    starts = [float(row[1]) for row in spans]
    stops = [float(row[2]) for row in spans]
    check(starts[1:] == stops[:-1], 'Missing visit')
    selection = [i for i in range(len(spans)) if starts[i] < 5000 and stops[i] > 2400]
    test = [spans[i] for i in selection]
    check([row[0] for row in test] == ['19_13', '19_14', '19_13', '19_14'], 'Hairpin visits lost')
    crossings = [float(row[1]) for row in test[1:]]
    check(np.max(np.abs(np.interp(crossings, axis[:, 0], axis[:, 1])-2000)) < 1.e-7, 'Crossing position')
    return crossings


def radius(axis, step):
    xy = axis[:, 1:3]
    i = np.argmin(abs(axis[:, 0]-3206))
    a, b = xy[i-step]-xy[i], xy[i+step]-xy[i]
    return np.linalg.norm(a)*np.linalg.norm(b)*np.linalg.norm(a-b)/(2*abs(a[0]*b[1]-a[1]*b[0]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    sys.path.insert(0, str(args.source/'Build'))
    import county as c

    axis, xyz, faces, addr = read_surface(args.output)
    limits = np.loadtxt(args.output/'Limits.txt')
    check(len(limits) == 4 and limits[0] < limits[2] < limits[3] < limits[1], 'Invalid ride window')
    limits = limits[:2]
    west, north, cols, rows, step = np.loadtxt(args.output/'Grid.txt', dtype=int)
    check(cols*rows == len(c.cells) and step == 1000, 'Grid dimensions')
    for cell in c.cells.values():
        r, col = c.indices(cell['key'])
        check((int(cell['west_m']), int(cell['north_m'])) == (west+col*step, north-r*step), 'Grid origin')
    first, last = np.searchsorted(axis[:, 0], limits)
    check(np.array_equal(limits, axis[[first, last], 0]), 'Caps between stations')
    check(first <= 2400 and last >= 5001, 'Priority section missing')
    check_sources(c, axis, xyz, faces, addr, first, last)
    report = check_seams(xyz, faces, last-first)
    report['priority_crossings_m'] = check_visits(axis, args.output)
    report['R03_radius_m_1m_5m'] = [radius(axis, 1), radius(axis, 5)]
    check(np.allclose(report['R03_radius_m_1m_5m'], [7.13, 15.46], atol=.01), 'R03 unexpectedly changed')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
