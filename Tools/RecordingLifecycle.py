"""Local test media reviews. No discovery-based deletion and no audit replay."""
import argparse
import contextlib
import hashlib
import html
import json
import os
from pathlib import Path
import re
import sqlite3
import stat
import subprocess
import sys
from urllib.parse import unquote, urlsplit
import uuid


REGISTRY = "Saved/RecordingLifecycle/registry.sqlite"
CUSTOM = "Saved/TestRecordings"
RUNS = "Saved/SaddleGap01/Runs"
RUN = re.compile(r"\d{8}-\d{6}-\d+-(?:Check|Traverse|Views|Pace|Film)[0-4]?"
                 r"(?:-[0-9.]+){0,2}(?:-Down)?(?:-[A-Za-z0-9_]+)?", re.I)
MEDIA = {".bgra", ".png", ".jpg", ".jpeg", ".bmp", ".exr", ".mp4", ".webm", ".avi", ".mkv"}
PROTECTED = {"active", "baseline", "comparison", "defect", "pinned", "original", "uncertain"}
CLOSED = {"analyzed", "superseded", "resolved", "converted", "duplicate", "selected"}
TEXT = {".md", ".html", ".htm", ".css", ".js", ".mjs", ".json", ".txt", ".py",
        ".ps1", ".bat", ".cmd", ".vbs", ".ini", ".cpp", ".h", ".inl", ".csv"}


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def local(root, key, *, missing=False):
    """Only canonical relative names. Inspect each existing segment without following links."""
    parts = key.replace("\\", "/").split("/")
    path = root
    for part in parts:
        require(part and not part.endswith((" ", ".")) and ":" not in part
                and not os.path.isreserved(part), "unsafe path")
        path /= part
        try:
            info = path.lstat()
        except FileNotFoundError:
            if missing:
                continue
            raise
        attr = getattr(info, "st_file_attributes", 0)
        require(not stat.S_ISLNK(info.st_mode) and not attr & (
            stat.FILE_ATTRIBUTE_REPARSE_POINT | stat.FILE_ATTRIBUTE_OFFLINE), "linked or offline")
        if stat.S_ISREG(info.st_mode):
            require(info.st_nlink == 1, "hard link")
        else:
            require(stat.S_ISDIR(info.st_mode), "special file")
    require(path.resolve().is_relative_to(root), "outside checkout")
    return path


def identity(file):
    data = file.stat()
    require(data.st_size > 0 and stat.S_ISREG(data.st_mode), "empty or missing evidence")
    return [data.st_dev, data.st_ino, data.st_mtime_ns, data.st_size]


def fingerprint(file):
    before = identity(file)
    with file.open("rb") as stream:
        digest = hashlib.file_digest(stream, "sha256").hexdigest()
    require(identity(file) == before, "changed during check")
    return {"identity": before, "sha256": digest}


