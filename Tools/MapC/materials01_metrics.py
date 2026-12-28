"""Read completed Materials 01 Map C timing and optional mirror checks offline.

python -B Tools/MapC/materials01_metrics.py A B --delivery AD BD --json

Use folders or launcher pointer files. Each timed run gets one separate
-P2Delivery diagnostic in the same input order if supplied. No files written.
The report measures simulation and render throughput, not display scan-out.
"""

import argparse
import csv
from datetime import datetime, timezone
from hashlib import sha256
import json
import math
from pathlib import Path
import re
from statistics import mean

if __package__:
    from .pace_compare import pacing, read_lap, windows
    from .frame_report import summarize
else:
    from pace_compare import pacing, read_lap, windows
    from frame_report import summarize


def text(path):
    return path.read_text(encoding="utf-8-sig", errors="replace").strip()


def fields(line):
    return dict(re.findall(r"(\w+)=(\S+)", line))


def check(condition, problem):
    if not condition:
        raise ValueError(problem)


def memory(folder):
    """nvidia-smi measures the whole board, not UE's texture allocation."""
    path = folder / "memory.csv"
    if path.exists():
        for row in csv.reader(text(path).splitlines()):
            if len(row) == 4 and all(x.strip().isdigit() for x in row[1:]):
                stamp = datetime.fromisoformat(row[0])
                if stamp.tzinfo:
                    yield stamp, int(row[1]) / 1048576, int(row[2]), int(row[3])


def timing(rows, observations):
    # Never use slow windows or estimate mirror rates across the gap between laps.
    stats = summarize(rows)
    stats.pop("mirrorHz", None)
    stats.pop("lost")  # Use the whole-lap ledger below, including the last update.
    stats.pop("over33")  # Legacy helper counts >33.3, the Materials brief uses >33.33.
    wall = sorted((r["wallMs"] for r in rows), reverse=True)
    stats.update(low1Fps=round(1000 / mean(wall[:math.ceil(len(rows) / 100)]), 4),
                 over33_33=sum(t > 33.33 for t in wall), memorySamples=len(observations),
                 devicePeakMiB=max((o[2] for o in observations), default=None),
                 workingSetPeakMiB=max((o[1] for o in observations), default=None))
    return stats


def mirror_trace(log):
    """Match both interior RGB checksums to GT submission frames (PerfRear.inl)."""
    trace = {}
    for line in re.findall(r"P2Delivery (frame=.*)", log):
        item = fields(line)
        frame = int(item["frame"])
        check(frame not in trace and int(item["request"]) <= frame, "bad readback order")
        trace[frame] = item
    check(trace, "no mirror readbacks")
    return trace


def delivery(rows, trace):
    # A gap or unbound pane invalidates the result. Never infer fresh images
    # from capture requests or count the transition across staged laps.
    counts = dict(left=0, right=0, requests=0, mismatch=0)
    duration = 0
    for row in rows:
        frame = int(row["ueFrame"])
        a, b = trace.get(frame - 1), trace.get(frame)
        check(a and b and a["bound"] == b["bound"] == "3", f"missing or unbound mirror at {frame}")
        dt = float(b["time"]) - float(a["time"])
        check(dt > 0 and float(b["hz"]) == 30, f"bad mirror time or setting at {frame}")
        duration += dt
        requested = b["request"] != a["request"]
        left, right = (b[p] != a[p] for p in ("left", "right"))
        counts["requests"] += requested
        counts["left"] += left
        counts["right"] += right
        counts["mismatch"] += not (left == right == requested)
    return dict(intervals=len(rows), seconds=round(duration, 6), **counts,
                leftHz=round(counts["left"] / duration, 4), rightHz=round(counts["right"] / duration, 4))


