"""Inventory or stage the cleared local Farm 3E subset, never overwrite content."""
from pathlib import Path
import argparse
import hashlib
import re
import json
import subprocess


def select():
    root="Batch01/"
    yield from (root+"Meshes/SM_"+x for x in ["Oak","Bale"]+["Weed"+c for c in "ABCDEFGHIJK"])
    for i,letters in [(41,"ADEGH"),(42,"BDEFG")]:
        yield from (f"Batch02/Meshes/SM_{i}_{c}" for c in letters)
    for i in ("01","02","03","07","08"):
        for suffix in ("BaseColor","Normal","Roughness"):
            yield root+f"Textures/T_{i}_{suffix}"
    for name in ("Oxide","Wood","Forged","Recess","Hedgerow","HedgerowFar"):
        yield "Farm_1226/M_"+name
    yield "Pasture3E/MI_Chip"
    yield "Pasture3E/MI_Rake"
    yield "Pasture3E/MI_Zinc"
    yield root+"Materials/M_Metal"


def inventory(src):
    queue=list(select())
    result={}
    while queue:
        key=queue.pop()
        if key in result:
            continue
        path=src/(key+".uasset")
        raw=path.read_bytes()
        refs=set(m.decode() for m in re.findall(rb"/Game/[A-Za-z0-9_/]+",raw))
        deps=[]
        for item in sorted(refs):
            if not item.startswith("/Game/ArtLab/"):
                raise ValueError((key,item))
            ref=item.removeprefix('/Game/ArtLab/')
            if ref!=key and (src/(ref+".uasset")).is_file():
                queue.append(ref)
                deps.append(ref)
        result[key]=dict(bytes=len(raw),sha256=hashlib.sha256(raw).hexdigest(),dependencies=deps)
    return result


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("artlab",type=Path)
    parser.add_argument("--extend",action="store_true")
    parser.add_argument("--approved",help="SHA256 of individually reviewed inventory")
    args=parser.parse_args()
    root=args.artlab/"Content/ArtLab"
    manifest=inventory(root)
    data=json.dumps(manifest,sort_keys=True,indent=2).encode()
    signature=hashlib.sha256(data).hexdigest()
    dest=Path("Content/ArtLab")
    files=[dest/(k+".uasset") for k in manifest]
    result=subprocess.run(["git","check-ignore","-v","--no-index","--stdin"],
                          input="".join(p.as_posix()+"\n" for p in files),text=True,capture_output=True,check=True)
    assert len(result.stdout.splitlines())==len(files)
    print(signature,len(manifest),sum(r["bytes"] for r in manifest.values()))
    print(" ".join(sorted(set(manifest)-set(select()))))
    if args.approved:
        if args.approved!=signature or dest.exists()!=args.extend:
            raise RuntimeError("Different dependencies or destination exists")
        out=Path("Saved/FlintCounty3E")
        old={}
        if args.extend:
            old=json.loads((out/"Assets.json").read_text())
            if any(manifest.get(k)!=v or not (dest/(k+".uasset")).exists() for k,v in old.items()):
                raise RuntimeError("Original dependency set changed")
        with (out/("Extended.json" if args.extend else "Assets.json")).open("xb") as f:
            f.write(data)
        (out/"Ignored.txt").write_text(result.stdout)
        for k,p in zip(manifest,files):
            if k in old: continue
            p.parent.mkdir(parents=True,exist_ok=True)
            with p.open("xb") as f:
                f.write((root/(k+".uasset")).read_bytes())
            assert hashlib.sha256(p.read_bytes()).hexdigest()==manifest[k]['sha256']
