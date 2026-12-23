"""Generate the Map C network index from Groundwork alone. Run with QGIS Python."""
import argparse
from collections import Counter, defaultdict
import csv
import hashlib
import json
from pathlib import Path

import numpy as np
from osgeo import ogr


def require(ok, message):
    if not ok:
        raise ValueError(message)


def rows(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream))


def check_manifest(root):
    manifest = root / "Manifest.sha256"
    seen = set()
    for line in manifest.read_text(encoding="utf-8-sig").splitlines():
        digest, name = line.split("  ", 1)
        path = (root / name).resolve()
        require(path.is_relative_to(root) and path not in seen, f"Invalid manifest entry {name}")
        seen.add(path)
        with path.open("rb") as stream:
            require(hashlib.file_digest(stream, "sha256").hexdigest() == digest, f"Source changed: {name}")
    return {"manifest_sha256": hashlib.sha256(manifest.read_bytes()).hexdigest(), "files": len(seen)}


def cells(xy):
    """Source EN to zero-based row and column, including far edges."""
    return np.clip(np.floor((xy[..., ::-1] * [-1, 1] + 12000) / 1000), 0, 23).astype(np.int32)


def key(rc):
    return f"{rc[0]:02}_{rc[1]:02}"


def bounds(points):
    return [points.min(axis=0).tolist(), points.max(axis=0).tolist()]


def triangle_cells(triangles):
    # Conservative cell references include a straddling triangle's whole XY
    # rectangle, even when a corner cell contains none of its vertices.
    rc = cells(triangles[:, :, :2])
    lo, hi = rc.min(axis=1), rc.max(axis=1)
    result = set()
    for r0, c0, r1, c1 in np.unique(np.column_stack((lo, hi)), axis=0):
        for r in range(r0, r1 + 1):
            for c in range(c0, c1 + 1):
                result.add(key((r, c)))
    return sorted(result)


def topology(root):
    db = ogr.Open(str(root / "World/Roads.gpkg"))
    nodes, roads = {}, {}
    incidence = defaultdict(list)
    for f in db.GetLayerByName("nodes"):
        node = f["node_id"]
        require(node not in nodes, f"Duplicate node {node}")
        nodes[node] = dict(f.items(), xyz=list(f.GetGeometryRef().GetPoint()), patch=None)
    for f in db.GetLayerByName("graded_lines"):
        road = f["road_id"]
        require(road not in roads, f"Duplicate road {road}")
        require(f["direction"] in ("One-way", "Two-way"), f"Unknown direction {road}")
        axis = np.asarray(f.GetGeometryRef().GetPoints())
        require(axis.shape[1] == 3 and len(axis) >= 2 and np.isfinite(axis).all(), f"Bad axis {road}")
        for end, i, tag in (("from_node", 0, "S"), ("to_node", -1, "E")):
            node = f[end]
            require(np.allclose(axis[i], nodes[node]["xyz"], atol=1e-6, rtol=0), f"Detached {road}{tag}")
            incidence[node].append(road + tag)
        rc = cells(axis[:, :2])
        starts = np.r_[0, np.flatnonzero(np.any(np.diff(rc, axis=0), axis=1)) + 1]
        visits = [[key(rc[i]), int(i), int(j)-1] for i, j in zip(starts, [*starts[1:], len(rc)])]
        roads[road] = dict(f.items(), samples=len(axis), visits=visits, crossings=[])
    for node, data in nodes.items():
        require(len(incidence[node]) == data["degree"] and
                sorted(incidence[node]) == sorted(data["incident"].split()), f"Incidence mismatch {node}")
    return nodes, roads


