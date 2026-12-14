"""Windows gallery review receipts must prove both readiness and actual draw checks."""
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
import gallery_check as gallery
import next_duel


class GalleryTests(unittest.TestCase):
    ready = "LogAutomationController: Shop graphics ready | meshes 824 polls 138 seconds 2.003\n"

    def review(self, timing, change=lambda s: s):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            folder = root / "first"
            folder.mkdir()
            original = dict(carrier="Delta Tree", nextDuel=3, shop=True, duel=2, capacity=2, jobMount=0,
                            partsMask=3, jobBerth=0, elapsedMs=0, emptyMounts=[12],
                            berths=[dict(berth=1, empty=False, hull=9), dict(berth=2, empty=True)])
            (root / "original.json").write_text(json.dumps(original))
            saved = dict(original, partsMask=2, jobBerth=2, elapsedMs=26000,
                         berths=[original["berths"][0], dict(berth=2, empty=False, hull=20)])
            snapshot = folder / "Delta.json"
            snapshot.write_text(json.dumps(saved))
            entry = 4 if timing == "Early" else 19
            log = "" if timing == "Immediate" else self.ready
            log += "Shop order | Delta Tree\nShop delivered | Delta Tree | berth=2 aboard=3\n"
            log += "".join(f"LogAutomationController: Shop graphics visible | {v}\n" for v in gallery.PHASES.split())
            log += (f"LogAutomationController: Gallery entry | {timing} {entry}.000\n"
                    f"LogAutomationController: Gallery complete | {timing} | first assembly 0.120 | delivery wall 26.001\n"
                    "LogAutomationController: Display: Test Completed. Result={Success} Name={Gallery} Path={Aquila.Windows.Gallery}\n")
            (folder / "game.log").write_text(change(log))
            with patch.object(gallery, "inspect_frames", return_value={}) as frames:
                result = gallery.inspect_gallery(timing, folder, "Delta", snapshot, False)
                frames.assert_called_once_with(folder, set(gallery.PHASES.split()))
                return result

    def test_waited_and_immediate_runs_are_distinct(self):
        for timing in gallery.TIMINGS:
            data = self.review(timing)
            self.assertEqual(data["graphics"]["waited"], timing != "Immediate")
        with self.assertRaises(RuntimeError):
            self.review("Immediate", lambda s: self.ready + s)
        with self.assertRaises(RuntimeError):
            self.review("Immediate", lambda s: s.replace("26.001", "3.675"))

    def test_reject_missing_evidence_and_timeouts(self):
        for token in ("graphics ready", "visible | assembly", "visible | crossing", "visible | pilot", "19.000"):
            with self.subTest(token=token), self.assertRaises(RuntimeError):
                self.review("Late", lambda s: s.replace(token, "missing"))
        for bad in ("Shop graphics timeout", "Missing delivery graphics", self.ready):
            with self.assertRaises(RuntimeError):
                self.review("Early", lambda s: s + bad)

    def test_limits_never_apply_to_interactive_launch(self):
        with self.assertRaises(RuntimeError):
            next_duel.launch(None, None, "Simulator", visit="Delta", graphics_workers=2)
        with self.assertRaises(RuntimeError):
            next_duel.launch(None, None, "Simulator", visit="Delta", gallery="Immediate")
