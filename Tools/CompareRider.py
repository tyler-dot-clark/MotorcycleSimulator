"""Compare two VerifyRider sessions with identical rates and control inputs."""
import csv
import sys
from pathlib import Path


def read(session, hz):
    cases = {}
    with (session / str(hz) / "Saved/RiderExperience2/Trace.csv").open() as f:
        for row in csv.DictReader(f):
            case = row.pop("case")
            cases.setdefault(case, []).append({k: float(v) for k, v in row.items()})
    return cases


def compare(before, after, hz):
    a, b = read(before, hz), read(after, hz)
    if len(a) != 23 or a.keys() != b.keys():
        raise ValueError("Incomplete or mismatched exercise sets")
    keys = "t x y z mph gear rpm accel bank gap front back surface crash shift forkRate frontN".split()
    total = 0
    for case, rows in b.items():
        if len(a[case]) != len(rows):
            raise ValueError(f"Frame count mismatch in {case}")
        for old, new in zip(a[case], rows):
            total += 1
            for key in keys:
                if old[key] != new[key]:
                    raise ValueError(f"{hz} Hz {case} {new['t']}s mismatch in {key}")
    print(hz, "Hz matched", total, "physical samples across", len(b), "exercises")
    for case in ("Gentle", "Lift"):
        # Match the first renewed contact to the model's event clock.
        start = next(i for i, row in enumerate(b[case]) if row["age"] >= 0)
        if not start or b[case][start-1]["front"] or not b[case][start]["front"]:
            raise ValueError("Touchdown does not agree with contact")
        def differences(i):
            return {k: b[case][i][k]-a[case][i][k] for k in ("eyeX","eyeZ","eyePitch")}
        contact = b[case][start]
        peak = max(range(start, len(b[case])), key=lambda i: b[case][i]["landing"])
        tail = [i for i, row in enumerate(b[case]) if row["age"] >= .8]
        worst = {k: max(abs(differences(i)[k]) for i in tail) for k in differences(peak)}
        print(case, "contact s", round(contact["t"]+1/hz-contact["age"],4),
              "closing", contact["closing"], "peak age", b[case][peak]["age"],
              "eye deltas cm/deg", {k: round(v, 4) for k,v in differences(peak).items()},
              "residual after 800ms", {k: round(v, 4) for k,v in worst.items()})
    for case in ("Cruise30","Cruise60","Cruise80","Cruise100","Overrun"):
        row = b[case][-1]
        print(case, {k: row[k] for k in ("mph","dx","dz","nod","tuck","air","exposure","turbulence")})
    held = b["Cruise100"]
    print("100 mph 90% tuck s", next(row["t"]+1/hz for row in held if row["tuck"] >= .9))
    print("manual eye X cm", min(r["eyeX"] for r in b["Weight"]), max(r["eyeX"] for r in b["Weight"]))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("CompareRider.py <Previous session> <New session>")
    baseline, revised = map(Path, sys.argv[1:])
    rates = sorted(int(p.name) for p in revised.iterdir() if p.is_dir() and p.name.isdigit())
    if not rates:
        raise ValueError("No cadence folders")
    for rate in rates:
        compare(baseline, revised, rate)
