"""Offline R07 approach check, run under QGIS Python with NumPy and Pillow.

Pass the tree-shadow-disabled control first, then one or more normal/shadow
variants. Use --camera-from for pre-instrumentation replays, with a repeat
of the same approach and camera settings. Check the optional marked
crops before relying on the numbers. The sky classifier and motorcycle mask
are for fixed 18:00, mode 2 in the 1080p verification harness. A run with
-SaddleHelmet uses its current camera pose and unshifted motorcycle mask.
"""
import argparse
import csv
import re
import struct
from pathlib import Path

import numpy as np
from PIL import Image


def receiver(path, station, limit):
    with path.open("rb") as source:
        magic, ns, nv, nf = struct.unpack("<8sIII", source.read(20))
        if magic != b"SADDLE01":
            raise ValueError("Expected R07 Surface.bin")
        axis = np.fromfile(source, "<f8", ns * 6).reshape(ns, 6)
        vertices = np.fromfile(source, "<f8", nv * 3).reshape(nv, 3)
        faces = np.fromfile(source, "<u4", nf * 4).reshape(nf, 4)
    if not axis[0, 0] < station < axis[-1, 0]:
        raise ValueError("Station out of bounds")
    values = np.array([np.interp(station, axis[:, 0], v) for v in axis.T[1:]])
    center, tangent = values[:3], values[3:]
    print("Axis center (m)", center.round(4))
    along = tangent / np.linalg.norm(tangent)
    axes = np.array([along, [-along[1], along[0]]])
    # Keep every triangle intersecting the local box, including banks and
    # shoulder triangles. Use these as occluders, never as gravel samples.
    triangles = vertices[faces[:, :3]]
    local = ((triangles.min(axis=1) <= center + limit + 15)
             & (triangles.max(axis=1) >= center - limit - 15)).all(axis=1)
    return center, axes, triangles[local], faces[local, 3]


def basis(pitch, yaw, roll):
    sp, sy, sr = np.sin(np.radians([pitch, yaw, roll]))
    cp, cy, cr = np.cos(np.radians([pitch, yaw, roll]))
    return np.array([[cp * cy, cp * sy, sp],
                     [sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp],
                     [-cr * sp * cy - sr * sy, sr * cy - cr * sp * sy, cr * cp]])


def crowns(path, scene, ids):
    """Return tree centers on the actual terrain, keyed by zero-based site."""
    if not ids:
        return {}
    with path.open("rb") as file:
        magic, count = struct.unpack("<8sI", file.read(12))
        if magic != b"SGWOODS1":
            raise ValueError("Expected Woods.bin")
        sites = np.fromfile(file, [("values", "<f4", 6), ("codes", "u1", 4)], count)
    triangles, kinds = scene[2:]
    low, high = triangles[:, :, :2].min(axis=1), triangles[:, :, :2].max(axis=1)
    result = {}
    for index in ids:
        values, codes = sites[index]
        xy = values[:2]
        if codes[0] >= 32:
            raise ValueError(f"Not a tree: {index}")
        for tri in triangles[((low <= xy) & (high >= xy)).all(axis=1) & (kinds != 1) & (kinds != 2)]:
            try:
                uv = np.linalg.solve((tri[:2, :2] - tri[2, :2]).T, xy - tri[2, :2])
            except np.linalg.LinAlgError:
                continue
            if min(uv) >= -1e-7 and uv.sum() <= 1.0000001:
                z = tri[2, 2] + uv @ (tri[:2, 2] - tri[2, 2])
                result[index] = (np.r_[xy, z], *values[2:4])
                break
        if index not in result:
            raise ValueError(f"Tree {index} outside local bounds or unsupported")
    return result


def crown_area(camera, tree):
    # A projected elliptical neighbourhood, NOT an object ID buffer. Crowns
    # overlap and wind moves the silhouette; do not sum the counts across IDs.
    root, height, radius = tree
    offset = root - camera[:3] * .01
    offset[2] += .75 * height
    d, r, u = basis(*camera[3:6]) @ offset
    if d <= 0:
        return np.zeros((320, 1920), bool)
    scale = 960 / np.tan(np.radians(camera[6] / 2)) / d
    y, x = np.ogrid[:320, :1920]
    return (((x - 960 - scale * r) / (scale * radius)) ** 2
            + ((y - 540 + scale * u) / (scale * .3 * height)) ** 2 < 1)


