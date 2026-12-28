"""Prepare private Materials 01 inputs with existing Pillow and NumPy, outside UE.
Run from the project root. Never stage Saved, Content/ArtLab or the source packs.
"""
import argparse
import hashlib
import io
from pathlib import Path
from zipfile import ZipFile

import numpy as np
from PIL import Image

SOURCES = {
    "Grit": ("11-RoadGravelDirt/road_gravel_dirt_sgzcrdn_2k.zip",
             "c1f648cfc46e75eb4da2225fdc7e6c5cfe6cf1f721ebef181984024a71d59af3"),
    "Repair": ("12-AsphaltPatch/asphalt_patch_riqqwnp2_2k.zip",
               "3e2407e0b7c6e28ced597d7a088fbffa69fb67e02fe14ff349e4214e84dfba01"),
}


def pack(path, digest):
    if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(f"Unreviewed source: {path.name}")
    with ZipFile(path) as z:
        def read(channel):
            name, = (p for p in z.namelist() if p.endswith("_"+channel+".jpg"))
            return Image.open(io.BytesIO(z.read(name)))
        color = read("BaseColor").convert("RGB")
        color.putalpha(read("Opacity").convert("L"))
        # Downsample coverage with premultiplied colour before UE generates mips.
        return color.resize((1024, color.height//2), Image.Resampling.LANCZOS)


def weather():
    # Independently band-limited periodic masks for age, broken edges and dust.
    # Wrap the filter footprint on both axes so the first mip also tiles.
    rng = np.random.default_rng(4901)
    def band(n):
        tile = np.pad(rng.standard_normal((n,n)).astype("f"), 2, mode="wrap")
        img = Image.fromarray(tile).resize((512,512), Image.Resampling.BICUBIC,
                                           box=(2,2,n+2,n+2))
        return np.asarray(img)
    def fbm(n):
        return sum(band(n<<i)*k for i,k in enumerate((1,.55,.31,.19)))
    masks = np.stack([fbm(6), fbm(21), fbm(61)], axis=-1)
    return Image.fromarray(np.clip(128+47*masks,0,255).astype("uint8"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("incoming",type=Path)
    args = parser.parse_args()
    dest = Path("Saved/Materials01/Inputs")
    dest.mkdir(parents=True,exist_ok=True)
    for name, image in [("Weather",weather())]+[
        (label,pack(args.incoming/file,digest)) for label,(file,digest) in SOURCES.items()
    ]:
        out = dest/f"T_{name}.png"
        image.save(out)
        print(out, image.size, hashlib.sha256(out.read_bytes()).hexdigest())