def laps(folder, log):
    starts = re.findall(r"^\[([0-9.:-]+)\].*?MapCLap start (.*)", log, re.M)
    ledgers = re.findall(r"Pacing ledger (.*)", log)
    files = re.findall(r"MapCLap pace .*? csv=(MapCLap_[0-9_]+\.csv)", log)
    ends = re.findall(r"MapCLap complete (.*)", log)
    check(len(starts) == len(ledgers) == len(files) == len(set(files)) == len(ends) > 0,
          "incomplete or duplicate timing data")
    for (stamp, start), ledger, filename, end in zip(starts, ledgers, files, ends):
        rows = read_lap(folder / "Saved" / filename)
        s, l, e = map(fields, (start, ledger, end))
        lost = int(l["lost"])
        check(s["real"] == e["real"] == "1" and s["captures"] == e["shots"] == e["failures"] == "0"
              and int(e["frames"]) == len(rows) + 1 and s["route"] == e["route"]
              and all(b["ueFrame"] == a["ueFrame"] + 1 for a, b in zip(rows, rows[1:])),
              f"invalid or non-realtime lap {filename}")
        check(int(l["requested"]) - int(l["executed"]) == int(l["final"]) - int(l["initial"])
              == int(e["dropped"]) == lost >= rows[-1]["dropped"]
              and abs(float(l["seconds"]) - float(e["elapsed"])) < .001
              and abs(float(l["seconds"]) * 120 - int(l["requested"])
                      - float(l["endFrac"]) + float(l["startFrac"])) < .0002, f"ledger mismatch {filename}")
        start = datetime.strptime(stamp, "%Y.%m.%d-%H.%M.%S:%f").replace(tzinfo=timezone.utc)
        warm = dict(windows(rows)).get("warm")
        check(warm and len(warm) >= 2, f"no warmed data {filename}")
        first = rows[0]
        site = f"FC-{int(first['road']):04d} @ {first['station']:.1f} m"
        info = dict(site=site, route=int(s["route"]), startHour=first["hour"], endHour=rows[-1]["hour"],
                    fullLost=lost, fullRequested=int(l["requested"]), fullExecuted=int(l["executed"]),
                    fullPeakMps=float(e["peakMps"]), fullErrorM=float(e["maxErrorM"]))
        yield start, info, warm


def read_run(path, diagnostic):
    folder = Path(text(path)) if path.is_file() else path
    log = text(folder / "run.log")
    match = re.search(r"LogInit: Command Line: (.*)", log)
    check(match and "FireTowerTest PASSED" in log, "incomplete run")
    command = match[1]
    flags = command.split()
    active = "Materials01 active=1 lane=/Game/ArtLab/Materials01/M_Lane.M_Lane" in log
    check(active == ("-Materials01" in flags) and "Materials01 active=0" not in log,
          "unexpected material selection or fallback")
    if active:
        check("field=/Game/ArtLab/Materials01/M_Field.M_Field" in log and
              "parking=/Game/ArtLab/Materials01/M_Strip.M_Strip" in log, "partial surface set")
    check(("-P2Delivery" in flags) == diagnostic, "keep -P2Delivery separate from timed runs")
    check(not any(x in flags for x in ("-P021Capture", "-MapCShots", "-P021Events", "-P2Hands",
                                      "-SaddleMirrorTrace", "-SaddleFreezeMirrors", "-MapCPacingTrace")),
          "recording or extra diagnostic flags in timing data")
    check(all(x in flags for x in ("-MapCReal", "-PaceMetrics", "-ResX=1920", "-ResY=1080",
                                   "-Vegetation06", "-Lighting01", "-Performance021")), "wrong timing preset")
    check(all(x in log for x in ("AA=TAA scale=100 grass=2 trees=2 shadows=2 mirrors=30 Hz",
                                 "Veg06 converted=10557 fallback=0", "mirrors=live 576x176")),
          "unverified vegetation, rear view or graphics settings")
    af = re.findall(r'r\.MaxAnisotropy = "(\d+)"', log)
    pool = re.findall(r'streamingpoolsizemb="(\d+)"', log)
    uncapped = 't.MaxFPS = "0"' in log and 'r.VSync = "0"' in log
    common = sorted(x for x in flags if x not in ("-P2Delivery", "-Materials01", "-AF8")
                    and not x.startswith(("-UserDir=", "-abslog=")))
    profile = (folder / "Saved/Automation/CountyGraphics.json").read_bytes()
    signature = sha256(profile + repr(common).encode()).hexdigest()[:16]
    dll = text(folder / "DLL.sha256")
    check(re.fullmatch("[0-9a-fA-F]{64}", dll), "invalid DLL hash")
    report = dict(run=path.name, candidate="-Materials01" in flags, dll=dll, settings=signature,
                  dusk="-Dusk021" in flags,
                  uncappedConfirmed=uncapped, anisotropy=int(af[-1]) if af else None,
                  poolMiB=int(pool[-1]) if pool else None,
                  poolWarnings=len(re.findall(r"texture streaming pool.*over|page pool overflow", log, re.I)),
                  laps=[])
    trace = mirror_trace(log) if diagnostic else None
    samples = list(memory(folder))
    combined, observations = [], []
    for start, info, warm in laps(folder, log):
        if diagnostic:
            info.update(delivery(warm, trace))
        else:
            seen = [s for s in samples if warm[0]["seconds"] <= (s[0] - start).total_seconds() <= warm[-1]["seconds"]]
            stats = pacing(warm)
            info.update(timing(warm, seen), requestHz=stats["mirrorHz"])
            for k in ("slowestHz", "slowFrom", "slowTo", "lateStreak"):
                info[k] = stats.get(k)
            if info["site"].startswith("FC-0022 "):
                band = [r["wallMs"] for r in warm if r["road"] == 22 and 142 <= r["station"] <= 146]
                info.update(frames142to146=len(band), worst142to146Ms=max(band, default=None))
            observations.extend(seen)
        combined.extend(warm)
        report["laps"].append(info)
    if "-LightingPace" in flags and "-PaceSingle" not in flags:
        check([lap["site"] for lap in report["laps"]] ==
              ["FC-0022 @ 70.0 m", "FC-0022 @ 90.0 m", "FC-0202 @ 143.0 m"], "wrong route 11 starts")
    total = delivery(combined, trace) if diagnostic else timing(combined, observations)
    total["fullLost"] = sum(lap["fullLost"] for lap in report["laps"])
    report["total"] = total
    if diagnostic:
        report["readWarnings"] = len(re.findall("P2Delivery (?:unreadable|skipped)", log))
    return report


