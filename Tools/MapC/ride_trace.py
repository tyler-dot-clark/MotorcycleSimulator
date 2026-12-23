"""Read real MapCDrive traces with the QGIS Python used for the bake.

    python-qgis-ltr.bat -B Tools/MapC/ride_trace.py Saved/Land02/H5 Saved/SaddleGap01/Runs/*-Hymnal*Before --csv Saved/Land03/Before.csv

Supply the matching active bake per group of runs. Keep each run.log beside
its Saved directory. Station is local to TR-07. Positive offset is right
when leaving Bellflower.
Tire and chord errors use the actual contact line and the unmodified 1.6%
crown. Speed, line and error percentiles use 120 Hz samples. D2 is the
absolute second difference f(s-.5)-2f(s)+f(s+.5), sampled
every 10 cm of road. It rejects constant grade and keeps short spatial changes.
It is neither acceleration nor a comfort threshold. Wheel heave/pitch are
deck-relative, rendered chassis and helmet quantities are world space.
"""
import argparse
import csv
from glob import glob
from pathlib import Path

import numpy as np
from region import address, check
from test_ride_quality import Surface


SECTIONS = [('interior', 24, 527), ('drive2', 207, 221), ('quiet', 245, 265),
            ('bend', 318, 370), ('farm', 503, 517)]


def read(path):
    with path.open(encoding='utf-8-sig') as file:
        names = file.readline().strip().split(',')
        values = np.loadtxt(file, delimiter=',')
    check(values.ndim == 2 and values.shape[1] == len(names) and np.isfinite(values).all(),
          f'Invalid samples in {path}')
    return np.rec.fromarrays(values.T, names=names)


def completion(run, route):
    lines = (run/'run.log').read_text(encoding='utf-8-sig', errors='replace').splitlines()
    result, = [line.split('MapCLap complete ')[1] for line in lines if 'MapCLap complete ' in line]
    log = dict(token.split('=', 1) for token in result.split())
    check(log['route'] == route and log['real'] in ('0', '1') and
          log['shots'] == log['failures'] == '0', f'Failed or unmatched run {run}')
    return log


def contacts(row, steps):
    row.update(steps=len(steps), peak_mps=steps.mps.max(), median_mps=np.median(steps.mps))
    for wheel in ('front', 'rear'):
        load = steps[wheel+'N']
        row[wheel+'_min_N'] = load.min()
        row[wheel+'_max_N'] = load.max()
        row[wheel+'_lost'] = np.count_nonzero(steps[wheel+'Contact'] == 0)
        row[wheel+'_unreachable'] = np.count_nonzero(steps[wheel+'Reach'] == 0)


def timing(row, wall):
    row['wall_samples'] = len(wall)
    for p in (50, 95, 99, 100):
        row[f'wall_p{p}_ms'] = np.percentile(wall, p)
    row['over_16_67_ms'] = np.count_nonzero(wall > 16.67)


def magnitude(row, key, values, station):
    i = np.argmax(abs(values))
    row[key+'_p95'] = np.percentile(abs(values), 95)
    row[key+'_peak'] = abs(values[i])
    row[key+'_at_m'] = station[i]


def spatial(row, station, lo, hi, **series):
    # Repeated poses on fast render frames have no new spatial information.
    # Keep the last view at each position. Require a continuous traversal.
    check(np.all(np.diff(station) >= 0) and station[0] <= lo-.5 and station[-1] >= hi+.5,
          'Incomplete or non-monotone TR-07 pass')
    moved = np.diff(station) > 0
    keep = np.r_[moved, True] if row['direction'] == 'out' else np.r_[True, moved]
    grid = np.arange(lo*10-5, hi*10+6) * .1
    for key, value in series.items():
        v = np.interp(grid, station[keep], value[keep])
        magnitude(row, key+'_D2', v[:-10] - 2*v[5:-5] + v[10:], grid[5:-5])


def probes(mesh, steps, total):
    # StepLive samples P +/- 70 cm along the incoming pitched heading before
    # integrating. Only the very first entering pose is absent from the trace.
    current, previous = steps[1:], steps[:-1]
    xy = np.column_stack((previous.x, previous.y))
    yaw = np.radians(previous.yaw)
    span = 1.4 * np.cos(np.radians(previous.actorPitch))
    half = .5 * span[:, None] * np.column_stack((np.cos(yaw), np.sin(yaw)))
    front, rear = xy+half, xy-half
    z, _ = mesh.sample(np.vstack((front, rear)))
    gap = 1000 * abs(z-np.r_[current.frontZ, current.rearZ])
    total.update(probes=len(z), max_mesh_gap_mm=gap.max())
    check(gap.max() < .01, f'Check bake and pose timing, support mismatch {gap.max():.6f} mm')
    return front, rear, span


