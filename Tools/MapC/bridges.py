"""Groundwork bridge geometry in ENU metres, before widening Highway 155."""

import argparse
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree

import region
from network import cells, key, require, rows


def chain(points):
    return np.r_[0., np.cumsum(np.linalg.norm(np.diff(points[:, :2], axis=0), axis=1))]


def at(stations, points, query):
    return np.stack([np.interp(query, stations, col) for col in points.T], axis=-1)


def strip(points):
    """Regular cross sections with increasing left offset. Keep the wet edge shared."""
    a, b = points[:-1, :-1], points[1:, :-1]
    c, d = points[1:, 1:], points[:-1, 1:]
    return np.stack([a, b, c, a, c, d], axis=-2).reshape(-1, 3, 3)


def raise_by(points, metres):
    return points + [0., 0., metres]


def solid(base, height):
    """Extrude a two-column strip with continuous sides and closed ends."""
    top = raise_by(base, height)
    rim = np.vstack((base[:, 0], base[::-1, 1], base[0, 0]))
    sides = strip(np.stack([rim, raise_by(rim, height)], axis=1))
    return np.vstack([strip(base)[:, ::-1], strip(top), sides])


class Surface:
    """Query only one physical layer and reject contacts above the probe.

    Deliberately no fallback to a higher surface. The water skin is a separate
    non-drivable layer. Structural sides and rails never supply wheel contact.
    """
    def __init__(self, faces):
        self.xyz = faces
        edge = faces[:, 1:] - faces[:, :1]
        require(np.all(np.cross(edge[:, 0], edge[:, 1])[:, 2] > 0), "Invalid surface winding")
        self.inverse = np.linalg.inv(edge[:, :, :2])
        self.centers = faces[:, :, :2].mean(axis=1)
        self.radius = np.linalg.norm(faces[:, :, :2] - self.centers[:, None], axis=2).max()
        self.tree = cKDTree(self.centers)

    def sample(self, xy, ceiling=np.inf):
        hits = self.tree.query_ball_point(xy, self.radius + 1e-8)
        probes = np.repeat(np.arange(len(xy)), [len(h) for h in hits])
        sources = np.concatenate(hits).astype(int)
        delta = xy[probes] - self.xyz[sources, 0, :2]
        uv = np.einsum("ij,ijk->ik", delta, self.inverse[sources])
        weights = np.column_stack([1 - uv.sum(axis=1), uv])
        z = (self.xyz[sources, :, 2] * weights).sum(axis=1)
        valid = (weights.min(axis=1) >= -1e-8) & (z <= np.broadcast_to(ceiling, len(xy))[probes])
        result = np.full(len(xy), -np.inf)
        np.maximum.at(result, probes[valid], z[valid])
        return np.where(np.isfinite(result), result, np.nan)


class Crossing:
    """Distinguish dry ride contacts, channel floor and non-solid water at a given Z."""
    def __init__(self, mesh):
        self.deck = Surface(np.vstack([mesh["lane"], mesh["shoulder"]]))
        self.bed = Surface(mesh["channel"])
        self.water = Surface(mesh["water"])
        self.lane = Surface(mesh["lane"])

    def support(self, xy, ceiling):
        deck = self.deck.sample(xy, ceiling)
        bed = self.bed.sample(xy, ceiling)
        require(not np.any(bed > deck), "Channel penetrates deck")
        z = np.fmax(deck, bed)
        kind = np.where(np.isfinite(deck), "road", np.where(np.isfinite(bed), "bed", "none"))
        return kind, z, self.water.sample(xy)

    def recovery(self, xy, heading, anchor_z):
        """Only accept a local dry pavement pose in-place. Never lift a submerged anchor."""
        wheels = xy[:, None, :] + np.array([-.70, .70])[None, :, None]*heading[:, None, :]
        probes = wheels.reshape(-1, 2)
        ceiling = np.repeat(anchor_z+.15, 2)
        surface, contact, water = self.support(probes, ceiling)
        lane = self.lane.sample(probes, ceiling)
        safe = (surface == "road") & (abs(contact-lane) < .001) & ~(water >= contact)
        heights = contact.reshape(-1, 2)
        return (safe.reshape(-1, 2).all(axis=1) &
                (np.abs(heights.mean(axis=1)-anchor_z) < .15) &
                (np.abs(heights[:, 1]-heights[:, 0]) < .05))


