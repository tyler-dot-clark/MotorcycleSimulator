"""Read-only geometry regression for an active MapC03 export against the H5 survey.

    python-qgis-ltr.bat -B Tools/MapC/test_ride_quality.py Saved/Land02/H5 Saved/Land03/Edges

Use H5 as both arguments for the negative control. All limits are local to this
R2 study. This checks exported geometry in metres east/south/up only.
"""
import argparse
from pathlib import Path

import numpy as np

from region import address, check
from ride_surface import CrownTest, Surface as MapSurface, frame, interior


SEAL = (3, 0, 4, 1)
SHOULDER = (3, 0, 2, 2)
PRIVATE = (0, 0, 2, 2)
TURN = np.array([-2495.25, 11560.82])
HALF_SPAN = .70
# R2 tie stations and side (+right outbound), independent of the candidate fit.
MOUTHS = [('HY1', 121.95709, -1), ('HY2', 213.84292, 1), ('HY3', 298.64128, 1),
          ('HY4', 445.71815, 1), ('farm', 509.82750, -1)]


class Surface(MapSurface):
    def __init__(self, path):
        super().__init__(path, 'TR-07')
        check(self.slot == 3 and self.width == 2.65 and len(self.axis) == 1150 and
              len(self.lane) == 555, 'Expected the H5 survey')


def distant(path, mesh):
    # Indices can change when replacing a row. Compare physical triangles and
    # their attached data, in stable order, everywhere outside the study cell.
    xy = mesh.tri[:, :, :2].mean(1)
    cell = np.floor((xy+12000)/1000).astype(int) @ [1, 100]
    away = cell != 2309
    faces = np.fromfile(path/'Surface.bin', '<u4',
                        offset=20+48*len(mesh.axis)+24*len(mesh.xyz)).reshape(-1, 4)[away, :3]
    addr = np.fromfile(path/'Address.bin', '<f8').reshape(len(mesh.xyz), 2)
    cover = np.fromfile(path/'Cover.bin', 'u1').reshape(len(mesh.xyz))
    rows = np.column_stack((mesh.tri[away].reshape(-1, 9), mesh.tags[away],
                            addr[faces].reshape(-1, 6), cover[faces]))
    return rows[np.lexsort(rows.T[::-1])]


def geometry(mesh, original):
    check(np.array_equal(mesh.axis, original.axis), 'Axis, grades or stationing changed')
    # The first 2,372 faces are the original Bellflower strip, including
    # the 52 retagged T faces. Later patch faces belong to the new mouth.
    host = slice(0, 2372)
    check(np.all(original.tags[host, 2] == 4), 'Expected H5 chip seal')
    check(np.array_equal(mesh.tri[host], original.tri[host]) and
          np.array_equal(mesh.tags[host], original.tags[host]), 'Bellflower pavement changed')
    xy = mesh.tri[:, :, :2]
    centers = xy.mean(1)
    edges = np.linalg.norm(xy-np.roll(xy, 1, axis=1), axis=2)
    area = mesh.normal[:, 2]/2
    aspect = edges.max(1)**2/(2*area)  # longest edge / shortest altitude
    # H5 has a 1.861 mm edge and reaches aspect 211.2. Check the ends
    # separately so that old outlier cannot mask new slivers at either end.
    for name, mask, limit in [
            ('all', slice(None), 212),
            ('T', np.linalg.norm(centers-mesh.lane[0, 1:3], axis=1) < 24, 25),
            ('bulb', np.linalg.norm(centers-TURN, axis=1) < 30, 55)]:
        print(f'{name}: {len(area[mask])} triangles, min {area[mask].min():.7f} m2, '
              f'min edge {edges[mask].min()*1000:.3f} mm, max aspect {aspect[mask].max():.2f}')
        check(area[mask].min() > .00010 and edges[mask].min() > .0018 and
              aspect[mask].max() < limit, name+' triangle quality')


def ends(mesh):
    # Outside the simple crown. Follow both host turns, flared entries and a
    # full 4.5 m semicircle, with a tangent wheel pair at every sample.
    lane = mesh.lane
    paths = {'T': [], 'bulb': []}
    for side, host in [(-1, mesh.axis[:246]), (1, mesh.axis[246:595])]:
        for sign in [-1, 1]:
            xy, _, right = frame(host, host[0 if side > 0 else -1, 0]+side*8)
            start = xy-sign*side*.6*right
            xy, _, right = frame(lane, np.linspace(8, 24, 801))
            end = xy+sign*.6*right
            t = np.arange(800)[:, None]/800
            arc = (1-t)**2*start+2*t*(1-t)*lane[0, 1:3]+t**2*end[0]
            paths['T'].append(np.vstack((arc, end)))
    s = np.linspace(527, lane[-1, 0], 1501)
    xy, _, right = frame(lane, s)
    x = np.clip((s-lane[-1, 0]+18)/18., 0, 1)[:, None]
    flare = x*x*(3-2*x)
    for sign in [-1, 1]:
        paths['bulb'].append(xy+sign*(.6+3.9*flare)*right + flare*(TURN-xy[-1]))
    angle = np.linspace(0, np.pi, 750)[:, None]
    paths['bulb'].append(TURN+4.5*(np.sin(angle)*lane[-1, 4:]+np.cos(angle)*right[-1]))
    for name, curves in paths.items():
        steepest = 0.
        for xy in curves:
            tangent = np.gradient(xy, axis=0)
            tangent /= np.linalg.norm(tangent, axis=1)[:, None]
            for span in [-HALF_SPAN, 0, HALF_SPAN]:
                q = xy+span*tangent
                z, tags = mesh.sample(q)
                check(((tags[:, 2] == 4) & np.isin(tags[:, 3], [1, 5, 6])).all(),
                      name+' missing public support')
                grade = np.diff(z)/np.linalg.norm(np.diff(q, axis=0), axis=1)
                steepest = max(steepest, abs(grade).max())
        print(f'{name}: {sum(map(len, curves))} supported pairs, max path grade {steepest*100:.3f}%')
        check(steepest < .06, name+' path discontinuity')


