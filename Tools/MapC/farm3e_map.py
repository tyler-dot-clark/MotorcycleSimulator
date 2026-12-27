"""Write an offline, north-up map from a single -FarmInventory B session."""
from collections import Counter, defaultdict
import csv
import json
from pathlib import Path
import re
import struct
import zlib

import numpy as np

from farm3e_verify import mesh, ROOT, OUT


def _rings(vertices, faces):
    """Exterior and interior loops of actual triangles. Fill by parity."""
    if not len(faces):
        return ""
    edges = np.concatenate([faces[:, [0, 1]], faces[:, [1, 2]], faces[:, [2, 0]]])
    edges.sort(axis=1)
    encoded = edges[:, 0].astype(np.uint64) << 32 | edges[:, 1].astype(np.uint64)
    ids, counts = np.unique(encoded, return_counts=True)
    adjacency = defaultdict(set)
    for key in ids[counts % 2 == 1].tolist():
        i, j = key >> 32, key & 0xffffffff
        if i != j:
            adjacency[i].add(j)
            adjacency[j].add(i)
    paths = []
    while adjacency:
        first = at = next(iter(adjacency))
        points = []
        while True:
            x, y = vertices[at, :2]
            points.append(f"{x:.3f},{y:.3f}")
            nxt = min(adjacency[at])
            adjacency[at].remove(nxt)
            adjacency[nxt].remove(at)
            if not adjacency[at]:
                del adjacency[at]
            if not adjacency[nxt]:
                del adjacency[nxt]
            at = nxt
            if at == first:
                break
        paths.append("M" + " ".join(points) + "Z")
    return "".join(paths)


def _surface():
    # Mirror SaddleScene's material assignments including cuts at the terminal.
    # The areas describe projected shader footprints, not sampled pixels.
    _, xyz, faces, tags = mesh()
    raw = Path("Saved/Land12/Turn/Landing.bin").read_bytes()
    magic, surface, info, n, crc = struct.unpack_from("<8s4I", raw)
    if (magic != b"ROADCUT1" or len(raw) != 24 + 44*n or zlib.crc32(raw[24:]) != crc
            or zlib.crc32((ROOT/"Surface.bin").read_bytes()) != surface
            or zlib.crc32((ROOT/"FaceInfo.bin").read_bytes()) != info):
        raise ValueError("Landing material cuts do not match this mesh")
    cuts = np.frombuffer(raw, dtype=[("face", "<u4"), ("finish", "<u4"), ("p", "<f4", (3, 3))], offset=24)
    material = tags[:, 2].copy()
    material[(material == 0) & (tags[:, 3] == 4)] = 7  # rock
    material[cuts["face"]] = 99
    cut_material = cuts["finish"].copy()
    if not set(np.unique(cut_material)) <= {0, 2, 4}:
        raise ValueError("Unrecognized surface cut")
    tri = xyz[faces[cuts["face"], :3], :2]
    bc = cuts["p"][:, :, :2].astype(float)
    points = tri[:, :1] + bc @ (tri[:, 1:] - tri[:, :1])
    cut_xyz, inverse = np.unique(points.reshape(-1, 2).round(4), axis=0, return_inverse=True)
    cut_faces = inverse.reshape(-1, 3)
    out = {}
    for key, codes in (("ground", [0]), ("asphalt", [1]), ("gravel", [2, 3]),
                       ("concrete", [5]), ("terminal", [4]), ("timber", [6]), ("rock", [7])):
        area = 0.
        count = 0
        paths = []
        for verts, idx, mask in ((xyz, faces[:, :3], material), (cut_xyz, cut_faces, cut_material)):
            part = idx[np.isin(mask, codes)]
            paths.append(_rings(verts, part))
            pts = verts[part, :2]
            a, b = pts[:, 1]-pts[:, 0], pts[:, 2]-pts[:, 0]
            area += .5 * np.abs(a[:, 0]*b[:, 1]-a[:, 1]*b[:, 0]).sum()
            count += len(part)
        out[key] = dict(area=round(float(area), 1), count=count, path="".join(paths))
    if sum(r["count"] for r in out.values()) != len(faces)-len(np.unique(cuts["face"]))+n:
        raise ValueError("Unaccounted surface triangles")
    return out


def _inventory(log, plants):
    oak = re.findall(r"FarmOak site x=(\S+) y=(\S+) role=(\S+) mesh=(\S+) page=\S+ radius=(\S+) height=(\S+)", log)
    totals = re.findall(r"FarmOak active=1 shade=(\d+) stand=(\d+)", log)
    if len(totals) != 1 or not oak or tuple(sum(t[2] == role for t in oak) for role in ("shade", "stand")) != tuple(map(int, totals[0])):
        raise ValueError("Oak inventory and runtime counts disagree")
    trees = [[float(x), float(y), role, name, float(r), float(h)] for x, y, role, name, r, h in oak]
    craft = defaultdict(Counter)
    for x, y, z, role, asset, count in re.findall(
            r"FarmInventory craft x=(\S+) y=(\S+) z=(\S+) role=(\S+) asset=(\S+) count=(\d+)", log):
        craft[float(x), float(y), role][asset.split(".")[-1]] += int(count)
    if not craft:
        raise ValueError("No runtime craft records")
    # Home trim uses the original county finish, outside the imported batches.
    # Join actual built part counts to the accepted owner frames, never a
    # nearest-road guess. Keep these distinct from imported material counts.
    sites = np.loadtxt(ROOT/"FarmSites.txt")
    homes = re.findall(r"Farm3E site=(\d+) type=([12]) parts=(\d+) role=(porch|ranch)\b", log)
    if len(homes) != 2:
        raise ValueError("Expected two home trim witnesses")
    for owner, kind, count, role in homes:
        entry = sites[int(owner)-1]
        if entry[0] != int(kind) or int(count) <= 0:
            raise ValueError("Home trim and site ledger disagree")
        craft[entry[1], entry[2], role]["County trim (procedural)"] = int(count)
    places = [[x, y, role, assets, "buildings" if role in {"porch", "ranch", "hay-barn"} else "props"]
              for (x, y, role), assets in craft.items()]
    plants_by_type = defaultdict(list)
    with Path(plants).open(encoding="utf-8-sig", newline="") as f:
        for item in csv.DictReader(f):
            asset = item["asset"].split(".")[-1]
            key = asset, item["role"]
            plants_by_type[key].extend(round(float(item[k])*100) for k in ("x_m", "y_m"))
    vegetation = [[asset, role, points] for (asset, role), points in sorted(plants_by_type.items())]
    counts = Counter()
    for name, _, points in vegetation:
        counts[name] += len(points)//2
    actual = {a.split(".")[-1]: int(n) for a,n in re.findall(r"Farm3E plant asset=(\S+) group=\S+ prepared=(\d+)", log)}
    if not counts or counts != Counter(actual):
        raise ValueError("Plant CSV and UE mesh counts disagree")
    return dict(trees=trees, places=places, vegetation=vegetation)


def build(log: str, plants: Path, survey=None):
    if survey is None:
        from farm3e_review import survey as read_survey
        survey = read_survey()
    data = _inventory(log, plants)
    data.update(surface=_surface(), roads=survey["roads"], water=survey["streams"])
    template = Path(__file__).with_suffix(".html").read_text(encoding="utf-8")
    payload = json.dumps(data, ensure_ascii=False, separators=(",", ":"), allow_nan=False)
    target = OUT/"Deployment.html"
    target.write_text(template.replace("__DEPLOYMENT__", payload.replace("</", "<\\/")), encoding="utf-8")
    return target
