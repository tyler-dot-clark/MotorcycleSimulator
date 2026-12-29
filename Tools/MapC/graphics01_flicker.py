"""Canoe Landing temporal stability tripwire for P021ShadeCheck (no video)."""
import argparse
import csv
import math
from pathlib import Path
import re


def require(ok, message):
    if not ok:
        raise ValueError(message)


def stable(moving, pixel, block, peak, count):
    # Include a margin over the corrected trail and return samples, but catch
    # the previous fixed-light instability. Motion crosses real branch edges.
    if moving:
        return 0 < pixel < 1.35 and 0 < block < .15 and peak < 10 and count < 15
    return 0 < pixel < .35 and 0 < block < .05 and peak < 4 and count == 0


def verify(path, view):
    folder = Path(path.read_text(encoding="utf-8-sig").strip()) if path.is_file() else path
    log = (folder / "run.log").read_text(errors="replace")
    moving = view == "approach"
    road, station, left, top = {
        "approach": (63, 119, 480, 130),
        "trail": (63, 145, 480, 128),
        "return": (-63, 108, 0, 130),
    }[view]
    for stamp in ("-P021ShadeCheck", "P021 capture complete written=72 missing=0",
                  "Veg06 converted=10557 fallback=0", "G01 preset=2 aa=0 quality=2 scale=100 ",
                  "Saddle DFAO weight=0.850",
                  f"P021 park road={road} station={station}.000 ", f"P021 crop x={left} y={top}",
                  "P021 cycle=0 ", "County display light=golden ", "fixedStep=0",
                  "P021 moving shade reprojection active" if moving else "P021 stationary shade history active"):
        require(stamp in log, f"{path}: missing {stamp}")
    require(not (folder / "Saved/Park.bgra").exists(), "expected statistics only")
    with (folder / "Saved/Park.csv").open() as f:
        rows = [list(map(float, row.values())) for row in csv.DictReader(f)]
    require(len(rows) == 72 and all(len(row) == 12 and all(map(math.isfinite, row))
                                    and row[0] == i and row[1] == rows[0][1]+i
                                    and row[3:6] == rows[0][3:6] and row[3] == 18
                                    for i, row in enumerate(rows)), "check samples, clock and sun")
    require(1.1 < rows[-1][2]-rows[0][2] < 1.4, "expected real-time 60 Hz cap")
    if moving:
        require(240 < math.dist(rows[0][6:9], rows[-1][6:9]) < 340, "approach did not roll")
    else:
        require(all(r[6:] == rows[0][6:] for r in rows), "view moved")
    match = re.search(r"ShadeCheck pixelRMS=([\d.]+) blockRMS=([\d.]+) peak=([\d.]+) events=(\d+) samples=72", log)
    require(match, "missing measurements")
    pixel, block, peak, count = map(float, match.groups())
    print(view, match[0])
    # Moving branches can cross adjacent pixels even in a perfectly stable render.
    # These thresholds detect a return of the observed burst, not perceptual acceptance.
    require(stable(moving, pixel, block, peak, count),
            "inspect for renewed foliage shimmer or shade flashes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("view", choices=("approach", "trail", "return"))
    parser.add_argument("run", type=Path, help="check directory or pointer file")
    args = parser.parse_args()
    verify(args.run, args.view)
