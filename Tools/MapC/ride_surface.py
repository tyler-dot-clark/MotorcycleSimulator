"""Check any constant-crown Map C lane directly on its exported triangles.

Example (independent of the Hymnal junction fixtures):
    python-qgis-ltr.bat -B Tools/MapC/ride_surface.py Saved/Land03/Edges --segment TR-07 --start 24 --end 527 --crossfall .016 --material 4

Use local metres, fractional crossfall and positive offsets to the right in
the exported east/south frame. Exclude intentional tapers and junctions.
The default error limits belong to this study, not a ride comfort standard.
"""
import argparse
from dataclasses import dataclass
from functools import cached_property
from pathlib import Path
import struct

import numpy as np
import shapely as sh

from region import address, check


@dataclass(frozen=True)
class CrownTest:
    start: float
    end: float
    crossfall: float
    material: int
    offsets: tuple
    wheelbase: float = 1.4
    crossing: float = 1.25
    period: float = 24.


def frame(axis, station):
    row = np.column_stack([np.interp(station, axis[:, 0], col) for col in axis[:, 1:].T])
    tangent = row[:, 3:]
    tangent /= np.linalg.norm(tangent, axis=1)[:, None]
    return row[:, :2], tangent, tangent[:, ::-1]*[-1, 1]


class Surface:
    def __init__(self, path, segment):
        keys = [row.split() for row in (path/'SegmentKeys.txt').read_text().splitlines()]
        slot, = [int(k) for k, _, name in keys if name == 'segment:'+segment]
        roads = [row.split() for row in (path/'Roads.txt').read_text().splitlines()]
        road, = [row for row in roads if int(row[0]) == slot]
        index, count = map(int, road[1:3])
        self.slot, self.width = slot, float(road[6])
        with (path/'Surface.bin').open('rb') as src:
            magic, n, nv, nt = struct.unpack('<8sIII', src.read(20))
            check(magic == b'SADDLE01' and index >= 0 and count >= 2 and index+count <= n, 'Invalid Map C lane')
            self.axis = np.fromfile(src, '<f8', n*6).reshape(n, 6)
            self.xyz = np.fromfile(src, '<f8', nv*3).reshape(nv, 3)
            records = np.fromfile(src, '<u4', nt*4).reshape(nt, 4)
            check(not src.read(1), 'Unexpected trailing data')
        self.tags = np.fromfile(path/'FaceInfo.bin', '<u4').reshape(nt, 4)
        check(np.isfinite(self.xyz).all() and np.isfinite(self.axis).all(), 'Nonfinite data')
        check(records[:, :3].max() < nv, 'Bad vertex reference')
        check(np.array_equal(records[:, 3], np.array([0, 1, 2, 3, 4, 1, 2])[self.tags[:, 3]]),
              'Surface kind and face role disagree')
        self.tri = self.xyz[records[:, :3]]
        self.normal = np.cross(self.tri[:, 1]-self.tri[:, 0], self.tri[:, 2]-self.tri[:, 0])
        check(self.normal[:, 2].min() > 0, 'Degenerate or inverted triangle')
        self.lane = self.axis[index:index+count].copy()
        check(np.all(np.diff(self.lane[:, 0]) > 0) and self.width > 0 and
              np.all(np.linalg.norm(np.diff(self.lane[:, 1:3], axis=0), axis=1) > 0), 'Invalid axis')
        self.lane[:, 0] -= self.lane[0, 0]

    @cached_property
    def index(self):
        return sh.STRtree(sh.polygons(self.tri[:, :, :2]))

    def sample(self, xy):
        # Query the exported triangles including the unsealed ground. Never retriangulate.
        i, face = self.index.query(sh.points(xy), predicate='intersects')
        check(len(np.unique(i)) == len(xy), 'Lost support')
        origin = self.tri[face, 0]
        n = self.normal[face]
        z = origin[:, 2] - ((xy[i]-origin[:, :2])*n[:, :2]).sum(1)/n[:, 2]
        height, owner = np.empty(len(xy)), np.empty(len(xy), int)
        height[i], owner[i] = z, face
        check(np.max(abs(z-height[i])) < 1.e-7, 'Conflicting heights on a shared edge')
        return height, self.tags[owner]


