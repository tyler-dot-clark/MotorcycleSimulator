"""Read-only ESU contact and structural audit on a raw or widened Circuit Yard.

Use the QGIS Python interpreter. Runtime collision, actual wheel queries,
recovery and pacing are separate tests.
"""

import argparse
from pathlib import Path
import struct
from types import SimpleNamespace
from unittest.mock import patch

import numpy as np
import shapely as sh

import bridges
import expansion02
from bridges import at
from check_region import sample
from network import rows, require
from test_bridges import clearance


def reject_bad_schedules(records):
    # Synthetic connectivity isolates schedule acceptance. Real topology
    # and road lengths are independently checked by expansion02_test.
    county = SimpleNamespace(REPORT=Path('.'))
    roads = {k: dict(nodes=(1, 2), lo=0., hi=1e5, axis=[0], full=[0])
             for k in [19, 68, *expansion02.OPTIONS['circuit']]}
    with patch.object(bridges, 'rows', return_value=records):
        expansion02.gate(county, roads)
    for key in ('W02', 'W03', 'W18', 'W19', 'W20'):
        record, = [r for r in records if r['key']==key]
        missing = [r for r in records if r['key']!=key]
        for invalid in (missing, records+[record], missing+[dict(record, style='unknown')],
                        missing+[dict(record, road_id='FC-0069')], records+[dict(record, key='X')],
                        *(missing+[dict(record, **{field: str(float(record[field])+.5)})]
                          for field in ('start_m','station_m','end_m'))):
            with patch.object(bridges, 'rows', return_value=invalid):
                try:
                    expansion02.gate(county, roads)
                except ValueError:
                    continue
                raise AssertionError('Modified schedule accepted at '+key)
    print('Rejected eight malformed schedules for each of five new sites')


