"""Audit complete real-time Map C route 3 runs without touching the game.

Pass run directories, not profile paths. The summary goes to stdout. Optional
private detail includes surrounding frames and nearby forest events. Times in
MapCLap are sampled before the current advance. A drop first visible in row
N+1 belongs to the update at N, not necessarily to the work timed at N.
"""
import argparse
import csv
import datetime as dt
import itertools
import json
import math
import re
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def fields(line):
    return dict(re.findall(r"(\w+)=([^ \r\n]+)", line))


def clock(lines):
    phases = [fields(s) for s in lines if "Timing20 mode=Ride phase=" in s]
    require([s["phase"] for s in phases] == ["init", "warm"], "missing clock phases")
    for s in phases:
        require(int(s["requested"]) == int(s["executed"]) + int(s["discarded"]),
                "requested step discrepancy")
        require(abs(int(s["executed"]) / 120 - float(s["completed"])) < 1e-6,
                "executed time discrepancy")
    delivered = sum(float(s["gameDeltaSec"]) for s in phases)
    last = phases[-1]
    residue = float(last["sessionFraction"])
    require(0 <= residue < 1, "whole step debt")
    accounted = ((sum(int(s["requested"]) for s in phases) + residue) / 120
                 + float(last["resetSec"]))
    require(abs(delivered - accounted) < 0.000003, "lifetime time discrepancy")
    return phases


def summarize(rows, complete):
    n = len(rows)
    require(n > 0 and int(complete["frames"]) == n + 1, "missing wall intervals")
    require(all(r["frame"] == i for i, r in enumerate(rows, 1)), "frame index gap")
    require(all(all(math.isfinite(v) for v in r.values()) and r["wallMs"] > 0
                for r in rows), "invalid sample")
    require(all(a["seconds"] <= b["seconds"] for a, b in zip(rows, rows[1:])),
            "nonmonotonic game time")
    final = int(complete["dropped"])
    totals = [0] + [r["dropped"] for r in rows] + [final]
    losses = [b - a for a, b in zip(totals, totals[1:])]
    require(all(v >= 0 and int(v) == v for v in losses), "invalid drop counter")
    times = sorted(r["wallMs"] for r in rows)
    bands = [16.67, 33.33, 50, 100, 250]
    counts = [sum(t > x for t in times) for x in bands]
    series = itertools.groupby(enumerate(rows), lambda x: x[1]["wallMs"] > bands[0])
    spans = []
    for slow, group in series:
        if slow:
            indices = [i for i, r in group]
            spans.append((sum(rows[i]["wallMs"] for i in indices), indices))
    worst, indices = max(spans, default=(0, []))
    wall = math.fsum(times) / 1000
    # The original log rounds delivered time to milliseconds. The actual
    # executed count can differ by one tick due to the unlogged start fraction.
    game = float(complete["elapsed"])
    result = dict(intervals=n, wall_s=round(wall, 4), game_s=game,
                  executed_est_s=round(game - final / 120, 4),
                  p_ms=[round(times[math.ceil(n*p/1000)-1], 3) for p in (500, 950, 990, 999, 1000)],
                  above=counts, worst_run_ms=round(worst, 3), worst_run_n=len(indices),
                  worst_run_start=indices[0]+1 if indices else None,
                  first_drops=int(rows[0]["dropped"]), last_drops=int(rows[-1]["dropped"]),
                  final_drops=final, over100_min=round(counts[3]*60/wall, 4),
                  mean_threads_ms=[round(math.fsum(r[k] for r in rows)/n, 3)
                                   for k in ("gameMs", "renderMs", "gpuMs")])
    return result, losses, spans


