"""Verify paired -LivingViews -DogwoodViews captures from the same Woodland 02 bake."""
import argparse
from pathlib import Path
import re

import numpy as np
from PIL import Image

from region import check, woods
from woodland_views import bright, log


def verify(data, control, candidate):
    rows = np.fromfile(data/'Woods.bin', dtype=woods.ROW, offset=12)
    near = rows[rows['distance'] < 15.]
    counts = tuple(np.count_nonzero((near['stand'] == stand) & (near['code'] == code))
                   for stand, code in [(65, 58), (65, 59), (64, 35), (64, 51)])
    check(all(counts), 'Missing near-edge reference population')
    signature = 'Hymnal dogwood fork=%d limb=%d sapling=%d upright=%d ' % counts
    a, b = log(control), log(candidate)
    check('Hymnal dogwood ' not in a and b.count(signature) == 1, 'Wrong variant or population')
    check((control/'Saved/Automation/CountyGraphics.json').read_bytes() ==
          (candidate/'Saved/Automation/CountyGraphics.json').read_bytes(), 'Different graphics')
    for body in (a, b):
        check('-DogwoodViews' in body and f'Living Landscape 02 woodland active plants={len(rows)}' in body
              and re.search(r'-SaddleGap="?' + re.escape(str(data.resolve())) + r'"?(?=\s)', body, re.I)
              and 'Dogwood envelope mismatch' not in body,
              'Wrong bake, views or envelope')
    forest = re.findall(r'Saddle forest near=.*', a)
    check(len(forest) == 1 and forest == re.findall(r'Saddle forest near=.*', b), 'Different forest totals')
    lines = re.findall(r'Living view Saddle_C1_.*', a)
    check(len(lines) == 14 and lines == re.findall(r'Living view Saddle_C1_.*', b), 'Different view poses')
    print(signature, 'matched graphics, forest totals and 14 poses')
    for index in range(14):
        name = f'Saddle_C1_{index:02d}_FC0003.png'
        frames = []
        for folder in (control, candidate):
            path, = folder.rglob(name)
            with Image.open(path) as im:
                check(im.size == (1920, 1080), name)
                frames.append(im.convert('RGB'))
        if index in (2, 10):
            # Require rendered differences at both edges, excluding the sky and instruments.
            x, y = [np.asarray(im, dtype=np.int16)[160:410, 40:1080] for im in frames]
            delta = np.max(np.abs(x-y), axis=2)
            check(np.count_nonzero(delta > 20) > 500, f'No visible treatment at {name}')
            print(name, 'pixels changed >20/255', np.count_nonzero(delta > 20))
        if index == 6 and 'hour=12.000' in lines[index]:
            for box in [(500, 308, 837, 326), (950, 330, 1110, 348)]:
                print('404 m bright %', box, [round(bright(frame, box), 2) for frame in frames])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'control', 'candidate'):
        parser.add_argument(key, type=Path)
    verify(**vars(parser.parse_args()))