def crossing_sources(c, package, circuit=False):
    """Use the original Old Mill proof plus the two approved Cove Fork decks."""
    requested = rows(package / "Notes/Crossings.csv")
    require([r["key"] for r in requested] == ["W14", "W04"], "Unexpected crossing selection")
    survey = rows(c.REPORT / "crossings.csv")
    schedule = {r["key"]: r for r in survey}
    require(len(schedule) == len(survey), "Duplicate crossing")
    if circuit:
        for name, road, begin, end in (("W02", "FC-0004", 676., 716.), ("W18", "FC-0078", 1955., 2010.)):
            record = schedule[name]
            require((record['road_id'], record['style'], record['treatment']) == (road, 'girder', 'bridge')
                    and (float(record['start_m']), float(record['end_m'])) == (begin, end),
                    f"Unexpected bridge {name}")
            requested.append(record)
    db = c.ogr.Open(str(c.WORLD / "water.gpkg"))
    channels = {f["water_id"]: (f.items(), np.array(f.geometry().GetPoints()))
                for f in db.GetLayerByName("channels")}
    deck_layer = db.GetLayerByName("bridge_decks")
    decks = {f["key"]: f for f in deck_layer}
    require(len(decks) == deck_layer.GetFeatureCount(), "Duplicate bridge deck")
    for row in requested:
        name = row["key"]
        require(row == schedule[name], f"Crossing schedule mismatch {name}")
        deck = decks[name]
        attrs = deck.items()
        require(all(type(v)(row[k]) == v for k, v in attrs.items()), f"Deck metadata mismatch {name}")
        outline = np.array(deck.geometry().GetGeometryRef(0).GetPoints()[:-1])
        right, left = np.split(outline, 2)
        left = left[::-1]
        require(np.allclose(np.linalg.norm(left-right, axis=1), attrs["deck_width_m"], rtol=0, atol=1e-6),
                f"Deck width mismatch {name}")
        yield attrs, np.stack([right, left], axis=1), channels[deck["water_id"]]


