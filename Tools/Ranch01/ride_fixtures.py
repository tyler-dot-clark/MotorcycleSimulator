"""Rebuild the private Ranch 01 Development ride fixtures with standard Python.

After Tools/MapC/ranch_fit.py, run from the simulator project root:

    python -B Tools/Ranch01/ride_fixtures.py Saved/Ranch01/Pilot.json Saved/LivingCounty011/ArcLiving/Ridge3/Coverage.json Saved/Ranch01/Fixtures

Output is local test input. This command never invokes Unreal. Use the guarded
Run adapter, one fresh -UserDir per run, based on Living County 01.2 Ridge3 B
at fixed noon with the manual MT-07 and Ultra. Omit -Ranch01 for A. Add it
for B. For the automated passes append the selected .args to:

    -CountyTest -unattended -LiveTest -CountyReloadGraphics -RenderOffscreen -SaddleLayer=4 -MapCLand -MapCRegion -SaddleCheck -MapCDrive -MapCRoute=11 -VergeSettle -PaceSingle -PaceMetrics -MapCReal -PaceClock -nosound

Views A and B use identical stops. For B also append -RanchContacts and copy
RanchContacts.txt into that run's Saved directory. Match each positive log
item to the site's firstHit plus the box index after the hyphen. Clear sweeps
must miss. GarageInterior targets test the solid closed garage enclosing the
probe, not independent hits on the internal steps. Proof A is the three
return angles after disabling the pilot.
Night B requires replacing -CountyDaylight with -AfterDarkHour=20.5
-ExpansionLamps. Drive B requires RanchProbe.txt in the run's Saved directory.
Pace A/B use the same two powered approaches without screenshots. Return B
is the opposite-direction mirror readback and not a timing comparison.
"""
import argparse
import json
import math
from pathlib import Path
import zlib


# Carport test paths move 30 cm away from the side steps. The closed
# garage uses its center. Offsets are in the approved mesh frame, metres.
LANES = {'FC-HO-002': 8.625, 'FC-HO-005': -10.925, 'FC-HO-007': 11.375}


def parked(home, axis, reverse=False, offset=13):
    station = home['station'] + (offset if reverse else -offset)
    remaining = station
    for a, b in zip(axis, axis[1:]):
        length = math.dist(a, b)
        if 0 <= remaining < length:
            dx, dy = [(b[i] - a[i]) / length for i in (0, 1)]
            x = home['home'][0] - a[0] - remaining * dx
            y = home['home'][1] - a[1] - remaining * dy
            sign = -1 if reverse else 1
            yaw = math.degrees(math.atan2(sign * (y * dx - x * dy), sign * (x * dx + y * dy)))
            return sign * home['road'], round(station, 3), round(max(-90, min(90, yaw)), 2), home['id']
        remaining -= length
    raise ValueError(f"No road sample at {station} m for {home['id']}")


def enclosing_garage(boxes, step_index, start):
    """Find the closed garage containing the ray origin and exposed tread.

    The tread is inset 1.5 mm into the shared house wall. Require that
    portion to lie fully within the adjoining house core. Never extend the
    tolerance beyond numerical roundoff or classify an exposed lip as solid.
    """
    def bounds(box):
        return [(x - size/2, x + size/2) for x, size in zip(box, box[3:])]

    def contains(outer, inner):
        return all(a - 1e-9 <= c and d <= b + 1e-9
                   for (a, b), (c, d) in zip(outer, inner))

    garage = bounds(boxes[-1])
    house = bounds(boxes[0])
    # Only a side volume spanning the entire enclosed depth can be a garage.
    if garage[0] != house[0] or boxes[-1][5] < 2.5:
        return None
    if not contains(garage, [(v, v) for v in start]):
        return None
    step = bounds(boxes[step_index])
    if not contains(garage, step):
        side = 1 if boxes[-1][1] > 0 else 0
        seam = house[1][side]
        lo, hi = step[1]
        if not lo < seam < hi:
            return None
        portions = [(lo, seam), (seam, hi)]
        if not contains(garage, [step[0], portions[side], step[2]]) or not contains(
                house, [step[0], portions[1-side], step[2]]):
            return None
    return len(boxes) - 1


