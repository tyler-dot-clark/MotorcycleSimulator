"""Compare isolated County replays at their recorded 120 Hz physics instants."""

import argparse
import csv
import math
from collections import defaultdict
from pathlib import Path


def load(file):
    cases = defaultdict(list)
    with file.open(encoding="utf-8-sig", newline="") as f:
        for row in csv.DictReader(f):
            name = row.pop("case")
            if any(not math.isfinite(float(value)) for value in row.values()):
                raise ValueError(f"{file}: non-finite reading in {name}")
            cases[name].append(row)
    return cases


def compare(a, b, is_ride=False):
    if a.keys() != b.keys() or len(a) < (23 if is_ride else 13):
        raise ValueError(f"Unexpected coverage: {list(a)}, {list(b)}")
    compared = 0
    for name, pairs in a.items():
        if is_ride and name == "Impact":
            if not any(int(x["crash"]) for x in b[name]):
                raise ValueError("Impact no longer commits")
            continue
        for step, (x, y) in enumerate(zip(pairs, b[name], strict=True), 1):
            if x != y:
                changes = {key: (x[key], y.get(key)) for key in x if x[key] != y.get(key)}
                raise ValueError(f"{name}, sample {step}: {changes}")
            if not is_ride and int(x["step"]) != step:
                raise ValueError(f"{name}: missing tick {step}")
            compared += 1
    return compared


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rides", nargs=2, type=Path, metavar=("REFERENCE", "REVISED"),
                        help="Directories printed by VerifyRider (without -Crash)")
    parser.add_argument("--frames", nargs="+", type=Path,
                        help="Directories printed by VerifyCrashFrames at different rates")
    args = parser.parse_args()
    if not (args.rides or args.frames):
        parser.error("Specify --rides or --frames")
    if args.rides:
        for hz in (30, 60, 120):
            a, b = (load(root / str(hz) / "Saved/RiderExperience2/Trace.csv") for root in args.rides)
            print(hz, "Hz clean samples identical", compare(a, b, True), "cases", len(a)-1)
    if args.frames:
        if len(args.frames) < 2:
            parser.error("At least two frame runs required")
        paths = iter(args.frames)
        a = load(next(paths) / "Saved/CrashFrames.csv")
        for root in paths:
            b = load(root / "Saved/CrashFrames.csv")
            print(root.name, "aligned physics samples identical", compare(a, b), "cases", len(a))


if __name__ == "__main__":
    main()
