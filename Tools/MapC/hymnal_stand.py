"""QGIS Python: hymnal_stand.py MDGold MDGoldWarm MEGold MEGoldWarm

Track the Dogwood follow-up's stand on straight-ahead -WoodPass approaches.
Supply unique run suffixes, with the control first. Run separately per sky.
Optional -StandProbe logs cross-check model, page, shadow, bounds and bands.
For stills, pass only -StandViews runs, e.g. MDProbe1 MDProbe4 MDProbe5.
All outputs stay in Saved. Values describe this small sample only.
"""
import argparse
from collections import Counter
import csv
from pathlib import Path
import re

import numpy as np
from PIL import Image, ImageDraw
import shapely as sh

import hymnal
from living_landscape import roots
from region import check
from test_living import plants
from test_woodland import view
from SaddleGap.crown_metric import basis


OUT = Path('Saved/Land07/Stand')
C = np.array([-2495.25, -11560.82])  # survey east, north
F = np.array([.46555658, -.88501812])
R = np.array([F[1], -F[0]])
UE = np.array([1, -1])  # east, south, metres
STATIONS = [430, 445.72, 458, 486, 526]


def sample(data, r2):
    rows = plants(data)
    points = roots(rows)
    inside = (abs((points-C) @ F-29.25) <= 10) & (abs((points-C) @ R) <= 7.5)
    indices = np.flatnonzero(inside & (rows['stand'] == 65) & np.isin(rows['code'], [38, 60]))
    xy = points[indices]*UE
    shrubs = rows[indices]
    check(len(xy) and min(shrubs['distance']) >= 15, 'Missing or changed interior shrubs')
    thorn = shrubs['code'] == 60
    models = np.where(thorn, 'ValleyShrubWoodThorn',
                      np.where(shrubs['variant'] < 47, 'ValleyShrubSumacGapWoodCore', 'ValleyShrubOakWoodCore'))
    bands = np.column_stack((np.where(thorn, 96, 112), np.where(thorn, 147, 150)))
    print(len(xy), 'sampled shrubs', Counter(models.tolist()), 'UE range', xy.min(0), xy.max(0))
    with (OUT/'roots.csv').open('w', newline='') as fp:
        out = csv.writer(fp)
        out.writerow('row x y model radius height road_distance start end'.split())
        for i, pos, model, shrub, band in zip(indices, xy, models, shrubs, bands):
            out.writerow([i, *pos, model, shrub['radius'], shrub['height'], shrub['distance'], *band])
    lane = sh.LineString(hymnal.plan(r2, False)['lanes'][0]['xy'])
    for station in STATIONS:
        distance = np.linalg.norm(xy-view(lane, station, 1)[0]*UE, axis=1)
        print('plan', station, fade(distance, bands))
    return xy, models, bands


def fade(distance, bands):
    """Beyond, in band, near and mean linear weight. No clipping/occlusion model."""
    start, end = bands.T
    weight = np.ones_like(distance)
    np.divide(end-distance, end-start, out=weight, where=end > start)
    weight = weight.clip(0, 1)
    return (int(sum(weight == 0)), int(sum((weight > 0) & (weight < 1))),
            int(sum(weight == 1)), round(float(weight.mean()), 4))


def projection(pose):
    # Track two 8 x 2.2 m camera-facing windows, one at the sampled stand
    # and a second 13 m across the trunks. Nominal level helmet pitch, roll
    # and horizontal FOV. The camera height and yaw come from each real pose.
    centers = np.array([C+29.25*F-R*u for u in [0, 13]])*UE
    pitch, roll = pose[4:6] if len(pose) == 6 else (-13., 0.)
    depth, side, up = basis(pitch, pose[3], roll) @ (np.c_[centers, [231.55]*2]-pose[:3]).T
    x, y = 960+960*side/depth, 540-960*up/depth
    dx, dy = 960*4/depth, 960*1.1/depth
    boxes = np.rint(np.c_[x-dx, y-dy, x+dx, y+dy]).astype(int)
    check(min(depth) > 0 and np.all(boxes >= 0) and np.all(boxes <= [1920,1080]*2), 'Window out of view')
    return boxes


def green(image, box):
    # sRGB green-like pixels, affected by grass, sky, grade, shadows,
    # occluders, JPEG and registration. Review crops alongside this proxy.
    red, green, blue = np.asarray(image.crop(tuple(box)), float).transpose(2, 0, 1)
    return round(100*float(((green > red+3) & (green > blue+5)).mean()), 2)


def check_probe(log, xy, expected, page, bands):
    records = re.findall(r'Stand root (\S+) ([-.\d]+) ([-.\d]+) z=[-.\d]+ key=(.+?) '
                         r'band=(\d+)\.\.(\d+) shadow=(\d) bounds=(.+)', log)
    actual = []
    for point, model, band in zip(xy, expected, bands):
        row = [line for line in records if line[0] == model and
               np.linalg.norm(np.asarray(line[1:3], float)-point) < .002]
        check(len(row) == 1, f'{point} {model}: found {len(row)} probe matches')
        name, x, y, key, start, end, shadow, bounds = row[0]
        check(key == page and shadow == '0', f'{point} {key} shadow={shadow}')
        check(np.max(np.abs(np.array([start, end], int)-100*band)) <= 1, f'{name} band {start}..{end}')
        actual.append(re.findall(r'[XYZ]=\s*([-.\d]+)', bounds))
    extent = np.array(actual, float)
    check(extent.shape == (len(xy),3) and extent.min() > 0, 'Invalid extent')
    print('verified', len(xy), page, 'UE box half-extents', extent.min(0), extent.max(0))


