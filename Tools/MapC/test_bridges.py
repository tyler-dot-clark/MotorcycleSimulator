"""Verify baked ENU bridge samples against source data and the independent route index."""

import argparse
from collections import Counter
import json
from pathlib import Path

import numpy as np
import shapely as sh

import bridges
from bridges import Surface, at, chain
import network
from network import require, rows
import region


def variant(data, package, roads):
    steps = rows(package / "Notes/First-Saturday.csv")
    turns = rows(package / "Notes/Turns.csv")
    require(len(steps) == len(turns) == 27, "Missing leg")
    spec = json.loads(Path(__file__).with_name("motorworks.json").read_text())
    require(spec["spawn"] == dict(road=19, before_end_m=22), "Workshop entry")
    pads = {f'N{p["node"]:03}': p["radius_m"] for p in spec["pads"]}
    trial = json.loads((package / "Hymnal/Trial.json").read_text())["layers"]
    lane, = trial["lanes"]
    require(lane["row"]["id"] == "TR-07" and lane["row"]["start_id"] == "FC-0172", "Trial ID")
    spur = np.asarray(lane["xy"])
    host = roads[172]["axis"][:281, 1:3]
    require(np.linalg.norm(host[-1]-spur[0]) < .001, "Detached trial")
    require(sh.Polygon(trial["turning"][0]["xy"][0]).covers(sh.Point(spur[-1])), "Turn reservation")
    movements = set(network.movements(data["legs"]))
    signed, crossings, distance = [], [], 0.
    for i, step in enumerate(steps, 1):
        ident = step["segment"]
        forward = step["way"] == "forward"
        require(int(step["leg"]) == i and step["way"] in ("forward", "reverse"), "Wrong direction")
        require(abs(distance - float(step["start_km"])*1000) < .051, "Incorrect start")
        signed.append(ident + ("F" if forward else "R"))
        if ident == "TR-07":
            length = chain(spur)[-1]
        else:
            require(signed[-1] in data["legs"] and ident != "FC-0064", "Unavailable movement")
            road = data["roads"][ident]
            length = chain(host)[-1] if ident == "FC-0172" else road["length_m"]
            crossings.extend((w, signed[-1]) for w in road["crossings"])
        distance += length
        require(abs(distance - float(step["stop_km"])*1000) < .051, "Incorrect stop")
    require(crossings == [("W14", "FC-0069F"), ("W04", "FC-0005R")], "Unexpected crossing")
    exceptional = {
        5: ("existing_pad", "N068", "FC-0063F", "FC-0063R"),
        16: ("proposed_junction", "FC-0172@280", "FC-0172F", "TR-07F"),
        17: ("turn_reservation", "TR-07@end", "TR-07F", "TR-07R"),
        18: ("proposed_junction", "FC-0172@280", "TR-07R", "FC-0172R"),
        27: ("home_pad", "N025", "FC-0019F", "FC-0019R"),
    }
    for i, turn in enumerate(turns, 1):
        a, b = signed[i-1], signed[i % len(steps)]
        node = turn["node"]
        require(int(turn["after_leg"]) == i and (turn["incoming"], turn["outgoing"]) == (a, b),
                f"Mismatched turn {i}")
        if i in exceptional:
            require((turn["basis"], node, a, b) == exceptional[i], f"Wrong reservation {i}")
            if i in (5, 27):
                require(pads[node] == 13 and data["nodes"][node]["degree"] == 1 and
                        data["legs"][a]["destination"] == data["legs"][b]["origin"] == node,
                        f"Missing Motor Works pad {node}")
        else:
            require(turn["basis"] == "network" and (a, b) in movements and
                    data["legs"][a]["destination"] == node == data["legs"][b]["origin"] and
                    data["legs"][a]["to_patch"] == turn["detail"] == data["legs"][b]["from_patch"],
                    f"Incorrect actual patch {i}")
    return dict(drawn_m=distance, network_turns=len(turns)-len(exceptional), existing_pads=2,
                trial_transitions=3, playable_claim=False)


def clearance(top, bottom):
    """Piecewise planar separation reaches its minimum at overlay vertices."""
    a, b = sh.polygons(top[:, :, :2]), sh.polygons(bottom[:, :, :2])
    i, j = sh.STRtree(b).query(a, predicate="intersects")
    xy, owner = sh.get_coordinates(sh.intersection(a[i], b[j]), return_index=True)
    require(len(xy), "No footprint overlap")

    def level(faces):
        normal = np.cross(faces[:, 1]-faces[:, 0], faces[:, 2]-faces[:, 0])
        offset = ((xy-faces[:, 0, :2])*normal[:, :2]).sum(axis=1)
        return faces[:, 0, 2]-offset/normal[:, 2]

    return float(np.min(level(top[i[owner]])-level(bottom[j[owner]])))


