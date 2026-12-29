"""Private offline inventory for Expansion 01. Run from the checkout root.

    python -I -B Tools/MapC/expansion_assets.py

Read a saved game log, unmodified packages and local source catalogs. No
editor operations. Keep the output with the owner as it contains private
paths. Use a new output folder for each different input set.
"""
import argparse
import csv
import hashlib
import html
import json
import re
import subprocess
from pathlib import Path


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def data(path):
    with path.open(encoding="utf-8-sig", newline="") as src:
        return list(csv.DictReader(src))


def packages(root):
    return {"/Game/" + p.relative_to(root).with_suffix("").as_posix(): p
            for p in sorted(root.rglob("*.uasset"))}


def owner(name):
    m = re.match(r"(?:SM_|T_|M_|M|Cards|M_Soft|M_Grove|M_Projection|T_Projection|M_Bark|T_Bark)(\d\d)", name)
    if m:
        return m[1]
    for prefix, key in (("SM_Oak", "04"), ("SM_Weed", "09"), ("SM_Bale", "10"),
                        ("T_Grit", "11"), ("T_Repair", "12")):
        if name.startswith(prefix):
            return key


# Intended contexts for review only. Every use remains subject to the
# procurement notes and credit requirements, even if a package is present.
def setting(key):
    for ids, intent in (
        ("01 03 08 11 12 13 32", "Lane wear, gravel apron and compacted soil. Preserve grip boundaries."),
        ("02 09 24 41 42 59 71", "Grass and weeds along maintained margins, thin across entrances."),
        ("04 26 49 56", "Hardwood shade at the oak bend and wet bank. Keep pasture views open."),
        ("06 43 58 65 70", "Shaded understory pockets outside the sight triangle."),
        ("07 66", "Fragmented woodland litter away from wheel tracks."),
        ("10 15 16 17 25 34 39 40", "Working fields and barn details only where the crop and parcel match."),
        ("14 38 54", "Occupied properties with mapped access, away from the unbuilt district."),
        ("18 30 31 45 51", "Verified crossing and culvert details after the crossing study."),
        ("19 33 35", "Landing, carry and wet margins with continuous pedestrian access."),
        ("20", "Mapped exposed rock faces only, exclude the level fields."),
        ("21 22 23 36 37 47", "Service bays and industrial yards, no new sites on this extension."),
        ("29 44 48 52 53", "Field boundaries, mapped utilities and operable farm entrances."),
        ("46 61 62 63 64", "Compare understory silhouettes in ArtLab before any regional substitution."),
        ("50 57 67 72 74", "Pine and cedar setbacks on dry stands, with species checks."),
        ("27 28 55 60 68 69 73", "Background stand diversity and distance representation studies."),
        ("05", "Excluded from all use.")):
        if key in ids.split():
            return intent
    return "Unassigned"


def observations(log):
    evidence = {}
    for key, token in (("56", "Cards56"), ("72", "Cards72"), ("73", "Cards73"), ("74", "Cards74"),
                       ("09", "SM_Weed"), ("41", "SM_41"), ("42", "SM_42")):
        rows = [s.split("Display: ")[-1] for s in log.splitlines()
                if ("Veg04 bound mesh=" in s or "Farm3E plant asset=" in s) and token in s]
        if rows:
            counts = [int(re.search(r"(?:prepared|live)=(\d+)", row)[1]) for row in rows]
            evidence[key] = (str(sum(counts)) + (" crowns bound" if token.startswith("Cards")
                                                 else " placements prepared"), rows)
    for key in ("58", "59", "71"):
        # Never sum across different visits to the same district.
        rows = [line.split("Display: ")[-1] for line in log.splitlines()
                if "Expansion verge id=" in line and " epoch=1 " in line and f"mesh=SM_{key}_" in line]
        if rows:
            total = sum(int(line.split("instances=")[1]) for line in rows)
            evidence[key] = (f"{total} first-generation district instances submitted", rows)
    oak = re.search(r"FarmOak active=1 shade=(\d+) stand=(\d+).*", log)
    if oak:
        evidence["04"] = (f"{int(oak[1])+int(oak[2])} oaks", re.findall(r"FarmOak .*", log))
    return evidence


