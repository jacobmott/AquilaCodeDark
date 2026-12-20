"""Check service footage against the saved order and second duel, without launching a game."""
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
from service_film import CHAPTERS, verify_service


class CarrierService(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.run_dir = Path(temp.name)
        (self.run_dir / "NextDuel").mkdir()
        self.path = self.run_dir / "NextDuel/Delta.json"
        self.save = dict(partsMask=2, shop=False, duel=2, berths=[dict(berth=1, empty=False), dict(berth=2, empty=False)],
                         emptyMounts=[59], elapsedMs=26000, jobBerth=2, jobMount=0)
        self.log = "Service opened | Delta | Fighter | berth 2 | mount 59 |\n"
        self.log += "Service verified | 552 frames | Delta | Fighter | sorties 2 | replacement 1 | mounts 59 | parts 2\n"
        self.log += "".join(f"Service stop | {key} | {i * 40}\n" for i, (key, _) in enumerate(CHAPTERS))
        self.frames = [self.run_dir / f"Bay{i:04d}.png" for i in range(552)]

    def check(self, job="Fighter", film=True):
        self.path.write_text(json.dumps(self.save), encoding="utf8")
        return verify_service(self.run_dir, self.log, self.frames, "Delta", job, film)

    def test_fighter(self):
        self.assertEqual(self.check()["launch"], 440)

    def test_wrong_choice(self):
        with self.assertRaises(RuntimeError):
            self.check("Turret")

    def test_early_delivery(self):
        self.save["elapsedMs"] = 25999
        with self.assertRaises(RuntimeError):
            self.check()

    def test_wrong_berth_with_correct_count(self):
        self.save["jobBerth"] = 1
        with self.assertRaises(RuntimeError):
            self.check()

    def test_turret_destination(self):
        self.save["berths"][1]["empty"] = True
        self.save.update(emptyMounts=[], jobBerth=0, jobMount=59)
        self.log = self.log.replace("Fighter", "Turret").replace(
            "sorties 2 | replacement 1 | mounts 59", "sorties 1 | replacement 0 | mounts 60")
        self.assertEqual(self.check("Turret")["launch"], 440)
        self.save["jobMount"] = 60
        with self.assertRaises(RuntimeError):
            self.check("Turret")

    def test_wrong_launch_chapter(self):
        self.log = self.log.replace("launch | 440", "launch | 560")
        with self.assertRaises(RuntimeError):
            self.check()

    def test_keep(self):
        self.save["berths"][1]["empty"] = True
        self.save.update(partsMask=3, elapsedMs=0, jobBerth=0)
        self.log = "Service opened | Delta | Keep | berth 2 | mount 59 |\n"
        self.log += "Service verified | 8 frames | Delta | Keep | sorties 1 | replacement 0 | mounts 59 | parts 3"
        self.frames = self.frames[:8]
        self.assertEqual(self.check("Keep", False), {})