def poses(axis, stations, offsets, sign):
    s, xyz = axis[:, 0], axis[:, 1:]
    center = at(s, xyz, stations)
    tangent = at(s, xyz[:, :2], stations+.1) - at(s, xyz[:, :2], stations-.1)
    tangent /= np.linalg.norm(tangent, axis=1)[:, None]
    xy = center[:, :2] + tangent[:, ::-1]*[-1, 1]*offsets[:, None]
    heading = np.gradient(xy, axis=0)
    heading *= sign/np.linalg.norm(heading, axis=1)[:, None]
    return xy, heading, center[:, 2]


def tracks(surface, axis, stations, offsets, sign):
    # WheelDynamics::WheelbaseM = 1.40 m. Two rigid wheel points on the
    # local heading, including oblique sweeps across both shoulder joints.
    xy, heading, anchor_z = poses(axis, stations, offsets, sign)
    wheels = np.stack([xy-.70*heading, xy+.70*heading], axis=1)
    z = surface.sample(wheels.reshape(-1, 2), np.repeat(anchor_z+.20, 2)).reshape(-1, 2)
    require(np.isfinite(z).all(), "Wheel missed its deck")
    return z


def check_deck(m, record, road):
    a, b = record["start_m"], record["end_m"]
    axis = m["axis"]
    lane, shoulder = m["lane"], m["shoulder"]
    crossing = bridges.Crossing(m)
    pavement = crossing.deck
    require(m["materials"].tolist() == ([1, 2, 2] if record["key"] == "W14" else [1, 1, 1]),
            "Wrong traction tags")
    # A rectangular strip has no unpaired interior edges. Both longitudinal
    # joints are part of the same triangle complex, even at fractional cuts.
    points, ids = np.unique(np.vstack([lane, shoulder]).reshape(-1, 3), axis=0, return_inverse=True)
    ids = ids.reshape(-1, 3)
    directed = Counter(zip(ids.ravel(), np.roll(ids, -1, axis=1).ravel()))
    boundary = [(x,y) for x,y in directed if (y,x) not in directed]
    require(max(directed.values()) == 1 and len(boundary) == 2*(len(axis)-1)+8 and
            len(points) == 5*len(axis), "Open joint or duplicate face")
    joint = at(axis[:, 0], axis[:, 1:], [a, b])
    test = np.vstack([joint[:, :2], [record["east_m"], record["north_m"]]])
    expected = [record["start_z_m"], record["end_z_m"], record["deck_z_m"]]
    error = np.max(abs(pavement.sample(test)-expected))
    require(error < .0001, "Road height mismatch")
    center = test[-1:]
    bed, water = crossing.bed, crossing.water
    deck_z = pavement.sample(center)[0]
    require(np.isnan(pavement.sample(center, record["water_z_m"]+.20)[0]), "Jumped from water to deck")
    require(abs(bed.sample(center)[0]-record["bed_z_m"]) < .001 and
            abs(water.sample(center)[0]-record["water_z_m"]) < .001, "Water or bed level")
    require(np.isnan(bed.sample(center, record["bed_z_m"]-.10)[0]), "Reached through bed")
    levels = np.array([deck_z+.1, record["water_z_m"]+.1, record["bed_z_m"]-.1])
    layers, _, _ = crossing.support(np.repeat(center, 3, axis=0), levels)
    require(layers.tolist() == ["road", "bed", "none"], "Layer selection")
    require(not crossing.recovery(center, np.array([[1., 0.]]), levels[1:2]).any(), "Recovered through slab")
    section = m["sections"]
    flow = m["flow"]
    require(np.all(np.diff(flow[:, 2]) <= 0), "Uphill water")
    require(np.max(abs(bed.sample(flow[:, :2])-(flow[:, 2]-.65))) < 1e-6 and
            np.max(abs(water.sample(flow[:, :2])-flow[:, 2])) < 1e-6, "Channel interruption")
    for name in ("inlet", "outlet"):
        expected = [record[name+suffix] for suffix in ("_e_m", "_n_m", "_water_z_m")]
        require(np.linalg.norm(flow-expected, axis=1).min() < .001, "Wrong flow direction or endpoint")
    wet = np.isclose(section[:, :, 2], flow[:, None, 2], atol=1e-8, rtol=0.)
    require(np.all(wet.sum(axis=1) == 2) and
            np.max(abs(water.sample(section[wet][:, :2])-section[wet][:, 2])) < 1e-6,
            "Open wet edge")
    air = clearance(m["soffit"], m["water"])
    gap = clearance(m["soffit"], m["channel"])
    require(air >= record["air_bound_m"] and gap > 0, "Insufficient underside clearance")
    seat = np.unique(m["seats"].reshape(-1, 3), axis=0)
    embed = bed.sample(seat[:, :2])-seat[:, 2]
    require(len(embed) == 16 and (embed > .2).sum() == 8 and (embed < -.1).sum() == 8,
            "Floating or buried seat")
    rail = m["protection"]
    footprint = sh.union_all(sh.polygons(rail[:, :, :2]))
    require(sh.get_num_geometries(footprint) == 2 and
            sh.area(sh.intersection(footprint, sh.union_all(sh.polygons(lane[:, :, :2])))) == 0 and
            np.allclose(np.linalg.norm(np.diff(m["edges"][:, :, :2], axis=1), axis=2),
                        record["deck_width_m"], atol=.001), "Missing edge protection")
    for side in (0, 1):
        for p in m["edges"][:, side]:
            require(np.min(np.linalg.norm(rail - p, axis=2)) < 1e-6, "Unprotected outer edge")
    half = .5*road["width"]
    st = np.arange(a-8., b+8.001, .05)
    count, change = 0, 0.
    for sign in (1, -1):
        for path in (0., sign*half*.5, sign*(half+.3),
                     sign*(half+.3*np.sin(.4*(st-a)))):
            z = tracks(pavement, axis, st, np.broadcast_to(path, len(st)), sign)[::sign]
            count += z.size
            change = max(change, float(np.max(abs(np.diff(z, axis=0)))))
            require(np.max(abs(z[:, 1]-z[:, 0])) < .08 and change < .004, "Wheel step")
    # Offline recovery eligibility only. Resolve the original lane anchor,
    # never the highest triangle anywhere above a submerged probe.
    recoveries = 0
    for joint in (a, b):
        for sign in (1, -1):
            stations = joint + np.array([-2., -.1, 0., .1, 2.])
            offset = np.full(len(stations), -sign*half*.5)
            require(crossing.recovery(*poses(axis, stations, offset, sign)).all(), "Unsafe recovery")
            recoveries += len(stations)
    return dict(deck_z_m=deck_z, air_m=air, bank_clearance_m=gap, wheel_hits=count,
                max_step_mm=change*1000, max_reference_error_mm=float(error*1000),
                eligible_road_anchors=recoveries)