def approaches(mesh, errors):
    # Converge from both directions and cross normally. A 1 cm lateral step
    # samples pavement through 3.85 m past the seal. Check the net shoulder
    # fall and local reverse grades separately. No hydraulic model here.
    distance = np.arange(1, 651)*.01
    print('Tie   skew    seal mm    drop mm   max shoulder %   peak grade %   grade change pp')
    for name, station, side in MOUTHS:
        center, tangent, right = frame(mesh.lane, station)
        for skew in [-.25, 0., .25]:
            xy = center + distance[:, None]*right*side + skew*(distance-3.3)[:, None]*tangent
            z, tags = mesh.sample(xy)
            s, d = address(mesh.lane, xy).T
            d = abs(d)
            seal = d <= 2.64
            shoulder = (d >= 2.66) & (d <= 3.29)
            gravel = d >= 3.31
            residual = z - np.interp(s, mesh.lane[:, 0], mesh.lane[:, 3]) + .016*d
            peak = abs(residual[seal]).max()*1000
            grade = np.diff(z)/np.linalg.norm(np.diff(xy, axis=0), axis=1)
            jump = abs(np.diff(grade)).max()
            drop = (np.interp(2.65, d, z)-np.interp(3.30, d, z))*1000
            reverse = grade[(d[:-1] >= 2.65) & (d[1:] <= 3.30)].max()
            label = f'{name:4} {skew:+.2f}'
            print(f'{label} {peak:9.4f} {drop:10.3f} {reverse*100:15.3f} '
                  f'{abs(grade).max()*100:14.3f} {jump*100:16.3f}')
            if not ((tags[seal] == SEAL).all() and (tags[shoulder] == SHOULDER).all() and
                    (tags[gravel] == PRIVATE).all() and (tags[d >= 2.66, 2] == 2).all()):
                errors.append(label+' material or ownership')
            if peak > .5 or abs(grade).max() > .08 or jump > .05:
                errors.append(label+' apron continuity')
            if drop < 10 or reverse > .005:
                errors.append(label+' shoulder runoff')


def material(mesh, errors):
    # Bracket the nominal edge rather than imposing an arbitrary tie-break
    # between coincident public and shoulder triangles exactly on the line.
    s = np.arange(2400, 52701)*.01
    center, _, right = frame(mesh.lane, s)
    for side in (-1, 1):
        for d, expected in [(2.64, SEAL), (2.66, SHOULDER)]:
            _, tags = mesh.sample(center + side*d*right)
            bad = (tags != expected).any(1)
            print(f'Edge {side*d:+.2f} m: {bad.sum()}/{len(s)} material mismatches')
            if bad.any():
                errors.append(f'edge {side*d:+.2f} m near {s[bad][0]:.2f}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('h5', type=Path)
    parser.add_argument('candidate', type=Path)
    args = parser.parse_args()
    for name in ('SegmentKeys.txt', 'Roads.txt', 'Intervals.txt', 'Woods.bin', 'HymnalSites.txt',
                 'HymnalRows.txt', 'Access.json', 'Limits.txt', 'Closures.txt', 'Junctions.txt'):
        check((args.h5/name).read_bytes() == (args.candidate/name).read_bytes(), name+' changed')
    mesh = Surface(args.candidate)
    original = Surface(args.h5)
    geometry(mesh, original)
    check(np.array_equal(distant(args.h5, original), distant(args.candidate, mesh)),
          'Surface, address or cover change outside the Hymnal cell')
    ends(mesh)
    errors = []
    approaches(mesh, errors)
    material(mesh, errors)
    interior(mesh, errors, CrownTest(24, 527, .016, 4,
             (0, -.15, .15, -.30, .30, -.60, .60, -.78, .78, -1.25, 1.25,
              -1.75, 1.75, -2.1, 2.1, -2.5, 2.5)))
    if errors:
        raise SystemExit('Failed: '+', '.join(errors))
    print('Passed H5 survey, pavement, geometry, materials, approaches and wheel chords')


if __name__ == '__main__':
    main()
