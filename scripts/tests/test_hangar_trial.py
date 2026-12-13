"""Offline checks for the capture verifier. No Unreal process, input, or player journals."""
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
import hangar_trial as trial


class HangarVerificationTests(unittest.TestCase):
    def setUp(self):
        td = tempfile.TemporaryDirectory()
        self.addCleanup(td.cleanup)
        self.folder = Path(td.name)
        self.save = self.folder / "Delta.json"
        self.save.write_text(json.dumps(dict(schema=1, carrier="Delta Tree", berths=[
            dict(berth=1, empty=True),
            dict(berth=2, empty=False, hull=5, shield=12, rounds=96, guided=2)])))
        frames = self.folder / "frames"
        frames.mkdir()
        # This test covers filenames and viewport dimensions. Visual review needs actual game frames.
        for label in ("reloaded", "repair", "rearm", "ready", "launch", "complete"):
            (frames / (label + ".png")).write_bytes(b"\x89PNG\r\n\x1a\n" + bytes(8) + struct.pack(">II", 1600, 900))
        self.log = "\n".join(
            f"Hangar trial | Delta Tree | {stage} | berth=2 hull={hp} rounds={guns} guided={guided} "
            f"sorties={flights} dockings=0 time={time}"
            for stage, hp, guns, guided, flights, time in [
                ("reloaded", 5, 96, 2, "0,0", 0),
                ("repair", 5, 96, 2, "0,0", 0),
                ("rearm", 20, 96, 2, "0,0", 0),
                ("ready", 20, 120, 4, "0,0", 0),
                ("second", 20, 120, 4, "0,0", 0),
                ("complete", 20, 119, 3, "0,1", 32),
            ])

    def replay(self, log):
        (self.folder / "game.log").write_text(log)
        return trial.verify("Delta", self.folder, self.save, True)

    def test_cold_replay(self):
        self.assertEqual(self.replay(self.log)["survivor"], 2)

    def test_reject_early_repair_wrong_berth_and_campaign_activity(self):
        for bad in (self.log.replace("hull=5", "hull=20", 1),
                    self.log.replace("sorties=0,1", "sorties=1,0"),
                    self.log.replace("sorties=0,0", "sorties=0,1", 1),
                    self.log.replace("berth=2", "berth=1"),
                    self.log + "\nAquila save:"):
            with self.assertRaises(RuntimeError):
                self.replay(bad)

    def test_reject_material_substitution_even_after_successful_cook(self):
        with self.assertRaisesRegex(RuntimeError, "Shader compiler"):
            self.replay(self.log + "\nLogMaterial: Warning: Default Material will be used in game.")

    def test_missing_launch_view(self):
        (self.folder / "frames/launch.png").unlink()
        with self.assertRaisesRegex(RuntimeError, "capture"):
            self.replay(self.log)


if __name__ == "__main__":
    unittest.main()