def profile(mesh, xy, spec):
    z, tags = mesh.sample(xy)
    check((tags == (mesh.slot, 0, spec.material, 1)).all(), 'Missing public seal')
    s, d = address(mesh.lane, xy).T
    ref = np.interp(s, mesh.lane[:, 0], mesh.lane[:, 3])-spec.crossfall*abs(d)
    return np.array([z, ref])


def interior(mesh, errors, spec):
    half = spec.wheelbase/2
    check(0 < half < spec.start < spec.end < mesh.lane[-1, 0]-half and
          spec.end-spec.start > .1 and 0 <= spec.crossfall < 1 and spec.period > 0 and
          0 < spec.crossing < mesh.width and all(abs(d) < mesh.width for d in spec.offsets),
          'Check lane width, station limits, crossing and tire span')
    # On each axis chord, the residual is linear up to the next triangle edge.
    # Include all such breakpoints so even a gap shorter than the sweep is tested.
    line = sh.LineString(mesh.lane[:, 1:3])
    faces = mesh.index.query(line, predicate='intersects')
    cuts = sh.get_coordinates(sh.intersection(mesh.index.geometries[faces], line))
    stations = address(mesh.lane, cuts)[:, 0]
    bounds = frame(mesh.lane, [spec.start, spec.end])[0]
    q = np.vstack((bounds, cuts[(stations >= spec.start) & (stations <= spec.end)]))
    actual, target = profile(mesh, q, spec)
    peak = abs(actual-target).max()*1000
    print(f'{len(q)} axis break samples, peak {peak:.5f} mm')
    if peak > .001:  # a fitted ridge should follow every survey chord
        errors.append('axis break residual')
    s = np.linspace(spec.start, spec.end, 1+int(np.ceil((spec.end-spec.start)/.02)))
    xy, tangent, right = frame(mesh.lane, s)
    print('Line    peak/p95 abs mm    peak/p95 abs chord deg    peak span residual mm')
    for offset in (*spec.offsets, 'cross'):
        if offset == 'cross':
            phase = 2*np.pi*(s-spec.start)/spec.period
            q = xy+right*np.sin(phase[:, None])*spec.crossing
            forward = np.gradient(q, axis=0)
            forward /= np.linalg.norm(forward, axis=1)[:, None]
        else:
            q, forward = xy+offset*right, tangent
        actual, target = profile(mesh, q, spec)
        rise = profile(mesh, q+half*forward, spec)-profile(mesh, q-half*forward, spec)
        pitch = np.degrees(np.arctan2(rise, spec.wheelbase))
        peak, p95 = np.percentile(abs(actual-target)*1000, [100, 95])
        angle, typical = np.percentile(abs(pitch[0]-pitch[1]), [100, 95])
        span = abs(rise[0]-rise[1]).max()*1000
        label = offset if isinstance(offset, str) else f'{offset:g}'
        print(f'{label:6} {peak:8.4f} {p95:7.4f} {angle:11.6f} {typical:10.6f} {span:10.4f}')
        if peak > .5 or p95 > .1 or angle > .025 or typical > .005 or span > .60:
            errors.append('profile '+str(offset))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('--segment', required=True)
    for flag in ('start', 'end', 'crossfall'):
        parser.add_argument('--'+flag, type=float, required=True)
    parser.add_argument('--material', type=int, required=True)
    parser.add_argument('--wheelbase', type=float, default=1.4)
    parser.add_argument('--offsets', type=float, nargs='+', help='Positive track distances, mirrored automatically')
    args = parser.parse_args()
    surface = Surface(args.data, args.segment)
    offsets = args.offsets or [surface.width*f for f in (.06, .12, .25, .5, .75, .94)]
    spec = CrownTest(args.start, args.end, args.crossfall, args.material,
                     (0., *offsets, *(-d for d in offsets)), args.wheelbase, surface.width*.5)
    errors = []
    interior(surface, errors, spec)
    if errors:
        raise SystemExit('Failed: '+', '.join(errors))
