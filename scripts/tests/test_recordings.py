"""Offline fixture checks for temporary media. No game or real recordings."""
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
import boarding_review_run
import recordings


class RecordingTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.clip = self.root / "take.MP4"
        self.clip.write_bytes(b"first take")

    def mark(self, *files, role="temporary"):
        recordings.register(files, role, "Playtest", root=self.root)

    def test_copies_report_dependency_and_hard_links(self):
        playback = self.root / "reports/task/site/media/preview.mp4"
        playback.parent.mkdir(parents=True)
        playback.write_bytes(self.clip.read_bytes())
        linked = self.root / "earlier.mp4"
        os.link(playback, linked)
        receipt = self.root / "Docs/Testing/result.json"
        receipt.parent.mkdir(parents=True)
        receipt.write_text(json.dumps({"file": self.clip.name}))
        self.mark(self.clip, playback, linked)
        data = recordings.inventory(self.root)
        self.assertEqual(data, recordings.inventory(self.root))
        self.assertEqual(data["summary"]["distinctFiles"], 2)
        self.assertEqual(data["summary"]["distinctContents"], 1)
        self.assertEqual(data["summary"]["bytesCountingHardLinksOnce"], 2 * self.clip.stat().st_size)
        self.assertTrue(all(f["reportMedia"] == ["reports/task/site/media/preview.mp4"] for f in data["files"]))
        source = next(f for f in data["files"] if f["path"] == self.clip.name)
        self.assertEqual(source["testReceipts"], ["Docs/Testing/result.json"])
        self.assertEqual(self.clip.read_bytes(), b"first take")

    def test_replacement_never_inherits_a_label(self):
        self.mark(self.clip)
        self.clip.write_bytes(b"final cut!")
        data = recordings.inventory(self.root)
        self.assertEqual(data["files"][0]["retention"], "unclassified")
        self.assertEqual(len(data["missingOrReplaced"]), 1)
        self.mark(self.clip, role="keep")
        self.assertEqual(recordings.inventory(self.root)["summary"]["keep"], 1)

    def test_explicit_keep_and_nonvideo_scope(self):
        still = self.root / "poster.png"
        still.write_bytes(b"poster")
        (self.root / "art.png").write_bytes(b"source")
        (self.root / "unknown.mov").write_bytes(b"unclassified")
        self.mark(self.clip, still)
        self.mark(self.clip, role="keep")
        data = recordings.inventory(self.root)
        self.assertEqual({f["path"]: f["retention"] for f in data["files"]},
                         {"take.MP4": "keep", "poster.png": "temporary", "unknown.mov": "unclassified"})

    def test_outside_private_and_nonmedia_are_rejected(self):
        for path in ("../other.mp4", "Secrets/passwords.mp4", "save.json"):
            with self.assertRaises(ValueError):
                self.mark(Path(path))

    def test_completed_review_does_not_hide_replacements_or_later_losses(self):
        self.mark(self.clip)
        record = recordings.inventory(self.root)["files"][0]
        self.clip.unlink()
        self.assertEqual(len(recordings.inventory(self.root)["missingOrReplaced"]), 1)
        path = self.root / recordings.STORE / "retired" / "review.json"
        recordings.write_json(path, dict(schema=1, purpose="Reviewed", completedUTC=record["registeredUTC"],
                                         files=[record]))
        inventory = recordings.inventory(self.root)
        self.assertEqual(inventory["retiredReviews"], {"paths": 1, "bytes": len(b"first take")})
        self.assertFalse(inventory["missingOrReplaced"])
        self.clip.write_bytes(b"replacement")
        self.assertEqual(len(recordings.inventory(self.root)["missingOrReplaced"]), 1)
        self.clip.write_bytes(b"first take")
        self.assertEqual(recordings.inventory(self.root)["retiredReviews"]["paths"], 0)
        self.mark(self.clip)
        self.clip.unlink()
        self.assertEqual(len(recordings.inventory(self.root)["missingOrReplaced"]), 1)

    def test_removal_receipt_cannot_hide_a_missing_master(self):
        self.mark(self.clip, role="keep")
        record = recordings.inventory(self.root)["files"][0]
        path = self.root / recordings.STORE / "retired" / "invalid.json"
        recordings.write_json(path, dict(schema=1, purpose="Reviewed", completedUTC=record["registeredUTC"],
                                         files=[record]))
        self.clip.unlink()
        self.assertEqual(len(recordings.inventory(self.root)["missingOrReplaced"]), 1)

    def test_only_successful_review_encodes_register(self):
        with patch.object(boarding_review_run, "ROOT", self.root), \
                patch.object(boarding_review_run.subprocess, "run") as run, \
                patch.object(boarding_review_run.subprocess, "CREATE_NO_WINDOW", 0, create=True):
            args = ["ffmpeg", self.clip]
            log = self.root / "test.log"
            boarding_review_run.run_log(args, log)
            run.side_effect = RuntimeError("encoder failed")
            with self.assertRaises(RuntimeError):
                boarding_review_run.run_log(args, log, review="Test")
            self.assertEqual(recordings.inventory(self.root)["summary"]["unclassified"], 1)
            run.side_effect = None
            boarding_review_run.run_log(args, log, review="Test")
            self.assertEqual(recordings.inventory(self.root)["summary"]["temporary"], 1)


if __name__ == "__main__":
    unittest.main()
