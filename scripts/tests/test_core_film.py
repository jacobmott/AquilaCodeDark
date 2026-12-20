"""Test core recording validation without starting Unreal."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
from core_film import verify_core


class CoreFilm(unittest.TestCase):
    def setUp(self):
        self.frames = [Path(f"Core{i:04d}.png") for i in range(610)]
        self.log = ("Result={Success} Name={Core} Path={Aquila.Windows.Core}\n"
                    "Core verified | 610 frames | 2 robots | 1 crate | scout linked | saved\n")
        self.stops = dict(dispatch=0, presses=32, assembly=140, ready=237, vale=300, hold=457, delivery=480, scout=514, orbit=589)
        self.cues = "".join(f"Core mark | {k} | {v}\n" for k, v in self.stops.items())

    def test_complete(self):
        self.assertEqual(verify_core(self.frames, self.log+self.cues, True), self.stops)
        stills = "".join(f"Core mark | {k} | {i}\n" for i, k in enumerate(self.stops))
        self.assertEqual(list(verify_core(self.frames[:9], self.log.replace("610", "9")+stills, False)),
                         list(self.stops))

    def test_bad_chapters(self):
        for cues in [self.cues.replace("514", "610"), self.cues.replace("237", "140"),
                     self.cues.replace("assembly", "ready"), self.cues+self.cues]:
            with self.assertRaises(RuntimeError):
                verify_core(self.frames, self.log+cues, True)

    def test_incomplete(self):
        for frames, log in [(self.frames[1:], self.log), (self.frames, self.log.replace("1 crate", "2 crates")),
                            (self.frames, self.log.replace("saved", "failed"))]:
            with self.assertRaises(RuntimeError):
                verify_core(frames, log+self.cues, True)
