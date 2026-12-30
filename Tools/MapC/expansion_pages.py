"""Write opt-in MapC02 contact leaves using only standard Python.

python -B Tools/MapC/expansion_pages.py Saved/Expansion01/Ready/Yard --cells 2005

Run expansion_survey first or pass --network from network.py. Source geometry
keeps its existing east/south winding. Render inputs and road tags stay global.
"""
import argparse
from dataclasses import dataclass
import json
import math
from pathlib import Path
import struct
import zlib


HEADER = struct.Struct('<8sII')
RECORD = struct.Struct('<I15dI')
MAGIC = b'EXPAND01'
SURFACE = struct.Struct('<8sIII')
FACE = struct.Struct('<4I')
XYZ = struct.Struct('<3d')
ADDRESS = struct.Struct('<2d')
VERSION = 1
NETWORK = Path('Saved/Expansion01/Survey/network.json')


def check(valid, error):
    if not valid:
        raise ValueError(error)


def text_rows(path):
    return [line.split() for line in path.read_text(encoding='utf-8-sig').splitlines()]


@dataclass(frozen=True)
class Reference:
    owner: str
    slot: int
    epoch: int
    key: str


class Slots:
    """An offline ownership contract. Serialize keys and parent metres, never slots."""
    def __init__(self, owner):
        self.owner = owner
        self.live = {}
        self.epoch = 0

    def acquire(self, key, preferred=None):
        check(key and all(r.key != key for r in self.live.values()), 'Duplicate segment')
        if preferred is None:
            preferred = next((i for i in range(1, 256) if i not in self.live), None)
        check(preferred and 1 <= preferred <= 255 and preferred not in self.live, 'No free contact slot')
        self.epoch += 1
        ref = Reference(self.owner, preferred, self.epoch, key)
        self.live[preferred] = ref
        return ref

    def resolve(self, ref):
        check(self.live.get(ref.slot) == ref, 'Stale attachment')
        return ref.key

    def release(self, ref):
        self.resolve(ref)
        del self.live[ref.slot]


def identities(yard, network):
    roads = json.loads(network.read_text(encoding='utf-8'))['roads']
    spans = {int(k): (float(begin), float(length))
             for k, _, _, begin, _, length, *_ in text_rows(yard/'Roads.txt')}
    ends = {int(k): (int(left), int(right)) for k, _, _, left, right in text_rows(yard/'Ends.txt')}
    slots = Slots('MapC02')
    mapping = {}
    for k, source, key in text_rows(yard/'SegmentKeys.txt'):
        slot, src = int(k), int(source)
        check(src not in mapping and 0 < src < 0xffffffff, 'Bad source ID')
        slots.acquire(key, slot)
        begin, length = spans[slot]
        start = 0.
        if key == 'segment:fork':
            parent = key
        elif key in ('segment:boathouse.east', 'segment:boathouse.west'):
            parent = 'FC-0062'
            if key.endswith('.east'):
                start = spans[62][1]
                check(abs(start+length-roads[parent]['length_m']) < .001, 'Split station mismatch')
        else:
            parent = f'FC-{src:04d}'
            check(key == 'segment:'+parent, 'Unrecognized road mapping')
            original = roads[parent]['length_m']
            check(length <= original + .001, 'Longer than source')
            # A clipped arm leading INTO its only junction retains the tail.
            if not ends[slot][0] and ends[slot][1] and length < original-.001:
                start = original - length
        mapping[src] = dict(key=key, slot=slot, parent=parent, parent_begin_m=start,
                            parent_end_m=start+length, local_begin_m=begin)
    check(set(spans) == set(slots.live), 'Missing road ownership')
    return dict(version=VERSION, roads=mapping)


def resolve_attachment(mapping, version, key, parent, metres):
    check(version == mapping['version'] == VERSION, 'Stale mapping version')
    for road in mapping['roads'].values():
        if road['key'] == key and road['parent'] == parent and road['parent_begin_m'] <= metres <= road['parent_end_m']:
            return road['local_begin_m'] + (metres-road['parent_begin_m'])
    raise ValueError('Invalid segment or parent station')


def contact_kind(raw, road, patch, material, role):
    # MapCIndex.inl TagNetworkFace mutates the surface kind before IndexNetwork.
    timber = material == 6 and role == 3 and not road and not patch
    check(role <= 6 and raw == {5: 1, 6: 2}.get(role, role) and (material <= 5 or timber)
          and road <= 255 and (role != 5 or patch), 'Invalid tagged face')
    if timber or material in (1, 4, 5):
        return 1
    if material in (2, 3):
        return 2
    check(role != 1, 'Unclassified lane')
    return 3 if role == 4 else 0


def source(yard):
    mesh = (yard/'Surface.bin').read_bytes()
    addr = (yard/'Address.bin').read_bytes()
    tags = (yard/'FaceInfo.bin').read_bytes()
    magic, ns, nv, nf = SURFACE.unpack_from(mesh)
    start = SURFACE.size + 48*ns
    end = start + XYZ.size*nv
    check(magic == b'SADDLE01' and ns >= 2 and nv and nf and len(mesh) == end+nf*FACE.size
          and len(addr) == nv*ADDRESS.size and len(tags) == nf*FACE.size, 'Invalid mesh lengths')
    vertices = list(XYZ.iter_unpack(memoryview(mesh)[start:end]))
    check(all(abs(x) < 20000 and abs(y) < 20000 and abs(z) < 5000 for x, y, z in vertices)
          and all(math.isfinite(v) for v, in struct.iter_unpack('<d', addr)), 'Invalid coordinates')
    return vertices, memoryview(mesh)[end:], addr, tags


