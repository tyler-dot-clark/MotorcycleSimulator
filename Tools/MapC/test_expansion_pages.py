"""Offline leaf and identity checks. From root, python -B Tools/MapC/test_expansion_pages.py.

Integration fixtures: generate the control with expansion_pages.py
Saved/LandingCorn01/Joined/Yard --out Saved/Expansion01/Pages. Also build
the opt-in Ready/Yard and its leaf as described by expansion_pages.py.
"""
import bisect
from concurrent.futures import ThreadPoolExecutor
import csv
import json
import math
from pathlib import Path
import struct
import tempfile
from threading import Event
import time
import unittest

import expansion_pages as pages


ROOT = Path('Saved/Expansion01')
CONTROL = Path('Saved/LandingCorn01/Joined/Yard')
EXTENDED = ROOT/'Ready/Yard'


def contact_bins(rows):
    grid = {}
    for row in rows:
        if row[-1] not in (1, 2):
            continue
        x, y = row[1:10:3], row[2:10:3]
        for i in range(math.floor(min(x)/4), math.floor(max(x)/4)+1):
            for j in range(math.floor(min(y)/4), math.floor(max(y)/4)+1):
                grid.setdefault((i, j), []).append(row)
    return grid


def sample(grid, x, y):
    for record in grid.get((math.floor(x/4), math.floor(y/4)), []):
        ax, ay, az, bx, by, bz, cx, cy, cz = record[1:10]
        area = (bx-ax)*(cy-ay)-(by-ay)*(cx-ax)
        u = ((x-ax)*(cy-ay)-(y-ay)*(cx-ax))/area
        v = ((bx-ax)*(y-ay)-(by-ay)*(x-ax))/area
        if min(u, v, 1-u-v) >= -1.e-7:
            return az + u*(bz-az) + v*(cz-az)
    raise AssertionError(f'Missing support at {x}, {y}')


class UnitTests(unittest.TestCase):
    def test_kind(self):
        for raw, tag, expected in [(1, (0, 901, 2, 5), 2), (3, (0, 0, 6, 3), 1),
                                   (4, (0, 0, 0, 4), 3), (2, (68, 0, 5, 2), 1)]:
            self.assertEqual(pages.contact_kind(raw, *tag), expected)
        with self.assertRaises(ValueError):
            pages.contact_kind(1, 68, 0, 0, 1)

    def test_edge_tolerance(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root/'Grid.txt').write_text('-12000 12000 24 24 1000')
            vertices = b''.join(struct.pack('<9d', -6400.,7999.,196., -6399.,7999.,196.,
                                            -6400.,8000.-delta,196.) for delta in (0., .5e-6, 2e-6))
            faces = b''.join(struct.pack('<4I', i, i+1, i+2, 0) for i in (0,3,6))
            (root/'Surface.bin').write_bytes(struct.pack('<8sIII', b'SADDLE01', 2,9,3) +
                                             bytes(96) + vertices + faces)
            (root/'Address.bin').write_bytes(bytes(16*9))
            (root/'FaceInfo.bin').write_bytes(bytes(16*3))
            leaves = pages.build(root, [1905,2005])
            self.assertEqual(len(leaves[1905]), 16+128*3)
            self.assertEqual(len(leaves[2005]), 16+128*2)
            self.assertEqual(leaves[2005][16:], leaves[1905][16:16+128*2])

    def test_ownership(self):
        slots = pages.Slots('district-1')
        first = slots.acquire('segment:boathouse.east', 201)
        second = slots.acquire('segment:fork', 202)
        dairy = slots.acquire('segment:FC-0201')
        creamery = slots.acquire('segment:FC-0202')
        self.assertEqual(len({r.slot for r in (first,second,dairy,creamery)}), 4)
        for i in range(251):
            slots.acquire(f'dummy-{i}')
        with self.assertRaises(ValueError):
            slots.acquire('one-more')
        slots.release(first)
        relocated = slots.acquire(first.key)
        self.assertEqual(first.slot, relocated.slot)
        self.assertEqual(slots.resolve(relocated), first.key)
        with self.assertRaises(ValueError):
            slots.resolve(first)
        other = pages.Slots('district-2')
        other.acquire(first.key, first.slot)
        with self.assertRaises(ValueError):
            other.resolve(first)


@unittest.skipUnless((ROOT/'Pages/Expansion.txt').exists() and (EXTENDED/'Expansion.txt').exists(),
                     'Generate both private fixtures first')
