"""Independent regression checks against First-Loop CSVs and the reviewed Groundwork revision."""
import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path

import numpy as np

from network import contacts, directions, movements, require, rows, triangle_cells


REFERENCE = "7ef295d174e7e01c167e24b1479d9f34fa5563b9af12982586052da72a4631d4"


def coverage(data):
    require(data["version"] == 1 and data["source"] == {"manifest_sha256": REFERENCE, "files": 849},
            "Changed source or schema. Recheck the reference tables before comparison.")
    roads, nodes, legs = data["roads"], data["nodes"], data["legs"]
    require(len(roads) == 202 and len(nodes) == 163 and len(legs) == 400, "Network counts")
    require(abs(sum(r["length_m"] for r in roads.values())-247810.914) < .0005, "Station length")
    require(Counter(r["surface"] for r in roads.values()) ==
            {"Asphalt": 162, "Gravel": 29, "Chip seal": 9, "Dirt": 2}, "Surface totals")
    require(Counter(r["degree"] for r in nodes.values()) == {1: 45, 2: 11, 3: 91, 4: 16}, "Node degrees")
    require(len({cell for r in roads.values() for cell, _, _ in r["visits"]}) == 217, "Centerline cells")
    require(Counter(r["treatment"] for r in data["crossings"].values()) ==
            {"bridge": 10, "culvert": 25}, "Crossing count")
    require(data["audit"] == dict(triangles=1005697, contacts=359, shared_edges=718,
                                  loops=41, exposed_edges=498287), "Road-top seams")
    require(len(data["parts"]) == 320 and
            sum(n["patch"] is not None for n in nodes.values()) == 118, "Patch count")
    require(len(data["grid"]) == 576 and sum(map(bool, data["grid"].values())) == 218, "Road-top grid")
    require("FC-0062" in data["grid"]["18_05"], "Boathouse Lane pavement beyond centerline cells")
    require({i for i, n in nodes.items() if n.get("closure") == "Keep closed"} == {"N110", "N111"},
            "Old Stokes Bridge closures")
    require(all({l["origin"], l["destination"]} != {"N110", "N111"} for l in legs.values()),
            "Old Stokes Bridge gap")
    pairs = defaultdict(list)
    for name, road in sorted(roads.items()):
        pairs[tuple(sorted((road["from_node"], road["to_node"])))].append(name)
    require(sorted(v for v in pairs.values() if len(v) > 1) ==
            [[f"FC-{a:04}", f"FC-{b:04}"] for a, b in
             [(32, 34), (147, 148), (150, 151), (153, 154), (157, 159), (166, 171)]], "Parallel roads")
    for start, end in (("origin", "destination"), ("destination", "origin")):
        graph = defaultdict(set)
        for leg in legs.values():
            graph[leg[start]].add(leg[end])
        reached, pending = set(), ["N025"]
        while pending:
            n = pending.pop()
            reached.add(n)
            pending.extend(graph[n] - reached)
        require(reached == nodes.keys(), f"N025 connectivity via {start}: missing {nodes.keys()-reached}")


def compare_leg(row, data):
    leg = data["legs"][row["leg"]]
    road = data["roads"][leg["road_id"]]
    sign = leg["sign"]
    expected = dict(road_id=leg["road_id"], road=road["name"], direction="forward" if sign == 1 else "reverse",
                    origin=leg["origin"], destination=leg["destination"], from_patch=leg["from_patch"] or "",
                    to_patch=leg["to_patch"] or "", surface=road["surface"], shoulder=road["shoulder"],
                    cells_in_order=" ".join(v[0] for v in road["visits"][::sign]),
                    crossings_in_order=" ".join(road["crossings"][::sign]))
    for key, value in expected.items():
        require(row[key] == value, f"{row['leg']} {key}: got {value!r}, expected {row[key]!r}")
    require(abs(float(row["length_m"])-road["length_m"]) <= .00005, f"Length of {row['leg']}")
    return road["length_m"]


def compare(data, reference):
    legs = data["legs"]
    traversals = rows(reference / "directions.csv")
    require(Counter(r["leg"] for r in traversals) == Counter(legs.keys()), "Direction IDs")
    for row in traversals:
        compare_leg(row, data)
    turns = rows(reference / "movements.csv")
    require(len(turns) == 747 and Counter((r["incoming"], r["outgoing"]) for r in turns)
            == Counter(movements(legs)), "Incoming/outgoing movement pairs")
    changes = 0
    for row in turns:
        node = data["nodes"][row["node"]]
        loc = [float(row[k]) for k in ("east_m", "north_m", "height_m")]
        require(node["patch"] == row["patch"] and np.allclose(node["xyz"], loc, atol=.000005, rtol=0),
                f"Patch mismatch {row['patch']}")
        for side, field, port in (("in", "incoming", "destination"), ("out", "outgoing", "origin")):
            leg = legs[row[field]]
            road = data["roads"][leg["road_id"]]
            require(leg[port] == row["node"] and road["surface"] == row[side+"_surface"],
                    f"Movement mismatch {row}")
        changes += row["in_surface"] != row["out_surface"]
    require(changes == 134, "Mixed surface turn count")
    routes = defaultdict(list)
    for row in rows(reference / "rides.csv"):
        routes[row["ride"]].append(row)
    require(len(routes) == 8 and sum(map(len, routes.values())) == 89, "Missing itinerary")
    lengths = {}
    for ride, steps in sorted(routes.items()):
        last, length = None, 0.
        for i, row in enumerate(sorted(steps, key=lambda r: int(r["sequence"])), 1):
            require(int(row["sequence"]) == i and (last is None or row["origin"] == last),
                    f"Disconnected ride at {ride} {i}")
            length += compare_leg(row, data)
            last = row["destination"]
            require(abs(length-float(row["cumulative_m"])) <= .0005, f"Cumulative distance {ride} {i}")
        lengths[ride] = round(length, 3)
    return dict(directions=len(traversals), movements=len(turns), surface_changes=changes, rides_m=lengths)


def fixtures():
    nodes = {"a": {"patch": None}, "b": {"patch": "J"}}
    road = dict(from_node="a", to_node="b", direction="Two-way")
    legs = directions({"x": road, "y": dict(road, direction="One-way")}, nodes)
    require(set(legs) == {"xF", "xR", "yF"} and set(movements(legs)) == {("xR", "yF"), ("yF", "xR")},
            "Parallel one-way fixture")
    corners = np.array([[[-1., 1., 0.], [1., 1., 0.], [-1., -1., 0.]]])
    require(triangle_cells(corners) == ["11_11", "11_12", "12_11", "12_12"], "Cell corner fixture")
    verge = np.array([(0, 1), (1, 2), (2, 3), (3, 0)], dtype=[("a", "<u4"), ("b", "<u4")])
    for faces, reason in (([[0, 1, 2], [2, 0, 3]], "Inconsistent winding"),
                          ([[0, 1, 2], [0, 2, 3], [0, 2, 4]], "Nonmanifold edge")):
        try:
            contacts(np.array(faces, dtype="<u4"), np.arange(len(faces)), verge)
        except ValueError as error:
            require(str(error) == reason, f"Unexpected failure {error}")
        else:
            raise ValueError(f"Failed to reject {reason}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("index", type=Path)
    parser.add_argument("reference", type=Path)
    args = parser.parse_args()
    fixtures()
    network = json.loads(args.index.read_text(encoding="utf-8"))
    coverage(network)
    report = compare(network, args.reference)
    print(json.dumps(dict(network["audit"], **report), indent=2))
