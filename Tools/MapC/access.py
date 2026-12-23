"""Validate one reversible Boathouse plan against the full Map C network and terrain.

This checks proposed work rights and geometry, not vehicle simulation. No legacy
features, hold corridors or generated triangles are inputs to the land inventory.
"""
import argparse
from collections import defaultdict, deque
import hashlib
import itertools
import json
from pathlib import Path

import numpy as np
from osgeo import gdal, ogr
from scipy.ndimage import map_coordinates
import shapely as sh

try:
    from . import network
except ImportError:  # Direct CLI use
    import network

CASES = ("proposal", "revision")
TABLES = dict(parcels="parcel_id", patches="patch_id", links="link_id", nodes="node_id",
              destinations="target_id", buildings="site_id", context_places="place_id")
TYPES = dict(parcels="parcel", patches="patch", nodes="node", links="link",
             destinations="stop", buildings="site", context_places="place")
# Stable keys and pilot rights. A declared equipment lane continues through
# the yard via STOP_Y. A field or residential stop never confers onward rights.
PLACES = {"Flint County Motor Works": ("motor_works", "FC-0019", "N025"),
          "Canoe Landing": ("canoe_landing", "FC-0063", "N068")}
FOOTPRINT = {"older_home": (14, 17), "infill_home": (12, 21), "barn": (11, 22)}
GATES = {"HOME_W": "H1Y", "HOME_E": "H2Y", "FARM_IN": "AGY",
         "PASTURE_GATE": "AGP", "GATE_C": "POINT", "GATE_D": "BEND"}
RIGHTS = {"public": ("A1", "A2", "A3", "A4"),
          "HH01": ("IN_W", "DRIVE_W"), "HH02": ("IN_E", "DRIVE_E"),
          "FARM": ("IN_Y", "DRIVE_Y", "YARD_EXIT", "HAY_GATE",
                   "C", "D", "ENTER_C", "ENTER_D")}
ACCESS = {key: user for user, names in RIGHTS.items() for key in names}
WIDTH = {"public": 5., "FARM": 4., "HH01": 3.4, "HH02": 3.4}
KINDS = {"shared_lane", "approach", "drive", "yard_track", "field_entry", "track"}
TOL = 1.e-5


def check(condition, message):
    if not condition:
        raise ValueError(message)


def canonical(value):
    return json.dumps(value, sort_keys=True, allow_nan=False, separators=(",", ":"))


def digest(value):
    return hashlib.sha256(canonical(value).encode()).hexdigest()


def keyed(rows, key):
    result = {}
    for row in rows:
        name = row[key]
        check(isinstance(name, str) and name.strip() == name and name and name not in result,
              f"Invalid or duplicate {key} {name}")
        result[name] = row
    return result


def records(features):
    for feature in features:
        geom = feature.GetGeometryRef()
        check(geom is not None, "Missing geometry")
        yield dict(feature.items(), geom=sh.from_wkb(bytes(geom.ExportToWkb())))


def read(package, case):
    """Keep exactly one revision, in metres east and north, keyed by authored IDs."""
    check(case in CASES, f"Select one of {CASES}")
    ogr.UseExceptions()
    db = ogr.Open(str(package / "pilot/Boathouse.gpkg"), 0)
    data = {}
    for table, key in TABLES.items():
        source = table if table in ("buildings", "context_places") else case + "_" + table
        layer = db.GetLayerByName(source)
        check(layer is not None, f"No {source}")
        data[table] = keyed(records(layer), key)
    return data


def object_index(data):
    """Digest content by identity. Neither FIDs nor packed indices define identity."""
    index = {}
    for table, rows in data.items():
        for name, row in rows.items():
            if table == "context_places":
                name = PLACES[name][0]
            geom = row["geom"]
            attrs = {k: v for k, v in row.items() if k != "geom"}
            index[f"{TYPES[table]}:{name}"] = dict(
                bounds=list(geom.bounds), sha256=digest([attrs, geom.normalize().wkb_hex]))
    for holding in sorted({p["holding_id"] for p in data["parcels"].values()}):
        members = sorted(k for k, p in data["parcels"].items() if p["holding_id"] == holding)
        index["holding:" + holding] = dict(sha256=digest(members))
    for key, patch in GATES.items():
        index["entrance:" + key] = dict(index["node:" + key],
                                        sha256=digest([index["node:" + key], patch]))
    return index


