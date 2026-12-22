"""Read-only adapter for the accepted QTROUT02/QTCELL02 engineering reference.

Only this adapter knows the Fire Tower origin, mesh classes, roadside rules
and regression landmarks. The builder works in the county frame throughout.
"""
from hashlib import sha256
import json
from pathlib import Path
import struct

import numpy as np
import shapely as sh


MANIFEST = 'df933e61a624c1941d59eaab923a1b15b032bb5c99cf5b755e22c764c3faffcb'
ORIGIN = np.array([2780.6248500271722, -100.18731929617513, 259.11385546259595])
AXES = np.array([1., -1., 1.])


def _verified(path, expected):
    try:
        data = path.read_bytes()
    except OSError as exc:
        raise ValueError(f'QT reference missing {path.name}. Supply the verified M2 A directory.') from exc
    if sha256(data).hexdigest() != expected:
        raise ValueError(f'QT reference changed in {path.name}. Restore the accepted M2 A directory.')
    return data


def _records(data, magic, fields):
    # FireTowerResident.h uses little-endian count-prefixed arrays.
    if data[:8] != magic:
        raise ValueError(f'Expected {magic.decode()} in the locked parent')
    pos = 8
    arrays = []
    for dtype, width in fields:
        count, = struct.unpack_from('<I', data, pos)
        pos += 4
        arr = np.frombuffer(data, dtype, count * width, pos)
        arrays.append(arr.reshape(count, width) if width > 1 else arr)
        pos += arr.nbytes
    if pos != len(data):
        raise ValueError('Unexpected QT reference layout. Check FireTowerResident.h.')
    return arrays