def pavement(c, road, apron, record, outline):
    """Retain every original lane triangle across the gap plus 15 m approaches."""
    axis = road["axis"][:, 1:4]
    s = chain(axis)
    joint = [record["start_m"], record["end_m"]]
    begin, end = np.searchsorted(s, [joint[0]-15., joint[1]+15.])
    selected = np.arange(begin, end+1)
    ids = region.part(c, road["key"])
    tree = cKDTree(axis[:, :2])
    near = tree.query(c.V[ids, :2])[1]
    faces = c.V[ids[((near >= begin) & (near <= end)).all(axis=1)]]
    require(len(faces) == 4 * (end-begin), "Unexpected road cross section")
    lips, points, nxt, water, material = apron
    edges = np.flatnonzero(np.isin(lips, np.unique(ids)))
    station = tree.query(points[edges, 0, :2])[1]
    edges = edges[np.isin(station, selected)]
    station = tree.query(points[edges, 0, :2])[1]
    tangent = road["axis"][station, 4:]
    normal = tangent[:, ::-1] * [-1, 1]
    left = ((points[edges, 0, :2] - axis[station, :2]) * normal).sum(1) > 0
    # The raw verge includes asymmetric extra masked rows at the abutments.
    # A bridge interior lip is padded flat. Restore crossfall between the
    # first healthy sections, preserving both endpoints and the lip XY.
    shoulders, margins = [], []
    materials = []
    for side in (False, True):
        order = np.argsort(station[left == side])
        idx = edges[left == side][order]
        require(np.array_equal(station[left == side][order], selected), "Missing verge section")
        outgoing = idx[:-1] if not side else idx[1:]
        require(np.array_equal(nxt[outgoing], idx[1:] if not side else idx[:-1]), "Reversed verge")
        mask = water[outgoing] > 0
        require(np.all(water[outgoing[mask]] == int(record["key"][1:])) and
                np.array_equal(np.flatnonzero(mask), np.arange(mask.argmax(), mask.argmax()+mask.sum()))
                and mask.any() and not mask[0] and not mask[-1], "Missing opening")
        padded = np.r_[False, mask[:-1] & mask[1:], False]
        pl = points[idx, :2].copy()
        drop = pl[:, 1, 2] - pl[:, 0, 2]
        st = s[selected]
        pl[padded, 1, 2] += np.interp(st[padded], st[~padded], drop[~padded]) - drop[padded]
        margins.append(pl[:, 1])
        shoulders.append(strip(pl if side else pl[:, ::-1]))
        require(len(np.unique(material[outgoing])) == 1, "Changing shoulder family")
        materials.append(region.VERGE[material[outgoing[0]]])
    # Match the planning polygon endpoints, including fractional joint stations.
    centers = outline.mean(axis=1)
    deck_s = np.r_[joint[0], s[(s > joint[0]) & (s < joint[1])], joint[1]]
    require(np.max(np.abs(centers-at(s, axis, deck_s))) < .001, "Detached deck")
    outer = outline.copy()
    rails = []
    fascia = []
    depth = record["top_reserve_m"]
    for side in (0, 1):
        edge = outer[:, side]
        inner = at(st, margins[side], deck_s)
        reserve = np.linalg.norm(edge[:, :2]-inner[:, :2], axis=1)
        require(np.all((reserve > .2) & (reserve < .5)), "Unsupported parapet")
        edge[:, 2] = inner[:, 2]
        base = np.stack([inner, edge], axis=1)
        if not side:
            base = base[:, ::-1]
        outside = edge[::-1] if side else edge
        fascia.append(strip(np.stack([raise_by(outside, -depth), outside], axis=1)))
        if record["key"] == "W14":
            # Low kerb and an open upper rail leave the church side visible.
            rails.extend([solid(base, .16), solid(raise_by(base, .72), .16)])
            for j in np.linspace(deck_s[0]+.1, deck_s[-1]-.1, int(np.ceil(np.ptp(deck_s)/2))+1):
                post = at(deck_s, base.reshape(len(base), -1), [j-.08, j+.08])
                rails.append(solid(raise_by(post.reshape(2, 2, 3), .16), .56))
        else:
            rails.append(solid(base, .94))
    # A single contact surface spans both joints. The soffit follows the
    # edge drop across the entire width as a conservative clearance envelope.
    soffit = raise_by(outer, -depth)
    seats = []
    for i, j in ((0, 1), (-1, -2)):
        section = np.stack([soffit[i], soffit[i] + .45*(soffit[j]-soffit[i])/(abs(deck_s[j]-deck_s[i]))])
        seats.append(solid(raise_by(section if i == 0 else section[::-1], -1.), 1.))
    return dict(axis=np.column_stack([s[selected], axis[selected]]), lane=faces,
                shoulder=np.vstack(shoulders), materials=[road["material"], *materials],
                soffit=strip(soffit), edges=outer, fascia=np.vstack(fascia),
                protection=np.vstack(rails), seats=np.vstack(seats))


def ground_height(ground, xy):
    rc = cells(xy)
    # W18 crosses a DEM tile boundary. Resolve each bank in its own cell.
    if np.any(rc != rc[0]):
        heights = np.empty(len(rc))
        for cell in np.unique(rc, axis=0):
            mask = (rc == cell).all(axis=1)
            heights[mask] = ground_height(ground, xy[mask])
        return heights
    z = ground.cell(key(rc[0]))
    pixel = xy * [1., -1.] + 12000 - rc[0, ::-1] * 1000
    i, j = np.minimum(999, pixel.astype(int)).T
    x, y = pixel.T - [i, j]
    return (1-y)*((1-x)*z[j, i]+x*z[j, i+1]) + y*((1-x)*z[j+1, i]+x*z[j+1, i+1])


