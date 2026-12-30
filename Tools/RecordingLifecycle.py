"""Local test media reviews. No discovery-based deletion and no audit replay."""
import argparse
import contextlib
import datetime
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
# Inventory is intentionally wider than deletion authority. Never add audio,
# incomplete writes or arbitrary private roots to check_media's allowlist.
INVENTORY = MEDIA | {".mov", ".raw", ".rgba", ".gray", ".rgb", ".yuv", ".m4v", ".mjpeg",
                     ".mpg", ".mpeg", ".tga", ".webp", ".tif", ".tiff", ".gif", ".wav",
                     ".flac", ".mp3", ".ogg", ".m4a", ".part", ".partial"}
SEEDS = {"engineaudio", "menumusic", "flintenvironment", "impactaudio"}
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


EDITOR_THUMBNAIL = "Saved/AutoScreenshot.png"


def thumbnail_versions(db):
    # Older read-only registries have no version history. The immutable
    # original remains the sole review consulted by the removal workflow.
    if not db.execute("SELECT 1 FROM sqlite_master WHERE type='table' AND name='editor_thumbnails'").fetchone():
        return []
    versions = [json.loads(row[0]) for row in db.execute("SELECT data FROM editor_thumbnails ORDER BY rowid")]
    require(all(v["classification"] == "original" and v["path"] == EDITOR_THUMBNAIL for v in versions),
            "unexpected thumbnail review")
    return versions


def review(root, args):
    for field in ("purpose", "assignment", "reason", "until"):
        require(getattr(args, field).strip(), f"missing {field}")
    if args.status in CLOSED:
        require(args.verified and args.evidence, "verify origin, closure, findings and dependencies first")
    if args.status in ("duplicate", "converted"):
        require(args.preserve, "name the independent surviving copy")
    if args.test:
        require(args.test.strip(), "missing originating test")
    if args.files_from:
        args.files.extend(local(root, args.files_from).read_text(encoding="utf-8-sig").splitlines())
    require(args.files, "supply exact paths or a sequence list")
    if args.editor_thumbnail:
        require(args.files == [EDITOR_THUMBNAIL] and args.status == "original" and args.test and
                args.evidence and not (args.release or args.verified or args.preserve),
                "editor thumbnail refresh requires its own permanent original review and evidence")
    with registry(root, True) as db:
        dependencies = {json.loads(r[0]).get("preserve", "").casefold()
                        for r in db.execute("SELECT data FROM reviews")}
        for key in args.files:
            if args.test and args.status in PROTECTED:
                # A hold can describe an interrupted, pinned or private output.
                # It grants no permission to delete that output.
                path = local(root, key)
                require(args.test.strip() and path.is_relative_to(root / "Saved") and path.is_file()
                        and recorded(path), "expected a test recording under Saved")
                proof = None
            else:
                path, proof = check_media(root, key)
            name = path.relative_to(root).as_posix()
            row = dict(path=name, assignment=args.assignment, purpose=args.purpose, reason=args.reason,
                       until=args.until, classification=args.status, verified=args.verified,
                       test=args.test or proof.parent.name, bytes=path.stat().st_size,
                       media=fingerprint(path) if proof else {"identity": stamp(path)},
                       origin=fingerprint(proof) if proof else None)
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
            if args.editor_thumbnail:
                require(old and json.loads(old[0])["classification"] == "original", "missing protected original")
                versions = [json.loads(old[0]), *thumbnail_versions(db)]
                row["media"] = fingerprint(path)
                require(all(v["media"]["identity"] != row["media"]["identity"] for v in versions),
                        "already reviewed thumbnail")
                db.execute("CREATE TABLE IF NOT EXISTS editor_thumbnails(data TEXT NOT NULL)")
                db.execute("INSERT INTO editor_thumbnails(data) VALUES (?)", (json.dumps(row),))
                continue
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
            if not url.lower().split("?", 1)[0].split("#", 1)[0].endswith(tuple(INVENTORY)):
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
        if document.parent == root / "Saved/DevelopmentStorage" and (
                document.name in {"current.json", "previous.json"} or
                re.fullmatch(r"(closed|pending|scope)-[a-zA-Z0-9_-]+\.json", document.name)):
            continue  # Ledger receipts contain exact paths and do not play media.
        receipt = document.suffix == ".json" and document.parent == root / "Saved/SaddleGap01/Checks"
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