def viewer_rows(runs, diagnostics):
    """Only label matched F and Materials 01 timings as a direct comparison."""
    if [r["candidate"] for r in runs] != [False, True] or not all(r["dusk"] for r in runs):
        return []
    metrics = []

    def compare(data, label, key, decimals=2):
        a, b = [r["total"][key] for r in data]
        if a is not None and b is not None:
            metrics.append([label, f"{a:.{decimals}f}", f"{b:.{decimals}f}", f"{b-a:+.{decimals}f}"])

    for name, key in (("Average FPS", "fps"), ("1% low FPS", "low1Fps"), ("Median ms", "median"),
                      ("p95 ms", "p95"), ("p99 ms", "p99"), ("Worst ms", "worst"),
                      ("Median game ms", "gameMs"), ("Median render ms", "renderMs"),
                      ("Median GPU ms", "gpuMs"), ("Median draws", "drawCalls")):
        compare(runs, name, key)
    for name, key in (("Peak sampled GPU MiB", "devicePeakMiB"), ("Frames >16.67 ms", "over16"),
                      ("Frames >33.33 ms", "over33_33"), ("Lost steps incl. warmup", "fullLost")):
        compare(runs, name, key, 0)
    if diagnostics:
        compare(diagnostics, "Left mirror Hz", "leftHz")
        compare(diagnostics, "Right mirror Hz", "rightHz")
        compare(diagnostics, "Mirror mismatches", "mismatch", 0)
    return metrics


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runs", nargs="+", type=Path)
    parser.add_argument("--delivery", nargs="+", type=Path, default=[])
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()
    if args.delivery and len(args.delivery) != len(args.runs):
        parser.error("supply one mirror diagnostic per timed run")
    try:
        runs = [read_run(p, False) for p in args.runs]
        diagnostics = [read_run(p, True) for p in args.delivery]
        for run, diag in zip(runs, diagnostics):
            check(all(run[k] == diag[k] for k in ("candidate", "dll", "settings", "anisotropy")),
                  f"mirror diagnostic does not match {run['run']}")
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.error(str(exc))
    differences = [k for k in ("settings", "dll", "anisotropy", "uncappedConfirmed", "poolMiB")
                   if len({r[k] for r in runs}) > 1]
    if args.json:
        report = dict(runs=runs, delivery=diagnostics, differences=differences,
                      metrics=[] if differences else viewer_rows(runs, diagnostics))
        print(json.dumps(report, indent=2, allow_nan=False))
        return
    print("Warmed after 5 s per lap. Full step loss includes warmup. 1% low = 1000 / slowest 1% mean ms.")
    print("Thread/GPU columns are medians. Peak MiB samples the entire GPU. Pool counts are log warnings only.")
    if differences:
        print("Different inputs:", ", ".join(differences))
    for r in runs:
        print(r["run"], "candidate" if r["candidate"] else "control", "uncapped confirmed", r["uncappedConfirmed"],
              "AF", r["anisotropy"], "pool warnings", r["poolWarnings"])
        print("site                  fps  1%low   p50   p95   p99   max  >16.67 >33.33 lost game render GPU calls MiB")
        for m in [*r["laps"], r["total"]]:
            print(f"{m.get('site','Combined'):20} {m['fps']:5.2f} {m['low1Fps']:5.2f}",
                  *(f"{m[k]:5.2f}" for k in ("median", "p95", "p99", "worst")),
                  *(f"{m[k]:5}" for k in ("over16", "over33_33", "fullLost")),
                  *(f"{m[k]:5.2f}" for k in ("gameMs", "renderMs", "gpuMs")), m["drawCalls"], m["devicePeakMiB"])
            if "requestHz" in m:
                print("  Worst second", m["slowestHz"], "FPS", m["slowFrom"], "to", m["slowTo"],
                      "mirror requests", m["requestHz"], "Hz")
    for d in diagnostics:
        print(d["run"], "mirror texture readbacks at submission, warnings", d["readWarnings"])
        for m in [*d["laps"], d["total"]]:
            print(m.get("site", "Combined"), "L/R Hz", m["leftHz"], m["rightHz"], "mismatched intervals", m["mismatch"])


if __name__ == "__main__":
    main()
