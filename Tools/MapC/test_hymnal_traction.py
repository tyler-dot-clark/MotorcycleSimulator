"""Offline E comparison. From the project root, run with QGIS Python:

python -B Tools/MapC/test_hymnal_traction.py

Inputs are the accepted Woodland bake and E sidecar. No game data is written.
"""
import argparse
import json
from pathlib import Path

import numpy as np
import shapely as sh

import hymnal
import hymnal_seams as seams
from hymnal_traction import Traction, coverage
from region import check


# MapCIndex::TagNetworkFace and FireTowerContact::Probe. These are surface
# coefficients before application of the vehicle's loose grip multiplier.
GRIP = np.array([.40, 1., .66, .66, 1., 1.])
REFERENCE = {
    'Surface.bin': '6c2c57a8ba167c1e06fee9ce89f4000c2a76af9d0da72b2e04020fac45212132',
    'FaceInfo.bin': '23e9e8b8a80689705ad64c4963619283288aad0a7ed85ed05ec3337a6aa4ea11',
    'RoadSkin.bin': '7f16e7d05077a0e91a2b0e334e1020170ba9c29832badea73c1d3dc954a4caa9',
}


def exercise():
    # Two half-faces. A duplicated half plus a missing half has the right
    # total signed area, but accepting it would leave a hole.
    a, b, c, m = (0, 0), (1, 0), (0, 1), (.5, .5)
    left, right = [a, b, m], [a, m, c]
    coverage([left, right])
    for damaged in ([left], [left, right, left], [left, left]):
        try:
            coverage(damaged)
        except ValueError:
            continue
        raise AssertionError('Accepted a damaged partition')


def witnesses(model, xy):
    # Use the runtime witness coordinates, including the rounded millimetre-
    # scale pad exception. The outer pad abuts turf, not a gravel ring.
    lower, upper = xy.min(1), xy.max(1)
    rows = []
    for east, north, old, new in [
        (-2557.655373, -11032.877477, 2, 4), (-2556.758011, -11033.445691, 4, 2),
        (-2502.114022, -11539.554018, 2, 4), (-2486.536147, -11557.505068, 4, 0),
    ]:
        point = np.array([east, north])
        candidates = np.flatnonzero(((lower <= point) & (upper >= point)).all(1))
        tri = xy[candidates]
        uv = np.linalg.solve((tri[:, 1:] - tri[:, :1]).transpose(0, 2, 1),
                             (point - tri[:, 0])[:, :, None])[:, :, 0]
        inside = (uv.min(1) >= -1.e-9) & (uv.sum(1) <= 1. + 1.e-9)
        ids = candidates[inside]
        check(len(ids) == 1, 'Ambiguous or missing witness')
        result = model.lookup(ids, uv[inside])
        check((model.original[ids[0]], result[0]) == (old, new), f'Witness failed at {point}: {result}')
        rows.append(dict(east_m=east, north_m=north, parent=int(ids[0]), before=GRIP[old], proposal=GRIP[new]))
    return rows


def parent_edges(model, faces):
    # Include uncut neighbours around the treatment perimeter. Every edge
    # must have exactly two original owners. At a true parent tie we
    # preserve the old winner, which can differ from re-ranking by finish.
    vertices = np.unique(faces[model.count > 0])
    near = np.flatnonzero(np.isin(faces, vertices).sum(1) >= 2)
    edges = np.stack([faces[near], np.roll(faces[near], -1, axis=1)], axis=2).reshape(-1, 2)
    _, key, counts = np.unique(np.sort(edges, axis=1), axis=0, return_inverse=True, return_counts=True)
    key = key.ravel()
    owner = np.repeat(near, 3)
    active = np.unique(key[model.count[owner] > 0])
    check((counts[active] == 2).all(), 'Open or duplicate edge on the original deck')
    sides = np.flatnonzero(np.isin(key, active))
    pair = sides[np.argsort(key[sides], kind='stable')].reshape(-1, 2)
    mid = np.array([[.5, 0.], [.5, .5], [0., .5]])
    proposed = model.lookup(owner, mid[np.arange(len(owner)) % 3])
    winner = GRIP[model.original[owner[pair]]].argmax(1)
    selected = pair[np.arange(len(pair)), winner]
    different = GRIP[proposed[selected]] != GRIP[proposed[pair]].max(1)
    check(not different.any(), 'Winning parent has different traction at a shared midpoint')
    return dict(shared_edge_midpoints=len(pair), old_owner_vs_reordered_ties=int(different.sum()))