class Parent:
    """Survey station s increases from The Fork. XY is east/north in metres."""

    def __init__(self, folder, locked_xyz):
        root = Path(folder)
        meta = json.loads(_verified(root / 'manifest.json', MANIFEST))
        offsets, samples, _, left, right, _ = _records(
            _verified(root / 'QT.route', meta['route']['sha256']), b'QTROUT02',
            [('<f8', w) for w in (1, 6, 3, 1, 1, 1)])
        self.offsets = offsets
        self.route = samples[:, :4].copy()
        self.route[:, 1:] = ORIGIN + AXES * samples[:, 1:4]
        self.route.flags.writeable = False
        self.tangent = samples[:, 4:] * AXES[:2]
        locked = np.asarray(locked_xyz, dtype=float)
        xyz = self.route[:, 1:]
        if locked.shape != xyz.shape or not np.isfinite(locked).all():
            raise ValueError(f'locked_qt must match all {len(xyz)} surveyed XYZ samples from The Fork.')
        errors = np.max(np.abs(locked - xyz), axis=1)
        if errors.max() > 1e-8:
            i = errors.argmax()
            raise ValueError(f'locked_qt differs by {errors[i]:.8g} m at QT {self.route[i,0]:.3f} m. '
                             'Restore the locked LineStringZ in the supplied local grid.')
        self.line = sh.LineString(xyz[:, :2])
        self._arc = np.r_[0., np.cumsum(np.linalg.norm(np.diff(xyz[:, :2], axis=0), axis=1))]
        self.cut = ORIGIN[:2] + AXES[:2] * meta['cut_xy']
        self._load_faces(root, meta)
        self.structures = list(self._roadside(left, right))
        self._landmarks()
        deck, kinds = self.sample(xyz[:, :2])
        deck_error = float(np.max(np.abs(deck - xyz[:, 2])))
        if deck_error > 1e-7 or np.any(kinds != 1):
            raise ValueError('QT master lacks matching paved contact. Restore the accepted four cells.')
        self.checks = {
            'manifest_sha256': MANIFEST, 'route_sha256': meta['route']['sha256'],
            'cell_sha256': {k: v['sha256'] for k, v in meta['cells'].items()},
            'samples': len(samples), 'locked_max_error_m': float(errors.max()),
            'deck_max_error_m': deck_error, 'asphalt_samples': int(np.sum(kinds == 1)),
            'notch': [dict(index=i, station_m=float(samples[i, 0]), county_h_m=float(deck[i]),
                           local_z_m=float(samples[i, 3]), kind=int(kinds[i])) for i in (1951, 2639)],
            'structures': {k: sum(r['type'] == k for r in self.structures)
                           for k in ('rail', 'wall', 'tower')},
        }
        if self.checks['structures'] != dict(rail=21, wall=12, tower=1):
            raise ValueError('Unexpected parent roadside inventory. Check FireTowerRoadside.inl.')

    def at(self, s):
        """Interpolate survey station to east, north and elevation."""
        if np.any((np.asarray(s) < 0) | (np.asarray(s) > self.route[-1, 0])):
            raise ValueError('Station outside the QT survey')
        return np.stack([np.interp(s, self.route[:, 0], v) for v in self.route[:, 1:].T], axis=-1)

    def station(self, xy):
        # Polyline chord lengths differ from survey station increments on curves.
        arc = sh.line_locate_point(self.line, sh.points(np.asarray(xy, dtype=float)))
        return np.interp(arc, self._arc, self.route[:, 0])

    def _load_faces(self, root, meta):
        triangles, kinds, owners = [], [], []
        for owner, name in enumerate(('NW', 'NE', 'SW', 'SE')):
            data = _verified(root / (name + '.cell'), meta['cells'][name]['sha256'])
            vertices, faces, *_ = _records(data, b'QTCELL02', [
                ('<f8', 3), ('<u4', 4), ('<f8', 1), ('V16', 1), ('<u4', 1),
                ('<u4', 1), ('V80', 1)])
            triangles.append((ORIGIN + AXES * vertices)[faces[:, :3]])
            kinds.append(faces[:, 3].astype(np.int8))
            owners.append(np.full(len(faces), owner, dtype=np.int8))
        tri = np.concatenate(triangles)
        self._kind = np.concatenate(kinds)
        self._owner = np.concatenate(owners)
        low, high = tri[:, :, :2].min(axis=1) - 1e-7, tri[:, :, :2].max(axis=1) + 1e-7
        self._tree = sh.STRtree(sh.box(*low.T, *high.T))
        # Preserve the exact triangles and face order used by Mesh::Query.
        # Never interpolate a new Delaunay triangulation through a road edge.
        self._a = tri[:, 0]
        u, v = tri[:, 1] - self._a, tri[:, 2] - self._a
        normal = np.cross(u, v)
        self._slope = -normal[:, :2] / normal[:, 2:]
        self._b = v[:, [1, 0]] * [1, -1] / normal[:, 2:]
        self._c = u[:, [1, 0]] * [-1, 1] / normal[:, 2:]

    def _faces(self, points, strict):
        xy = np.asarray(points, dtype=float)
        if xy.shape[-1:] != (2,) or not np.isfinite(xy).all():
            raise ValueError('QT sample requires finite east and north coordinates in metres')
        result = np.full(xy.shape[:-1], -1, dtype=np.int64)
        flat = result.reshape(-1)
        for start in range(0, len(flat), 32768):
            batch = xy.reshape(-1, 2)[start:start+32768]
            p, f = self._tree.query(sh.points(batch))
            owner = (batch[:, 0] >= self.cut[0]).astype(np.int8) + 2 * (batch[:, 1] <= self.cut[1])
            d = batch[p] - self._a[f, :2]
            b = np.einsum('ij,ij->i', self._b[f], d)
            c = np.einsum('ij,ij->i', self._c[f], d)
            keep = ((self._owner[f] == owner[p]) & (b >= -1e-9) & (c >= -1e-9) & (b+c <= 1+1e-9))
            p, f = p[keep], f[keep]
            # Resolve shared edges exactly as Mesh::Query does, with asphalt
            # before gravel before other terrain, then lowest local face index.
            rank = np.array([2, 0, 1, 2])[self._kind[f]]
            order = np.lexsort((f, rank, p))
            i = order[np.diff(p[order], prepend=-1) != 0]
            flat[start + p[i]] = f[i]
        if strict and np.any(flat == -1):
            e, n = xy.reshape(-1, 2)[np.argmax(flat == -1)]
            raise ValueError(f'No QT surface at E {e:.3f} N {n:.3f} m. Check coverage and coordinate frame.')
        return xy, result

    def sample(self, xy, strict=True):
        """Return final height in m and raw kind (0 ground, 1 asphalt, 2 shoulder, 3 rock)."""
        xy, f = self._faces(xy, strict)
        a = self._a[f]
        h = a[..., 2] + np.sum(self._slope[f] * (xy - a[..., :2]), axis=-1)
        return np.where(f < 0, np.nan, h), np.where(f < 0, -1, self._kind[f])

    def slope(self, xy, strict=True):
        """Exact selected face gradient (dH/dE, dH/dN), dimensionless."""
        _, f = self._faces(xy, strict)
        return np.where((f < 0)[..., None], np.nan, self._slope[f])

    def _roadside(self, left, right):
        # FireTowerRoadside.inl uses signed relief at the 5.35 m seam.
        # Plan envelopes include the wall lip or rail posts and folds.
        s, e, n, h = self.route.T
        normal = self.tangent[:, [1, 0]] * [1, -1]
        for side, sign, seam in [('L', -1, left), ('R', 1, right)]:
            rise = seam - (h - ORIGIN[2]) + .03
            for kind, relief, start, trigger, offset in [
                    ('rail', -rise, 1.05, 2.40, 4.025), ('wall', rise, 1.85, 3.05, 4.40)]:
                use = relief >= start
                use[:22] = use[-22:] = False
                runs = np.flatnonzero(np.diff(use, prepend=False, append=False)).reshape(-1, 2)
                for a, b in runs:
                    if s[b-1]-s[a] < 14 or relief[a:b].max() < trigger:
                        continue
                    axis = self.route[a:b, 1:3] + sign * offset * normal[a:b]
                    yield dict(id=f'QT-{kind}-{side}-{a}', type=kind, side=side,
                               s0=float(s[a]), s1=float(s[b-1]),
                               geometry=sh.LineString(axis).buffer(.20))

    def _landmarks(self):
        # FireTowerScenery.inl places the 7 m catwalk north of the terminus.
        s, e, n, _ = self.route[-1]
        self.structures.append(dict(id='QT-tower', type='tower', side='summit',
                                    s0=float(s), s1=float(s),
                                    geometry=sh.box(e-3.5, n+21.5, e+3.5, n+28.5)))
        x, y, _ = self.at(1047.)
        self.vista = sh.union_all([
            sh.box(x-174., y-190., x+86., y+18.), sh.Point(e, n).buffer(74.),
            sh.Polygon([(e,n), (e-220.,n+92.4), (e-220.,n-92.4)])])