def verify_ledger(field, meta, lifetime):
    initial, final, due, executed, lost = (int(field[k]) for k in
                                          ("initial", "final", "requested", "executed", "lost"))
    require(0 <= initial <= final <= lifetime and
            final - initial == lost == meta["final_drops"], "route drop counter mismatch")
    require(due == executed + lost, "route requested step discrepancy")
    begin, end = float(field["startFrac"]), float(field["endFrac"])
    require(0 <= begin < 1 and 0 <= end < 1, "invalid route residue")
    seconds = float(field["seconds"])
    require(abs((due + end - begin)/120 - seconds) < 1e-6 and
            abs(seconds - meta["game_s"]) < .00051, "route time discrepancy")
    return executed


def audit(folder, output=None):
    lines = (folder/"run.log").read_text(encoding="utf-8", errors="replace").splitlines()
    start = next(s for s in lines if "MapCLap start route=3 " in s)
    zero = dt.datetime.strptime(start.split("]")[0][1:], "%Y.%m.%d-%H.%M.%S:%f")
    complete = fields(next(s for s in lines if "MapCLap complete route=3 " in s))
    require(all(complete[k] == v for k, v in dict(real="1", legs="11", pad="1",
                shots="0", failures="0").items()) and abs(float(complete["progress"])-3252.81) < .02
            and any("FireTowerTest PASSED" in s for s in lines), "incomplete route")
    phases = clock(lines)
    path, = (folder/"Saved").glob("MapCLap_3_*.csv")
    with path.open(encoding="utf-8-sig", newline="") as f:
        rows = [{k: float(v) for k, v in r.items()} for r in csv.DictReader(f)]
    meta, losses, spans = summarize(rows, complete)
    lifetime = sum(int(s["discarded"]) for s in phases)
    require(lifetime >= int(complete["dropped"]), "route exceeds lifetime losses")
    ledger = next((fields(s) for s in lines if "Pacing ledger " in s), None)
    if ledger:
        meta["executed_steps"] = verify_ledger(ledger, meta, lifetime)
        meta["ledger"] = ledger
    meta.update(label=folder.name.split("-")[-1], peak_mib=float(complete["peakMiB"]),
                peak_mps=float(complete["peakMps"]), error_m=float(complete["maxErrorM"]),
                init_warm_drops=[int(s["discarded"]) for s in phases],
                outside_drops=lifetime-int(complete["dropped"]))
    device = folder/"device.csv"
    if device.exists():
        with device.open() as f:
            meta["device_mib"] = max(int(r[1]) for r in csv.reader(f))
    if output:
        output.mkdir(parents=True, exist_ok=True)
        events = []
        for s in lines:
            if any(key in s for key in ("Saddle forest detail", "Saddle window", "Capture End",
                                       "Capture Stop", "Pacing trigger", "Pacing focus",
                                       "Pacing snapshot", "LogGarbage:")) and s.startswith("[20"):
                ts = dt.datetime.strptime(s.split("]")[0][1:], "%Y.%m.%d-%H.%M.%S:%f")
                events.append(((ts-zero).total_seconds(), s.split(": ")[-1]))
        ends = list(itertools.accumulate(r["wallMs"]/1000 for r in rows))
        detail = []
        for length, group in spans:
            i, j = group[0], group[-1]
            if max(rows[k]["wallMs"] for k in group) <= 33.33 and not any(losses[i:j+3]):
                continue
            a = ends[i] - rows[i]["wallMs"]/1000
            b = ends[j]
            view = []
            for k in range(max(0,i-4), min(j+6,len(rows))):
                view.append(dict(rows[k], end_s=round(ends[k],6), lost_next=int(losses[k+1])))
            detail.append(dict(start_s=round(a,6), duration_ms=round(length,4),
                               near=[e for e in events if a-1 <= e[0] <= b+1], frames=view))
        target = output/(folder.name+".json")
        target.write_text(json.dumps(dict(summary=meta, clock=phases, completion=complete,
                                          utc=str(zero), stalls=detail), indent=2), encoding="utf-8")
    return meta


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("folders", type=Path, nargs="+")
    p.add_argument("--detail", type=Path)
    args = p.parse_args()
    for folder in args.folders:
        print(json.dumps(audit(folder, args.detail)))
