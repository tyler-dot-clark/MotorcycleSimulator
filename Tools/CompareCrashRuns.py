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


def weight(root):
    """Mechanical and cue regression on actual generated County instances."""
    files = [load(root / "Saved" / (name + ".csv"))
             for name in ("CrashFrames", "Budget", "Loads", "Cues")]
    frames, budget, loads, cues = files

    def require(test, reason):
        if not test:
            raise ValueError(f"{root.name}: {reason}")

    def num(rows):
        return [{k: float(v) for k, v in x.items()} for x in rows]

    require(set(frames) == set("Overlook Slope Bluff OverlookFixed BluffFixed Driveway Brush Trunk Steel".split())
            and sum(map(len, frames.values())) == 3900, "Incomplete weight capture")
    for name in frames:
        body = [x for x in num(budget[name]) if x["body"]]
        strikes = num(loads[name])
        heard = num(cues[name])
        require(heard, f"{name} silent")
        if name == "Brush":
            require(not body and all(not int(x["crash"]) and int(x["running"]) for x in frames[name])
                    and any(x["surface"] == 7 for x in heard), "Glance must remain rideable on the concrete bridge rail")
            continue
        require(body and all(x["caps"] == 0 for x in body), f"{name} exhausted sweep")
        require(all(x["ns"] < 30.001 for x in strikes if x["part"] == 4), f"{name} rigid mirror")
        require(all(x["ns"] < 260.001 for x in strikes if x["part"] == 3), f"{name} rigid bar")
        require(all(x["repair"] == 0 for x in strikes if x["yielded"]), f"{name} trim moved body")
        # Difference in cumulative work should explain the kinetic energy change.
        # Also compare with potential energy, allowing for discrete gravity
        # integration and split position repair. Stock fixture is 183+82 kg.
        residual = [x["kinetic"] - sum(x[field] for field in
                    ("gravity", "drag", "damping", "buoyancy", "contact")) for x in body]
        total = [r + x["gravity"] + 265 * 9.81 * x["height"] - x["repair"]
                 for x, r in zip(body, residual)]
        require(max(residual)-min(residual) < 50 and max(total)-min(total) < 600,
                f"{name} unexplained energy change")
        if name in ("Trunk", "Steel"):
            kind = 6 if name == "Trunk" else 5
            first = strikes[0]
            require(first["kind"] == kind and first["id"] and first["trunk"] == (kind == 6)
                    and first["part"] == 0 and 15.8 < first["closing"] < 16.1
                    and any(x["surface"] == kind and x["id"] == first["id"] for x in heard),
                    f"{name} instance or cue mismatch")
        if name in ("Overlook", "Bluff"):
            require(any(x["kind"] == 5 and x["part"] == 0 and x["ns"] > 5000
                        and x["work"] < 0 and x["iz"] < 0 and x["fx"] < -.6
                        and x["fy"] < -.5 for x in strikes), f"{name} missing post catch")
            require(any(x["metal"] > 0 for x in body), f"{name} no rail drag")
            require(any(x["surface"] == 8 for x in heard), f"{name} missing brush")
            for table in files:
                side = table[name + "Fixed"]
                # Each new shot must reset its audio generation, even when
                # rerunning the very same motion for another camera.
                follow = [x for x in table[name] if int(x.get("tick", x.get("step"))) <= 420]
                if table is cues:
                    require(int(side[0]["generation"]) > int(follow[0]["generation"]),
                            f"{name} did not reset sound")
                    follow = [dict(x, generation=side[0]["generation"]) for x in follow]
                require(side == follow, f"{name} witness changed replay")
        if name in ("Slope", "Bluff", "Overlook"):
            cut = next(int(x["step"]) for x in frames[name] if int(x["shutdown"]))
            require(any(x["surface"] == 2 and x["tick"] > cut and x["ns"] > 100 for x in heard),
                    f"{name} missing soil secondary after cut")
        if name == "Slope":
            tree = next(x for x in strikes if x["trunk"] and x["part"] == 4)
            require(tree["yielded"] and any(x["id"] == tree["id"] and x["part"] in (0, 1, 2, 5)
                    and x["tick"] >= tree["tick"] and x["ns"] > 1000 for x in strikes),
                    "Yielding trim lost the next load-bearing contact")
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rides", nargs=2, type=Path, metavar=("REFERENCE", "REVISED"),
                        help="Directories printed by VerifyRider (without -Crash)")
    parser.add_argument("--frames", nargs="+", type=Path,
                        help="Directories printed by VerifyCrashFrames at different rates")
    parser.add_argument("--weight", nargs="+", type=Path,
                        help="Check and compare VerifyCrashFrames -Weight directories")
    args = parser.parse_args()
    if not (args.rides or args.frames or args.weight):
        parser.error("Specify --rides, --frames or --weight")
    if args.weight:
        ref = weight(args.weight[0])
        for root in args.weight[1:]:
            if weight(root) != ref:
                raise ValueError(f"{root.name} motion, budget, load or cue mismatch")
        print(len(args.weight), "weight runs passed, 3900 steps per run, matching loads and cues")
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