def recorded(file):
    suffix = file.suffix.lower()
    if suffix == ".js" and re.fullmatch(r"p[01]-\d+\.js", file.name):
        return True  # Paired lossless viewer chunks, never eligible for automated deletion.
    if suffix in (".tmp", ".incomplete"):
        suffix = Path(file.stem).suffix.lower()
    return suffix in INVENTORY


def stamp(file):
    s = file.stat()
    return [s.st_dev, s.st_ino, s.st_mtime_ns, s.st_size]


def capture_inventory(root, scope):
    """Find media independently of eligibility for automatic retirement."""
    saved = local(root, "Saved", missing=True)
    files, pages = {}, set()
    if not saved.exists():
        return files, pages
    since = datetime.datetime.fromisoformat(scope["opened"]).timestamp() if scope else None

    def add(path, test, owned, info=None):
        if not (recorded(path) or path.suffix.lower() in {".html", ".htm"}):
            return
        name = path.relative_to(root).as_posix()
        require(path.is_relative_to(saved), "outside test storage")
        if path.suffix.lower() == ".wav" and SEEDS.intersection(
                part.casefold() for part in path.relative_to(saved).parts[:-1]):
            return
        info = info or path.lstat()
        if not owned and since is not None and max(info.st_mtime, info.st_birthtime
                if hasattr(info, "st_birthtime") else info.st_ctime) < since:
            return
        require(not path.is_symlink() and ".." not in path.parts,
                "linked or invalid recording")
        if not recorded(path):
            pages.add(path)
        else:
            files[name.casefold()] = (path, test)

    def walk(folder, test=None):
        local(root, folder.relative_to(root).as_posix())
        queue = [folder]
        while queue:
            with os.scandir(queue.pop()) as entries:
                for item in entries:
                    if item.is_symlink() or item.is_junction():
                        raise ValueError(f"linked recording path {item.name}")
                    if item.is_dir(follow_symlinks=False):
                        if item.name not in ("Intermediate", "DerivedDataCache"):
                            queue.append(item.path)
                    else:
                        path = Path(item.path)
                        add(path, test or path.parent.name, test is not None, item.stat(follow_symlinks=False))

    # Catch direct producers and abandoned profiles, even without a reservation.
    # A global audit includes earlier assignments. End only owns new/changed
    # files and explicitly reserved outputs, never old personal profiles.
    for key in (CUSTOM, RUNS, "Saved/Automation", "Saved/Screenshots", "Saved/VideoCaptures",
                "Saved/MovieRenders", "Saved/AudioReview", "Saved/RiderExperience2", "Saved/Previews"):
        folder = local(root, key, missing=True)
        if folder.is_dir():
            walk(folder)
    for study in saved.iterdir():
        if study.name.lower().startswith("performance") and study.is_dir():
            walk(study)
        elif study.is_dir() and not study.is_junction() and not study.is_symlink():
            checks = study / "Ride/Support/Checks"
            if checks.is_dir():
                walk(checks)
        elif study.is_file():
            add(study, "Saved", False)
    if scope:
        for entry in scope["entries"]:
            require(not entry["Open"], "writer is active or measurement incomplete")
            if entry.get("Regression"):
                for path in entry["OutputPaths"]:
                    p = Path(path)
                    if p.exists() and (recorded(p) or p.suffix.lower() in (".html", ".htm")):
                        local(root, p.relative_to(root).as_posix())
                        add(p, entry["Purpose"], True)
            elif entry.get("PrivateRoot"):
                for profile in entry["Profiles"]:
                    walk(Path(profile), entry["Purpose"])
            else:
                walk(Path(entry["Folder"]), entry["Purpose"])
    return files, pages