def check_media(root, key):
    target = local(root, key)
    name = target.relative_to(root).as_posix()
    require(target.suffix.lower() in MEDIA and target.is_file(), "only generated test imagery or video")
    for folder in target.parents:
        if folder == root:
            break
        for marker in (".keep", ".active", ".git"):
            require(not os.path.lexists(folder / marker), f"protected by {marker}")
    require(not os.path.lexists(str(target) + ".keep"), "pinned file")
    require(not getattr(target.stat(), "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_READONLY,
            "read-only file")
    if name.startswith(CUSTOM + "/"):
        folder, leaf = name[len(CUSTOM)+1:].split("/")
        require(re.fullmatch("[a-f0-9]{32}", folder) and not leaf.startswith("."), "unmanaged output")
        proof = local(root, f"{CUSTOM}/{folder}/origin.json")
        origin = json.loads(proof.read_text(encoding="utf8"))
        require(origin["id"] == folder and origin["producer"] == "MotoSim-RecordingLifecycle",
                "invalid custom provenance")
    else:
        require(name.startswith(RUNS + "/"), "outside managed test outputs")
        folder, leaf = name[len(RUNS)+1:].split("/", 1)
        require(RUN.fullmatch(folder) and re.fullmatch(
            r"Saved/(?:Screenshots/WindowsEditor/)?[A-Za-z0-9_.-]+", leaf), "unmanaged profile")
        proof = local(root, f"{RUNS}/{folder}/run.log")
        log = proof.read_text(encoding="utf8", errors="replace")
        command = re.search(r"LogInit: Command Line: (.*)", log)
        require(command and "Log file closed," in log and
                re.search(r" -CountyTest\b", command[1]) and
                re.search(r" -Saddle(?:Check|Traverse|Views|Pace|Film)\b", command[1], re.I) and
                re.search(r' -UserDir="?' + re.escape(proof.parent.as_posix()) + r'"?(?: |$)',
                          command[1].replace("\\", "/"), re.I), "no matching completed automated run")
    return target, proof


@contextlib.contextmanager
def registry(root, write):
    db = local(root, REGISTRY, missing=True)
    if write:
        db.parent.mkdir(parents=True, exist_ok=True)
    with contextlib.closing(sqlite3.connect(db.as_uri() + ("?mode=rwc" if write else "?mode=ro"),
                                          uri=True)) as conn, conn:
        conn.execute("PRAGMA trusted_schema=OFF")
        if write:
            conn.execute("BEGIN IMMEDIATE")
            conn.execute("CREATE TABLE IF NOT EXISTS reviews(path TEXT PRIMARY KEY, data TEXT NOT NULL)")
            conn.execute("CREATE TABLE IF NOT EXISTS manifest(utc TEXT DEFAULT CURRENT_TIMESTAMP,"
                         " data TEXT NOT NULL, outcome TEXT, recoveredBytes INTEGER)")
        yield conn


def review(root, args):
    for field in ("purpose", "assignment", "reason", "until"):
        require(getattr(args, field).strip(), f"missing {field}")
    if args.status in CLOSED:
        require(args.verified and args.evidence, "verify origin, closure, findings and dependencies first")
    if args.status in ("duplicate", "converted"):
        require(args.preserve, "name the independent surviving copy")
    with registry(root, True) as db:
        dependencies = {json.loads(r[0]).get("preserve", "").casefold()
                        for r in db.execute("SELECT data FROM reviews")}
        for key in args.files:
            path, proof = check_media(root, key)
            name = path.relative_to(root).as_posix()
            row = dict(path=name, assignment=args.assignment, purpose=args.purpose, reason=args.reason,
                       until=args.until, classification=args.status, verified=args.verified,
                       bytes=path.stat().st_size, media=fingerprint(path), origin=fingerprint(proof))
            if args.evidence:
                evidence = local(root, args.evidence)
                require(evidence.suffix.lower() in {".md", ".json", ".csv", ".txt", ".log"}
                        and evidence != proof, "supply separate durable findings")
                row.update(evidence=args.evidence, findings=fingerprint(evidence))
            if args.preserve:
                keep = local(root, args.preserve)
                require(keep != path and keep.suffix.lower() in MEDIA, "invalid retained recording")
                row.update(preserve=keep.relative_to(root).as_posix(), preserved=fingerprint(keep))
                other = db.execute("SELECT data FROM reviews WHERE path=?",
                                   (row["preserve"].casefold(),)).fetchone()
                require(not other or json.loads(other[0])["classification"] in PROTECTED,
                        "cannot depend on another pending removal")
                if args.status == "duplicate":
                    require(row["preserved"]["sha256"] == row["media"]["sha256"], "different copies")
                dependencies.add(row["preserve"].casefold())
            if args.status in CLOSED:
                require(name.casefold() not in dependencies, "required retained copy")
            old = db.execute("SELECT data FROM reviews WHERE path=?", (name.casefold(),)).fetchone()
            if old:
                previous = json.loads(old[0])["classification"]
                require(previous != "original", "original permanently protected")
                require(previous not in PROTECTED or args.status in PROTECTED or args.release == previous,
                        "explicitly release the prior protection after verifying its endpoint")
            db.execute("INSERT OR REPLACE INTO reviews VALUES (?,?)", (name.casefold(), json.dumps(row)))
    return {"reviewed": len(args.files), "classification": args.status}


def tree(path):
    """Search only local documents. Do not enter other projects or symlinked trees."""
    with os.scandir(path) as entries:
        for item in entries:
            if item.is_symlink() or item.is_junction():
                continue
            if item.is_dir(follow_symlinks=False):
                if item.name not in {".git", ".vs", "Binaries", "Intermediate", "DerivedDataCache"}:
                    yield from tree(Path(item.path))
            elif item.name.lower().endswith(tuple(TEXT)):
                yield Path(item.path)


def normalized(text):
    return unquote(html.unescape(text.replace("\\/", "/").replace("\\\\", "/").replace("\\", "/")))


def verify_viewers(root, viewers, result):
    for base in ("Saved/Previews", CUSTOM):
        folder = local(root, base, missing=True)
        if folder.exists():
            viewers.update(p for p in tree(folder) if p.suffix.lower() in {".htm", ".html"})
    for page in viewers:
        source = normalized(page.read_text(encoding="utf-8-sig"))
        paths = set(re.findall(r'''["']([^"'<> \r\n]+(?: [^"'<> \r\n]+)*)["']''', source))
        paths.update(re.findall(r'''(?:src|poster|href)\s*=\s*([^\s"'<>]+)''', source, re.I))
        # Paired motion scrubbers build each filename from JSON. Never run viewer code.
        motion = re.search(r'const paths=(\[[^\]]+\]),clips=', source)
        if motion and "row[0]+'.jpg'" in source:
            folders = json.loads(motion[1])
            clips, _ = json.JSONDecoder().raw_decode(source[motion.end():])
            paths.discard(".jpg")
            paths.update(f"{folder}/{frame[0]}.jpg" for folder in folders
                         for group in clips for frame in group)
        for url in paths:
            if not url.lower().split("?", 1)[0].split("#", 1)[0].endswith(tuple(MEDIA)):
                continue
            ref = urlsplit(url)
            if ref.netloc or (ref.scheme not in ("", "file") and len(ref.scheme) != 1):
                continue
            result["viewerLinks"] += 1
            name = ref.scheme + ":" + ref.path if len(ref.scheme) == 1 else ref.path
            if not (page.parent / re.sub("^/([A-Za-z]:/)", r"\1", name)).is_file():
                result["viewerIssues"] += 1
                if len(result["notes"]) < 12:
                    result["notes"].append(f"Missing link in {page.name}: {url[:200]}")


def references(root, candidates):
    """Conservative literal guard alongside required manual review of dynamic or external dependencies."""
    blocked = {}
    tracked = subprocess.run(["git", "ls-files", "-z", "--", "Saved"], cwd=root, check=True,
                             stdout=subprocess.PIPE).stdout.decode("utf8").casefold().split("\0")
    watch = {}
    for row in candidates:
        name = row["path"].casefold()
        if name in tracked:
            blocked[name] = "tracked"
        watch.setdefault(Path(name).name, set()).add(name)
        folder = name.split("/")[3 if name.startswith(RUNS.casefold()+"/") else 2]
        watch.setdefault(folder, set()).add(name)
    for document in tree(root):
        if not watch:
            break
        receipt = document.suffix == ".json" and (
            document.parent == root / "Saved/SaddleGap01/Checks" or
            document.is_relative_to(root / "Saved/DevelopmentStorage"))
        tail = ""
        with document.open("rb") as f:
            while data := f.read(1024 * 1024):
                text = normalized(tail + data.replace(b"\0", b"").decode("utf8", "replace")).casefold()
                tail = text[-1024:]
                for needle in list(watch):
                    if document.name == "origin.json" and document.parent == root / CUSTOM / needle:
                        continue
                    if receipt and (RUN.fullmatch(needle) or re.fullmatch("[a-f0-9]{32}", needle)):
                        # Budget and batch receipts identify output folders. They don't play media.
                        continue
                    if needle in text:
                        for name in watch.pop(needle):
                            blocked[name] = f"possible dependency in {document.relative_to(root)}"
    return blocked


def interrupted(db, result, apply):
    # An intent can straddle an interrupted unlink. Never replay or infer a saving.
    for index, data in db.execute("SELECT rowid,data FROM manifest WHERE outcome='intent'").fetchall():
        result["notes"].append(f"Interrupted cleanup of {json.loads(data)['path']}. "
                               "Recheck the path and issue a fresh review if still present.")
        result["errors"] += 1
        if apply:
            db.execute("UPDATE manifest SET outcome='interrupted' WHERE rowid=?", (index,))


def unreviewed(root, rows, result):
    folder = local(root, CUSTOM, missing=True)
    if not folder.exists():
        return
    reviewed = {r["path"].casefold() for r in rows}
    for capture in folder.iterdir():
        if not re.fullmatch("[0-9a-f]{32}", capture.name):
            continue
        local(root, capture.relative_to(root).as_posix())
        for file in capture.iterdir():
            name = file.relative_to(root).as_posix()
            if file.suffix.lower() in MEDIA and name.casefold() not in reviewed:
                result["unreviewed"] += 1
                if result["unreviewed"] <= 10:
                    result["notes"].append(f"Needs a recording review: {name}")


def housekeeping(root, apply=False, viewers=()):
    result = dict(reviewed=0, removed=0, retained=0, pending=0, errors=0, recoveredBytes=0,
                  viewerLinks=0, viewerIssues=0, unreviewed=0, notes=[], manifest=REGISTRY)
    verify_viewers(root, {local(root, v) for v in viewers}, result)
    if not local(root, REGISTRY, missing=True).exists():
        unreviewed(root, [], result)
        return result
    with registry(root, apply) as db:
        interrupted(db, result, apply)
        rows = [json.loads(r[0]) for r in db.execute("SELECT data FROM reviews")]
        unreviewed(root, rows, result)
        result["reviewed"] = len(rows)
        protected = {r["preserve"].casefold() for r in rows if "preserve" in r}
        candidates = [r for r in rows if r["classification"] in CLOSED]
        blocked = references(root, candidates) if candidates else {}
        for row in candidates:
            name = row["path"].casefold()
            try:
                require(row["verified"] is True and name not in protected, "protected or not certified")
                require(name not in blocked, blocked.get(name))
                require(not result["viewerIssues"], "resolve missing viewer links")
                path, proof = check_media(root, row["path"])
                require(fingerprint(proof) == row["origin"], "producer changed")
                require(fingerprint(local(root, row["evidence"])) == row["findings"], "findings changed")
                if "preserve" in row or row["classification"] in ("duplicate", "converted"):
                    require(fingerprint(local(root, row["preserve"])) == row["preserved"], "copy changed")
                    if row["classification"] == "duplicate":
                        require(row["preserved"]["sha256"] == row["media"]["sha256"], "different copies")
                require(fingerprint(path) == row["media"] and path.stat().st_size == row["bytes"],
                        "media changed")
                if not apply:
                    result["pending"] += 1
                    continue
                # Durable intent consumes this exact review, even on interruption.
                require(db.execute("DELETE FROM reviews WHERE path=? AND data=?",
                                   (name, json.dumps(row))).rowcount == 1,
                        "review no longer active")
                cursor = db.execute("INSERT INTO manifest(data,outcome,recoveredBytes) VALUES(?,?,NULL)",
                                    (json.dumps(row), "intent"))
                db.commit()
                check_media(root, row["path"])
                require(identity(path) == row["media"]["identity"], "changed before removal")
                path.unlink()
                db.execute("UPDATE manifest SET outcome='removed',recoveredBytes=? WHERE rowid=?",
                           (row["bytes"], cursor.lastrowid))
                db.commit()
                result["removed"] += 1
                result["recoveredBytes"] += row["bytes"]
            except (ValueError, OSError, KeyError) as exc:
                result["notes"].append(f"Retained {name}: {exc}")
                if apply:
                    # A later missing viewer or unpinned profile must not resurrect an old decision.
                    hold = dict(row, classification="uncertain", verified=False, hold=str(exc))
                    db.execute("UPDATE reviews SET data=? WHERE path=? AND data=?",
                               (json.dumps(hold), name, json.dumps(row)))
        result["retained"] = len(rows) - result["removed"]
        result["errors"] += db.execute("SELECT count(*) FROM manifest WHERE outcome='intent'").fetchone()[0]
    return result


def main(root, argv):
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    new = sub.add_parser("new")
    enroll = sub.add_parser("review")
    for entry in (new, enroll):
        entry.add_argument("--assignment", required=True)
        entry.add_argument("--purpose", required=True)
    enroll.add_argument("files", nargs="+")
    enroll.add_argument("--status", choices=sorted(CLOSED | PROTECTED), required=True)
    enroll.add_argument("--reason", required=True)
    enroll.add_argument("--until", required=True)
    enroll.add_argument("--verified", action="store_true", help="Confirm all documented retirement checks")
    enroll.add_argument("--evidence")
    enroll.add_argument("--preserve")
    enroll.add_argument("--release", choices=sorted(PROTECTED - {"original"}))
    finish = sub.add_parser("housekeeping")
    finish.add_argument("--apply", action="store_true")
    finish.add_argument("--viewer", action="append", default=[])
    sub.add_parser("inventory")
    args = parser.parse_args(argv)
    if args.command == "housekeeping":
        return housekeeping(root, args.apply, args.viewer)
    if args.command == "new":
        require(args.assignment.strip() and args.purpose.strip(), "specify assignment and purpose")
        token = uuid.uuid4().hex
        folder = local(root, f"{CUSTOM}/{token}", missing=True)
        folder.mkdir(parents=True)
        origin = dict(id=token, producer="MotoSim-RecordingLifecycle", assignment=args.assignment,
                      purpose=args.purpose)
        with (folder / "origin.json").open("x", encoding="utf8") as f:
            json.dump(origin, f)
        return {"directory": folder.relative_to(root).as_posix()}
    if args.command == "review":
        return review(root, args)
    if not local(root, REGISTRY, missing=True).exists():
        return {"reviews": [], "manifest": []}
    with registry(root, False) as db:
        return {"reviews": [json.loads(r[0]) for r in db.execute("SELECT data FROM reviews")],
                "manifest": [dict(json.loads(d), utc=t, outcome=o, recoveredBytes=b)
                             for t, d, o, b in db.execute("SELECT * FROM manifest")]}


if __name__ == "__main__":
    try:
        report = main(Path(__file__).resolve().parents[1], sys.argv[1:])
    except (OSError, ValueError, KeyError, sqlite3.Error, subprocess.CalledProcessError) as error:
        report = {"errors": 1, "notes": [str(error)], "recoveredBytes": None}
    print(json.dumps(report))
    sys.exit(1 if report.get("errors") else 0)
