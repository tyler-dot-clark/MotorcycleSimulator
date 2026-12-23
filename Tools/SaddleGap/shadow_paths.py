"""Frame-indexed Saddle Gap shadow replays. Run from the project root."""
from argparse import ArgumentParser
from math import ceil
from pathlib import Path

# A change in ownership can force an early refresh. Include the three crossings.
SURVEY = [(3100, 3210), (3220, 3110), (4299, 4605), (4610, 4308),
          (6680, 6550), (6550, 6680), (2350, 2480), (2480, 2350)]
EXTENDED = [(2950, 3095), (4190, 4320), (4320, 4180), (4420, 4530),
            (3190, 3000), (4720, 4860), (4860, 4690)]
# Initial approach, last update, sign, metres per frame, frames, lead-in to threshold.
MOTION = [(3100, 3116.8, 1, .33, 44, 5), (3160, 3092, -1, .33, 44, 5),
          (4490, 4542.6, 1, .33, 44, 5), (4570, 4534.4, -1, .33, 44, 5),
          (3100, 3116.8, 1, .05, 28, .55), (4490, 4542.6, 1, .05, 28, .55),
          (6660, 6630, -1, .33, 36, 5), (4730, 4750, 1, .33, 36, 5)]
REVERSE = [(4420, 4366.4, -1, .33, 44, 5), (4420, 4366.4, -1, .05, 28, .55),
           (6660, 6630, -1, .05, 24, .60), (4730, 4750, 1, .05, 24, .60)]
PROBE = """1 0 3100 1 0
1 1 3108.4 1 0
1 2 3116.8 1 0
1 3 3125.2 1 1
1 4 3133.6 1 1
2 0 4440 1 0
2 1 4534.2 1 0
2 2 4542.6 1 0
2 3 4551 1 1
2 4 4559.4 1 1
3 0 4560 -1 0
3 1 4534.4 -1 0
3 2 4526 -1 1
3 3 4517.6 -1 1
3 4 4509.2 -1 1
4 0 4420 -1 0
4 1 4366.4 -1 0
4 2 4358 -1 1
4 3 4349.6 -1 1
4 4 4358 1 1
4 5 4366.4 1 1
4 6 4358 -1 1
4 7 4358 1 1
5 0 6600 -1 0
5 1 6630 -1 1
6 0 4750 1 0
6 1 4760 1 1
7 0 3070 1 0
7 1 3100 1 1
7 2 3125.2 1 1"""


def survey(legs, step):
    for course, (a, b) in enumerate(legs, 1):
        sign = 1 if b > a else -1
        yield f'{course} 0 {a} {sign} 0'
        for i in range(1, ceil(abs(b - a) / step) + 1):
            yield f'{course} {i} {a + sign * i * step:.4f} {sign} 1'


def motion(clips, mode=2):
    for course, (base, anchor, sign, step, count, lead) in enumerate(clips, 1):
        start = anchor + sign * (8 - lead)
        for i, s in enumerate((base, anchor, start)):
            yield f'{course} {i} {s:.4f} {sign} 0'
        for i in range(count):
            yield f'{course} {i+3} {start + sign * step * i:.4f} {sign} {mode}'


if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('destination', type=Path)
    out = parser.parse_args().destination
    out.mkdir(parents=True, exist_ok=False)
    paths = dict(survey=survey(SURVEY, 8.4), extended=survey(EXTENDED, 12.5),
                 motion=motion(MOTION), reverse=motion(REVERSE),
                 probe=PROBE.splitlines(), diag=PROBE.splitlines()[:15],
                 pin=PROBE.splitlines()[5:23])
    # Fixed light and advancing cycle. Stop the helmet at the return for
    # a clock-only update, then reverse to test hysteresis on the same cut.
    short = [(a, b, sign, .33, 18, 2.5)
             for a, b, sign, *_ in (MOTION[0], MOTION[2], REVERSE[0], MOTION[7])]
    for name, mode in [('sky', 2), ('cycle', 3)]:
        paths[name] = list(motion(short, mode))
    paths['cycle'] += [f'5 {i} 4358.0000 -1 3' for i in range(110)]
    for name, path in paths.items():
        (out / (name + '.txt')).write_text('\n'.join(path) + '\n', encoding='ascii')
