"""Bake a bounded forest corridor from Map C. Requires QGIS Python, NumPy and SciPy.

Positions are rooted on the actual triangle mesh at scene construction. Data
here is in metres, east/south and clockwise yaw, grouped by 125 m patch. The
source's 1 km grid is only a storage boundary. No randomness depends on the
order a rider visits cells, or on how many road intervals were selected.
"""
import argparse
import hashlib
import importlib.util
from pathlib import Path
import struct

import numpy as np
from scipy.spatial import cKDTree

BASE = Path(__file__).resolve().parents[2] / 'Saved/SaddleGap01'
ROW = np.dtype([('x', '<f4'), ('y', '<f4'), ('height', '<f4'), ('radius', '<f4'),
                ('yaw', '<f4'), ('distance', '<f4'), ('code', 'u1'), ('stand', 'u1'),
                ('variant', 'u1'), ('patch', 'u1')])
UNDER = 32


def load_county(root):
    spec = importlib.util.spec_from_file_location('county', root / 'Build/county.py')
    source = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(source)
    return source


def road_axis(source, route, directory):
    db = source.ogr.Open(str(source.WORLD / 'Roads.gpkg'))
    line = next(f for f in db.GetLayerByName('graded_lines') if f['road_id'] == route)
    with (directory / 'Surface.bin').open('rb') as f:
        magic, ns, nv, nf = struct.unpack('<8sIII', f.read(20))
        if magic != b'SADDLE01' or ns != line.geometry().GetPointCount():
            raise ValueError('Rebake the selected road before baking its forest')
        full = np.fromfile(f, dtype='<f8', count=6*ns).reshape(-1, 6)
    low, high = np.loadtxt(directory / 'Limits.txt').ravel()[:2]
    bounded = full[(full[:, 0] >= low - 1.e-6) & (full[:, 0] <= high + 1.e-6)]
    if len(bounded) < 2 or not np.allclose(bounded[[0, -1], 0], [low, high]):
        raise ValueError('Bad road interval')
    return bounded[:, 1:3], line['width_m'] / 2 + line['margin_m']


def bake_cell(source, ground, key, axis, shoulder, backdrop):
    cell = source.cells[key]
    corner = np.array([int(cell['west_m']), -int(cell['north_m'])])
    if axis.query(corner + 500.)[0] > backdrop + 708:
        return
    samples = ground.cell(key)
    bands = ground.stand(key)
    rng = np.random.default_rng([7301, *source.indices(key)])
    for layer in ('Canopy', 'Understory', 'Fill', 'Verge'):
        tree = layer == 'Canopy'
        if layer == 'Verge':
            # The source leaves a clear strip on either side of the lane.
            # Dress just this construction scar, leaving the shoulder bare.
            near = axis.data[np.all(np.abs(axis.data-corner-500) <= 508, axis=1)]
            if len(near) < 2:
                continue
            normals = np.gradient(near, axis=0)[:, ::-1] * (1, -1)
            directions = normals / np.maximum(.01, np.linalg.norm(normals, axis=1)[:, None])
            offsets = rng.uniform(shoulder + .44, shoulder + 4.1, size=(len(near), 4))
            xy = (near[:, None, :] + directions[:, None, :] *
                  (offsets * [-1., -1., 1., 1.])[:, :, None]).reshape(-1, 2)
            xy = xy[np.all((xy >= corner) & (xy < corner+1000.), axis=1)]
        elif layer != 'Fill':
            xyz, kind, h, r, yaw = source.placements(key, samples, layer)
            xy = xyz[:, :2] * (1, -1)
        else:
            # One inexpensive cohort candidate per stand sample beyond the
            # author's dense 50 m band. Respect open fields and view breaks.
            xy = corner + (np.indices((200, 200)).reshape(2, -1).T + rng.random((40000, 2))) * 5
        uv = xy - corner
        col, row = (uv / 5).astype(int).T
        stand, brush, floor, rock, wood = bands[:, row, col]
        d = axis.query(xy)[0]
        if layer == 'Verge':
            r = rng.uniform(.25, .76, len(d))
            kind = np.where(np.isin(stand, [4, 7]), 1, 18)
            kind[rng.random(len(d)) < .12 + wood/950.] = 21
            kind[rng.random(len(d)) < rock/1300.] = 16
            h = r * np.where(kind == 21, .08, rng.uniform(.25, .58, len(d)))
            yaw = rng.random(len(d))*360.
            keep = ((d > shoulder+r+.1) & (rng.random(len(d)) < .39+floor/420.)
                    & ~np.isin(stand, [15, 16, 17, 20, 21]))
        elif layer == 'Fill':
            kind = np.where(np.isin(stand, [4, 7]), 6, 7)
            h, r = rng.uniform(1., 2.8, len(d)), rng.uniform(1., 2., len(d))
            yaw = rng.random(len(d))*360.
            keep = ((d > 51) & (d < 94) & (rng.random(len(d)) < brush/255.)
                    & np.isin(stand, [2, 3, 4, 5, 6, 7, 9, 12, 13, 18]))
        elif tree:
            # Retain every near-field root. In the distance each proxy
            # represents several overlapping crowns, without moving the stem.
            weight = np.interp(d, [100., 230., 500., 1150.], [1., .42, .14, .067])
            keep = (d < backdrop) & (rng.random(len(d)) < weight) & (d > shoulder + .55)
            r /= np.sqrt(weight)
        else:
            # Allow verge tufts close to the edge. Reserve clearance for the
            # full footprint of woody plants at hairpins, including both arms.
            clearance = np.where(np.isin(kind, [1, 11, 12, 18, 21, 23]), r*.60, r)
            keep = (d < 51.) & (d > shoulder + clearance + .08)
        result = np.empty(np.count_nonzero(keep), dtype=ROW)
        result['x'], result['y'] = xy[keep].T
        result['height'], result['radius'] = h[keep], r[keep]
        result['yaw'], result['distance'] = yaw[keep], d[keep]
        result['code'] = kind[keep] + (0 if tree else UNDER)
        result['stand'] = stand[keep]
        result['variant'] = rng.integers(0, 256, len(d), dtype='u1')[keep]
        u, v = (uv[keep] / 125).astype(int).T
        result['patch'] = 8*v + u
        yield result


