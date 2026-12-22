"""Freeze two independent cell sets from a verified, immutable QT replay."""
from pathlib import Path
import hashlib
import json
import struct
import subprocess
import time

ROOT = Path(__file__).resolve().parents[2]
ROAD = 'b5abf545a81077886d3c87bb46d7a51d131af6a05f88abcd7f5e1a27d15f207a'
MANIFEST = '763603fd184809534960222a5811aa5ae153bf5bc49c4280540c655675a21ccb'
IDS = ('NW', 'NE', 'SW', 'SE')
CUT = (1219.3751499728278, -100.18731929617513)


def check(ok, message):
    if not ok:
        raise ValueError(message)


def digest(file):
    return hashlib.sha256(file.read_bytes()).hexdigest()


def write(file, data):
    file.write_bytes((json.dumps(data, sort_keys=True, indent=2, allow_nan=False)+'\n').encode())


def reference():
    for report in sorted((ROOT/'Saved/FireTowerM1').glob('*/report.json'), reverse=True):
        r = json.loads(report.read_text())
        if r.get('passed') and r.get('revision', '').startswith('56e0ce4') and r.get('baseline', '').startswith('1a7a95b'):
            path = report.parent/'A'
            check(digest(path/'QT.road') == ROAD and digest(path/'manifest.json') == MANIFEST,
                  f'Restore the approved blended M1 replay at {path}')
            return path
    raise ValueError('No passing M1 replay from 56e0ce4 available. Restore the archived passing run.')


def manifest(path):
    def info(file):
        return dict(bytes=file.stat().st_size, sha256=digest(file))
    data = dict(format='QTCELL02', road='QT', source_sha256=ROAD, source_manifest_sha256=MANIFEST,
                axes=['east','south','up'], units='metres', coordinate_origin='The Fork',
                cut_xy=CUT, route=info(path/'QT.route'), cells={})
    for k, name in enumerate(IDS):
        file = path/(name+'.cell')
        blob = file.read_bytes()
        n, = struct.unpack_from('<I', blob, 8)
        faces, = struct.unpack_from('<I', blob, 12+24*n)
        verts = list(struct.iter_unpack('<3d', memoryview(blob)[12:12+24*n]))
        bounds = [[min(v), max(v)] for v in zip(*verts)]
        sw = [4000 if k&1 else 2000, -2000 if k&2 else 0]
        check(bounds[0][0] >= CUT[0]-2000 and bounds[0][1] <= CUT[0]+2000 and
              bounds[1][0] >= CUT[1]-2000 and bounds[1][1] <= CUT[1]+2000, 'Unexpected footprint')
        data['cells'][name] = dict(**info(file), county_sw_en=sw, vertices=n, faces=faces, bounds=bounds)
    write(path/'manifest.json',data)
    return data


def generate(work):
    source = reference()
    replay = work/'input.road'
    with replay.open('xb') as f:
        f.write((source/'QT.road').read_bytes())
    start = time.perf_counter()
    outputs = []
    for build in ('A','B'):
        dest = work/build
        dest.mkdir()
        check(digest(replay)==ROAD,'Unverified replay')
        proc = subprocess.run([work/'Split.exe'],cwd=dest,capture_output=True,text=True)
        (work/(build+'.txt')).write_text(proc.stdout+proc.stderr)
        check(proc.returncode==0, f'Build {build} failed. Inspect {work}/{build}.txt')
        outputs.append(manifest(dest))
    check(outputs[0]==outputs[1] and digest(work/'A/manifest.json')==digest(work/'B/manifest.json'),
          'Clean builds differ')
    check(reference()==source, 'M1 changed')
    return dict(source=str(source), data=outputs[0], manifest_sha256=digest(work/'A/manifest.json'),
                pair_seconds=time.perf_counter()-start, audit=(work/'A.txt').read_text().splitlines())
