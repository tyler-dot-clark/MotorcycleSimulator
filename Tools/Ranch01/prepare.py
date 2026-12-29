"""Check a sealed studio receipt against its staged files. Never write to staging."""
import csv, hashlib, json, sys
from pathlib import Path

def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def check(row, root):
    asset, rev = row["ID"], row["Revision"]
    source = root / (asset + "-" + rev)
    if source.resolve().parent != root.resolve() or source.is_symlink():
        raise ValueError("stage redirect")
    files = {}
    for f in source.rglob("*"):
        if f.is_symlink() or not f.resolve().is_relative_to(source.resolve()):
            raise ValueError("payload redirect")
        if f.is_file():
            files[f.relative_to(source).as_posix()] = dict(bytes=f.stat().st_size, sha256=sha(f))
    if len(files) != int(row["Files"]) or sum(v["bytes"] for v in files.values()) != int(row["Bytes"]):
        raise ValueError("inventory")
    if files.pop("manifest.json")["sha256"] != row["Manifest_SHA256"]:
        raise ValueError("manifest hash")
    manifest = json.loads((source / "manifest.json").read_text())
    key = hashlib.sha256(json.dumps(files, sort_keys=True, separators=(",", ":")).encode()).hexdigest()
    if not (manifest["files"] == files and manifest["id"] == asset and manifest["revision"] == rev
            and key == row["Delivery_SHA256"] == manifest["delivery_sha256"]
            and files[source.name+".blend"]["sha256"] == row["Source_SHA256"] == manifest["source_sha256"]):
        raise ValueError("delivery or source")
    model = json.loads((source / "asset.json").read_text())
    if model["fbx_sha256"] != files[row["FBX"]]["sha256"] or model["name"] != row["Name"]:
        raise ValueError("FBX or identity")
    for slot in json.loads((source / "materials.json").read_text())["slots"]:
        for m in slot["maps"]:
            if files[m["path"]]["sha256"] != m["sha256"] or m["role"] not in ("BaseColor", "Height"):
                raise ValueError("recipe map")
    return source

def normals(source, dest):
    import numpy as np
    from PIL import Image
    dest.mkdir(exist_ok=True, parents=True)
    for slot in json.loads((source / "materials.json").read_text())["slots"]:
        for m in slot["maps"]:
            if m["role"] != "Height":
                continue
            path = source / m["path"]
            z = np.asarray(Image.open(path), dtype=np.float32)
            if z.ndim == 3:
                z = z[:,:,0]
            z *= slot["height_m"] / (65535 if z.max() > 255 else 255)
            # UV0 repeats. Symmetric wrapped differences with image Y down (DirectX).
            y, x = [(np.roll(z, 1, i) - np.roll(z, -1, i)) * .5 * z.shape[i] for i in (0,1)]
            n = np.stack([x, y, np.ones_like(z)], axis=2)
            n /= np.linalg.norm(n, axis=2, keepdims=True)
            Image.fromarray(np.rint(127.5*(1+n)).astype('uint8')).save(dest/path.name.replace('_Height','_Normal'))

if __name__ == "__main__":
    root, receipt, out = map(Path, sys.argv[1:4])
    records, errors = [], {}
    for row in csv.DictReader(receipt.read_text(encoding="utf-8-sig").splitlines()):
        try:
            source = check(row, root)
            normals(source, out/source.name)
            records.append(str(source.resolve()))
        except Exception as e:
            errors[row["ID"]] = str(e)
    (out/"approved.json").write_text(json.dumps(records, indent=2))
    print(len(records), "verified", errors)
    sys.exit(bool(errors))