def inventory(data):
    check(set(data) == set(TABLES), "Mixed revisions, study or legacy table")
    for table, key in TABLES.items():
        for name, item in data[table].items():
            geom = item["geom"]
            expected = {"links": "LineString", "parcels": "Polygon", "patches": "Polygon"}.get(table, "Point")
            check(item[key] == name and geom.geom_type == expected and geom.is_valid and geom.is_simple
                  and not geom.is_empty and np.isfinite(sh.get_coordinates(geom)).all(), f"Invalid {table}:{name}")
    patches = data["patches"]
    parcels = data["parcels"]
    for table in (patches, parcels):
        for (k, a), (j, b) in itertools.combinations(sorted(table.items()), 2):
            check(a["geom"].intersection(b["geom"]).area < TOL, f"Overlap {k}/{j}")
    for k, p in patches.items():
        parcel = parcels.get(p["parcel_id"])
        check(parcel and parcel["geom"].buffer(TOL).covers(p["geom"]), f"Patch outside parcel {k}")
        check(p["land_use"] in ("shelter", "crop", "home", "farmyard", "pasture"), f"Unknown use {k}")
    required, buildings, active = {}, {}, set()
    check(set(data["buildings"]) == {"WEST_HOUSE", "EAST_HOUSE", "HAY_BARN"}, "Incomplete building inventory")
    check(set(patches) == set(GATES.values()) | {"GROVE", "H1W"}, "Unexpected or missing pilot patch")
    check(set(parcels) == {"HH01", "HH02", "AG01", "AG02"}, "Unexpected or missing pilot parcel")
    for key, site in sorted(data["buildings"].items()):
        kind = site["kind"]
        check(kind in FOOTPRINT, f"Unknown building {key}")
        x, y = site["geom"].coords[0]
        dx, dy = FOOTPRINT[kind]
        envelope = sh.box(x-dx/2, y-dy/2, x+dx/2, y+dy/2)
        buildings[key] = envelope
        use = "farmyard" if kind == "barn" else "home"
        fits = [k for k, p in patches.items() if p["land_use"] == use and p["parcel_id"] == site["parcel_id"]
                and p["geom"].contains(envelope)]
        check(len(fits) == 1, f"Unresolved site {key}")
        required[key] = fits[0]
        active.add(fits[0])
    for k, p in patches.items():
        if p["land_use"] in ("crop", "pasture"):
            check(k not in required, f"Ambiguous stop {k}")
            required[k] = k
        if p["land_use"] in ("home", "farmyard"):
            check(k in active, f"Occupied patch missing site {k}")
    dest = data["destinations"]
    check(required.keys() == dest.keys(), f"Destination inventory mismatch {sorted(required.keys() ^ dest.keys())}")
    nodes = data["nodes"]
    stops = set()
    for k, patch in required.items():
        row = dest[k]
        stop = row["stop_id"]
        p = patches[patch]
        check(row["patch_id"] == patch and row["use_type"] == ({"farmyard": "yard"}.get(p["land_use"], p["land_use"]))
              and stop in nodes and stop not in stops and nodes[stop]["purpose"] == "service_stop"
              and nodes[stop]["geom"].distance(row["geom"]) < TOL
              and p["geom"].contains(row["geom"]), f"Bad stop {k}")
        stops.add(stop)
    check(stops == {n for n, r in nodes.items() if r["purpose"] == "service_stop"}, "Service stops disagree")
    check(GATES.keys() == {n for n, r in nodes.items() if r["purpose"] == "gate"}, "Gate inventory mismatch")
    check({n for n, row in nodes.items() if row["purpose"] == "public_tie"} == {"T"}, "Illegal public tie")
    check({n for n, row in nodes.items() if row["purpose"] == "junction"} == {"W","E","Y","FORK"},
          "Missing or ambiguous junction")
    for gate, patch in GATES.items():
        check(patch in patches and patches[patch]["geom"].boundary.distance(nodes[gate]["geom"]) < TOL,
              f"Entrance {gate} misses {patch}")
    check(set(data["context_places"]) == set(PLACES), "Place inventory mismatch")
    return buildings


