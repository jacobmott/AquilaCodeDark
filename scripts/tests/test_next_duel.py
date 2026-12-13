"""Offline checks for Next duel evidence. No game process or player files."""
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
from next_duel import inspect_run


class NextDuelTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.run = Path(tmp.name)
        self.save = self.run / "Glacier.json"
        self.frames = self.run / "frames"
        self.frames.mkdir()
        self.save.write_text(json.dumps(dict(nextDuel=1, carrier="Glacier Tongue", capacity=2, berths=[
            dict(berth=1, empty=True),
            dict(berth=2, empty=False, hull=9, shield=12, rounds=42, guided=1)])))
        for label in ("menu", "arrival", "repair", "rearm", "ready", "second"):
            (self.frames / f"{label}.png").write_bytes(b"\x89PNG\r\n\x1a\n" + bytes(8) + struct.pack(">II", 1600, 900))
        self.text = (
            "LogTemp: Display: Next duel | Glacier Tongue | reopened | berths=2 mask=2\n"
            "LogAutomationController: Display: Test Completed. Result={Success} Name={NextDuel} Path={Aquila.Windows.NextDuel}\n"
            "LogAutomationController: Second duel | time 36.33 | saved 2 | flown 2 | opponent 2\n")

    def inspect(self, text):
        (self.run / "game.log").write_text(text)
        return inspect_run(self.run, "Glacier", 1, self.save, True)

    def test_identity(self):
        self.assertEqual(self.inspect(self.text)["mask"], 2)
        with self.assertRaises(RuntimeError):
            self.inspect(self.text.replace("flown 2", "flown 1"))

    def test_missing_service_view(self):
        (self.frames / "repair.png").unlink()
        with self.assertRaises(RuntimeError):
            self.inspect(self.text)

    def test_reject_failed_completion_and_campaign_writes(self):
        for text in [self.text.replace("{Success}", "{Fail}"), self.text + "Aquila save: saved",
                     self.text + "Default Material will be used in game", self.text + self.text]:
            with self.assertRaises(RuntimeError):
                self.inspect(text)


if __name__ == "__main__":
    unittest.main()