def inspect(yard, survey):
    records = rows(survey)
    reject_bad_schedules(records)
    reference = {r['key']: r for r in records}
    require(len(records) == len(reference), 'Duplicate schedule')
    path = yard/'Surface.bin'
    with path.open('rb') as stream:
        magic, na, nv, nf = struct.unpack('<8sIII', stream.read(20))
    require(magic == b'SADDLE01' and path.stat().st_size == 20+48*na+24*nv+16*nf, 'Bad surface')
    axis = np.memmap(path, '<f8', 'r', 20, (na, 6))
    vertices = np.memmap(path, '<f8', 'r', 20+48*na, (nv, 3))
    faces = np.memmap(path, '<u4', 'r', 20+48*na+24*nv, (nf, 4))[:, :3]
    tags = np.memmap(yard/'FaceInfo.bin', '<u4', 'r', shape=(nf, 4))
    roads = {int(line.split()[0]): line.split() for line in (yard/'Roads.txt').read_text().splitlines()}

    def roadway(header, key, offset):
        record = reference[key]
        road = int(header[1])
        require(header[0] == key and record['road_id'] == f'FC-{road:04}', 'Wrong road '+key)
        start, end = map(float, header[offset:offset+2])
        require(start == float(record['start_m']) and end == float(record['end_m']), 'Wrong station '+key)
        first, count = map(int, roads[road][1:3])
        line = axis[first:first+count]
        s = line[:, 0]-line[0, 0]
        half = float(roads[road][6])
        mid = at(s, line[:, 1:3], .5*(start+end))
        # Restrict to the crossing. Avoid reading the entire resident triangle
        # table as a single mesh in a second process.
        near = (np.abs(vertices[:, 0]-mid[0])<48.) & (np.abs(vertices[:, 1]-mid[1])<48.)
        local = np.flatnonzero(near[faces[:, 0]])
        drive = local[(tags[local, 0]==road) & np.isin(tags[local, 3], [1, 2])]
        road_faces = faces[drive]
        require(len(drive) and np.all(np.isin(tags[drive, 2], [2, 3] if road==79 else
                [1, 2] if road in (69, 72) else [1])), 'Unexpected material '+key)
        stations = np.arange(start-2., end+2.001, .05)
        forward = at(s, line[:, 4:6], stations)
        normal = forward[:, ::-1]*[-1., 1.]
        lanes = [-5.325, -1.775, 1.775, 5.325] if half==7.1 else [-half/2, half/2]
        paths = np.array([0., -half-.25, *lanes, half+.25])
        xy = at(s, line[:, 1:3], stations)[:, None]+normal[:, None]*paths[None, :, None]
        z = sample(vertices, road_faces, xy.reshape(-1, 2)).reshape(len(xy), -1)
        step = np.abs(np.diff(z,axis=0)).max()
        require(step < .005, f'{key} excessive 50 mm step {step}')
        return half, record, road_faces, step, local

    lines = (yard/'Bridges.txt').read_text().splitlines()
    cursor = 0
    for key in ('W14', 'W04', 'W02', 'W18'):
        header = lines[cursor].split()
        half, record, lanes, step, local = roadway(header, key, 2)
        require(len(header)==10 and record['style']=='girder', 'Bridge header '+key)
        cursor += 1
        blocks = []
        for count in map(int, header[4:]):
            blocks.append(np.loadtxt(lines[cursor:cursor+count]).reshape(count, -1, 3))
            cursor += count
        edges, water, fascia, soffit, guards, seats = blocks
        width = np.linalg.norm(edges[:, 0, :2]-edges[:, 1, :2], axis=1)
        expected = 18.16 if half==7.1 else float(record['deck_width_m'])
        require(np.max(abs(width-expected))<.01, 'Deck mismatch '+key)
        require(np.all(np.cross(water[:, 1]-water[:, 0], water[:, 2]-water[:, 0])[:, 2]>0.),
                'Water fold '+key)
        air = clearance(soffit, water)
        require(air >= float(record['air_bound_m']), 'Insufficient clearance '+key)
        soil = faces[local[tags[local, 3]==0]]
        # Approach earth deliberately embeds the abutments. Test the open
        # channel and its immediate banks here. expansion02_test separately
        # checks every overlap of the riding surface and the full earth tie.
        shore = sh.union_all(sh.polygons(water[:, :, :2])).buffer(.50)
        wet_soil = vertices[soil[sh.intersects(shore, sh.polygons(vertices[soil,:2]))]]
        gap = clearance(soffit, wet_soil)
        require(gap>0., f'Blocked opening {key}: {gap}')
        guard = sh.union_all(sh.polygons(guards[:, :, :2]))
        require(sh.get_num_geometries(guard)==2 and
                sh.area(guard.intersection(sh.union_all(sh.polygons(vertices[lanes, :2]))))<.001,
                'Detached guard or shoulder conflict '+key)
        print(f'{key} width {width.min():.3f} m, air {air:.4f} m, bank gap {gap:.4f} m, '
              f'max step {step*1000:.3f} mm', flush=True)
    require(cursor==len(lines), 'Extra bridge')

    lines = (yard/'Culverts.txt').read_text().splitlines()
    cursor = 0
    tail = None
    for key in ('W15', 'W20', 'W19', 'W03'):
        header = lines[cursor].split()
        half, record, lanes, step, local = roadway(header, key, 3)
        require(len(header)==13 and record['style']==('arch' if key=='W19' else 'box') and
                float(header[2])==float(record['station_m']), 'Culvert header '+key)
        n = int(header[5])
        wet, depth, cover = map(float, header[6:9])
        inlet, outlet, first, count = map(int, header[9:])
        require((tail is None or first==tail) and count==2*(outlet-inlet) and
                0<inlet<outlet<n-1 and (wet, depth, cover)==(1.632, .27, .56), 'Bore index '+key)
        if tail is None:
            top_end = first
        tail = first+count
        data = np.loadtxt(lines[cursor+1:cursor+n+1])
        cursor += n+1
        require(data.shape==(n, 7 if half==7.1 else 3) and np.max(np.diff(data[:, 2]))<=0.,
                'Flow mismatch '+key)
        tangent = np.gradient(data[:, :2], axis=0)
        norm = tangent[:, ::-1]*[-1, 1]/np.linalg.norm(tangent,axis=1)[:, None]
        a, b = data[:, :3].copy(), data[:, :3].copy()
        a[:, :2] = data[:, 3:5] if half==7.1 else a[:, :2]+norm*wet
        b[:, :2] = data[:, 5:7] if half==7.1 else b[:, :2]-norm*wet
        i,j = inlet,outlet
        expected = np.vstack([np.stack([a[i:j],b[i+1:j+1],a[i+1:j+1]],1),
                              np.stack([a[i:j],b[i:j],b[i+1:j+1]],1)])-[0.,0.,depth]
        require(np.abs(vertices[faces[first:tail]]-expected).max()<.001, 'Detached invert '+key)
        # Every 5 cm of physical length including the widened, skewed tube.
        chain = np.r_[0.,np.cumsum(np.linalg.norm(np.diff(data[:, :2], axis=0),axis=1))]
        s = np.arange(chain[i]+.05, chain[j]-.04, .05)
        right, left = at(chain,a,s), at(chain,b,s)
        lateral = right-left
        wall = lateral*.18/np.linalg.norm(lateral,axis=1)[:,None]
        points = (left-wall)[:,None]+(lateral+2*wall)[:,None]*np.linspace(0.,1.,15)[None,:,None]
        xy = points[:, :, :2].reshape(-1,2)
        over = sample(vertices,faces[local[local<top_end]],xy)
        road = sh.contains_xy(sh.union_all(sh.polygons(vertices[lanes,:2])),*xy.T)
        margin = over-points[:, :, 2].ravel()-(.86 if key=='W03' else 1.)
        require(road.any() and margin[road].min()>=cover and margin.min()>=-.001,
                f'{key} cover below reserve: {margin[road].min()}, {margin.min()}')
        print(f'{key} cover {margin[road].min():.4f} m, roof samples {len(xy)}, '
              f'max step {step*1000:.3f} mm', flush=True)
    require(cursor==len(lines) and tail==nf, 'Extra culvert or detached contact tail')


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('yard', type=Path)
    parser.add_argument('--survey', type=Path, default=Path('Saved/SaddleGap01/Flint County/Reports/crossings.csv'))
    args = parser.parse_args()
    inspect(args.yard,args.survey)
