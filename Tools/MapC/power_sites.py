"""Ridge destination service points outside the generated home inventory, ESU metres.

Use the same local frames as the runtime buildings. Only offsets on the walls are
art decisions. Moving a site in the upstream bake moves its tap and keep-outs.
"""

import struct
from pathlib import Path

import numpy as np
import shapely as sh


def _right(t):
    return np.array([-t[1], t[0]])


def _box(p, t, depth, width):
    along, across = t * depth / 2, _right(t) * width / 2
    return sh.Polygon([p - along - across, p + along - across,
                       p + along + across, p - along + across])


def _sites(yard):
    keys = (yard / 'PlaceKeys.txt').read_text().splitlines()
    names = {r[0]: int(r[1]) for r in map(str.split, keys) if r}
    works = names['place:motor_works']
    canoe = names['place:canoe_landing']
    sites, clear, buildings = [], [], []

    def add(uid, road, p, front, height, reason):
        # Even omitted sites have a road address for the inventory.
        sites.append(dict(id=uid, road=road, anchor=p, tap=p.tolist() if height else None,
                          front=front.tolist(), height=height, reason=reason))

    # MapCPlaces::Workshop keeps the whole training pad open. The side-wall mast
    # sits behind the front trim, clear of both doors and the returning rider.
    for road, x, y, _, dx, dy, radius in np.loadtxt(yard / 'Pads.txt', ndmin=2):
        p, t = np.array([x, y]), np.array([dx, dy])
        clear.append(sh.Point(p).buffer(radius))
        if road == works:
            face = p + t * (radius + .35)
            buildings.append(_box(face + t * 5, t, 10, 14))
            add('motor_works', works, face + t * .55 + _right(t) * 7.34, _right(t),
                5.45, 'Workshop side wall outside the training pad')
        elif road == canoe:
            # Both racks, boat ends and their pickup area in MapCPlaces::Landing.
            clear.append(_box(p - t * 1.37 + _right(t) * (radius + 1), t, 12, 4))
            add('canoe_landing', canoe, p, -t, 0., 'Open turnaround and canoe racks, no occupied building')

    # PaddlesPlace and PaddlesShop rotate the long shop axis into the gable
    # normal. Keep the porch, loading bay, parking and rental access clear.
    for row in (yard / 'Paddles.txt').read_text().splitlines():
        key, *fields = row.split()
        if key not in ('REF0066', 'PORCH', 'GARAGE', 'BAY1', 'BAY2', 'HARD', 'PARK', 'SIGN', 'ENTRY', 'FORK'):
            continue
        x, y, _, degrees, length, width = map(float, fields)
        angle = np.deg2rad(degrees)
        p, t = np.array([x, y]), np.array([np.cos(angle), np.sin(angle)])
        footprint = _box(p, t, length, width)
        if key in ('SIGN', 'ENTRY', 'FORK'):
            clear.append(footprint.buffer(2))
        elif key in ('HARD', 'PARK'):
            clear.append(footprint)
        else:
            buildings.append(footprint)
        if key == 'REF0066':
            tap = p + t * (length / 2 + .34) - _right(t) * (width / 2 - 3.25)
            add('paddles_bait', canoe, tap, t, 5.25, 'Shop gable off the porch, shared outfitter service')

    # ExpansionParish::Sanctuary. Set the mast midway between two windows,
    # facing Church Lane. Protect the portico, stalls, side aisles and turnout.
    x, y, _, fx, fy, width, depth = np.loadtxt(yard / 'Parish.txt', max_rows=1)
    p, t = np.array([x, y]), -np.array([fx, fy])
    d, w = .47 * depth, .47 * width
    buildings.append(_box(p, t, 2 * d, 2 * w))
    buildings.append(_box(p - t * (d + 2.3), t, 4.6, 10.4))
    tap = p + t * (d / (2 * 3.78)) + _right(t) * (w + .34)
    add('first_baptist', 24, tap, _right(t), 5.95, 'Sanctuary side wall between windows')
    # RoadsLot contains painted stripes. Bound the whole parking envelope
    # conservatively from the surveyed stall probes and their access route.
    probes = [row.split() for row in (yard / 'ParkingProbe.txt').read_text().splitlines()]
    stalls = np.array([row[1:] for row in probes if row[0] == 'S'], float).reshape(-1, 2)
    clear.append(sh.MultiPoint(stalls).minimum_rotated_rectangle.buffer(8))
    drive = np.array([row[1:] for row in probes if row[0] == 'R'], float)
    clear.append(sh.LineString(drive).buffer(5))

    # living_county.service already emits both farmhouse drops in Ridge3.
    # Preserve their IDs so the graph can match the two retained kind-10 poles.
    sizes = {1: (8.7, 15.8), 2: (10.84, 20), 3: (10, 20.6)}
    for role, x, y, _, dx, dy in np.loadtxt(yard / 'FarmSites.txt', ndmin=2):
        if role not in sizes:
            continue
        p, t = np.array([x, y]), np.array([dx, dy])
        depth, width = sizes[role]
        buildings.append(_box(p, t, depth, width))
        if role == 1:
            buildings.append(_box(p - t * 5.62, t, 2.64, 12.79))
        reason = 'Hay storage, no independent service' if role == 3 else 'Retained farmhouse service in Parts.bin'
        add(f'historic-{int(role)}', 202, p, -t, 0., reason)
    return sites, clear, buildings


def destinations(yard: Path):
    sites, _, _ = _sites(yard)
    with (yard / 'Surface.bin').open('rb') as file:
        magic, n, _, _ = struct.unpack('<8sIII', file.read(20))
        if magic != b'SADDLE01':
            raise ValueError('Unsupported service address surface')
        axis = np.fromfile(file, '<f8', n * 6).reshape(n, 6)
    roads = {}
    for row in (yard / 'Roads.txt').read_text().splitlines():
        road, i, n = map(int, row.split()[:3])
        roads[road] = sh.LineString(axis[i:i+n, 1:3])
    for site in sites:
        site['station'] = float(roads[site['road']].project(sh.Point(site['anchor'])))
    return sites


def exclusions(yard: Path):
    """No-pole envelopes including the buildings and their eaves."""
    _, clear, buildings = _sites(yard)
    return clear + [g.buffer(1) for g in buildings]


def roofs(yard: Path):
    """Wall footprints for the same span setback used on generated homes."""
    return _sites(yard)[2]