def water(root, roads, nodes):
    db = ogr.Open(str(root / "World/water.gpkg"))
    crossings = {}
    for layer, treatment in (("bridge_decks", "bridge"), ("culvert_runs", "culvert")):
        for f in db.GetLayerByName(layer):
            name, road = f["key"], f["road_id"]
            require(name not in crossings and f["treatment"] == treatment, f"Invalid crossing {name}")
            require(0 <= f["start_m"] <= f["station_m"] <= f["end_m"] <= roads[road]["length_m"],
                    f"Crossing outside road {name}")
            crossings[name] = {field: f[field] for field in (
                "road_id", "water_id", "waterway", "treatment", "style", "station_m", "start_m",
                "end_m", "east_m", "north_m", "deck_z_m", "water_z_m")}
            roads[road]["crossings"].append(name)
    points = db.GetLayerByName("crossings")
    by_key = {f["key"]: f.items() for f in points}
    schedule = rows(root / "Reports/crossings.csv")
    require(len(points) == len(by_key) == len(schedule) == len(crossings), "Crossing count mismatch")
    require({row["key"] for row in schedule} == crossings.keys(), "Crossing schedule mismatch")
    for row in schedule:
        name = row["key"]
        for field, value in crossings[name].items():
            require(value == by_key[name][field] == type(value)(row[field]), f"Mismatch {name} {field}")
    for road in roads.values():
        road["crossings"].sort(key=lambda name: crossings[name]["station_m"])
    for f in db.GetLayerByName("lost_crossing"):
        road = roads[f["road_id"]]
        point = f.GetGeometryRef().GetPoint()
        ends = [road["from_node"], road["to_node"]]
        match = [n for n in ends if np.allclose(nodes[n]["xyz"], point, rtol=0, atol=1e-6)]
        require(len(match) == 1 and nodes[match[0]]["degree"] == 1, "Lost crossing joined")
        nodes[match[0]]["closure"] = f["treatment"]
    return crossings


def edge_keys(a, b):
    return (np.minimum(a, b).astype(np.uint64) << 32) | np.maximum(a, b)


