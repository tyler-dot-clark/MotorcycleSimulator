"""Summarize MapCLap wall-frame CSVs offline, with no Unreal dependency."""

import argparse
import csv
import math
import statistics as stats
import sys
from pathlib import Path


def read_lap(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        samples = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(stream)]
    previous = 0
    for i, row in enumerate(samples, 1):
        if (row["frame"] != i or not all(math.isfinite(v) for v in row.values())
                or row["wallMs"] <= 0 or row["dropped"] < previous):
            raise ValueError(f"Invalid sample {i} in {path}")
        row["lost"] = int(row["dropped"] - previous)
        previous = row["dropped"]
    if not samples:
        raise ValueError(f"Empty lap in {path}")
    return samples


def summarize(rows):
    """Use recorded wall intervals, including long ones. Thread times overlap."""
    if not rows:
        raise ValueError("No samples in requested window")
    wall = sorted(row["wallMs"] for row in rows)
    seconds = sum(wall) / 1000
    worst = max(rows, key=lambda r: r["wallMs"])
    result = dict(frames=len(rows), seconds=seconds, fps=len(rows) / seconds,
                  median=stats.median(wall), p95=wall[math.ceil(len(wall) * .95) - 1],
                  p99=wall[math.ceil(len(wall) * .99) - 1], worst=wall[-1],
                  road=int(worst["road"]), station=worst["station"],
                  over16=sum(t > 16.67 for t in wall), over33=sum(t > 33.3 for t in wall),
                  slow_s=sum(t for t in wall if t > 16.67) / 1000,
                  excess_s=sum(max(0, t - 16.67) for t in wall) / 1000,
                  lost=sum(r["lost"] for r in rows))
    for k in ("gameMs", "renderMs", "rhiMs", "gpuMs", "drawCalls", "primitives"):
        if k in rows[0]:
            result[k] = stats.median(r[k] for r in rows)
    if "mirrorFrame" in rows[0] and len(rows) > 1:
        # Updates are scheduled, not read back from the render target.
        updates = sum(a["mirrorFrame"] != b["mirrorFrame"] for a, b in zip(rows, rows[1:]))
        result["mirrorHz"] = updates / (seconds - rows[0]["wallMs"] / 1000)
    return {k: round(v, 5) if isinstance(v, float) else v for k, v in result.items()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", nargs="+", type=Path)
    parser.add_argument("--warm", type=float, default=5, help="Skip initial seconds once per lap")
    args = parser.parse_args()
    results = []
    for path in args.csv:
        samples = read_lap(path)
        for label, subset in (("full", samples), ("warm", [r for r in samples if r["seconds"] >= args.warm])):
            results.append(dict(file=str(path), span=label, **summarize(subset)))
    writer = csv.DictWriter(sys.stdout, list(dict.fromkeys(k for row in results for k in row)), lineterminator="\n")
    writer.writeheader()
    writer.writerows(results)


if __name__ == "__main__":
    main()
