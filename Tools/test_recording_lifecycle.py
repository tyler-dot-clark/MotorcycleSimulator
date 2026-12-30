"""Synthetic-only coverage. No real checkout files or live media enter these tests."""
from pathlib import Path
import json
import tempfile
import types
import unittest
from unittest.mock import patch

import RecordingLifecycle as media


class Lifecycle(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        git = patch.object(media.subprocess, "run")
        self.git = git.start()
        self.addCleanup(git.stop)
        self.git.return_value.stdout = b""
        self.meta = ["--assignment", "Synthetic01", "--purpose", "check a cut"]
        self.folder = media.main(self.root, ["new", *self.meta])["directory"]
        self.test = self.write(self.folder + "/trial.mp4")
        self.evidence = self.write("Saved/notes.md", b"Cut measured and resolved at frame 50")

    def write(self, key, content=b"disposable synthetic bytes"):
        path = self.root / key
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(content)
        return key

    def review(self, key=None, status="analyzed", *opts):
        return media.main(self.root, ["review", key or self.test, *self.meta, "--status", status,
                                      "--reason", "Synthetic finding", "--until", "after measurement",
                                      "--evidence", self.evidence, "--verified", *opts])

    def sweep(self):
        return media.main(self.root, ["housekeeping", "--apply"])

    def assertKept(self):
        self.assertEqual(self.sweep()["removed"], 0)
        self.assertTrue((self.root / self.test).exists())

    def test_verified_dry_run_removal_and_no_replay(self):
        self.review()
        self.assertEqual(media.main(self.root, ["housekeeping"])["pending"], 1)
        size = (self.root / self.test).stat().st_size
        self.assertEqual(self.sweep()["recoveredBytes"], size)
        self.assertFalse((self.root / self.test).exists())
        record, = media.main(self.root, ["inventory"])["manifest"]
        self.assertEqual((record["path"], record["outcome"], record["recoveredBytes"]),
                         (self.test, "removed", size))
        self.write(self.test)
        self.assertKept()

    def test_historical_log_requires_correct_automated_run_and_close(self):
        base = media.RUNS + "/20261225-100000-100-vIeWs4-12-Down-Cut_01"
        frame = self.write(base + "/Saved/Screenshots/WindowsEditor/Trial_01.png")
        log = "LogInit: Command Line: /Game/Maps/FlintBend -CountyTest -UserDir=" + str(self.root / base)
        self.write(base + "/run.log", (log + " -SaddleViews").encode())
        with self.assertRaises(ValueError):
            self.review(frame)
        self.write(base + "/run.log", (log + " -SaddlevIeWs\nLog file closed,\n").encode())
        self.review(frame, "selected")
        self.assertEqual(self.sweep()["removed"], 1)
        self.assertFalse((self.root / frame).exists())

    def test_refuse_uncertified_retirement(self):
        with self.assertRaises(ValueError):
            media.main(self.root, ["review", self.test, *self.meta, "--status", "resolved",
                                   "--reason", "fixed", "--until", "now", "--evidence", self.evidence])
        self.assertKept()

    def test_dynamic_scrubber(self):
        self.write("Saved/Previews/Motion.html",
                   b"""const paths=["A","B"],clips=[[["pos1"]]];img.src=paths[j]+'/'+row[0]+'.jpg'""")
        self.write("Saved/Previews/A/pos1.jpg")
        self.assertEqual(self.sweep()["viewerIssues"], 1)
        self.write("Saved/Previews/B/pos1.jpg")
        self.assertEqual(self.sweep()["viewerIssues"], 0)

    def test_protected_reviews_and_explicit_release(self):
        for status in sorted(media.PROTECTED - {"original"}):
            self.review(self.test, status)
            self.assertKept()
            with self.assertRaises(ValueError):
                self.review()
        self.review(self.test, "original")
        with self.assertRaises(ValueError):
            self.review(self.test, "resolved", "--release", "baseline")
        self.assertKept()

    def test_refreshed_editor_thumbnail_preserves_original(self):
        key = self.write("Saved/AutoScreenshot.png")
        args = ["review", key, *self.meta, "--status", "original", "--test", "Editor exit",
                "--reason", "Shared thumbnail", "--until", "Permanent", "--evidence", self.evidence]
        media.main(self.root, args)
        before = media.main(self.root, ["inventory"])["reviews"]
        self.write(key, b"new editor thumbnail")
        self.assertEqual(self.sweep()["uncertain"], 1)
        with self.assertRaises(ValueError):
            media.main(self.root, args)
        media.main(self.root, [*args, "--editor-thumbnail"])
        after = media.main(self.root, ["inventory"])
        self.assertEqual(before, after["reviews"])
        self.assertEqual(len(after["editorThumbnails"]), 1)
        self.assertEqual(self.sweep()["uncertain"], 0)
        with self.assertRaises(ValueError):
            media.main(self.root, [*args, "--editor-thumbnail"])
        with self.assertRaises(ValueError):
            media.main(self.root, ["review", self.test, *args[2:], "--editor-thumbnail"])
        self.write(key, b"yet another version")
        self.assertEqual(self.sweep()["uncertain"], 1)
        with self.assertRaises(ValueError):
            self.review(key, "baseline", "--test", "Editor exit")
        self.assertTrue((self.root / key).exists())

    def test_original_audio_path_escape_and_private_profile(self):
        for key in ("Saved/EngineAudio/ride.wav", "Saved/TestRecordings/user/take.mp4",
                    "Content/Take.mp4", "Saved/Performance021/Ride/Private/Take.mp4",
                    self.folder + "/take.wav"):
            self.write(key)
            with self.assertRaises(ValueError):
                self.review(key)
        with self.assertRaises(ValueError):
            self.review(self.folder + "/../../TestRecordings/" + self.folder.split("/")[-1] + "/trial.mp4")
        self.assertKept()

    def test_pins_after_review(self):
        self.review()
        self.write(self.folder + "/.keep")
        self.assertKept()
        (self.root / self.folder / ".keep").unlink()
        self.assertKept()
        self.review(self.test, "analyzed", "--release", "uncertain")
        self.assertEqual(self.sweep()["removed"], 1)

    def test_tracked_copy_after_review(self):
        self.review()
        self.git.return_value.stdout = self.test.encode() + b"\0"
        self.assertKept()

    def test_hardlink_after_review(self):
        self.review()
        # The Windows app container denies creating real hardlinks.
        original = Path.lstat
        def linked(p):
            if p == self.root / self.test:
                return types.SimpleNamespace(st_mode=original(p).st_mode, st_nlink=2)
            return original(p)
        with patch.object(Path, "lstat", linked):
            self.assertKept()

    def test_changed_media(self):
        self.review()
        self.write(self.test, b"replaced")
        self.assertKept()

    def test_missing_findings(self):
        self.review()
        (self.root / self.evidence).unlink()
        self.assertKept()

    def test_lost_conversion_retained_source(self):
        encoded = self.write(self.folder + "/review.mp4", b"smaller")
        self.review(self.test, "converted", "--preserve", encoded)
        (self.root / encoded).unlink()
        self.assertKept()

    def test_unreviewed_and_unregistered_held(self):
        self.assertEqual(self.sweep()["unreviewed"], 1)
        self.assertKept()

    def test_saddle_inventory_independent_of_log_success(self):
        base = media.RUNS + "/20261228-101500-123-Views4-12-Down-Cut_01"
        clip = self.write(base + "/Saved/Park.bgra")
        self.write(base + "/run.log", ("LogInit: Command Line: /Game/Maps/FlintBend -CountyTest -UserDir="
                   + str(self.root / base) + " -SaddleViews\nLog file closed,\n").encode())
        media.check_media(self.root, clip)
        self.assertEqual(self.sweep()["unreviewed"], 2)
        self.write(base + "/run.log", b"crashed")
        self.write(base + "/Saved/nested/frame.raw.part", b"")
        self.assertEqual(self.sweep()["unreviewed"], 3)
        with self.assertRaises(ValueError):
            self.review(clip)

    def test_multiple_locations_and_shared_parent(self):
        private = "Saved/Performance021/Ride/Support/Checks/"
        profiles = [str(self.root / private / n) for n in ("RunA", "RunB")]
        for n in ("RunA", "RunB"):
            self.write(private + n + "/Saved/Park.bgra")
        self.write("Saved/Automation/Crash/Camera.mov")
        self.write("Saved/Screenshots/p1.exr")
        self.write("Saved/Performance021/probe.gray")
        self.write("Saved/Performance021/Ride/Support/Checks/RunA/Saved/EngineAudio/MT07.wav")
        scope = dict(assignment="Test", opened="2000-01-01T00:00:00Z",
                     entries=[dict(Open=False, PrivateRoot=private, Profiles=p, Purpose="test")
                              for p in (profiles[:1], profiles)])
        report = media.housekeeping(self.root, scope=scope)
        self.assertEqual((report["unreviewed"], report["recordings"]), (6, 6))
        self.assertEqual(report["recordingBytes"], 6 * len(b"disposable synthetic bytes"))
        self.assertEqual(len(json.loads((self.root / report["pendingReport"]).read_text())), 6)

    def test_sequence_review_and_invalidated_hold(self):
        paths = [self.write(f"Saved/Automation/Frames/cut{i}.jpg") for i in range(30)]
        listing = self.write("Saved/frames.lst", "\n".join(paths).encode())
        args = ["review", "--files-from", listing, *self.meta, "--test", "Track01",
                "--status", "comparison", "--reason", "A/B", "--until", "Ride decision"]
        for field in ("--until", "--reason", "--test"):
            bad = args.copy()
            bad[bad.index(field)+1] = "  "
            with self.assertRaises(ValueError):
                media.main(self.root, bad)
        media.main(self.root, args)
        self.assertEqual(self.sweep()["protected"], 30)
        self.write(paths[1], b"replacement")
        self.assertEqual(self.sweep()["uncertain"], 1)
        with self.assertRaises(ValueError):
            self.review(paths[0], "resolved", "--release", "comparison")

    def test_retirement_requires_new_decision_after_migration(self):
        page = self.write("Saved/Previews/Old.html", b'<a href="../' +
                          self.test.removeprefix("Saved/").encode() + b'">Playback</a>')
        self.review()
        self.assertEqual(self.sweep()["pending"], 1)
        self.write(page, b'<p>Retired. See findings.</p>')
        self.assertEqual(self.sweep()["uncertain"], 1)
        self.review(self.test, "resolved", "--release", "uncertain")
        self.assertEqual(self.sweep()["removed"], 1)
        self.assertEqual(self.sweep()["recordings"], 0)

    def test_pending_inventory_is_not_a_viewer(self):
        scope = dict(assignment="Test", opened="2000-01-01T00:00:00Z", entries=[])
        self.assertEqual(media.housekeeping(self.root, scope=scope)["unreviewed"], 1)
        self.review()
        self.assertEqual(media.housekeeping(self.root, True, scope=scope)["removed"], 1)
        self.assertEqual(media.housekeeping(self.root, True, scope=scope)["unreviewed"], 0)

    def test_private_payloads_partial_video_and_original_audio(self):
        self.write("Saved/Performance021/Study/p1-0.js")
        self.write("Saved/VideoCaptures/drive.mov.tmp")
        track = self.write("Saved/Automation/Film/track.wav")
        self.assertEqual(self.sweep()["unreviewed"], 4)
        self.review(track, "original", "--test", "Movie")
        self.assertEqual(self.sweep()["protected"], 1)
        with self.assertRaises(ValueError):
            self.review(track, "resolved", "--release", "active")
        self.assertTrue((self.root / track).is_file())

    def test_missing_hold_metadata_cannot_pass(self):
        self.review(self.test, "baseline")
        with media.registry(self.root, True) as db:
            row = json.loads(db.execute("SELECT data FROM reviews").fetchone()[0])
            row.pop("until")
            db.execute("UPDATE reviews SET data=?", (json.dumps(row),))
        self.assertEqual(self.sweep()["uncertain"], 1)

    def test_generated_reference_by_folder(self):
        self.review()
        self.write("Saved/viewer.js", f'const directory="{self.folder}"'.encode())
        self.assertKept()

    def test_budget_ledger_is_not_a_viewer(self):
        self.review()
        self.write("Saved/DevelopmentStorage/current.json", f'{{"Folder":"{self.folder}"}}'.encode())
        self.assertEqual(self.sweep()["removed"], 1)

    def test_active_viewer_and_missing_link(self):
        self.review()
        self.write(self.folder + "/index.html", b'<video src="trial%2Emp4?play=1"></video>')
        self.assertKept()
        self.write(self.folder + "/index.html", b'const page={"A":"missing.mp4"}')
        self.assertEqual(self.sweep()["viewerIssues"], 1)
        self.assertKept()

    def test_script_dependency(self):
        self.review()
        self.write("Tools/report.ps1", b"Read-Report 'Trial.MP4'")
        self.assertKept()

    def test_verified_duplicate_independent_copy(self):
        keep = self.write(self.folder + "/final.mp4", b"different")
        with self.assertRaises(ValueError):
            self.review(self.test, "duplicate", "--preserve", keep)
        self.write(keep)
        self.review(self.test, "duplicate", "--preserve", keep)
        with self.assertRaises(ValueError):
            self.review(keep)
        self.assertEqual(self.sweep()["removed"], 1)
        self.assertEqual(self.sweep()["removed"], 0)
        self.assertTrue((self.root / keep).exists())
        self.assertFalse((self.root / self.test).exists())

    def test_changed_retained_duplicate(self):
        keep = self.write(self.folder + "/final.mp4")
        self.review(self.test, "duplicate", "--preserve", keep)
        self.write(keep, b"not the same")
        self.assertKept()

    def test_interruption_requires_fresh_review(self):
        self.review()
        with patch.object(Path, "unlink", side_effect=KeyboardInterrupt), self.assertRaises(KeyboardInterrupt):
            self.sweep()
        self.assertEqual(self.sweep()["errors"], 1)
        self.assertEqual(self.sweep()["errors"], 0)
        self.assertKept()
        record, = media.main(self.root, ["inventory"])["manifest"]
        self.assertIsNone(record["recoveredBytes"])
        self.assertEqual(record["outcome"], "interrupted")


if __name__ == "__main__":
    unittest.main()