def groups(log, xy, models, bands):
    """Return independent root weights for detail and persistent cards."""
    split = '-HymnalMargins' in log
    if split:
        check(re.search(r'Hymnal brush partitions=[1-9]\d*', log), 'Inactive split')
    probe = re.search(r'-StandProbe=(\d+)', log)
    full = probe and int(probe[1]) == 3 and not split
    scale = (.51, .78, 1., 1.19)[int(re.search(r'County display .*?trees=(\d)', log)[1])]
    tiers = [('detail', 'SaddleBrushFill' if split else '', 125, bands*0 if full else bands)]
    if split:
        tiers.append(('frame', 'SaddleBrushFrame', 1000, np.tile([242,346], (len(xy),1))))
    for tier, prefix, size, band in tiers:
        (ix, iy), = np.unique((xy//size).astype(int), axis=0)
        key = f'X={ix} Y={iy} Z={size}'
        events = re.findall(r'SG forest frame=(\d+) add=(\d) block='+key+r' dist=([\d.]+)', log)
        print(tier, key, 'events', events or 'no recorded changes')
        if probe:
            names = [prefix+model+('Pinned' if full else '') for model in models]
            check_probe(log, xy, names, key, band*scale)
        yield tier, band*scale, [(int(frame), int(add)) for frame, add, _ in events]


def stills(tag, folder, log, display, xy, tiers):
    views = re.findall(r'Living view (\S+) station=([\d.]+) dir=1 head=0\.00 eye=([-\d.,]+) aim=([-\d.,]+) hour=([\d.]+)', log)
    paths, poses, scores = [], [], []
    for name, station, eye, aim, hour in views:
        if not 420 <= float(station) <= 526:
            continue
        path, = folder.rglob(name+'.png')
        pitch, yaw, roll = map(float, aim.split(','))
        pose = np.array([*map(float, eye.split(',')), yaw, pitch, roll])
        distance = np.linalg.norm(xy-pose[:2], axis=1)
        with Image.open(path) as image:
            check(image.size == (1920,1080), 'Need 1080p capture')
            image = image.convert('RGB')
            scores.append([float(station), *[green(image, box) for box in projection(pose)],
                           *[fade(distance, band)[-1] for _, band, _ in tiers]])
        paths.append(path)
        poses.append([float(station), float(hour), 0, len(poses), *pose])
    check(len(poses) == 9, 'Incomplete straight-ahead stills')
    with (OUT/f'{tag}.csv').open('w', newline='') as fp:
        out = csv.writer(fp)
        out.writerow(['station','stand%','adjacent%', *[tier+'_weight' for tier, *_ in tiers]])
        out.writerows(scores)
    print(tag, 'station, stand %, adjacent %, weights', scores)
    return display, np.arange(len(poses)), np.array(poses), paths, set(range(len(poses)))


def approach(tag, folder, stand):
    xy, models, bands = stand
    log = (folder/'run.log').read_text(encoding='utf-8-sig', errors='replace')
    check('FireTowerTest PASSED' in log, 'Missing completed verification')
    check('-HymnalDogwood' in log and 'Hymnal dogwood fork=56 limb=48 sapling=58 upright=60' in log,
          'Missing Dogwood control')
    display = re.search(r'County display (light=\S+ AA=\S+ scale=\S+ grass=\d trees=\d shadows=\d mirrors=\d+)', log)
    print(tag, display[1])
    tiers = list(groups(log, xy, models, bands))
    if '-StandViews' in log:
        return stills(tag, folder, log, display[1], xy, tiers)
    poses = np.array(re.findall(r'Wood eye (\d+) ([-.\d]+) ([-.\d]+) ([-.\d]+) yaw=([-.\d]+) head=([-.\d]+)', log), float)
    frames = re.findall(r'Living motion Living_0_(\d+) t=([\d.]+) station=([\d.]+) dir=(-?1) '
                        r'speed=([\d.]+) frame=(\d+)', log)
    paths = sorted(folder.rglob('Living_0_*.jpg'))
    check(len(frames) == len(paths) == len(poses) > 0, 'Missing motion frames')
    ids, times, stations, signs, speeds, counters = np.array(frames, float).T
    check((ids == np.arange(len(ids))).all() and (ids == poses[:,0]).all(), 'Pose sequence')
    # The subsequent turnaround uses a different station origin.
    window = np.flatnonzero((stations >= 400) & (stations <= 526.5) & (signs > 0))
    window = np.split(window, np.flatnonzero(np.diff(window) > 1)+1)[0]
    check(len(window) > 20 and max(abs(poses[window,5])) < .1, 'Short or off-axis sample')
    cadence = int(round(1/np.median(np.diff(times[window]))))
    check(np.allclose(np.diff(times[window]), 1/cadence, atol=.0002), 'Uneven capture cadence')
    gaps = window[:-1][np.diff(counters[window]) != 1]
    if '-MailboxPass' in log:
        i, = gaps
        hold = re.findall(r'Mailbox hold (\d+) s=([\d.]+) t=([\d.]+) eye=X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)', log)
        check([entry[0] for entry in hold] == ['1','60'] and hold[0][1:] == hold[1][1:] and
              counters[i+1]-counters[i] == 61 and np.allclose(np.array(hold[0][1:], float),
              [stations[i], times[i], *poses[i,1:4]], atol=.001, rtol=0), 'Hold drift')
        for label in ('01','60'):
            path, = folder.rglob('Mailbox_'+label+'.jpg')
            with Image.open(path) as held:
                print('hold', label, stations[i], 'green %', [green(held, box) for box in projection(poses[i,1:5])])
    else:
        check(not len(gaps), 'Unexpected render frame gaps')
    print('sampled', len(window), 'frames at', cadence, 'Hz')
    keyframes = set(window[np.argmin(abs(stations[window]-s))] for s in STATIONS)
    values = []
    with (OUT/f'{tag}.csv').open('w', newline='') as fp:
        out = csv.writer(fp)
        labels = [tier+'_'+field for tier, *_ in tiers for field in ('page','beyond','band','near','weight')]
        out.writerow('id frame t station speed eyeX eyeY eyeZ yaw nearest furthest'.split()+labels+['stand%', 'adjacent%'])
        for i in window:
            pose = poses[i,1:5]
            d = np.linalg.norm(xy-pose[:2], axis=1)
            check(paths[i].stem == f'Living_0_{i:04d}', f'Unexpected frame {i}')
            with Image.open(paths[i]) as image:
                check(image.size == (1920,1080), 'Need 1080p capture')
                values.append([green(image, box) for box in projection(pose)])
            row = []
            for tier, band, events in tiers:
                # Already resident at log start is possible. No event is not a removal.
                active = next((state for frame, state in reversed(events) if frame <= counters[i]), '?')
                row.extend([active, *fade(d, band)])
            out.writerow([i, int(counters[i]), times[i], stations[i], speeds[i], *pose,
                          round(min(d), 2), round(max(d), 2), *row, *values[-1]])
            if i in keyframes:
                print(i, stations[i], 'page and weights', row, 'green %', values[-1])
    values = np.array(values)
    for n in (1, cadence):
        delta = values[n:]-values[:-n]
        # Exclude pairs spanning a stationary hold from instantaneous spikes.
        # Longer windows measure distance travelled in one simulation second.
        if n == 1:
            delta[np.diff(counters[window]) != 1] = -np.inf
        for j, label in enumerate(('stand', 'adjacent')):
            peak = delta[:,j].argmax()
            a, b = window[peak], window[peak+n]
            print(label, f'peak gain over {n} samples', round(delta[peak,j], 2), 'pp', a, b, stations[a], stations[b])
            if n == cadence:
                keyframes.update((a, b))
    return display[1], window, np.c_[stations, signs, speeds, poses[:,:5]], paths, keyframes


def compare(runs):
    sky, window, route, _, _ = next(iter(runs.values()))
    keys = sorted(set.union(*(item[-1] for item in runs.values())))
    image = Image.new('RGB', (600*len(runs), 134*len(keys)))
    draw = ImageDraw.Draw(image)
    for column, (tag, (display, ids, poses, paths, _)) in enumerate(runs.items()):
        check(sky == display and np.array_equal(window, ids) and np.array_equal(route[window], poses[ids]),
              f'{tag} mismatched sky, quality, speed or pose')
        for row, i in enumerate(keys):
            x, y = column*600, row*134
            draw.text((x+5,y+3), f'{tag}   #{i}   {poses[i,0]} m    stand (cyan) / adjacent (gold)')
            with Image.open(paths[i]) as frame:
                image.paste(frame.crop((660,265,1260,379)), (x,y+20))
            for box, color in zip(projection(poses[i,4:]), ('cyan', 'gold')):
                draw.rectangle(tuple(box+[x-661,y-246,x-660,y-245]), outline=color)
    image.save(OUT/('_'.join(runs)+'.png'))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('tags', nargs='+')
    parser.add_argument('--data', type=Path, default=Path('Saved/Land05/Woodland'))
    parser.add_argument('--r2', type=Path, default=Path('Saved/Land02/Flint-County-Working-Land-R2/Hymnal'))
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    stand = sample(args.data, args.r2)
    runs = {}
    for tag in args.tags:
        check(re.fullmatch(r'[\w-]+', tag), 'Expected a run suffix')
        folder, = Path('Saved/SaddleGap01/Runs').glob('*-'+tag)
        runs[tag] = approach(tag, folder, stand)
    compare(runs)
