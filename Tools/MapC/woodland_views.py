"""Check the matched 1080p helmet evidence, independent of the generator.

stills takes one or more -LivingViews noon runs. motion takes a matched
before/after pair of -WoodPass directories, with or without -WoodGlance.
These are file and sampling checks. Review the frames for visible defects.
"""
import argparse
from pathlib import Path
import re

import numpy as np
from PIL import Image

from region import check


def log(folder):
    body = (folder/'run.log').read_text(encoding='utf-8-sig', errors='replace')
    check('FireTowerTest PASSED' in body and 'rejected=0' in body, str(folder))
    return body


def bright(image, box):
    # sRGB sample of warm, exposed soil and straw. Reject saturated greens,
    # sky blue and dark bark. This is a proxy, not a plant segmentation.
    red, green, blue = np.asarray(image.crop(box).convert('RGB'), float).transpose(2, 0, 1)
    return 100*np.mean((red > 135) & (green > 115) & (abs(red-green) < 24) &
                       (blue > 65) & (blue < .87*red))


def stills(folder):
    body = log(folder)
    scores = []
    for index, station, yaw, boxes in [
            (4, 404, 38, [(500,308,837,326), (950,330,1110,348)]),
            (6, 526, 0, [(615,292,1335,310)])]:
        name = f'Saddle_C1_{index:02d}_FC0003'
        check(re.search(fr'Living view {name} station={station}\.0 dir=1 head={yaw}\.00 .*hour=12\.000',body),
              'Expected a noon LivingViews pose at '+name)
        path, = folder.rglob(name+'.png')
        with Image.open(path) as image:
            check(image.size == (1920,1080), 'Expected 1080p')
            scores.extend(bright(image, box) for box in boxes)
    print(folder.name, 'bright % at stand, open lawn, turn', np.round(scores, 2))


def motion(folder):
    body = log(folder)
    samples = re.findall(r'Living motion Living_0_(\d+) t=([\d.]+) station=([\d.]+) dir=(-?1) '
                         r'speed=([\d.]+) frame=(\d+) mirror=(\d+) added=(\d+) removed=(\d+)', body)
    poses = re.findall(r'Wood eye (\d+) ([-.\d]+) ([-.\d]+) ([-.\d]+) yaw=([-.\d]+) head=([-.\d]+)', body)
    paths = sorted(folder.rglob('Living_0_*.jpg'))
    check(len(samples) == len(paths) == len(poses) > 250, 'Missing motion frames')
    data, eyes = np.array(samples,float), np.array(poses,float)
    for i, path in enumerate(paths):
        check(path.stem == f'Living_0_{i:04d}' and path.stat().st_size > 0, 'Missing image '+str(i))
    ids, times, station, sign, speed, frame, mirror, added, removed = data.T
    check((ids == np.arange(len(ids))).all() and (eyes[:,0] == ids).all(), 'Sequence numbers')
    check(np.max(abs(np.diff(times)-.05)) < .0002 and (np.diff(frame) == 1).all(), 'Capture cadence')
    # Rear view samples wall time. The first screenshot follows accelerated
    # preroll at 311 m. Report its age separately and check the entire
    # requested 320 m to turn to 320 m interval at capture cadence.
    check((frame[1:] == mirror[1:]).all() and min(speed) > 0., 'Mirror refresh or speed')
    print('Initial mirror age (render frames)', int(frame[0]-mirror[0]))
    glance = '-WoodGlance' in body
    check(np.max(abs(eyes[:,5]-(38. if glance else 0.))) < .1, 'Head drift')
    check(station[0] <= 320 and sign[0] == 1, 'Missing fresh approach')
    if glance:
        check(station[-1] >= 450 and min(sign) == 1, 'Incomplete glance')
    else:
        check(station[-1] <= 320 and sign[-1] == -1 and max(station) > 550 and
              'legs=4 pad=1' in body, 'Missing turn or return')
    if '-WoodRepeat' in body:
        check('Woodland warm traversal passed' in body, 'No warm traversal')
    print(folder.name, len(paths), 'frames', round(len(paths)/20,2), 's',
          'stations', station[0], max(station), station[-1], 'page events', sum(added+removed > 0))
    return np.column_stack([data[:,:5], eyes[:,1:]])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode', choices=['stills','motion'])
    parser.add_argument('folders', nargs='+', type=Path)
    args = parser.parse_args()
    if args.mode == 'stills':
        for folder in args.folders:
            stills(folder)
    else:
        one, two = args.folders
        check((one/'Saved/Automation/CountyGraphics.json').read_bytes() ==
              (two/'Saved/Automation/CountyGraphics.json').read_bytes(), 'Graphics mismatch')
        first, second = motion(one), motion(two)
        check(first.shape == second.shape and np.array_equal(first,second),
              'Different route, speed, timing or camera')
        print('Matched route and rider pose at logged precision')