def contacts(faces, owner, perimeter):
    """Audit the whole global mesh before any regional clipping or vertex remap."""
    a = faces.ravel()
    b = np.roll(faces, -1, axis=1).ravel()
    keys = edge_keys(a, b)
    order = keys.argsort()
    sorted_keys = keys[order]
    paired = np.diff(sorted_keys) == 0
    require(not np.any(paired[:-1] & paired[1:]), "Nonmanifold edge")
    left, right = order[:-1][paired], order[1:][paired]
    require(np.all(a[left] == b[right]), "Inconsistent winding")
    exposed = order[~(np.r_[False, paired] | np.r_[paired, False])]
    require(np.array_equal(keys[exposed], np.sort(edge_keys(perimeter["a"], perimeter["b"]))),
            "Verge and road edges do not match")
    x, y = owner[left // 3], owner[right // 3]
    boundary = x != y
    return Counter(tuple(sorted(pair)) for pair in zip(x[boundary].tolist(), y[boundary].tolist()))


def roadbed(root, roads, nodes):
    path = root / "Roadbed"
    xyz = np.fromfile(path / "vertices.f64", dtype="<f8").reshape(-1, 3)
    triangles = np.fromfile(path / "triangles.u32", dtype="<u4").reshape(-1, 3)
    require(np.isfinite(xyz).all() and triangles.max() < len(xyz), "Invalid global vertex")
    owner = np.empty(len(triangles), dtype=np.int32)
    records = rows(path / "parts.csv")
    parts = {}
    expected = Counter()
    shared = {tuple(sorted(r[:-1] for r in n["incident"].split())): k
              for k, n in nodes.items() if n["degree"] > 1}
    require(len(shared) == sum(n["degree"] > 1 for n in nodes.values()), "Ambiguous incident sets")
    end = 0
    for i, record in enumerate(records):
        name = record["part"]
        require(name not in parts, f"Duplicate part {name}")
        start, count = int(record["first_triangle"]), int(record["triangle_count"])
        require(start == end and count > 0, f"Bad part range {name}")
        end = start + count
        owner[start:end] = i
        points = xyz[triangles[start:end]]
        normals = np.cross(points[:, 1]-points[:, 0], points[:, 2]-points[:, 0])
        require(np.all(normals[:, 2] > 0), f"Nonpositive triangle in {name}")
        members = sorted(record["road_ids"].split())
        parts[name] = dict(roads=members, materials=sorted({roads[r]["surface"] for r in members}),
                           first_triangle=start, triangle_count=count,
                           bounds=bounds(points.reshape(-1, 3)), cells=triangle_cells(points))
        if name in roads:
            require(members == [name], f"Road ID mismatch {name}")
        else:
            signature = tuple(members)
            require(signature in shared, f"Unmatched junction patch {name}")
            node = shared.pop(signature)
            nodes[node]["patch"] = name
            parts[name]["node"] = node
            for road in members:
                expected[tuple(sorted((name, road)))] = 2
    require(end == len(triangles) and not shared and roads.keys() <= parts.keys(), "Missing road geometry")
    verge = np.fromfile(path / "verge.bin", dtype=[("a", "<u4"), ("b", "<u4"), ("tail", "V36")])
    rings = rows(path / "verge-loops.csv")
    end = 0
    for row in rings:
        require(end == int(row["first_row"]), "Missing verge row")
        ring = verge[end:end+int(row["row_count"])]
        require(np.array_equal(ring["a"], np.roll(ring["b"], 1)), f"Open verge loop {row['loop']}")
        end += len(ring)
    require(end == len(verge), "Incomplete perimeter")
    counts = contacts(triangles, owner, verge)
    names = list(parts)
    actual = Counter({tuple(sorted((names[i], names[j]))): n for (i, j), n in counts.items()})
    require(expected == actual, f"Incorrect seams: missing {expected-actual}, excess {actual-expected}")
    return parts, dict(triangles=len(triangles), contacts=len(actual), shared_edges=sum(actual.values()),
                       loops=len(rings), exposed_edges=len(verge))


def grid_index(root, roads, parts):
    grid = {r["key"]: [] for r in rows(root / "Reports/cells.csv")}
    require(grid.keys() == {key((r, c)) for r in range(24) for c in range(24)}, "Invalid Map C grid")
    visits = Counter((road, *v) for road, data in roads.items() for v in data["visits"])
    expected = Counter((row["road_id"], row["cell"], int(row["first_station"]), int(row["last_station"]))
                       for row in rows(root / "Reports/cell_routes.csv"))
    require(visits == expected, "Sampled cell visits disagree with schedule")
    for name, part in sorted(parts.items()):
        for cell in part["cells"]:
            grid[cell].append(name)
    return grid


def directions(roads, nodes):
    legs = {}
    for road, data in roads.items():
        ends = (data["from_node"], data["to_node"])
        for suffix, step in (("F", 1), ("R", -1)):
            if step == -1 and data["direction"] == "One-way":
                continue
            start, finish = ends[::step]
            legs[road+suffix] = dict(road_id=road, origin=start, destination=finish, sign=step,
                                     from_patch=nodes[start]["patch"], to_patch=nodes[finish]["patch"])
    return legs


def movements(legs):
    outgoing = defaultdict(list)
    for name, leg in legs.items():
        outgoing[leg["origin"]].append(name)
    for name, leg in legs.items():
        for after in outgoing[leg["destination"]]:
            if legs[after]["road_id"] != leg["road_id"]:
                yield name, after


def build(root):
    ogr.UseExceptions()
    source = check_manifest(root.resolve())
    nodes, roads = topology(root)
    crossings = water(root, roads, nodes)
    parts, audit = roadbed(root, roads, nodes)
    legs = directions(roads, nodes)
    return dict(version=1, units="m", axes="ENU", source=source, roads=roads, nodes=nodes,
                parts=parts, crossings=crossings, legs=legs, audit=audit, grid=grid_index(root, roads, parts))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    network = build(args.source)
    args.output.mkdir(parents=True, exist_ok=True)
    path = args.output / "network.json"
    path.write_text(json.dumps(network, allow_nan=False, sort_keys=True, separators=(",", ":")) + "\n",
                    encoding="utf-8", newline="\n")
    print(path, path.stat().st_size, "bytes", network["source"], network["audit"])


if __name__ == "__main__":
    main()
