"""Project-side acceptance and rejection cases for the two Boathouse snapshots."""
import argparse
from copy import deepcopy
from pathlib import Path
import random

import shapely as sh

try:
    from . import access
except ImportError:
    import access


def reject(function, expected):
    try:
        function()
    except ValueError as exc:
        access.check(expected in str(exc), f"Wanted {expected}, got {exc}")
        return str(exc)
    raise AssertionError(f"Unexpected acceptance, expected {expected}")


def run(package, world):
    source = access.Groundwork(world)
    terrain = access.Terrain(package)
    reports = {}
    records = {}
    for case in access.CASES:
        rows = access.read(package, case)
        records[case] = rows
        report = access.validate_data(rows, case, source, terrain)
        reports[case] = report
        # Independently reload every pilot table, then shuffle each record order.
        repeat = access.read(package, case)
        access.check(access.canonical(report) == access.canonical(
            access.validate_data(repeat, case, source, terrain)), "Unstable repeat")
        randomizer = random.Random(62)
        shuffled = {k: dict(randomizer.sample(list(v.items()), len(v))) for k, v in reversed(list(repeat.items()))}
        access.check(access.canonical(report) == access.canonical(
            access.validate_data(shuffled, case, source, terrain)), "Unstable shuffled result")
        west = report["lineage"]["segment:boathouse.west"]
        east = report["lineage"]["segment:boathouse.east"]
        access.check(west["start_m"] == 0 and west["end_m"] == east["start_m"]
                     and east["end_m"] == source.roads["FC-0062"]["length_m"]
                     and west["orientation"] == east["orientation"] == 1, "Incomplete lineage")
        access.check(len(report["routes"]) == 6 and all(
            set(r["path"]) <= set(report["public_links"]) | set(access.RIGHTS[r["holding"].split(":")[1]])
            for r in report["routes"].values()), "Improper access")
        access.check(len(set(report["public_links"])) == 4 and
                     not {"H1W", "GROVE"}.intersection(report["routes"]), "Through private land")
        for stop, path in report["routes"].items():
            print(case, stop, path["user"], " > ".join(path["path"]))

    original, moved = records.values()
    a, b = reports.values()
    new_buffer = access.shared(moved).buffer(14.)
    conflict = new_buffer.intersection(original["parcels"]["HH01"]["geom"])
    access.check(1951. < conflict.area < 1953. and new_buffer.disjoint(moved["parcels"]["HH01"]["geom"]),
                 "West lot conflict missing or unresolved")
    ids = a["objects"].keys()
    access.check(ids == b["objects"].keys() and a["places"] == b["places"], "Unstable anchors or lost identities")
    modified = {k for k in ids if a["objects"][k] != b["objects"][k]}
    expected = {"parcel:HH01", "patch:H1Y", "node:T", "node:W", "node:E", "node:HOME_W",
                "link:A1", "link:A2", "link:A3", "link:IN_W", "link:IN_E", "link:DRIVE_W",
                "entrance:HOME_W", "entrance:T", "route:fork", "segment:fork",
                "segment:boathouse.west", "segment:boathouse.east"}
    access.check(modified == expected, f"Unexpected footprint {modified ^ expected}")
    unchanged = {k: a["objects"][k]["sha256"] for k in sorted(ids-modified)}
    access.check(all(a["aprons"][k] != b["aprons"][k] for k in ("entrance:HOME_W", "entrance:HOME_E")),
                 "Both home approaches must refit")
    changes = {}
    for k in sorted(modified):
        bounds = [r["objects"][k].get("bounds") for r in reports.values()]
        if all(bounds):
            changes[k] = bounds
    distance = {n: original["nodes"][n]["geom"].distance(moved["nodes"][n]["geom"])
                for n in ("T", "HOME_W")}
    access.check(abs(distance["T"]-39.87) < .01 and abs(distance["HOME_W"]-27.14) < .01, "Move changed")
    rejected = {}

    def fail(name, expected, edit=None, barriers=()):
        candidate = deepcopy(original)
        if edit:
            edit(candidate)
        rejected[name] = reject(lambda: access.validate_data(candidate, "proposal", source, terrain, barriers), expected)

    fail("missing stop", "Destination inventory", lambda x: x["destinations"].pop("POINT"))
    fail("broken shared approach", "Unreachable", lambda x: x["links"].pop("A4"))
    access.check(all((s in rejected["broken shared approach"]) == (s in {"POINT", "BEND"})
                     for s in a["routes"]), "Wrong affected stops")

    def unseat(x):
        link = x["links"]["C"]
        coords = list(link["geom"].coords)
        p = link["geom"].interpolate(-.01)
        link["geom"] = sh.LineString(coords[:-1]+[p.coords[0]])
        link["length_m"] = link["geom"].length
    fail("near gate misses by 1 cm", "unsnapped GATE_C", unseat)
    fail("missed patch", "misses POINT", lambda x: x["nodes"]["GATE_C"].update(geom=sh.Point(-6120, -6252)))
    fail("bad stop", "Bad stop", lambda x: x["destinations"]["POINT"].update(stop_id="STOP_D"))
    fail("reversed arm", "unsnapped STOP_C", lambda x: x["links"]["ENTER_C"].update(
        geom=sh.reverse(x["links"]["ENTER_C"]["geom"])))
    fail("private shortcut", "Through private ground", lambda x: x["links"]["D"].update(
        **wrong_land(x["links"]["D"]["geom"])))
    fail("public shortcut", "Private branch", lambda x: x["links"]["A2"].update(dst="STOP_W"))
    fail("public rights", "Public/private mismatch", lambda x: x["links"]["C"].update(kind="shared_lane"))
    fail("unknown holding", "Unreachable", lambda x: x["parcels"]["AG02"].update(holding_id="HH01"))
    fail("orphan patch", "Patch outside parcel", lambda x: x["patches"]["AGP"].update(parcel_id="missing"))
    fail("mixed source", "Mixed revisions", lambda x: x.update(study_hold={}))
    fail("legacy row", "Unreviewed links", lambda x: x["links"].update(F1079=dict(
        x["links"]["C"], link_id="F1079")))
    fail("unattached tie", "Detached Boathouse", lambda x: x["nodes"]["T"].update(geom=sh.Point(-6077.,-7002.)))
    fail("old lot with new lane", "Planning overlap", lambda x: x.update(
        nodes=moved["nodes"], links=moved["links"], patches=moved["patches"]))
    for kind in ("water", "fence", "ditch", "vegetation", "building"):
        block = original["links"]["D"]["geom"].interpolate(110.).buffer(.25)
        fail(kind, "unresolved "+kind, barriers=[(kind, "control", block)])
    for name in ("legacy", "study", "proposal+revision"):
        rejected[name] = reject(lambda: access.read(package, name), "Select one")
    rejected["duplicate"] = reject(lambda: access.keyed([{"id":"Q"}, {"id":"Q"}], "id"), "duplicate")
    axis = sh.LineString([(0., 0.), (10., 0.)])
    for key, side in (("ambiguous", "left"), ("wrong side", "right")):
        rejected[key] = reject(lambda: access.attach("r", side, sh.Point(5., 1.),
                              {"a": ("r",axis), "b": ("r",axis)}, 3.), "Expected unique")
    branch = source.legs
    try:
        source.legs = {k:v for k,v in branch.items() if k != "FC-0063R"}
        fail("onward trip blocked", "No onward or return")
    finally:
        source.legs = branch
    old = access.WIDTH["FARM"]
    try:
        access.WIDTH["FARM"] = 2.5
        fail("narrow farm gate", "Study width")
    finally:
        access.WIDTH["FARM"] = old
    hold = source.nodes["N025"]["degree"]
    try:
        source.nodes["N025"]["degree"] = 2
        fail("yard converted to through road", "needs a dead end")
    finally:
        source.nodes["N025"]["degree"] = hold
    saved = terrain.layers[0][0].copy()
    try:
        terrain.layers[0][0][106:107,107:109] += 20.
        fail("bad grade", "raw profile")
    finally:
        terrain.layers[0][0][:] = saved
    result = dict(checked_cases=list(reports), full_and_shuffled_repeat=True, changed=sorted(modified),
                  before_after_bounds=changes, protected_sha256=unchanged, moved_m=distance,
                  conflict_area_m2=conflict.area, conflict_bounds=conflict.bounds, rejected=rejected,
                  digests={case:access.digest(report) for case,report in reports.items()})
    print("PASS", len(rejected), "negative cases,", len(unchanged), "stable hashes,", len(modified),
          "changed records,", round(conflict.area, 3), "m² conflict resolved")
    return dict(reports, changes=result)


def wrong_land(line):
    diverted = sh.LineString([line.coords[0], (-6510., -6578.), line.coords[-1]])
    return dict(geom=diverted, length_m=diverted.length)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    parser.add_argument("world", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    reports = run(args.package, args.world)
    args.output.mkdir(parents=True, exist_ok=True)
    for tag, report in reports.items():
        (args.output / (tag+".json")).write_text(access.canonical(report)+"\n", encoding="utf-8", newline="\n")