def inventory(args):
    art, fab = args.library.parent / "MotoSim_ArtLab", args.library
    package = packages(Path("Content"))
    lab = packages(art / "Content")
    log = args.log.read_text(encoding="utf-8-sig", errors="replace")
    used = observations(log)
    selected = re.findall(r"Materials01 active=1 .*", log)
    refs = {}
    for line in selected:
        for name in re.findall(r"/Game/[\w/]+", line):
            if name in package:
                refs[name] = sorted({m.decode() for m in re.findall(rb"/Game/[\w/]+", package[name].read_bytes())
                                     if m.decode() != name})
    profile = args.profile
    session = (profile / "EngineAudio/AudioV2Session.txt").read_text().strip()
    if not re.fullmatch(r"[\d-]+", session):
        raise ValueError("Unexpected private audio selection")
    command = re.search(r"LogInit: Command Line: (.*)", log)[1]
    yard = Path(re.search(r'-SaddleGap="?([^"]+?)"?(?= -|$)', command)[1])
    road = Path(re.search(r'-RoadSkin="?([^"]+?)"?(?= -|$)', command)[1])
    inputs = [args.log, Path("Binaries/Win64/UnrealEditor-MotorcycleSimulator.dll"),
              profile / "County/Graphics01.json", profile / f"EngineAudio/Review/{session}/Bank/v2.csv",
              art / "ATTRIBUTIONS.md", art / "First-import.md", art / "Saved/Batch01/Review/Inventory.json",
              art / "Saved/Pasture3E/auditVerified.json", Path("Content/Atlas/v1/catalog.txt"),
              Path("Docs/WATERFRONT_ASSETS.md"), Path("Docs/FLINT_AUDIO.md"), road,
              *sorted(x for x in yard.rglob("*") if x.is_file()), *sorted(fab.glob("Procurement*.csv"))]
    patterns = ("G01 blades", "G01 field", "G01 rear=", "Veg06 converted=", "Farm3E cover", "Roadside clipped",
                "BoathouseCrop ", "County display ", "EngineVoice V2", "ImpactAudio layer=", "Lighting01 enabled=",
                "G01 preset=", "Materials01 active=", "Saddle MapC", "Farm3E active=", "G01 t.MaxFPS")
    observations_log = list(dict.fromkeys(s.split("Display: ")[-1] for s in log.splitlines()
                                          if any(p in s for p in patterns)))
    sources = {}
    for p in sorted(fab.glob("Procurement*.csv")):
        if p.name == "Procurement-Materials-01.csv":
            continue
        for row in data(p):
            key = row["ID"].zfill(2)
            if key in sources:
                raise ValueError("Conflicting procurement ID " + key)
            sources[key] = (p.name, row)
    review = {r["ID"].zfill(2): r for r in data(fab / "Vegetation-Inventory.csv")}
    supplements = data(fab / "Procurement-Materials-01.csv")
    incoming = fab / "Incoming"
    folders = list(incoming.glob("[0-9]*-*")) + list(incoming.glob("Pass-*/[0-9]*-*"))
    rows = []
    for key, (register, r) in sorted(sources.items()):
        qa = review.get(key, {})
        roots = [d for d in folders if d.name.startswith(key + "-")]
        contents = [p for d in roots for p in d.rglob("*") if p.is_file()]
        notes = [p for p in contents if "note" in p.name.lower() and p.suffix.lower() == ".txt"]
        mapped = [n for n in package if n.startswith(("/Game/ArtLab/", "/Game/Study")) and owner(n.split("/")[-1]) == key]
        seen = [n for n, paths in refs.items() if set(paths).intersection(mapped)]
        status, details = used.get(key, ("Package reference in " + ", ".join(seen) if seen
                                         else "No direct binding established in this run", []))
        reason = {"05": "DO NOT USE. Preserve procurement prohibition.",
                  "72": "Existing V06 proxy only. Nonlocal pine. Keep species and dependency caveats.",
                  "73": "Sparse V06 setback only. Credit Next Spring and retain change notes.",
                  "74": "Sparse V06 setback only. External Poly Haven CC0, species unverified.",
                  "04": "Keep open groups and SachinGames attribution in ArtLab ATTRIBUTIONS.md."}.get(key)
        rows.append(dict(id=key, proposed_setting=setting(key), title=r.get("Title") or r.get("Name"), role=r.get("Role") or qa.get("Role") or
                         next((s["Role"] for s in supplements if s["ID"] == key), "No assigned expansion role"),
                         evidence=status, restriction=reason or qa.get("Recommendation") or r.get("Gap")
                         or r.get("Notes") or "Outside preserved ride set. No new import.",
                         license=r.get("License"), publisher=r.get("Publisher"), origin=register,
                         source=r.get("ListingURL") or r.get("URL"), account=r.get("AccountStatus") or r.get("Entitlement"),
                         file_status=r.get("FileStatus"), dependencies=r.get("Dependencies") or r.get("Notes"),
                         holds=qa.get("AIAndHolds") or r.get("AI_Use") or "Check owner records",
                         credits=qa.get("Credits"), prior_study=qa.get("Verdict"),
                         folders=[str(d) for d in roots], files=len(contents),
                         source_notes=[dict(file=str(p), sha256=digest(p)) for p in notes],
                         disk_bytes=sum(package[n].stat().st_size for n in mapped), mapped_packages=mapped,
                         log_details=details))
    return dict(revision=subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip(),
                command=command, runtime=observations_log, profile=json.loads((profile/"County/Graphics01.json").read_text()),
                inputs={str(p): digest(p) if p.is_file() else None for p in inputs},
                materials=refs, missing_packages=sorted({n for group in refs.values() for n in group if n not in package}),
                artlab_packages=list(lab), simulator_packages=list(package), supplement=supplements, records=rows)