class Terrain:
    """Bilinear pixel-centre sampling. The correction is applied once to raw terrain."""
    def __init__(self, package):
        gdal.UseExceptions()
        self.layers = []
        for name, step, factor in (("Height", 10, 1.), ("Terrain-cm", 1, .01)):
            ds = gdal.Open(str(package / f"pilot/{name}.tif"))
            x, dx, rx, y, ry, dy = ds.GetGeoTransform()
            check((dx, dy, rx, ry) == (step, -step, 0, 0), f"Registration error {name}")
            self.layers.append((ds.ReadAsArray(), [x+dx/2, y+dy/2], [dx, dy], factor))

    def sample(self, xy):
        result = 0.
        for values, origin, steps, factor in self.layers:
            ix = ((xy-origin)/steps)[:, ::-1].T
            result += factor*map_coordinates(values, ix, output=np.float64, order=1, cval=np.nan)
        check(np.isfinite(result).all(), "Terrain outside coverage")
        return result

    def measure(self, line, width):
        station = np.linspace(0., line.length, 1+int(np.ceil(line.length)))
        xy = sh.get_coordinates(sh.line_interpolate_point(line, station))
        perpendicular = np.gradient(xy, axis=0)[:, ::-1] * [1, -1]
        offset = perpendicular / np.linalg.norm(perpendicular, axis=1)[:, None] * width / 2.
        z = self.sample(xy)
        slope = np.diff(z)/np.diff(station)
        cross = (self.sample(xy+offset) - self.sample(xy-offset)) / width
        return dict(length_m=line.length, assumed_width_m=width, start_z_m=z[0], end_z_m=z[-1],
                    grade_pct=np.max(abs(slope))*100, crossfall_pct=np.max(abs(cross))*100,
                    grade_break_pp=np.max(abs(np.diff(slope)))*100, samples=len(z))


def attach(route, side, location, candidates, limit):
    """Side relative to forward tangent. Fail on ties, even at a physical split."""
    hits = []
    for key, (parent, line) in sorted(candidates.items()):
        if parent != route or location.distance(line) > limit:
            continue
        s = line.project(location)
        pt = line.interpolate(s)
        a = line.interpolate(max(0., s-.25))
        f = line.interpolate(min(line.length, s+.25))
        det = (f.x-a.x)*(location.y-pt.y) - (f.y-a.y)*(location.x-pt.x)
        if side == "endpoint":
            if line.length-s < TOL:
                hits.append((key, s))
        elif abs(det) > TOL and side == ("left" if det > 0 else "right"):
            hits.append((key, s))
    check(len(hits) == 1, f"Expected unique attachment {route} {side}, got {hits}")
    return hits[0]


def search(adjacency, first, last):
    queue = deque([(first, [])])
    seen = {first}
    while queue:
        current, path = queue.popleft()
        if current == last:
            return path
        for nxt, key in sorted(adjacency[current]):
            if nxt not in seen:
                seen.add(nxt)
                queue.append((nxt, path+[key]))
    return None