def sections(axis, steps, station, patches, frames, wall, sign):
    take = (steps.road == 3) & (steps.dir == sign) & (station > 22) & (station < 529)
    idx = np.flatnonzero(take)[::sign]
    check(len(idx) > 1 and idx.min() > 0 and np.all(np.diff(idx) == sign), 'Missing or split pass')
    current, previous = steps[idx], steps[idx-1]
    front_xy, rear_xy, span = (p[idx-1] for p in patches)
    # region.address uses north-positive world data. Exported Y is south-positive.
    s, left = address(axis, np.column_stack((previous.x, previous.y))).T
    patch_s, patch_left = address(axis, np.vstack((front_xy, rear_xy))).T
    check(np.max(abs(patch_left)) < 2.65 and np.all(current.frontKind == 1) and
          np.all(current.rearKind == 1), 'Probe left the sealed crown')
    design = np.interp(patch_s, axis[:, 0], axis[:, 3]) - .016 * abs(patch_left)
    front, rear = np.split(design, 2)
    error = 1000 * (np.r_[current.frontZ, current.rearZ] - design)
    deck = np.degrees(np.arctan2(front-rear, span))
    chord = current.chord - deck
    measured = np.degrees(np.arctan2(current.frontZ-current.rearZ, span))
    reached = (current.frontReach == 1) & (current.rearReach == 1)
    # Printed patch heights reproduce pitch tightly. The actor transform has
    # a separate .003 degree gate in FireTowerVerification::Motion.
    check(np.all(abs(measured[reached]-current.chord[reached]) < 1.e-6) and
          np.all(abs(previous.actorPitch[reached]-current.chord[reached]) < .003),
          'Tire chord does not match support heights and entering pose')
    center = np.interp(s, axis[:, 0], axis[:, 3]) - .016*abs(left)
    if frames is not None:
        live = (frames.step > 0) & take[frames.step.astype(int)-1]
        f = frames[live][::sign]
        fs = station[f.step.astype(int)-1]
    for name, lo, hi in SECTIONS:
        row = dict(section=name, direction='out' if sign == 1 else 'back', start_m=lo, end_m=hi)
        select = (s >= lo) & (s <= hi)
        offset = -left[select]
        contacts(row, current[select])
        row.update(min_mps=current.mps[select].min(), min_offset_m=offset.min(),
                   median_offset_m=np.median(offset), max_offset_m=offset.max(),
                   crossings=np.count_nonzero(np.diff(np.signbit(offset))))
        tire = (patch_s >= lo) & (patch_s <= hi)
        magnitude(row, 'support_mm', error[tire], patch_s[tire])
        peak = np.argmax(abs(error[tire]))
        row['support_peak_offset_m'] = -patch_left[tire][peak]
        row['support_signed_mm'] = error[tire][peak]
        magnitude(row, 'chord_deg', chord[select], s[select])
        spatial(row, s, lo, hi, heave_mm=current.heave*1000, pitch_deg=current.pitch,
                ground_mm=previous.z*1000, design_mm=center*1000,
                chord_deg=current.chord, design_deg=deck)
        if frames is not None:
            view = (fs >= lo) & (fs <= hi)
            timing(row, wall[f.frame[view].astype(int)-1])
            row['max_view_spacing_m'] = np.max(np.diff(fs[view]))
            spatial(row, fs, lo, hi, chassis_mm=f.chassisZ*1000, chassis_deg=f.chassisPitch,
                    helmet_mm=f.helmetZ*1000, helmet_deg=f.helmetPitch)
        yield row