def audit(rows, axis, shoulder):
    coords = np.column_stack((rows['x'], rows['y']))
    tree = rows['code'] < UNDER
    d = rows['distance']
    assert np.all(np.isfinite(coords)) and np.all(d > shoulder)
    assert np.all((rows['height'] > 0) & (rows['radius'] > 0))
    assert np.all((rows['stand'] >= 1) & (rows['stand'] <= 22))
    assert np.all(np.isin(rows['code'], [*range(1, 13), *range(UNDER+1, UNDER+24)]))
    assert np.all(np.abs(cKDTree(axis).query(coords)[0] - d) < .002)
    # Same 10–40 m disk coverage measure as Reports/Readout.md.
    v = np.gradient(axis, axis=0)[::4]
    n = v[:, ::-1] * (-1., 1.) / np.linalg.norm(v, axis=1)[:, None]
    probes = (axis[::4, None, :] + n[:, None, :] * np.r_[-40:-9:3, 10:41:3][None, :, None]).reshape(-1, 2)
    local = tree & (d <= 60.)
    radius = rows['radius'][local]
    pairs = cKDTree(probes).sparse_distance_matrix(cKDTree(coords[local]), radius.max(), output_type='coo_matrix')
    covered = np.unique(pairs.row[pairs.data <= radius[pairs.col]])
    print('Crown disk coverage %.2f%% (%d/%d probes)' % (100*len(covered)/len(probes), len(covered), len(probes)))
    print('Trees <=40 m, <=100 m, proxies >100 m:', (tree & (d <= 40)).sum(),
          (tree & (d <= 100)).sum(), (tree & (d > 100)).sum())
    print('Understory <=51 m, infill:', (~tree & (d <= 51)).sum(), (~tree & (d > 51)).sum())


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source', type=Path, default=BASE / 'Flint County')
    p.add_argument('--data', type=Path, default=BASE / 'Data')
    p.add_argument('--backdrop', type=float, default=1300.)
    p.add_argument('--verify', action='store_true', help='Rebuild in memory and compare without modifying the cache.')
    args = p.parse_args()
    source = load_county(args.source.resolve())
    route = (args.data / 'Route.txt').read_text(encoding='utf-8-sig').splitlines()[0]
    axis, shoulder = road_axis(source, route, args.data)
    index, ground = cKDTree(axis), source.Ground()
    cells = []
    for key in sorted(source.cells):
        records = list(bake_cell(source, ground, key, index, shoulder, args.backdrop))
        if records:
            cells.append(np.sort(np.concatenate(records), order=['patch', 'code']))
    rows = np.concatenate(cells)
    audit(rows, axis, shoulder)
    data = struct.pack('<8sI', b'SGWOODS1', len(rows)) + rows.tobytes()
    target = args.data / 'Woods.bin'
    if args.verify:
        if target.read_bytes() != data:
            raise ValueError('Existing forest does not match this bake')
        print('Reproduced Woods.bin byte for byte')
    else:
        target.write_bytes(data)
    print(len(rows), 'placements. SHA256', hashlib.sha256(data).hexdigest())


if __name__ == '__main__':
    main()