def partitions(model, xy, tags, route):
    ids = model.parent
    uv = model.uv
    check(np.array_equal(model.lookup(ids, uv.mean(1)), model.material), 'Missed a cut interior')
    # Probe every edge halfway, then just inside each piece. Duplicated
    # (parent, point) hits must choose the same firmer result on a tie.
    mid = (uv + np.roll(uv, 1, axis=1)) * .5
    owners = np.repeat(ids, 3)
    result = model.lookup(owners, mid.reshape(-1, 2))
    inside = .999 * mid + .001 * uv.mean(1, keepdims=True)
    check(np.array_equal(model.lookup(owners, inside.reshape(-1, 2)), np.repeat(model.material, 3)),
          'Wrong side of a seam')
    _, inverse = np.unique(np.column_stack([owners, mid.reshape(-1, 2)]), axis=0, return_inverse=True)
    inverse = inverse.ravel()
    firm = np.zeros(inverse.max() + 1, dtype=int)
    np.maximum.at(firm, inverse, np.repeat(model.material, 3))
    check(np.all(result >= firm[inverse]), 'Cut seam priority changed')
    # Some opposite edges differ by a few trillionths after the bake.
    # Require a real point-to-triangle tie for any additional firm hits.
    extra = np.flatnonzero(result > firm[inverse])
    for k in extra:
        candidates = (ids == owners[k]) & (model.material == result[k])
        distance = sh.distance(sh.Point(mid.reshape(-1, 2)[k]), sh.polygons(uv[candidates])).min()
        check(distance <= 1.e-9, 'Extended a cut beyond its tip')
    # The opposite edge of the parent is most sensitive to float32 B+C.
    # Sample it at the projection of every near-rim corner, including gaps.
    rim = abs(uv.sum(2) - 1.) < 6.e-8
    edge = uv[rim]
    edge /= edge.sum(1, keepdims=True)
    model.lookup(owners[rim.ravel()], edge)

    outside = np.flatnonzero(model.count == 0)
    check(np.array_equal(model.lookup(outside, np.full((len(outside), 2), 1./3)), model.original[outside]),
          'Contact escaped the E cuts')
    private = (tags[:, 0] == 0) & (tags[:, 2] == 2) & (tags[:, 3] == 2)
    check(private.any() and not model.count[private].any(), 'Private gravel contact changed')
    check(not model.count[tags[:, 2] == 5].any(), 'Host curb changed')
    # Exact plan areas from the serialized barycentrics, independent of
    # the grid pitch. Keep role counts separate from tire coefficients.
    tri = xy[ids]
    area = .5 * abs(np.linalg.det(tri[:, 1:] - tri[:, :1])) * np.linalg.det(uv[:, 1:] - uv[:, :1])
    original = model.original[ids]
    changed = original != model.material
    # Preserve the .78 m outbound and return offsets of MapCChecks. Measure
    # how close *any* changed material gets to the public turn and lane.
    piece_xy = tri[changed, :1] + uv[changed] @ (tri[changed, 1:] - tri[changed, :1])
    polygons = sh.polygons(piece_xy)
    lane_margin = float(sh.distance(polygons, route).min())
    turn_margin = float(sh.distance(polygons, sh.Point(hymnal.TURN)).min())
    check(lane_margin > .78 and turn_margin > hymnal.RADIUS - .1, 'Changed the interior of the public route')
    areas = {}
    for before, after in np.unique(np.column_stack([original, model.material])[changed], axis=0):
        areas[f'{before} to {after}'] = float(area[(original == before) & (model.material == after)].sum())
    return dict(parents=int((model.count > 0).sum()), pieces=len(ids), unchanged_outside=len(outside),
                private_gravel=int(private.sum()), edge_midpoints=len(owners), rim_probes=len(edge),
                additional_seam_ties=len(extra),
                nearest_to_axis_m=lane_margin, nearest_to_turn_center_m=turn_margin,
                peak_parent_difference=float(model.max_defect[0]), peak_parent_overlap=float(model.max_defect[1]),
                changed_plan_m2=areas, lane_role_changed_finish_m2=float(area[changed & (tags[ids, 3] == 1)].sum()))