class Groundwork:
    def __init__(self, world):
        ogr.UseExceptions()
        self.nodes, self.roads = network.topology(world)
        self.legs = network.directions(self.roads, self.nodes)
        db = ogr.Open(str(world / "World/Roads.gpkg"))
        self.axes = {f["road_id"]: np.array(f.GetGeometryRef().GetPoints())
                     for f in db.GetLayerByName("graded_lines") if f["road_id"] in ("FC-0062", "FC-0019", "FC-0063")}
        db = ogr.Open(str(world / "World/water.gpkg"))
        self.barriers = [("water", str(row["water_id"]), row["geom"].buffer(row["bank_half_width_m"]))
                         for row in records(db.GetLayerByName("channels"))]

    def resolve(self, data, terrain):
        nodes = data["nodes"]
        tie = nodes["T"]["geom"]
        axis = self.axes["FC-0062"]
        line = sh.LineString(axis[:, :2])
        near = np.flatnonzero(np.linalg.norm(axis[:, :2]-tie.coords[0], axis=1) < TOL)
        check(len(near) == 1 and 0 < near[0] < len(axis)-1, "Detached Boathouse tie")
        i = int(near[0])
        road_z = axis[i, 2]
        below = road_z-terrain.sample(np.asarray(tie.coords))[0]
        check(abs(below) < .25, f"T registration {below}")
        first = data["links"]["A1"]["geom"]
        check(first.coords[0] == tie.coords[0], "T approach is reversed")
        side = attach("route:FC-0062", "left", first.interpolate(5.), {"T": ("route:FC-0062", line)}, 6.)
        # region.source_lines uses uniform source stations. Chord lengths
        # differ slightly on bends, so keep both quantities explicit.
        length = self.roads["FC-0062"]["length_m"]
        s = length*i/(len(axis)-1)
        halves = [("west", 0., s, 62), ("east", s, length, 201)]
        split = {"segment:boathouse."+name: dict(route="route:FC-0062", start_m=a, end_m=b, orientation=1,
                                                  local_slot=slot) for name, a, b, slot in halves}
        # Trace through actual source endpoints in both directions, limited to
        # the retained connected loop, never a nearby clipped road or the hold.
        adj = defaultdict(list)
        for name, leg in self.legs.items():
            if leg["road_id"] in ("FC-0019", "FC-0020", "FC-0061", "FC-0021", "FC-0022", "FC-0063"):
                adj[leg["origin"]].append((leg["destination"], name))
        parent = self.roads["FC-0062"]
        check(parent["direction"] == "Two-way" and parent["surface"] == "Asphalt", "Boathouse restrictions changed")
        for seg, node, to_t in (("west", parent["from_node"], "F"), ("east", parent["to_node"], "R")):
            adj[node].append(("T", "segment:boathouse."+seg+":"+to_t))
            adj["T"].append((node, "segment:boathouse."+seg+":"+("R" if to_t=="F" else "F")))
        places = {}
        for title, (key, road, node) in PLACES.items():
            pin = data["context_places"][title]["geom"]
            points = self.axes[road]
            match, at = attach("route:"+road, "endpoint", pin, {"segment:"+road: (
                "route:"+road, sh.LineString(points[:, :2]))}, 20.)
            check(self.nodes[node]["degree"] == 1 and self.roads[road]["to_node"] == node,
                  f"Pad {key} needs a dead end")
            at = self.roads[road]["length_m"]
            there, back = search(adj, node, "T"), search(adj, "T", node)
            check(there and back, f"No onward or return travel to {key}")
            places["place:"+key] = dict(segment=match, station_m=at, source_node=node,
                                         pad=points[-1].tolist(), authored_pin=list(pin.coords[0]),
                                         spawn_station_m=at-22. if key == "motor_works" else None,
                                         axis_sha256=digest(points.tolist()), to_t=there, from_t=back)
        return dict(places=places, lineage=split, anchor=dict(id="entrance:T", side="left",
                    source="route:FC-0062", station_m=s, xyz=axis[i].tolist(),
                    side_probe_m=side[1], chord_m=line.project(tie), road_above_terrain_m=below))


class Blocked(ValueError):
    def __init__(self, reasons):
        self.stops = reasons
        super().__init__("Unreachable: " + canonical(reasons))


def connected(data, blocked):
    """Validate declared, directed trips with holding-specific use of private links."""
    routes, failed = {}, {}
    destinations = data["destinations"]
    terminals = {d["stop_id"] for d in destinations.values()} - {"STOP_Y"}
    for name, dest in sorted(destinations.items()):
        patch = data["patches"][dest["patch_id"]]
        holding = data["parcels"][patch["parcel_id"]]["holding_id"]
        intended = "equipment" if holding == "FARM" else "resident"
        graph = defaultdict(list)
        ideal = defaultdict(list)
        for k, row in sorted(data["links"].items()):
            a, b = row["src"], row["dst"]
            if ACCESS[k] not in ("public", holding) or a in terminals:
                continue
            ideal[a].append((b, k))
            if k not in blocked:
                graph[a].append((b, k))
        stop = dest["stop_id"]
        path = search(graph, "T", stop)
        if not path:
            expected = search(ideal, "T", stop) or []
            failed[name] = [f"{k}: {blocked[k]}" for k in expected if k in blocked] or [
                "no permitted connected path" + ("; missing " + ",".join(sorted(ACCESS.keys()-data["links"].keys()))
                                                   if set(ACCESS) != set(data["links"]) else "")]
            continue
        gate = data["links"][path[-1]]["src"]
        check(GATES.get(gate) == dest["patch_id"], f"Wrong entrance {gate} to {name}")
        # Screen only the straight vehicle envelope. Trailer sweep, grade
        # transitions and turning clearance need a vehicle-specific model.
        vehicle = "farm equipment" if holding == "FARM" else "resident car"
        assumed_body = 3.0 if holding == "FARM" else 2.0
        width = min(WIDTH[ACCESS[k]] for k in path)
        check(width >= assumed_body+.5, f"Study width below intended envelope {name}")
        routes[name] = dict(path=path, user=intended, holding="holding:"+holding, gate="entrance:"+gate,
                            vehicle=vehicle, assumed_body_m=assumed_body, assumed_minimum_corridor_m=width,
                            stop=stop, status="connected in plan", length_m=sum(data["links"][k]["length_m"] for k in path))
    if failed:
        raise Blocked(failed)
    return routes


