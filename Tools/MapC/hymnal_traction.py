"""Offline TR-07 material proposal. Requires the reviewed Woodland deck and E cuts.

Run test_hymnal_traction.py to compare it with accepted contact. Keep the
original winning face, plane, station, role and recovery authority. Only
select a tire material *after* the original support query has succeeded.
"""
import numpy as np
import shapely as sh

from region import check


def coverage(uv):
    """Reject holes and overlap separately, including cancelling area errors."""
    pieces = sh.polygons(uv)
    union = sh.union_all(pieces)
    parent = sh.Polygon([(0, 0), (1, 0), (0, 1)])
    difference = 2 * parent.symmetric_difference(union).area
    overlap = 2 * (sh.area(pieces).sum() - union.area)
    check(difference < 1.e-7 and overlap < 1.e-9, 'Incomplete or overlapping contact cuts')
    return difference, overlap


class Traction:
    def __init__(self, skin, tags):
        # Input is the hash-pinned E file checked by the test, never a new bake.
        cuts = np.fromfile(skin, [('face', '<u4'), ('finish', '<u4'), ('corners', '<f4', (3, 3))], offset=24)
        self.parent = cuts['face']
        self.material = cuts['finish']
        self.uv = cuts['corners'][:, :, :2].astype(float)
        self.original = tags[:, 2]
        check(np.all(self.parent[1:] >= self.parent[:-1]) and np.isin(self.material, [0, 2, 4]).all(),
              'Unexpected parent order or finish')
        self.fraction = np.linalg.det(self.uv[:, 1:] - self.uv[:, :1])
        check(self.fraction.min() > 0, 'Invalid winding')
        self.count = np.bincount(self.parent, minlength=len(tags))
        self.first = self.count.cumsum() - self.count
        # Even a full-face cut can have tiny B,C roundoff after the bake.
        parents = np.flatnonzero(self.count)
        defects = [coverage(self.uv[i:i+n]) for i, n in zip(self.first[parents], self.count[parents])]
        self.max_defect = np.max(defects, axis=0)

    def lookup(self, face, uv):
        """Classify accepted hits by original face and weights of corners B and C."""
        result = self.original[face].copy()
        count = self.count[face]
        one = count == 1
        result[one] = self.material[self.first[face[one]]]
        multi = np.flatnonzero(count > 1)
        if not len(multi):
            return result
        # Expand only the hits on split parents. A shared cut goes to the
        # firmer material, consistent with MapCIndex and FireTowerMesh.
        sizes = count[multi]
        starts = sizes.cumsum() - sizes
        owner = np.repeat(multi, sizes)
        piece = np.arange(len(owner)) + np.repeat(self.first[face[multi]] - starts, sizes)
        tri = self.uv[piece]
        point = uv[owner]
        edge = np.roll(tri, -1, axis=1) - tri
        dx, dy = (point[:, None] - tri).transpose(2, 0, 1)
        cross = edge[:, :, 0]*dy - edge[:, :, 1]*dx
        # Match FireTowerMesh::Query's relative area tolerance. Expanding
        # each half-plane by a fixed distance overextends acute slivers.
        inside = (cross >= -1.e-9*self.fraction[piece, None]).all(1)
        best = np.maximum.reduceat(np.where(inside, self.material[piece].astype(int), -1), starts)
        # Float32 B+C may undershoot 1 at the parent rim. Only within
        # roundoff, take the nearest cut on this same face. Never bridge
        # a genuine missing region or acquire a neighbouring road.
        missing = best < 0
        if missing.any():
            candidates = np.repeat(missing, sizes)
            dist = sh.distance(sh.points(point[candidates]), sh.polygons(tri[candidates]))
            offsets = sizes[missing].cumsum() - sizes[missing]
            nearest = np.minimum.reduceat(dist, offsets)
            check(nearest.max() < 6.e-8, 'Unsupported point inside a split parent')
            tied = dist <= np.repeat(nearest, sizes[missing]) + 1.e-12
            best[missing] = np.maximum.reduceat(np.where(tied, self.material[piece[candidates]], 0), offsets)
        result[multi] = best
        return result
