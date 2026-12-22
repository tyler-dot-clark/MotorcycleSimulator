"""Check world-space ISM and collision evidence from two -FireTowerM6Scenery runs.

Use the D/E Saved/TowerM6Scenery.csv paths followed by the two data directories.
Pass --same for independent repeats, unedited parity, or a restored generation.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import sys

import numpy as np
import shapely as sh

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'FireTowerM5'))
from build import _records, LAYOUT, CELLS


def scene(path):
    rows = path.read_bytes().splitlines()
    if not rows or len(set(rows)) != len(rows):
        raise ValueError(f'Empty or duplicate instances in {path}')
    counts = Counter(r.split(b',', 2)[1].decode() for r in rows)
    if counts['tree'] != counts['trunk'] or min(counts[k] for k in ('tree', 'solid', 'under')) < 1:
        raise ValueError(f'Incomplete scene {path} {counts}')
    # Ignore array index and transient crash ID. Compare role, stable model or
    # contact material, pose, scale and owner. Round-trip units are metres.
    digest = hashlib.sha256(b'\n'.join(sorted(rows))).hexdigest()
    return set(rows), dict(counts=counts, sha256=digest)


def geometry(folder):
    footprint, riding = [], []
    for tile in CELLS:
        v, f, *_, meta = _records((folder / (tile + '.cell')).read_bytes(), b'QTCELL05',
                                  LAYOUT + [('u1', 4)])
        branch = meta[:, 0] == 2
        if not branch.any():
            continue
        faces = sh.polygons(v[f[branch, :3], :2])
        footprint.append(faces)
        riding.append(faces[np.isin(meta[branch, 1], (1, 3, 4))])
    return np.concatenate(footprint), sh.STRtree(np.concatenate(riding))


def points(rows):
    return sh.points(np.array([r.split(b',', 5)[3:5] for r in rows], dtype=float))


def compare(original, candidate, before, after, same=False):
    a, original_stats = scene(original)
    b, new_stats = scene(candidate)
    old, old_lane = geometry(before)
    new, new_lane = geometry(after)
    footprint = sh.STRtree(np.concatenate((old, new)))
    for records, lane in ((a, old_lane), (b, new_lane)):
        overlap, _ = lane.query(points(records), predicate='intersects')
        if len(overlap):
            raise ValueError(f'WO lane contains {len(set(overlap))} plant or collision centers')
    result = dict(before=original_stats, after=new_stats, retained=len(a & b))
    for name, changed in (('removed', a - b), ('added', b - a)):
        counts = Counter(r.split(b',', 2)[1].decode() for r in changed)
        if changed:
            records = sorted(changed)
            # Quantized render-instance coordinates and slightly offset rail faces.
            hit, _ = footprint.query(points(records), predicate='dwithin', distance=.02)
            outside = set(range(len(records))) - set(hit)
            if outside:
                examples = [records[i] for i in sorted(outside)[:5]]
                raise ValueError(f'{len(outside)} {name} outside old/new footprint: {examples}')
        result[name] = counts
    result['by_tile'] = {
        tile: dict(stable=sum(r.startswith(f'{i},'.encode()) for r in a & b),
                   changes=sum(r.startswith(f'{i},'.encode()) for r in a ^ b))
        for i, tile in enumerate(CELLS)}
    if same and a != b:
        raise ValueError(f'Expected identical scene. {result}')
    return result


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for arg in ('original', 'candidate', 'before', 'after'):
        p.add_argument(arg, type=Path)
    p.add_argument('--same', action='store_true')
    print(json.dumps(compare(**vars(p.parse_args())), indent=2))