def shared(data):
    return sh.LineString([xy for k in RIGHTS["public"] for xy in data["links"][k]["geom"].coords])


def reserve(data, buildings):
    # Candidate circles wholly inside the appropriate use. Width/turning remain
    # planning assumptions until a real equipment footprint is supplied.
    result = {}
    for key, stop in sorted(data["destinations"].items()):
        patch = data["patches"][stop["patch_id"]]["geom"]
        center = stop["geom"]
        radius = 8. if stop["use_type"] != "home" else 4.
        room = min(center.distance(patch.boundary), *(center.distance(x) for x in buildings.values()))
        check(patch.contains(center) and room >= radius, f"No turning space at {key}")
        result[key] = dict(center=list(center.coords[0]), proposed_radius_m=radius, available_radius_m=room)
    return result


def validate_data(data, case, world, terrain, barriers=()):
    check(case in CASES, "Unknown revision")
    buildings = inventory(data)
    links, nodes, patches = data["links"], data["nodes"], data["patches"]
    check(set(links) <= set(ACCESS), f"Unreviewed links {sorted(set(links)-set(ACCESS))}")
    if set(links) != set(ACCESS):
        connected(data, {})
        raise ValueError("Incomplete link inventory")
    info = world.resolve(data, terrain)
    public = shared(data)
    check(public.is_simple, "Crossed public route")
    check([links[k]["src"] for k in RIGHTS["public"]] == ["T", "W", "E", "Y"]
          and [links[k]["dst"] for k in RIGHTS["public"]] == ["W", "E", "Y", "FORK"],
          "Private branch entered public routing")
    for name, parcel in data["parcels"].items():
        if name.startswith("HH"):
            check(public.buffer(14).intersection(parcel["geom"]).area < TOL, f"Planning overlap {name}")
    blocks = list(barriers) + world.barriers + [("building", k, b) for k,b in buildings.items()]
    blocks += [("retained vegetation", k, p["geom"]) for k,p in patches.items() if p["land_use"] == "shelter"]
    blocked, profiles, membership = {}, {}, defaultdict(set)
    for k, link in sorted(links.items()):
        line = link["geom"]
        a, b = link["src"], link["dst"]
        check(a != b and {a,b} <= set(nodes), f"Unresolved endpoints {k}")
        check(link["kind"] in KINDS and ((link["kind"] == "shared_lane") == (ACCESS[k] == "public")),
              f"Public/private mismatch {k}")
        check(line.length > 1 and abs(line.length - link["length_m"]) < TOL, f"Bad length {k}")
        for n, station in ((a, 0.), (b, line.length)):
            membership[n].add(k)
            if nodes[n]["geom"].distance(line.interpolate(station)) > TOL:
                blocked[k] = f"unsnapped {n}"
        width = WIDTH[ACCESS[k]]
        corridor = line.buffer(width/2, cap_style="flat")
        for kind, name, geom in blocks:
            if geom.intersects(corridor):
                blocked[k] = f"unresolved {kind} {name}"
        if line.distance(sh.LineString(world.axes["FC-0062"][:, :2])) <= TOL and k != "A1":
            raise ValueError(f"Unresolved secondary crossing {k}")
        for patch, rec in patches.items():
            # A gate mouth may overlap an edge slightly. The axis itself
            # must stay outside unrelated patches throughout its travel.
            if line.intersection(rec["geom"]).length <= TOL:
                continue
            lawful = GATES.get(a) == patch or (k == "YARD_EXIT" and patch == "AGY")
            check(lawful and rec["geom"].buffer(TOL).covers(line), f"Through private ground {k} in {patch}")
        if a in GATES:
            check(patches[GATES[a]]["geom"].contains(line.interpolate(1.)), f"Gate direction {k}")
        if b in GATES:
            check(not patches[GATES[b]]["geom"].covers(line.interpolate(-1.)), f"Gate approach {k}")
        profile = terrain.measure(line, width)
        if profile["grade_pct"] > 12 or profile["crossfall_pct"] > 8 or profile["grade_break_pp"] > 10:
            blocked[k] = "raw profile outside study limits"
        profiles[k] = dict(profile, privilege=ACCESS[k], surface="gravel study")
    routes = connected(data, blocked)
    check(not blocked, f"Unprotected corridors {blocked}")
    check(set(membership) == set(nodes), "Orphan node")
    for i, j in itertools.combinations(sorted(links), 2):
        a, b = links[i], links[j]
        meet = a["geom"].intersection(b["geom"])
        common = {a["src"],a["dst"]} & {b["src"],b["dst"]}
        check((meet.is_empty and not common) or (len(common) == 1 and meet.geom_type == "Point"
              and not meet.is_empty and meet.distance(nodes[next(iter(common))]["geom"]) < TOL), f"Invalid crossing {i}/{j}")
    # End-to-end profiles use the same terrain at a common station.
    for node, incident in membership.items():
        z = [profiles[k]["start_z_m" if links[k]["src"] == node else "end_z_m"] for k in incident]
        check(max(z)-min(z) < .001, f"Surface gap at {node}")
    info["lineage"]["segment:fork"] = dict(route="route:fork", start_m=0., end_m=public.length,
                                             orientation=1, local_slot=202)
    for key, code in (("boathouse.west",62), ("boathouse.east",256), ("fork",257)):
        info["lineage"]["segment:"+key]["source_id"] = code
    for name, attach_at in (("W", "HOME_W"), ("E", "HOME_E"), ("Y", "FARM_IN")):
        location = nodes[attach_at]["geom"]
        # Attach the projection to the same side of the durable route after a move.
        # The authored junction point, not the closest projection, controls the tie.
        side = "right" if name == "E" else "left"
        segment, projection = attach("route:fork", side, location,
                                     {"segment:fork": ("route:fork", public)}, 50.)
        info.setdefault("aprons", {})["entrance:" + attach_at] = dict(segment=segment, side=side,
            station_m=public.project(nodes[name]["geom"]), projection_m=projection,
            gate=list(location.coords[0]), junction=list(nodes[name]["geom"].coords[0]))
    info["anchor"]["source_length_m"] = world.roads["FC-0062"]["length_m"]
    identities = object_index(data)
    for key, segment in info["lineage"].items():
        identities[key] = dict(sha256=digest({k:v for k,v in segment.items() if k != "local_slot"}))
    identities["route:FC-0062"] = dict(sha256=digest(world.axes["FC-0062"].tolist()))
    identities["route:fork"] = dict(sha256=digest(public.wkb_hex), bounds=list(public.bounds))
    identities["entrance:T"] = dict(sha256=digest(info["anchor"]))
    return dict(version=1, case=case, **info, objects=identities, routes=routes, profiles=profiles,
                public_links=list(RIGHTS["public"]), turns=reserve(data, buildings),
                status="connected in plan; raw grades sampled; earthwork, equipment fit and runtime checks separate")


def validate(package, world, case):
    return validate_data(read(package, case), case, Groundwork(world), Terrain(package))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    parser.add_argument("world", type=Path)
    parser.add_argument("case", choices=CASES)
    parser.add_argument("report", type=Path)
    args = parser.parse_args()
    report = validate(args.package, args.world, args.case)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(canonical(report)+"\n", encoding="utf-8", newline="\n")
    print(report["status"], digest(report))


if __name__ == "__main__":
    main()