class PrivateTests(unittest.TestCase):
    def test_legacy_inputs(self):
        crc = pages.fingerprints(CONTROL)
        self.assertEqual([crc[p] for p in ('Landing.bin', 'Surface.bin', 'FaceInfo.bin', 'Woods.bin')],
                         [0x83468379, 0x0dfc88ec, 0x3ebf673d, 0x00ccd1e4])

    def test_split(self):
        data = json.loads((EXTENDED/'ExpansionMapping.json').read_text())
        control = json.loads((ROOT/'Pages/ExpansionMapping.json').read_text())
        self.assertEqual([data['roads'][k]['slot'] for k in ('256','257')], [201,202])
        network = json.loads(pages.NETWORK.read_text(encoding='utf-8'))['roads']
        active = pages.Slots('shared-boundary')
        for road in data['roads'].values():
            active.acquire(road['key'], road['slot'])
        for parent, name in [('FC-0201','Dairy Road'), ('FC-0202','Creamery Ridge Road')]:
            self.assertEqual(network[parent]['name'], name)
            self.assertNotIn(active.acquire('segment:'+parent).slot, (201,202))
        self.assertEqual(len(active.live), len(data['roads']) + 2)
        self.assertEqual(data['roads']['62']['parent_end_m'], data['roads']['256']['parent_begin_m'])
        for book in (data, control):
            east = book['roads']['256']
            self.assertAlmostEqual(pages.resolve_attachment(book, 1, east['key'], 'FC-0062',
                                                           east['parent_begin_m']), east['local_begin_m'])
            for version, parent, station in [(2,'FC-0062',500.),(1,'FC-0201',500.),(1,'FC-0062',10.)]:
                with self.assertRaises(ValueError):
                    pages.resolve_attachment(book, version, east['key'], parent, station)

    def test_faults(self):
        row = tuple(map(int, pages.text_rows(EXTENDED/'Expansion.txt')[0]))
        buf = bytearray((EXTENDED/f'Expansion-{row[0]}.bin').read_bytes())
        # Simulate a short file without altering the real input.
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp)/'pending'
            path.write_bytes(buf[:100])
            with self.assertRaises(ValueError):
                pages.decode(path.read_bytes(), *row)
        with self.assertRaises(ValueError):
            pages.decode(buf, row[0]+1, *row[1:])
        buf[-7] ^= 1
        with self.assertRaises(ValueError):
            pages.decode(buf, *row)

    def test_delayed_read(self):
        folder = ROOT/'Pages'
        row = tuple(map(int, pages.text_rows(folder/'Expansion.txt')[0]))
        active = pages.Slots('pilot')
        old = active.acquire('segment:boathouse.east', 201)
        ready = Event()

        def read():
            if not ready.wait(5):
                raise TimeoutError('read never released')
            return old, pages.decode((folder/f'Expansion-{row[0]}.bin').read_bytes(), *row)

        with ThreadPoolExecutor(max_workers=1) as pool:
            task = pool.submit(read)
            active.release(old)
            fresh = active.acquire('segment:FC-0201', 201)
            ready.set()
            stale, decoded = task.result()
        self.assertEqual(len(decoded), row[1])
        with self.assertRaises(ValueError):
            active.resolve(stale)
        self.assertEqual(active.resolve(fresh), 'segment:FC-0201')

    def test_reconstruction(self):
        for yard, location in [(CONTROL,ROOT/'Pages'), (EXTENDED,EXTENDED)]:
            row = next(tuple(map(int, r)) for r in pages.text_rows(location/'Expansion.txt') if r[0]=='2005')
            if yard == CONTROL:
                self.assertEqual(row[1], 8371)  # Previous Graphics B log
            expected = {k:int(v) for k,v in pages.text_rows(location/'ExpansionInputs.txt')}
            self.assertEqual(expected, pages.fingerprints(yard))
            start = time.perf_counter()
            encoded = (location/'Expansion-2005.bin').read_bytes()
            read = time.perf_counter()
            records = pages.decode(encoded, *row)
            built = time.perf_counter()
            print(f'{yard} {len(records)} faces, first read {(read-start)*1000:.3f} ms, '
                  f'Python CRC and unpack {(built-read)*1000:.3f} ms (OS cache uncontrolled)')
            self.assertEqual(encoded, pages.build(yard, [2005])[2005])
        grids = {2005:contact_bins(records)}
        # The baseline side uses the same winding as the common surface.
        other = pages.build(EXTENDED, [1905])[1905]
        grids[1905] = contact_bins(pages.RECORD.iter_unpack(memoryview(other)[16:]))
        mesh = (EXTENDED/'Surface.bin').read_bytes()
        axes = {}
        for line in pages.text_rows(EXTENDED/'Roads.txt'):
            first, n = map(int, line[1:3])
            raw = [struct.unpack_from('<6d', mesh, 20+48*i) for i in range(first, first+n)]
            axes[line[0]] = ([p[0]-raw[0][0] for p in raw], raw, float(line[6]))
        maximum = 0.
        samples = target = seam = 0
        with (EXTENDED.parent/'Stations.csv').open(newline='') as f:
            for row in csv.DictReader(f):
                spans, raw, half = axes[row['road']]
                s = float(row['station_m'])
                i = max(1, min(len(spans)-1, bisect.bisect_left(spans, s)))
                t = (s-spans[i-1]) / (spans[i]-spans[i-1])
                x,y,_,tx,ty = [a+t*(b-a) for a,b in zip(raw[i-1][1:], raw[i][1:])]
                for label, side in [('center',0), ('left',-1), ('right',1)]:
                    px, py = x-side*ty*half*.85, y+side*tx*half*.85
                    key = 2005 if py >= 8000 else 1905
                    z = sample(grids[key], px, py)
                    target += key == 2005
                    samples += 1
                    maximum = max(maximum, abs(z-float(row[label+'_z_m'])))
                    if abs(py-8000) < 1.e-6:
                        self.assertAlmostEqual(sample(grids[1905],px,8000),sample(grids[2005],px,8000),9)
                        seam += 1
        print(f'{samples} reconstructed heights ({target} target), {seam} exact seam, max error {maximum:.9f} m')
        self.assertTrue(samples > target > 0 and seam > 0)
        self.assertLess(maximum, 1.e-5)


if __name__ == '__main__':
    unittest.main()