def build(yard, cells):
    west, north, cols, rows, size = map(int, (yard/'Grid.txt').read_text().split())
    check(size > 0 and 0 < rows <= 100 and 0 < cols <= 100, 'Invalid grid')
    region = cells is None
    if region:
        cells = []
    check((region or cells) and all(0 <= i//100 < rows and i%100 < cols for i in cells), 'Invalid cell')
    vertices, faces, addr, tags = source(yard)
    pages = {i: bytearray(HEADER.size) for i in cells}
    # Same clamped floor and inclusive 1 micron expansion as Saddle::Cell and IndexNetwork.
    for index, (a, b, c, raw) in enumerate(FACE.iter_unpack(faces)):
        p, q, r = vertices[a], vertices[b], vertices[c]
        x0 = max(0, min(cols-1, math.floor((min(p[0],q[0],r[0])-1e-6-west)/size)))
        x1 = max(0, min(cols-1, math.floor((max(p[0],q[0],r[0])+1e-6-west)/size)))
        y0 = max(0, min(rows-1, math.floor((min(p[1],q[1],r[1])-1e-6+north)/size)))
        y1 = max(0, min(rows-1, math.floor((max(p[1],q[1],r[1])+1e-6+north)/size)))
        for row in range(y0, y1+1):
            for col in range(x0, x1+1):
                owner = 100*row+col
                # Preserve the original two waterfront columns for start and
                # recovery. Include even tiny triangles at a foreign tile edge.
                if region and owner not in (1905,1906) and owner not in pages:
                    pages[owner] = bytearray(HEADER.size)
                page = pages.get(owner)
                if page is None:
                    continue
                kind = contact_kind(raw, *FACE.unpack_from(tags, FACE.size*index))
                page.extend(RECORD.pack(index, *p, *q, *r, *ADDRESS.unpack_from(addr, 16*a),
                                        *ADDRESS.unpack_from(addr, 16*b), *ADDRESS.unpack_from(addr, 16*c), kind))
    for cell, page in pages.items():
        count = (len(page)-HEADER.size)//RECORD.size
        check(count, f'No faces in cell {cell}')
        HEADER.pack_into(page, 0, MAGIC, cell, count)
    return pages


def decode(page, cell, count, size, crc):
    check(size == HEADER.size+RECORD.size*count and count > 0 and len(page) == size
          and HEADER.unpack_from(page) == (MAGIC, cell, count) and zlib.crc32(page) == crc,
          'Invalid contact page')
    return list(RECORD.iter_unpack(memoryview(page)[HEADER.size:]))


def fingerprints(yard):
    paths = [p for p in yard.iterdir() if p.suffix.lower() in ('.bin', '.txt')
             and not p.name.startswith('Expansion')] + [yard.parent/'Landing.bin']
    return {p.name: zlib.crc32(p.read_bytes()) for p in sorted(paths)}


def export(yard, out, cells, network):
    out = out.resolve()
    check(any(out.is_relative_to(Path('Saved', key).resolve()) for key in ('Expansion01', 'Expansion02', 'Expansion03', 'LivingCounty011')), 'Write only to the private experiment')
    out.mkdir(parents=True, exist_ok=True)
    inputs = fingerprints(yard)
    mapping = identities(yard, network)
    pages = build(yard, cells)
    check(inputs == fingerprints(yard), 'Yard changed while baking')
    manifest = []
    for cell, page in sorted(pages.items()):
        count = HEADER.unpack_from(page)[2]
        row = (cell, count, len(page), zlib.crc32(page))
        decode(page, *row)
        with (out/f'Expansion-{cell}.bin').open('xb') as target:
            target.write(page)
        manifest.append('%d %d %d %d\n' % row)
    with (out/'ExpansionMapping.json').open('x', encoding='utf-8') as target:
        json.dump(mapping, target, indent=2, sort_keys=True)
    with (out/'ExpansionInputs.txt').open('x', encoding='ascii', newline='\n') as target:
        target.writelines(f'{name} {crc}\n' for name, crc in inputs.items())
    with (out/'Expansion.txt').open('x', encoding='ascii', newline='\n') as target:
        target.writelines(manifest)
    print(''.join(manifest), end='')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('yard', type=Path)
    parser.add_argument('--out', type=Path)
    parser.add_argument('--district', action='store_true', help='Page all cells except Motor Works and Canoe Landing')
    parser.add_argument('--cells', nargs='+', type=int, default=[2005])
    parser.add_argument('--network', type=Path, default=NETWORK)
    parser.add_argument('--roads01', type=Path, metavar='NEW_PROFILE',
                        help='Bake a separate marked-road variant after district paging (requires parish inputs)')
    args = parser.parse_args()
    if args.roads01 and (not args.district or args.out or args.roads01.exists() or args.yard.name != 'Yard'):
        parser.error('--roads01 needs a fresh destination, --district and in-place paging in a Yard')
    export(args.yard, args.out or args.yard, None if args.district else args.cells, args.network)
    if args.roads01:
        import roads01
        roads01.generate(args.yard.parent, args.roads01)