def channel_mesh(ground, channel, record, road):
    data, xyz = channel
    s = chain(xyz)
    start, end = record["inlet_m"]-5, record["outlet_m"]+5
    # Retain all flow chords. Include the scheduled inlet, crossing and outlet.
    picks = np.unique(np.r_[np.arange(start, end+.1, .5), s[(s > start) & (s < end)],
                            record["water_station_m"]])
    flow = at(s, xyz, picks)
    gradient = np.gradient(xyz[:, :2], s, axis=0)
    lateral = at(s, gradient, picks)[:, ::-1] * [-1, 1]
    lateral /= np.linalg.norm(lateral, axis=1)[:, None]
    h, wet, outer = (data[k+"_half_width_m"] for k in ("bank", "wet", "outer"))
    require(h == record["bank_half_width_m"] and wet == record["wet_half_width_m"], "Channel width")
    # Extend both banks past the skew seats into the original approaches.
    wing = record["zone_length_m"]*.5 + record["deck_width_m"]*.5 + 3.
    positive = np.r_[np.linspace(0, .32*h, 4), np.linspace(.32*h, wet, 6)[1:],
                     np.linspace(wet, outer, 16)[1:], np.arange(outer+.4, wing, .4)]
    distance = np.r_[-positive[:0:-1], positive]
    points = flow[:, None, :] + np.column_stack([lateral, np.zeros(len(picks))])[:, None]*distance[None, :, None]
    shore = np.flatnonzero(np.abs(distance) == wet)
    water = strip(points[:, shore[0]:shore[1]+1])
    inside = np.abs(distance) < wet
    t = np.clip((np.abs(distance[inside])-.32*h)/(wet-.32*h), 0., 1.)
    points[:, inside, 2] -= data["depth_m"]*(1.-t*t*(3.-2.*t))
    # Tie to the corrected county surface at H + 3 m. Where that would
    # penetrate the soffit, excavate beneath the deck and feather laterally.
    wings = np.abs(distance) >= outer
    tie = points[:, wings, :2].reshape(-1, 2)
    z = ground_height(ground, tie)
    axis = road["axis"]
    dist, near = cKDTree(axis[:, 1:3]).query(tie)
    limit = axis[near, 3] - record["top_reserve_m"] - .3
    end_dist = np.maximum(record["start_m"]-axis[near, 0], axis[near, 0]-record["end_m"])
    fade = np.clip((np.maximum(dist-record["deck_width_m"]*.5, end_dist)-1.)/2., 0., 1.)
    z -= (1.-fade)*np.maximum(0., z-limit)
    points[:, wings, 2] = z.reshape(len(flow), -1)
    require(np.all(points[:, wings, 2] > flow[:, None, 2]), "Drowned outer bank")
    for side in (-1, 1):
        bank = (distance*side > wet) & ~wings
        t = (distance[bank]*side-wet)/(outer-wet)
        z = points[:, distance*side == outer, 2]
        points[:, bank, 2] += (z-flow[:, 2:3])*t*t*(3.-2.*t)
    return dict(flow=flow, water=water, channel=strip(points), sections=points)


def build(root, package):
    c = region.woods.load_county(root.resolve())
    roads, apron, ground = region.source_lines(c), c.apron(), c.Ground()
    for record, outline, channel in crossing_sources(c, package):
        road = roads[int(record["road_id"][3:])]
        deck = pavement(c, road, apron, record, outline)
        yield record, {**deck, **channel_mesh(ground, channel, record, deck)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("source", "package", "output"):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    for crossing, geometry in build(args.source, args.package):
        path = args.output / (crossing["key"]+".npz")
        np.savez(path, **geometry)
        print(path, crossing["road_id"], len(geometry["lane"]), "original pavement triangles")