def mask(scene, camera, coarse, helmet):
    """Nearest triangle at each pixel center, clipped to a 4x4 m receiver."""
    center, axes, triangles, kinds = scene
    eye = camera[:3] * .01
    rotation = basis(*camera[3:6])
    focal = 960 / np.tan(np.radians(camera[6] / 2))
    forward, right, up = rotation
    # Conservative extent, then exact ray/triangle intersections. Cull faces
    # outside the four side planes without projecting through the near plane.
    box = np.array([[x, y, z] for x in (-3, 3) for y in (-3, 3) for z in (-.5, .5)])
    d, r, u = rotation @ (center + box - eye).T
    if d.min() <= 0:
        return np.array([], int), np.array([], int)
    x, y = 960 + focal * r / d, 540 - focal * u / d
    x0, y0 = max(0, int(x.min())), max(0, int(y.min()))
    x1, y1 = min(1920, int(x.max() + 1)), min(1080, int(y.max() + 1))
    if x0 >= x1 or y0 >= y1:
        return np.array([], int), np.array([], int)
    rel = triangles - eye
    planes = np.array([forward, focal * right + (960 - x0) * forward,
                       -focal * right + (x1 - 960) * forward,
                       -focal * up + (540 - y0) * forward,
                       focal * up + (y1 - 540) * forward])
    candidates = ((rel @ planes.T).max(axis=1) >= 0).all(axis=1)
    y, x = np.mgrid[y0:y1, x0:x1]
    ray = forward + ((x + .5 - 960) / focal)[..., None] * right
    ray -= ((y + .5 - 540) / focal)[..., None] * up
    depth = np.full(x.shape, d.max() + 1)
    lane = np.zeros(x.shape, bool)
    for tri, kind in zip(rel[candidates], kinds[candidates]):
        # Ray = triangle vertices times perspective-correct barycentric
        # weights divided by depth. Restrict work to the triangle's bounds.
        distances = tri @ forward
        rect = np.s_[:, :]
        if distances.min() > 0:
            tx = 960 + focal * (tri @ right) / distances
            ty = 540 - focal * (tri @ up) / distances
            rect = np.s_[max(0, int(ty.min()) - y0):int(ty.max()) + 1 - y0,
                         max(0, int(tx.min()) - x0):int(tx.max()) + 1 - x0]
        try:
            weights = ray[rect] @ np.linalg.inv(tri)
        except np.linalg.LinAlgError:
            continue
        inv_d = weights.sum(axis=2)
        hit = (weights.min(axis=2) >= -1e-10) & (inv_d * depth[rect] >= 1)
        depth[rect][hit] = 1 / inv_d[hit]
        lane[rect][hit] = kind == 1
    xy = eye[:2] + depth[..., None] * ray[..., :2]
    target = (abs((xy - center[:2]) @ axes.T) <= 2).all(axis=2)
    # Exclude all cockpit and mirror silhouettes of the fixed replay rig.
    dx = abs(x - 960)
    free = ((y < 340) | ((dx < 120) & (y < 435))
            | ((y >= 440) & (y < 480) & (dx > 250)))
    if coarse:
        # The camera is cached but the motorcycle has already moved 2.5 m.
        free &= (y < 330) | ((dx < 50) & (y < 380)) | ((dx > 250) & (y > 440))
    if helmet:
        free = (y < 345) | ((dx < 315) & (y < 515))
    valid = lane & target & free
    return y[valid], x[valid]


def read_run(run):
    lines = (run / "run.log").read_text(errors="replace").splitlines()
    helmet = any(line.startswith("LogInit: Command Line:") and "-saddlehelmet" in line.lower().split()
                 for line in lines)
    poses = {}
    previous = None
    for line in (run / "Saved/SGPoses.txt").read_text().splitlines():
        course, index, station, sign, mode, transform = line.split()
        # ShadowReplay moves the pawn after the world camera update. Match
        # on the previous pose, including the last warm-up for the first shot.
        current = float(station), int(sign), transform
        active = current if helmet else previous
        if mode == "2" and active is not None:
            poses[active] = int(course), int(index)
        previous = current
    cameras = {}
    for line in lines:
        if "SG camera c=" in line:
            row = re.findall(r"\w+=([-+.\d]+)", line.split("SG camera ")[1])
            if len(row) != 9:
                raise ValueError(line)
            cameras[int(row[0]), int(row[1])] = np.array(row[2:], float)
    images = {}
    for frame in (run / "Saved").rglob("SG_*_2.png"):
        _, route, number, _ = frame.stem.split("_")
        images[int(route), int(number)] = frame
    return poses, cameras, images, helmet


def read_image(path):
    with Image.open(path) as image:
        if image.size != (1920, 1080):
            raise ValueError(f"Unexpected viewport {path}")
        return np.asarray(image.convert("RGB"))