def reject(test, expected, *args):
    try:
        test(*args)
    except ValueError as error:
        require(expected in str(error), f"Unexpected rejection {error}")
    else:
        raise ValueError(f"Missing rejection {expected}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("source", "package", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    c = region.woods.load_county(args.source.resolve())
    roads = region.source_lines(c)
    report = {}
    for record, outline, channel in bridges.crossing_sources(c, args.package):
        name = record["key"]
        number = int(record["road_id"][3:])
        road = roads[number]
        reject(region.corridor, "Bridge opening requires deck treatment", c,
               {number: dict(road, full=road["axis"])}, {})
        with np.load(args.output/(name+".npz")) as m:
            require(np.array_equal(m["edges"][:, :, :2], outline[:, :, :2]), "Moved deck")
            face = c.V[region.part(c, road["key"])]
            source = {f.tobytes() for f in face}
            require(all(f.tobytes() in source for f in m["lane"]),
                    "Changed lane triangles")
            report[name] = check_deck(m, record, road)
            reject(check_deck, "Open joint", dict(m, shoulder=m["shoulder"][1:]), record, road)
            reject(check_deck, "Insufficient underside clearance",
                   dict(m, soffit=bridges.raise_by(m["soffit"], -.35)), record, road)
            reject(check_deck, "Missing edge protection", dict(m, protection=m["protection"][:2]),
                   record, road)
    index = json.loads((args.output/"Network/network.json").read_text())
    report["Hymnal"] = variant(index, args.package, roads)
    index["legs"]["FC-0063F"]["destination"] = "N069"
    reject(variant, "Missing Motor Works pad N068", index, args.package, roads)
    print(json.dumps(report, allow_nan=False, indent=2))


if __name__ == "__main__":
    main()
