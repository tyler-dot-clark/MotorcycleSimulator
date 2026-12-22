"""Locked QT replay. Keep source conventions out of the build runner."""
from pathlib import Path
import hashlib
import json
import math
import struct
import subprocess

ROOT = Path(__file__).resolve().parents[2]
INPUT = ROOT / 'Saved/FireTowerRide'
SOURCES = {
    'FireTower.ftm': '54a80905609af770ff2efa79664759e7ca6b2abccd45a41b1ec5f1c88b264f60',
    'FireTower-TerrainBlend.ftm': 'bb484b2890cdeb20669c1c3752f1a63a9ca3caddaea28065c482f2ebb823e0f2',
}
ORIGIN = (2780.6248500271722, -100.18731929617513, 259.11385546259595)
CROSSINGS = [143.372, 397.631, 1554.128, 2169.993, 2467.456, 3171.098, 3682.279, 4535.773, 4669.235]


def require(condition, message):
    if not condition:
        raise ValueError(message)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def save(path, data):
    path.write_bytes((json.dumps(data, indent=2, sort_keys=True, allow_nan=False) + '\n').encode())


def check_inputs(folder):
    for name, expected in SOURCES.items():
        path = folder / name
        require(path.is_file() and digest(path) == expected,
                f'QT missing or changed input {path}. Restore the matching Fire Tower file (SHA256 {expected}).')


def survey_check(file, source):
    # Independently read emitted stations and deck center vertices from disk.
    data = file.read_bytes()
    require(data[:8] == b'QTROAD01', 'Unexpected road format')
    offset = 8
    def section(layout):
        nonlocal offset
        count, = struct.unpack_from('<I', data, offset)
        start = offset + 4
        offset = start + count*struct.calcsize(layout)
        return memoryview(data)[start:offset]

    offsets = [v for v, in struct.iter_unpack('<d', section('<d'))]
    survey = list(struct.iter_unpack('<6d', section('<6d')))
    vertices = section('<3d')
    section('<4I')
    deck = section('<IId')
    starts = [v for v, in struct.iter_unpack('<I', section('<I'))]
    section('<d')
    require(offset == len(data) and len(survey) == 5063 and len(starts) == 5064, 'Incomplete QT payload')
    reference = source.read_bytes()
    header = 24 + len(offsets)*8
    worst = 0.
    for i, station in enumerate(survey):
        locked = struct.unpack_from('<6d', reference, header + 48*i)
        require(station == locked, f'Survey changed at QT station {i}')
        centers = [k for k in range(starts[i], starts[i+1]) if struct.unpack_from('<d', deck, k*16+8)[0] == 0]
        require(len(centers) == 1, f'Invalid QT center at {i}')
        xyz = struct.unpack_from('<3d', vertices, 24*centers[0])
        worst = max(worst, math.dist(xyz, locked[1:4]))
    require(worst <= .001, 'QT center exceeds 1 mm')
    for index, z in [(1951, 80.26868919160245), (2639, 86.8416162884671)]:
        require(abs(survey[index][3] - z) <= .001, f'Lost Notch pass at {index}')
    # Read-only markers for frame reporting. No clipping, grid creation or runtime transforms.
    crossings = []
    for a, b in zip(survey, survey[1:]):
        for axis, sign, boundary in [(1, 1, 4000.), (2, -1, 0.)]:
            x, y = (ORIGIN[axis-1] + sign*p[axis] - boundary for p in (a, b))
            if (x < 0) != (y < 0):
                crossings.append(a[0] + (b[0] - a[0])*x/(x-y))
    crossings.sort()
    require(len(crossings) == len(CROSSINGS) and all(abs(x-y) <= .001 for x,y in zip(crossings, CROSSINGS)),
            f'County coordinate check failed {crossings}')
    return dict(stations=len(survey), center_error_mm=worst*1000, crossings_m=crossings,
                notch_z_m=[survey[k][3] for k in (1951, 2639)])


def generate(exe, folder, dest):
    check_inputs(folder)
    dest.mkdir()
    file = dest / 'QT.road'
    subprocess.run([exe, *(folder/name for name in SOURCES), file], check=True)
    check_inputs(folder)
    audit = survey_check(file, folder / 'FireTower-TerrainBlend.ftm')
    manifest = dict(schema=1, generator='FireTowerReplay/1', format='QTROAD01', road='QT',
                    operation='replay locked survey, uncut', sources_sha256=SOURCES,
                    landscape='FireTower-TerrainBlend.ftm', planting='FireTower.ftm',
                    units='metres', axes=['east', 'south', 'up'], origin='The Fork',
                    county_east_north_height_m=ORIGIN, county_axis_sign=[1,-1,1],
                    surfaces={'0':'grass', '1':'asphalt', '2':'gravel', '3':'exposed rock'},
                    settings=dict(bank_deg=0, painted_grid_columns=11, lane_m=3.5, shoulder_m=.75,
                                  twist_target_mm=.12, maximum_subdivisions=192),
                    payload='QT.road', payload_sha256=digest(file), stations=audit['stations'])
    save(dest/'manifest.json', manifest)
    return audit


def build_pair(exe, run):
    audit = generate(exe, INPUT, run/'A')
    generate(exe, INPUT, run/'B')
    hashed = {name:digest(run/'A'/name) for name in ('QT.road','manifest.json')}
    for name, fingerprint in hashed.items():
        require(digest(run/'B'/name) == fingerprint, f'Non-deterministic {name}')
    bad = run/'invalid-input'
    bad.mkdir()
    for failure in ['missing', 'corrupt']:
        if failure == 'corrupt':
            (bad/'FireTower.ftm').write_bytes(b'FTMESH01')
        try:
            generate(exe, bad, run/failure)
        except ValueError as error:
            require('missing or changed input' in str(error) and not (run/failure).exists(), str(error))
        else:
            raise ValueError(f'Accepted {failure} input')
    return dict(sha256=hashed, inputs=SOURCES, survey=audit, negative=['missing','corrupt'])