def probes(site, route, stop):
    dx, dy = site['forward']
    x, y, z = site['center']

    def world(i, j, k):
        return x + dx*i - dy*j, y + dy*i + dx*j, z + k

    def row(kind, start, end, radius=0):
        values = ' '.join(f'{v:.5f}' for v in (*start, *end, radius))
        return f"{stop} {site['id']} {kind} {values}"

    for idx, (i, j, k, sx, sy, sz) in enumerate(site['boxes']):
        if sz > 2.5 and sx > 1:
            side = 1 if i > 0 else -1
            label = 'wall' if idx < 3 else 'garage'
            yield row(f'{label}-{idx}', world(i + side*(sx/2 + .2), j, 1.45),
                      world(i + side*(sx/2 - .15), j, 1.45))
        elif sx < .2 and sz >= 2:
            yield row(f'post-{idx}', world(i - .2, j, 1.85), world(i + .2, j, 1.85))
        elif sz < .21 and j != 0 and sx > .5:
            # Aim for the exposed tread, clear of the riser behind it.
            u, v = (i - .24, j) if sx < 1 else (i, j + math.copysign(sy*.41, j))
            enclosed = enclosing_garage(site['boxes'], idx, (u, v, k + .45))
            target = f'step-{idx}' if enclosed is None else f'garageInterior-{enclosed}'
            yield row(target, world(u, v, k + .45), world(u, v, k))

    lane = LANES[site['asset']]
    front = -site['boxes'][0][3] / 2
    court = (*route[-1][:2], route[-1][2] + .8)
    end = front - 1 if site['asset'] == 'FC-HO-007' else -front - .7
    corner = world(front - 2.6, lane, .9)
    yield row('clear', court, corner, .5)
    yield row('clear', corner, world(end, lane, .9), .5)


def fixtures(sites, coverage):
    homes = {h['id']: h for h in coverage['homes']}
    if len(sites) != 3 or {s['asset'] for s in sites} != set(LANES) or len({s['id'] for s in sites}) != 3:
        raise ValueError('Expected the approved Ranch 01 three-house pilot')
    ordered = sorted(sites, key=lambda s: s['station'])
    focus = [homes[s['id']] for s in ordered]
    # These timings apply to these specific two road windows only.
    for s, h, segment in zip(ordered, focus, (195, 650, 650)):
        if (s['road'] != 167 or h['road'] != 167 or abs(h['station'] - s['station']) > .001
                or not segment + 40 < h['station'] < segment + 155):
            raise ValueError(f"Recheck the pace windows for {h['id']}")
    axis = coverage['roads']['167']['axis']
    views = [(*parked(h, axis), 'Keep') for h in focus]
    views.append((-19, 48, 0, 'Workshop Drive', 'Keep'))
    views.extend((*parked(h, axis, reverse=True), 'Keep') for h in reversed(focus))
    views.extend((*parked(h, axis, offset=5), 'Golden') for h in focus)
    night = [(*v[:4], '20.50') for v in views[4:7]]
    files = {}
    for name, entries in [('Views', views), ('Proof', views[4:7]), ('Night', night)]:
        stops = '+'.join(f'{r}:{s}' for r, s, _, _, _ in entries)
        lights = '+'.join(f'{angle}:{hour}' for _, _, angle, _, hour in entries)
        files[name+'.json'] = json.dumps(entries, indent=2)
        files[name+'.args'] = f'-ExpansionStops={stops} -LightViews={lights}'
    contacts = []
    for site in sites:
        for n, v in enumerate(views):
            if v[3] == site['id'] and v[4] == 'Keep':
                contacts.extend(probes(site, homes[site['id']]['path'], n))
    files['RanchContacts.txt'] = '\n'.join(contacts) + '\n'
    drive = homes[next(s['id'] for s in sites if s['asset'] == 'FC-HO-002')]
    points = drive['path'][12:]  # The rider blends the first ~4.8 m into the turn.
    if len(points) < 15 or any(math.dist(a[:2], b[:2]) > 1 for a, b in zip(points, points[1:])):
        raise ValueError('Recheck private driveway sampling')
    files['RanchProbe.txt'] = str(drive['station']) + '\n' + '\n'.join(' '.join(map(str, p)) for p in points) + '\n'
    files['Drive.args'] = f"-ExpansionPace=167:{drive['station'] - 30:.4f} -RanchDrive"
    files['Pace.args'] = '-ExpansionPace=167:195+167:650 -VergeLengthM=165'
    files['Return.args'] = '-ExpansionPace=-167:845+-167:335 -VergeLengthM=165 -P2Delivery'
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('pilot', type=Path)
    parser.add_argument('coverage', type=Path)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    raw = args.pilot.read_bytes()
    if zlib.crc32(raw) != int(args.pilot.with_suffix('.crc').read_text()):
        raise ValueError('Pilot CRC mismatch')
    files = fixtures(json.loads(raw)['sites'], json.loads(args.coverage.read_bytes()))
    args.out.mkdir(parents=True, exist_ok=True)
    for name, body in files.items():
        (args.out/name).write_text(body, encoding='utf-8')
    print(f'{len(files)} fixtures in {args.out}')


if __name__ == '__main__':
    main()
