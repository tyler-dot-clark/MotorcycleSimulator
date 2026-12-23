"""Independent spatial checks on the cooked corridor and its forest recipes.

Uses QGIS Python with Shapely, NumPy and SciPy. No generated files are changed.
These are layout and residency checks, not measures of rendered visibility.
"""
import argparse
import struct
import sys
from pathlib import Path

import numpy as np
import shapely
from scipy.spatial import cKDTree

sys.dont_write_bytecode = True
from woods import BASE, ROW, UNDER


def project(verts, faces, xy):
    """Check actual projected road polygons, independently of axis offsets."""
    points = shapely.points(xy)
    lookup = shapely.STRtree(points)
    z = np.full(len(xy), np.nan)
    for start in range(0, len(faces), 30000):
        block = faces[start:start+30000]
        tris = verts[block[:, :3]]
        i, j = lookup.query(shapely.polygons(tris[:, :, :2]), predicate='intersects')
        if np.isin(block[i, 3], [1, 2]).any():
            raise ValueError('Lane or shoulder contains roots')
        a, b, c = tris[i].transpose(1, 0, 2)
        n = np.cross(b-a, c-a)
        z[j] = a[:, 2] - np.sum(n[:, :2]*(xy[j]-a[:, :2]), axis=1)/n[:, 2]
    assert np.isfinite(z).all(), 'Ungrounded placements'
    print('On supported faces:', len(z), 'Lane and shoulder intrusions: 0')
    return z


def stream(axis, xy):
    """Drive the 125 m patch window both ways through every hairpin."""
    patches, counts = np.unique(np.floor(xy / 125.), axis=0, return_counts=True)
    live = np.zeros(len(patches), dtype=bool)
    last = np.array([np.inf, np.inf])
    added, released, peak = 0, 0, 0
    for p in np.vstack([axis, axis[::-1]]):
        delta = np.maximum(0., np.abs(p - (patches+.5)*125.)-62.5)
        distance2 = np.sum(delta**2, axis=1)
        if np.sum((last-p)**2) >= 64:
            needed = distance2 < np.where(live, 254., 205.)**2
            added += np.sum(counts[needed & ~live])
            released += np.sum(counts[~needed & live])
            last = p
            live = needed
            peak = max(peak, counts[live].sum())
        assert (distance2[~live] > (145*1.19)**2).all(), 'Unloaded visible patch'
    assert added-released == counts[live].sum()
    print('Detail patches:', len(patches), 'peak active:', peak, '/', len(xy),
          'round trip model additions:', added, 'releases:', released)


def side_views(axis, xy, z, rows):
    # Same 1.45 m eye height as the source Readout. Count intersecting plant
    # envelopes only. Ground occlusion and actual leaf transparency are omitted.
    eye = np.repeat(axis[::8, 1:4], 2, axis=0)
    eye[:, 2] += 1.45
    ray = np.repeat(axis[::8, [5, 4]] * [-1, 1], 2, axis=0)
    ray[::2] *= -1
    near = rows['distance'] <= 55
    pairs = cKDTree(eye[:, :2] + ray*22).sparse_distance_matrix(cKDTree(xy[near]), 28., output_type='coo_matrix')
    i, j = pairs.row, np.flatnonzero(near)[pairs.col]
    delta = xy[j] - eye[i, :2]
    side = np.maximum(4., np.minimum(40., np.sum(delta * ray[i], axis=1)))
    lateral2 = np.sum((delta - ray[i]*side[:, None])**2, axis=1)
    radius, h, tree = rows['radius'][j], rows['height'][j], rows['code'][j] < UNDER
    level = (eye[i, 2] - z[j]) / h
    hit = (lateral2/radius**2 + ((level-np.where(tree, .7, .5))/np.where(tree, .3, .5))**2) <= 1.
    hit |= tree & (level >= 0.) & (level < 1.) & (lateral2 <= np.clip(.01*h, .045, .42)**2)
    print('Side rays hitting nominal plant envelopes: %d/%d' % (len(np.unique(i[hit])), len(eye)))


def check(directory):
    with (directory / 'Surface.bin').open('rb') as f:
        magic, ns, nv, nf = struct.unpack('<8sIII', f.read(20))
        assert magic == b'SADDLE01'
        axis = np.fromfile(f, dtype='<f8', count=6*ns).reshape(-1, 6)
        vertices = np.fromfile(f, dtype='<f8', count=3*nv).reshape(-1, 3)
        faces = np.fromfile(f, dtype='<u4', count=4*nf).reshape(-1, 4)
    low, high = np.loadtxt(directory / 'Limits.txt').ravel()[:2]
    axis = axis[(axis[:, 0] >= low-1.e-6) & (axis[:, 0] <= high+1.e-6)]
    with (directory / 'Woods.bin').open('rb') as f:
        magic, count = struct.unpack('<8sI', f.read(12))
        rows = np.fromfile(f, dtype=ROW)
        assert magic == b'SGWOODS1' and len(rows) == count
    xy = np.column_stack([rows['x'], rows['y']]).astype('f8')
    z = project(vertices, faces, xy)
    side_views(axis, xy, z, rows)
    # All close tree sprays, shrubs and floor decorations. Collision and
    # the skyline representatives stay anchored throughout the experiment.
    detail = (rows['code'] > UNDER) | (rows['distance'] <= 45.)
    stream(axis[:, 1:3], xy[detail])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, default=BASE / 'Data')
    check(parser.parse_args().data)