def disposition(root, files, rows, result, scope):
    reviewed = {r["path"].casefold(): r for r in rows}
    pending = []
    result.update(recordings=0, recordingBytes=0, uncertain=0, protected=0)
    for key, (path, test) in files.items():
        name = path.relative_to(root).as_posix()
        row = reviewed.get(key)
        current = stamp(path)
        result["recordings"] += 1
        result["recordingBytes"] += current[-1]
        if not row:
            state = "unreviewed"
        elif (row.get("classification") not in PROTECTED - {"uncertain"}
              or not all(str(row.get(k) or "").strip() for k in ("assignment", "purpose", "reason", "until", "test"))
              or row.get("media", {}).get("identity") != current or row.get("bytes") != current[-1]):
            state = "uncertain"
        else:
            result["protected"] += 1
            continue
        result[state] += 1
        pending.append(dict(path=name, test=test, bytes=current[-1], status=state))
        if len(result["notes"]) < 10:
            result["notes"].append(f"{state}: {name}")
    if scope:
        require(re.fullmatch("[a-zA-Z0-9_-]{1,80}", scope["assignment"]), "invalid assignment")
        key = f"Saved/DevelopmentStorage/pending-{scope['assignment']}.json"
        report = local(root, key, missing=True)
        if pending or report.exists():
            report.parent.mkdir(parents=True, exist_ok=True)
            report.write_text(json.dumps(pending, indent=1), encoding="utf8")
        if pending:
            result["pendingReport"] = key
    result["inventoryComplete"] = True


def housekeeping(root, apply=False, viewers=(), scope=None):
    result = dict(reviewed=0, removed=0, retained=0, pending=0, errors=0, recoveredBytes=0,
                  viewerLinks=0, viewerIssues=0, unreviewed=0, notes=[], manifest=REGISTRY)
    files, pages = capture_inventory(root, scope)
    verify_viewers(root, pages | {local(root, v) for v in viewers}, result)
    if not local(root, REGISTRY, missing=True).exists():
        disposition(root, files, [], result, scope)
        return result
    with registry(root, apply) as db:
        interrupted(db, result, apply)
        rows = [json.loads(r[0]) for r in db.execute("SELECT data FROM reviews")]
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
                files.pop(name, None)
                result["recoveredBytes"] += row["bytes"]
            except (ValueError, OSError, KeyError) as exc:
                result["notes"].append(f"Retained {name}: {exc}")
                result["pending"] += 1
                if apply:
                    # A later missing viewer or unpinned profile must not resurrect an old decision.
                    hold = dict(row, classification="uncertain", verified=False, hold=str(exc))
                    db.execute("UPDATE reviews SET data=? WHERE path=? AND data=?",
                               (json.dumps(hold), name, json.dumps(row)))
        result["retained"] = len(rows) - result["removed"]
        # Account for the most recently reviewed editor output, still
        # requiring an exact identity match. Never offer it for retirement.
        versions = thumbnail_versions(db)
        if versions:
            require(any(r["path"] == EDITOR_THUMBNAIL and r["classification"] == "original" for r in rows),
                    "missing original thumbnail review")
        disposition(root, files, rows + versions[-1:], result, scope)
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
    enroll.add_argument("files", nargs="*")
    enroll.add_argument("--files-from", help="checkout-relative text file with one exact path per line")
    enroll.add_argument("--test", help="originating test for a retention-only review")
    enroll.add_argument("--editor-thumbnail", action="store_true",
                        help="retain a reviewed Unreal thumbnail refresh without replacing the original record")
    enroll.add_argument("--status", choices=sorted(CLOSED | PROTECTED), required=True)
    enroll.add_argument("--reason", required=True)
    enroll.add_argument("--until", required=True)
    enroll.add_argument("--verified", action="store_true", help="Confirm all documented retirement checks")
    enroll.add_argument("--evidence")
    enroll.add_argument("--preserve")
    enroll.add_argument("--release", choices=sorted(PROTECTED - {"original"}))
    finish = sub.add_parser("housekeeping")
    finish.add_argument("--apply", action="store_true")
    finish.add_argument("--scope", help="locked assignment snapshot from DevelopmentStorage")
    finish.add_argument("--viewer", action="append", default=[])
    sub.add_parser("inventory")
    args = parser.parse_args(argv)
    if args.command == "housekeeping":
        scope = json.loads(Path(args.scope).read_text(encoding="utf-8-sig")) if args.scope else None
        return housekeeping(root, args.apply, args.viewer, scope)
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
                "editorThumbnails": thumbnail_versions(db),
                "manifest": [dict(json.loads(d), utc=t, outcome=o, recoveredBytes=b)
                             for t, d, o, b in db.execute("SELECT * FROM manifest")]}


if __name__ == "__main__":
    try:
        report = main(Path(__file__).resolve().parents[1], sys.argv[1:])
    except (OSError, ValueError, KeyError, sqlite3.Error, subprocess.CalledProcessError) as error:
        report = {"errors": 1, "notes": [str(error)], "recoveredBytes": None}
    print(json.dumps(report))
    sys.exit(1 if report.get("errors") else 0)