def grids(model, deck, skin, axis, points, faces, tags):
    # Repeat the Land07 windows with two independent lookups. The visible
    # reference flattens E into new world triangles. The proposal queries
    # only B,C on the original physical face, keeping its support and ID.
    weights = np.broadcast_to([[0., 0.], [1., 0.], [0., 1.]], (len(faces), 3, 2))
    verts, indices, finishes, paint = seams.rendered(skin, deck, points, faces, tags, weights)
    grid = np.stack(np.meshgrid(np.arange(seams.W), np.arange(seams.H)), 2)
    axis = axis.copy()
    axis[:, [2, 5]] *= -1.
    start = int(np.loadtxt(deck/'Roads.txt', usecols=1)[2])
    rows = {}
    for name, center, tangent, pitch, station, reference_count in [
        ('Bellflower', axis[start, 1:3], axis[start, 4:], .025, 6., 7277),
        ('Turn', hymnal.TURN, axis[-1, 4:], .04, -7., 130),
    ]:
        basis = np.array([tangent[::-1] * seams.SOUTH, -tangent])
        origin = center + tangent * station

        def pixels(p):
            return (p - origin) @ basis.T / pitch + [seams.W/2, seams.H/2]

        hit, uv, _ = seams.sample(pixels(points), faces, tags, weights, grid)
        image, _, _ = seams.sample(pixels(verts), indices, finishes, paint, grid)
        visible = finishes[image, 2].ravel()
        accepted = tags[hit, 2].ravel()
        proposed = model.lookup(hit.ravel(), uv.reshape(-1, 2))
        before = int((accepted != visible).sum())
        after = int((proposed != visible).sum())
        check(before == reference_count and after == 0, f'{name} mismatch counts {before} -> {after}')
        rows[name] = dict(pitch_m=pitch, probes=len(visible), before=before, proposal=after)
    return rows


def compare(deck, skin):
    def manifest():
        return {path.name: hymnal.digest(path) for path in [*deck.iterdir(), skin] if path.is_file()}

    original = manifest()
    check(REFERENCE.items() <= original.items(), 'Requires the accepted Woodland bake and E sidecar')
    axis, xyz, faces, tags = seams.read(deck)
    points = xyz[:, :2] * seams.SOUTH
    starts = np.loadtxt(deck/'Roads.txt', usecols=1, dtype=int)
    route = sh.MultiLineString(np.split(axis[:, 1:3] * seams.SOUTH, starts[1:]))
    model = Traction(skin, tags)
    report = dict(sha256=REFERENCE, witnesses=witnesses(model, points[faces]),
                  coverage=partitions(model, points[faces], tags, route), seams=parent_edges(model, faces),
                  grids=grids(model, deck, skin, axis, points, faces, tags))
    check(original == manifest(), 'Changed reference input')
    report['unchanged_files'] = len(original)
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--deck', type=Path, default=Path('Saved/Land05/Woodland'))
    parser.add_argument('--skin', type=Path, default=Path('Saved/Land07/RoadSkin.bin'))
    parser.add_argument('--out', type=Path, default=Path('Saved/Land08/Traction'))
    args = parser.parse_args()
    exercise()
    report = compare(args.deck, args.skin)
    text = json.dumps(report, indent=2)
    args.out.mkdir(parents=True, exist_ok=True)
    path = args.out/'summary.json'
    if path.exists():
        check(path.read_text() == text, 'Existing comparison differs. Supply a fresh --out')
    else:
        with path.open('x') as stream:
            stream.write(text)
    print(text)