def publish(out, evidence):
    out.mkdir(parents=True, exist_ok=True)
    with (out / "Inventory.json").open("x", encoding="utf-8") as f:
        json.dump(evidence, f, indent=2, ensure_ascii=False)
    page = """<!doctype html><meta charset="utf-8"><title>Expansion 01 • Asset evidence</title>
<style>body{margin:4% auto;width:92%;max-width:1250px;background:#162824;color:#f4f1de;font:16px/1.5 system-ui}
h1,summary,a{color:#ffd991}input{width:94%;padding:12px;font-size:18px}details{padding:12px 0;border-bottom:1px solid #527269}
summary{cursor:pointer}pre{white-space:pre-wrap;overflow-wrap:anywhere;color:#c0ddd2}</style>
<h1>Hidden Basin · Asset evidence</h1>Private offline audit • <a href="Inventory.json">Full inventory and input hashes</a>
<p>Each row joins one procurement record with prior QA and this saved run. Materials supplement rows overlap the
register and include unnumbered leads. Pass 04 lives in a nested directory. Preserve every hold and original credit.
No additional use or redistribution approval. Only existing local ride roles are in scope.</p>
<p>Package associations use naming conventions and serialized path strings from the selected materials.
Bytes cover matched on-disk packages only. GPU cost per asset is unknown. Prepared counts, bindings and selected
materials cannot establish visible pixels. Check the rider view, mirrors and return separately. The current
binary and input hashes identify files at inspection, with no guarantee they match an older run.</p>
<p>Keep V06 fallback roots when a replacement fails. Check M_FieldDistance, blades and clumps independently.
Retain the workshop opening, carry access and working gates. Preserve sparse fields on the creek approach.</p>"""
    page += "<details><summary>Runtime selections and any unresolved package references</summary><pre>"
    page += html.escape("\n".join(evidence["runtime"]) + "\nMissing references " + str(evidence["missing_packages"]))
    page += """</pre></details><p><input type=search placeholder="Search ID, role, asset, license or evidence"
 oninput="for(let d of document.querySelectorAll('details.asset'))d.hidden=!d.textContent.toLowerCase().includes(this.value.toLowerCase())"></p>"""
    for r in evidence["records"]:
        label = f"#{r['id']}  {r['title']}  ·  {r['evidence']}"
        page += "<details class=asset><summary>" + html.escape(label) + "</summary><pre>"
        page += html.escape(json.dumps(r, indent=2, ensure_ascii=False)) + "</pre></details>"
    with (out / "Index.html").open("x", encoding="utf-8") as f:
        f.write(page)
    print(len(evidence["records"]), "records", len(evidence["runtime"]), "observations", out)


if __name__ == "__main__":
    baseline = Path("Saved/Graphics01/Play/Support/Rides/B/Saved")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", type=Path, default=baseline)
    parser.add_argument("--log", type=Path)
    parser.add_argument("--library", type=Path, default=Path("../MotoSim_Fab"))
    parser.add_argument("--out", type=Path, default=Path("Saved/Expansion01/Assets"))
    args = parser.parse_args()
    args.log = args.log or args.profile / "Logs/MotorcycleSimulator.log"
    if not args.out.resolve().is_relative_to(Path("Saved").resolve()):
        parser.error("Keep this inventory under private Saved")
    publish(args.out, inventory(args))
