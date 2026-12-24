"""Offline acceptance for the Hymnal render-only trial. Use the same arguments as road_skin.py."""
import argparse
from pathlib import Path
import struct

import numpy as np
import shapely as sh

import hymnal
import road_skin as skin
from region import check


def exercise():
    # One tilted parent triangle split by two simultaneous material boundaries.
    # Vertex heights derived from weights must still lie in its original plane.
    xy = np.array([[[0., 0.], [3., 0.], [0., 3.]]])
    cuts = skin.cuts(xy, np.array([15]), sh.box(-1., -1., 1., 4.), sh.box(-1., -1., 1.5, 4.))
    check(set(cuts['finish']) == {0, 2, 4}, 'Lost transition')
    uv = cuts['corners'][:, :, :2].astype(float)
    heights = np.dstack([1.-uv.sum(2), uv]) @ [4., 7., 10.]
    check(np.max(abs(heights-4.-3.*uv[:, :, 0]-6.*uv[:, :, 1])) < 1.e-6, 'Raised surface')
    # Rotate the flared tie and move its terminal head off the surveyed axis.
    for angle in [0., 1.3, -2.52]:
        direction = np.array([np.cos(angle), np.sin(angle)])
        p = np.array([193., -19.])
        normal = direction[::-1]*[-1, 1]
        path = p+np.arange(31)[:, None]*direction
        center = path[-1]+4.*normal
        disk = sh.Point(center).buffer(7.)
        result, ribbon = skin.outline(path, 2., p, direction, 3., 5., 6., disk)
        check(disk.difference(result).area < 1.e-9 and result.contains(sh.Point(p+2.*direction+4.*normal))
              and not ribbon.contains(sh.Point(p+12.*direction+3.*normal)), 'Rotated seal')


def verify(package, deck, out):
    before = {path: hymnal.digest(path) for path in deck.iterdir() if path.is_file()}
    check(before[deck/'Surface.bin'] == '6c2c57a8ba167c1e06fee9ce89f4000c2a76af9d0da72b2e04020fac45212132',
          'Requires accepted Edges')
    original = out.read_bytes()
    check(original == skin.bake(package, deck), 'Road skin replay drift')
    check(all(hymnal.digest(path) == value for path, value in before.items()), 'Changed source')
    _, xyz, faces, tags = skin.read(deck)
    count, = struct.unpack_from('<I', original, 16)
    rows = np.frombuffer(original, [('face','<u4'), ('finish','<u4'), ('corners','<f4',(3,3))], offset=24)
    check(len(rows) == count and not np.any(tags[rows['face'],2] == 5), 'Curb or count drift')
    uv = rows['corners'][:, :, :2].astype(float)
    tri = xyz[faces[rows['face']]]
    points = tri[:, :1]+uv@(tri[:, 1:]-tri[:, :1])
    n = np.cross(tri[:, 1]-tri[:, 0], tri[:, 2]-tri[:, 0])
    n /= np.linalg.norm(n, axis=1, keepdims=True)
    error = np.max(abs(((points-tri[:, :1])*n[:, None]).sum(2)))
    check(error < 1.e-7 and np.min(np.linalg.det(uv[:, 1:]-uv[:, :1])) > 0., 'Surface drift')
    # Check the union separately from signed areas. Gaps and overlapping
    # fragments of equal area on the same parent would evade an area sum.
    parents, first, counts = np.unique(rows['face'], return_index=True, return_counts=True)
    ref = sh.Polygon([(0., 0.), (1., 0.), (0., 1.)])
    lost = max(sh.area(ref.symmetric_difference(sh.union_all(sh.polygons(uv[i:i+k]))))
               for i, k in zip(first, counts) if k > 1)
    check(lost < 1.e-5, 'Incomplete visual union')
    print('replay identical, protected files', len(before), 'faces', len(parents),
          'peak plane error m', error, 'worst parent symmetric difference fraction', 2.*lost)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('package', 'deck', 'out'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    exercise()
    verify(args.package, args.deck, args.out)