def analyse(mesh, run):
    saved = run/'Saved'
    paths = list(saved.glob('RideSteps_*.csv'))
    check(len(paths) == 1, f'Need one RideSteps trace in {saved}')
    path = paths[0]
    route = path.stem.split('_')[-1]
    check(route in ('7', '8', '9'), 'Expected route 7, 8 or 9')
    log = completion(run, route)
    steps = read(path)
    count, drops = int(log['frames']), int(log['dropped'])
    check(np.array_equal(steps.step, np.arange(1, len(steps)+1)) and
          np.all(np.diff(steps.frame) >= 0) and 1 <= steps.frame[0] <= steps.frame[-1] <= count and
          abs(len(steps) + drops - 120*float(log['elapsed'])) < 1.1,
          'Missing or out-of-order steps')
    for key in ('frontContact', 'rearContact', 'frontReach', 'rearReach'):
        check(np.isin(steps[key], (0, 1)).all(), f'Invalid {key}')
    frames = wall = None
    total = dict(section='whole', direction='both' if route != '9' else 'host', dropped=drops)
    contacts(total, steps)
    patches = probes(mesh, steps, total)
    print(f'\n{run.name}  route {route}  {len(steps)} steps  peak {total["peak_mps"]:.2f} m/s'
          f'  contact losses F/R {total["front_lost"]}/{total["rear_lost"]}'
          f'  unreachable {total["front_unreachable"]}/{total["rear_unreachable"]}')
    print('Checked {probes} patches, max mesh gap {max_mesh_gap_mm:.7f} mm'.format(**total))
    if log['real'] == '1':
        frames = read(saved/f'RideFrames_{route}.csv')
        pace, = saved.glob(f'MapCLap_{route}_*.csv')
        lap = read(pace)
        wall = lap.wallMs
        # MapCLap writes each wall interval at the start of the NEXT frame.
        check(np.array_equal(frames.frame, np.arange(1, count+1))
              and (wall > 0).all() and (frames.dt > 0).all()
              and frames.dropped[-1] == drops and np.all(np.diff(frames.dropped) >= 0)
              and np.array_equal(lap.frame, frames.frame[:-1])
              and np.array_equal(lap.dropped, frames.dropped[:-1])
              and np.array_equal(frames.step, np.searchsorted(steps.frame, frames.frame, side='right')),
              'Frame and fixed-step indices disagree')
        live = frames[frames.step > 0]
        last = steps[live.step.astype(int)-1]
        for key in ('road', 'dir', 'station', 'offset', 'mps'):
            check(np.array_equal(last[key], live[key]), f'Frame pose mismatch in {key}')
        timing(total, wall)
        total.update(frames=count, frames_without_step=np.count_nonzero(np.diff(frames.step, prepend=0) == 0))
        print('Wall {wall_samples} samples p50/p95/p99/max ms {wall_p50_ms:.2f}/'
              '{wall_p95_ms:.2f}/{wall_p99_ms:.2f}/{wall_p100_ms:.2f}, '
              '{over_16_67_ms} over 16.67 ms, {dropped} dropped steps'.format(**total))
    else:
        print(f'Batched, fixed steps only, {drops} dropped')
    yield total
    if route == '9':
        check(not np.any(steps.road == 3), 'Control entered TR-07')
        return
    print('dir  section    m/s   offset m  crosses   peaks: support mm @ m   chord deg   '
          'heave D2 mm   pitch D2 deg   helmet D2 mm / deg')
    # At the turning pad interpolated road addresses can fall inside the lane
    # interval. Use the recorded physical position to exclude those poses.
    station = address(mesh.lane, np.column_stack((steps.x, steps.y)))[:, 0]
    for sign in (1, -1):
        for row in sections(mesh.lane, steps, station, patches, frames, wall, sign):
            print(('{direction:4} {section:9} {median_mps:5.2f} {median_offset_m:9.3f} '
                   '{crossings:7} {support_mm_peak:17.3f} @ {support_mm_at_m:6.2f} {chord_deg_peak:10.4f} '
                   '{heave_mm_D2_peak:12.3f} {pitch_deg_D2_peak:14.4f} '
                   + ('{helmet_mm_D2_peak:12.3f} / {helmet_deg_D2_peak:.4f}' if frames is not None else ''))
                  .format(**row))
            yield row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('runs', nargs='+', help='Run directories or glob patterns')
    parser.add_argument('--csv', type=Path, help='Optional per-pass summary with p95 and peak stations')
    parser.add_argument('--require-quality', action='store_true',
                        help='Also reject contact loss, drops and deviations beyond the surface sweep limits')
    args = parser.parse_args()
    mesh = Surface(args.data)
    rows = []
    for pattern in args.runs:
        runs = sorted(glob(pattern))
        check(runs, f'No run matches {pattern}')
        for run in map(Path, runs):
            rows.extend(dict(run=run.name, **r) for r in analyse(mesh, run))
    if args.csv:
        with args.csv.open('w', newline='', encoding='utf-8') as file:
            writer = csv.DictWriter(file, fieldnames=dict.fromkeys(k for r in rows for k in r))
            writer.writeheader()
            writer.writerows(rows)
    if args.require_quality:
        failures = []
        for row in rows:
            if row['section'] == 'whole':
                keys = ('front_lost', 'rear_lost', 'front_unreachable', 'rear_unreachable', 'dropped')
                failures.extend(f"{row['run']} {k}={row[k]}" for k in keys if row[k])
            elif row['section'] == 'interior':
                for k, limit in [('support_mm_peak', .5), ('support_mm_p95', .1),
                                 ('chord_deg_peak', .025), ('chord_deg_p95', .005)]:
                    if row[k] > limit:
                        failures.append(f"{row['run']} {row['direction']} {k}={row[k]:.6f} exceeds {limit}")
        if failures:
            raise SystemExit('\n'.join(failures))


if __name__ == '__main__':
    main()
