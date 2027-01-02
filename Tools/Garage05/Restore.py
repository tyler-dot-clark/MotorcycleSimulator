"""Restore the private Garage 05 data into a clean source checkout. Python 3.11+."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[2]
MANIFEST = "bdf6877cc21feebd51242d87aa5998173cdaef5a4e6df1bb7c8d95a315bfdb16"
ARCHIVE = "e4f573c0f34ad1eff61cd82ade11a892afe99fe531ebe1d5be8ae72108319dc1"
PLAYER = "Saved/Garage05/Player/Saved/"
AUDIO = ("MenuMusic/", "EngineAudio/", "ImpactAudio/", "FlintEnvironment/")


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def destination(key, settings):
    if key.startswith(("WestBank01/Ride/Content/", "WestBank01/Ride/Saved/")):
        return key.removeprefix("WestBank01/Ride/")
    if key.startswith("WestBank01/Kit-Air/"):
        return "Saved/Garage05/" + key.removeprefix("WestBank01/")
    if key.startswith("WestBank01/Play/Rides/WB01-B/Saved/"):
        relative = key.removeprefix("WestBank01/Play/Rides/WB01-B/Saved/")
        if settings or relative.startswith(AUDIO):
            return PLAYER + relative
    return None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("backup", type=Path, help="Folder containing Garage05.zip and Garage05.json")
    parser.add_argument("--settings", action="store_true", help="Seed missing player settings from backup")
    parser.add_argument("--verify", action="store_true", help="Read-only verification of installed inputs")
    args = parser.parse_args()
    manifest = args.backup / "Garage05.json"
    archive = args.backup / "Garage05.zip"
    if digest(manifest) != MANIFEST or (not args.verify and digest(archive) != ARCHIVE):
        raise SystemExit("Unexpected Garage 05 backup revision")
    items = json.loads(manifest.read_bytes())
    plan = {}
    for key, (size, sha) in items.items():
        relative = destination(key, args.settings)
        if relative:
            target = (ROOT / relative).resolve()
            if target != ROOT / relative or not target.is_relative_to(ROOT) or relative in plan:
                raise SystemExit("Unsafe or duplicate destination: " + relative)
            plan[relative] = (key, size, sha)
    # Prevent accidental addition of private packages to the public source history.
    public = set(subprocess.check_output(["git", "ls-files", "-z"], cwd=ROOT).decode().split("\0"))
    private = set(plan) - public
    ignored = subprocess.check_output(["git", "check-ignore", "-z", "--stdin"], cwd=ROOT,
                                      input=("\0".join(sorted(private)) + "\0").encode())
    exposed = private - set(ignored.decode().split("\0"))
    if exposed:
        raise SystemExit("Unprotected paths: " + str(sorted(exposed)[:10]))
    missing = []
    preserved = 0
    for relative, (_, size, sha) in plan.items():
        path = ROOT / relative
        if not path.exists():
            if relative in public or args.verify:
                raise SystemExit("Missing input: " + relative)
            missing.append(relative)
        elif relative.startswith(PLAYER) and not relative[len(PLAYER):].startswith(AUDIO):
            preserved += 1
        elif path.stat().st_size != size or digest(path) != sha:
            raise SystemExit("Different existing input, left intact: " + relative)
    if missing:
        with zipfile.ZipFile(archive) as data:
            for relative in missing:
                key, size, sha = plan[relative]
                target = ROOT / relative
                target.parent.mkdir(exist_ok=True, parents=True)
                buf = data.read(key)
                if len(buf) != size or hashlib.sha256(buf).hexdigest() != sha:
                    raise SystemExit("Corrupt input: " + key)
                with target.open("xb") as output:
                    output.write(buf)
                if digest(target) != sha:
                    raise SystemExit("Write failed: " + relative)
    print(f"{len(plan)} inputs, {len(missing)} restored, {preserved} existing settings preserved")


if __name__ == "__main__":
    main()
