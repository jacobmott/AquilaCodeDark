"""Check the command chair capture contract without starting the engine."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
from captain_film import verify_chair


class CaptainFilm(unittest.TestCase):
    def setUp(self):
        self.frames = [Path(f"Chair{i:04d}.png") for i in range(211)]
        self.log = ("Result={Success} Name={Captain} Path={Aquila.Windows.Captain}\n"
                    "Captain verified | 4 views | dispatch, inspection, isolated return | 211 film frames\n")
        self.cues = "".join(f"Captain angle | {i} | {n}\n" for i, n in enumerate([0, 51, 120, 210]))

    def test_chapters(self):
        self.assertEqual(verify_chair(self.frames, self.log+self.cues, True),
                         dict(dispatch=0, chair=51, optic=120, side=210))
        self.assertEqual(verify_chair([Path(f"Captain{i}.png") for i in range(4)],
                                      self.log.replace("211", "0"), False), {})

    def test_missing_or_wrong_order(self):
        for log in [self.cues.replace("120", "30"), self.cues.replace("210", "209"),
                    self.cues.replace("2 |", "3 |"), self.cues+self.cues]:
            with self.assertRaises(RuntimeError):
                verify_chair(self.frames, self.log+log, True)

    def test_incomplete(self):
        with self.assertRaises(RuntimeError):
            verify_chair(self.frames[1:], self.log+self.cues, True)
        with self.assertRaises(RuntimeError):
            verify_chair(self.frames, self.log.replace("isolated return", "fail")+self.cues, True)
