"""Check a 60 Hz Workshop Drive P021 recording at the first 45 mph crossing."""

import argparse
import csv
import re
from pathlib import Path


def check(profile, gear):
    log = (profile / "run.log").read_text(encoding="utf-8", errors="replace")
    samples = {}
    for frame, mph, selected, active in re.findall(
        r"PeripheryCrossing frame=(\d+) mph=([\d.]+) gear=(\d+) active=(\d)", log
    ):
        samples[int(frame)] = (float(mph), int(selected), int(active))
    saved = profile / "Saved"
    with (saved / "Park.csv").open(newline="", encoding="utf-8-sig") as index:
        frames = [int(row["frame"]) for row in csv.DictReader(index)]
    raw = saved / "Park.bgra"
    stride = 960 * 360 * 4
    if (not frames or frames != list(range(frames[0], frames[0] + len(frames)))
            or raw.stat().st_size != stride * len(frames)
            or f"P021 capture complete written={len(frames)} missing=0" not in log
            or "LogTemp: Error:" in log or "P021 crop x=0 y=0" not in log):
        raise SystemExit("Expected a complete, consecutive top-left capture with no drive errors")

    first = next((f for f, (speed, _, _) in samples.items() if speed > 45), None)
    if first is None or first - 12 < frames[0] or first + 30 > frames[-1]:
        raise SystemExit("Missing first crossing or insufficient pre/post-roll")
    if any(frame not in samples for frame in range(first - 12, first + 31)):
        raise SystemExit("Missing speed or activation telemetry near first crossing")
    levels = []
    with raw.open("rb") as pixels:
        for frame in range(first - 12, first + 31):
            speed, selected, active = samples[frame]
            if selected != gear or active != int(frame >= first) or (frame >= first and speed < 45):
                raise SystemExit(f"Unexpected gear, speed or activation at {frame}: {samples[frame]}")
            # Noon sky across the top edge. A passing pole occupies very few columns.
            pixels.seek((frame - frames[0]) * stride)
            green = pixels.read(960 * 28 * 4)[1::4]
            levels.append(sum(green) / len(green))
    drop = max(a - b for a, b in zip(levels, levels[1:]))
    print(f"gear={gear} frame={first} mph={samples[first][0]:.3f} "
          f"top green range={min(levels):.2f}..{max(levels):.2f} max drop={drop:.2f}")
    # The original default border dropped the 8-bit mean by about 129 codes.
    if drop > 20:
        raise SystemExit("Abrupt darkening at first peripheral draw")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", type=Path)
    parser.add_argument("--gear", type=int, choices=(1, 2), required=True)
    args = parser.parse_args()
    check(args.profile, args.gear)
