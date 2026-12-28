"""Inspect real-time MapCLap CSVs offline. One file is one independently staged lap.

    python -B Tools/MapC/pace_compare.py <A.csv> <B.csv> --legs --json

This scores engine timings only. Verify the run log, complete step ledger,
profile, mirror delivery, lighting and rider views separately.
"""

import argparse
import csv
from itertools import groupby
import json
from pathlib import Path
import sys

if __package__:
    from .frame_report import read_lap, summarize
else:
    from frame_report import read_lap, summarize


def road_at(row):
    road = int(row["road"])
    direction = {1: "+", -1: "-", 0: ""}.get(row.get("direction"), "")
    return f"{direction}{road} @ {row['station']:.2f}"


def pacing(rows):
    """Measure contiguous slow stretches on the *wall* clock, including hitches.

    Count completed frame intervals in every full (start, start+1s] window
    starting at a frame boundary. Between boundaries the count cannot decrease.
    Use integer ticks at the exported 0.0001 ms precision to include exact ties.
    """
    result = summarize(rows)
    ticks = [0]
    longest = late = end = 0
    for i, row in enumerate(rows):
        ticks.append(ticks[-1] + round(row["wallMs"] * 10000))
        late = late + 1 if row["wallMs"] > 16.67 else 0
        if late > longest:
            longest, end = late, i + 1
    result.update(
        meanMs=round(ticks[-1] / len(rows) / 10000, 5),
        lateStreak=longest,
        lateFrom=road_at(rows[end - longest]) if longest else "",
        lateTo=road_at(rows[end - 1]) if longest else "",
        lateMs=round((ticks[end] - ticks[end - longest]) / 10000, 4),
        start=road_at(rows[0]), finish=road_at(rows[-1]),
        firstFrame=int(rows[0]["frame"]), lastFrame=int(rows[-1]["frame"]),
    )
    right = 0
    minimum = len(rows) + 1
    for left, start in enumerate(ticks):
        cutoff = start + 10000000
        if cutoff > ticks[-1]:
            break
        while right < len(rows) and ticks[right + 1] <= cutoff:
            right += 1
        if right - left < minimum:
            minimum = right - left
            result.update(slowestHz=minimum, slowFrom=road_at(rows[left]),
                          slowTo=road_at(rows[max(left, right - 1)]),
                          slowFrame=int(rows[left]["frame"]))
    if "mirrorFrame" in rows[0]:
        # The ID is the most recent scheduled update, not a texture readback.
        # CSV row i records the interval ending at ticks[i + 1].
        updates = [ticks[i + 1] for i in range(1, len(rows))
                   if rows[i - 1]["mirrorFrame"] != rows[i]["mirrorFrame"]]
        if len(updates) > 1:
            result["requestGapMs"] = max(b - a for a, b in zip(updates, updates[1:])) / 10000
    for field in ("hour", "sunYaw", "cell"):
        if field in rows[0]:
            result[field + "0"] = rows[0][field]
            result[field + "1"] = rows[-1][field]
    if "mps" in rows[0]:
        result["peakKmh"] = round(max(row["mps"] for row in rows) * 3.6, 3)
    return result


def target(row, lap_loss):
    """Evaluate the warmed window with lost steps from the entire lap."""
    return row["fps"] >= 60 and row["p99"] <= 16.67 and row["over33"] == 0 and lap_loss == 0


def windows(rows, legs=False, stations=(), minutes=False):
    """Apply the five-second cutoff once. A leg or minute never warms again."""
    if any(a["seconds"] > b["seconds"] for a, b in zip(rows, rows[1:])):
        raise ValueError("Elapsed lap clock moved backwards")
    warm = [r for r in rows if r["seconds"] >= 5]
    yield "full", rows
    if len(warm) < len(rows):
        yield "warmup", rows[:len(rows) - len(warm)]
    if warm:
        yield "warm", warm
    for lo, hi in stations:
        segment = [r for r in warm if lo <= r["station"] <= hi]
        if segment:
            yield f"{lo}-{hi} m", segment
    if legs:
        def road(r):
            return int(r["road"]), int(r["direction"])
        for i, ((number, direction), segment) in enumerate(groupby(warm, road), 1):
            yield f"leg {i} / {number * direction:+d}", list(segment)
    if minutes:
        for minute, segment in groupby(warm, lambda r: int(r["seconds"] // 60)):
            yield f"minute {minute+1}", list(segment)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="+", type=Path)
    parser.add_argument("--json", action="store_true")
    parser.add_argument("--legs", action="store_true", help="Split by signed road on -PaceMetrics runs")
    parser.add_argument("--minutes", action="store_true", help="Include sustained ride time slices")
    args = parser.parse_args()
    data = []
    for file in args.files:
        samples = read_lap(file)
        for span, subset in windows(samples, args.legs, minutes=args.minutes):
            row = dict(file=str(file), span=span, **pacing(subset))
            if span == "warm":
                row["lapLostInCsv"] = int(samples[-1]["dropped"])
                row["timingPassInCsv"] = target(row, row["lapLostInCsv"])
            data.append(row)
    if args.json:
        print(json.dumps(data, indent=2, allow_nan=False))
    else:
        writer = csv.DictWriter(sys.stdout, list(dict.fromkeys(k for r in data for k in r)), lineterminator="\n")
        writer.writeheader()
        writer.writerows(data)


if __name__ == "__main__":
    main()