def analyze(args):
    runs = [read_run(run) for run in args.run]
    poses, cameras, _, _ = read_run(args.camera_from) if args.camera_from else runs[0]
    helmet = all(run[3] for run in runs)
    shared = set(poses).intersection(*(set(run[0]) for run in runs))
    scene = receiver(args.surface, args.target, args.far)
    trees = crowns(args.surface.with_name("Woods.bin"), scene, args.trees)
    if args.mark:
        args.mark.mkdir(exist_ok=True, parents=True)
    for pose in sorted(shared):
        key = poses[pose]
        station, sign, _ = pose
        distance = (args.target - station) * sign
        if not args.near <= distance <= args.far or (args.distances and distance not in args.distances):
            continue
        camera = cameras[key]
        frames = []
        for run, (path, views, images, _) in zip(args.run, runs):
            if views and not np.allclose(views[path[pose]], camera, rtol=0, atol=.0001):
                raise ValueError(f"Camera or pose mismatch at {key} in {run}")
            if not views and not args.camera_from:
                raise ValueError(f"No camera in {run}. Supply --camera-from with matching replay.")
            frames.append(read_image(images[path[pose]]))
        y, x = mask(scene, camera, args.coarse, helmet)
        rgb = np.array([frame[y, x] for frame in frames]).astype(float)
        # Common support. Reject non-gravel colours on ANY pass (vegetation,
        # trunks, UI). Manually check the crops for unrelated warm occluders.
        red, green, blue = rgb.transpose(2, 0, 1)
        valid = ((red >= green) & (green >= blue) & (green > 45) & (red < 245)).all(axis=0)
        luminance = rgb[:, valid] @ np.array([.2126, .7152, .0722])
        if args.mark and len(y):
            crops = []
            for frame in frames:
                marked = frame.copy()
                marked[y[valid], x[valid], 1] = 255
                crops.append(marked[max(0, y.min()-55):y.max()+56, max(0, x.min()-55):x.max()+56])
            Image.fromarray(np.vstack(crops)).save(args.mark / f"{key[0]}-{key[1]:04d}.png")
        sky = [np.all(frame[:320] > 205, axis=2) for frame in frames]
        areas = {index: crown_area(camera, tree) for index, tree in trees.items()}
        for i, run in enumerate(args.run):
            course, index = runs[i][0][pose]
            row = dict(course=course, index=index, station=station, remaining=distance, run=run.name,
                       projected=len(x), gravel=int(valid.sum()), sky_px=int(sky[i].sum()),
                       sky_xor_control=int(np.count_nonzero(sky[i] ^ sky[0])),
                       sky_lost=int(np.count_nonzero(sky[1] & ~sky[i])),
                       sky_gained=int(np.count_nonzero(sky[i] & ~sky[1])),
                       mean_y=None, tree_delta_y=None, tree_mask_pct=None)
            for site, area in areas.items():
                row[f"sky_lost_{site}"] = int(np.count_nonzero(area & sky[1] & ~sky[i]))
                row[f"sky_gained_{site}"] = int(np.count_nonzero(area & sky[i] & ~sky[1]))
            if valid.sum() >= 12:
                # Differential mask from the no-tree-shadow render, NOT a
                # physical irradiance estimate or the renderer's VSM buffer.
                delta = luminance[0] - luminance[i]
                row.update(mean_y=round(luminance[i].mean(), 2), tree_delta_y=round(delta.mean(), 2),
                           tree_mask_pct=round(100 * np.mean(delta >= args.threshold), 2))
            yield row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("run", nargs="+", type=Path, help="No-tree-shadow run first, followed by variants")
    parser.add_argument("--camera-from", type=Path)
    parser.add_argument("--surface", type=Path, default=Path("Saved/SaddleGap01/SaddleR07/Surface.bin"))
    parser.add_argument("--target", type=float, default=5390)
    parser.add_argument("--near", type=float, default=10)
    parser.add_argument("--far", type=float, default=100)
    parser.add_argument("--distances", nargs="+", type=float)
    parser.add_argument("--trees", nargs="+", type=int, help="Woods.bin indices to track against first variant")
    parser.add_argument("--coarse", action="store_true", help="Also mask the 2.5 m replay cockpit")
    parser.add_argument("--threshold", type=float, default=24, help="Shadow-mask threshold, display Y units")
    parser.add_argument("--mark", type=Path)
    args = parser.parse_args()
    if len(args.run) < 2:
        parser.error("Need both a no-tree-shadow run and a comparison")
    rows = list(analyze(args))
    if not rows:
        parser.error("No matching moving samples")
    with args.output.open("x", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=rows[0])
        writer.writeheader()
        writer.writerows(rows)


if __name__ == "__main__":
    main()
