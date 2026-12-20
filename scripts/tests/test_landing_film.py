"""Check Salt Reach recording evidence without starting Unreal or encoding media."""
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
from landing_film import verify_landing


class LandingFilm(unittest.TestCase):
    def setUp(self):
        self.frames = [Path(f"Land{i:04d}.png") for i in range(1200)]
        self.stops = {"orbital": 0, "drop": 62, "ramp": 188, "chase": 253, "field": 378, "sensor": 451,
                      "mine": 502, "city": 655, "flight": 770, "lift": 912, "return": 1032,
                      "jump": 1114, "home": 1199}
        self.log = ("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}\n"
                    "Landing verified | 1200 frames | 2 crates | 1 guards\n")
        self.cues = "".join(f"Landing mark | {k} | {v}\n" for k, v in self.stops.items())

    def test_film_and_stills(self):
        self.assertEqual(verify_landing(self.frames, self.log + self.cues, True), self.stops)
        stills = {key: i for i, key in enumerate(self.stops)}
        cues = "".join(f"Landing mark | {k} | {v}\n" for k, v in stills.items())
        log = self.log.replace("1200", "13").replace("2 crates | 1 guards", "5 crates | 3 guards")
        self.assertEqual(verify_landing(self.frames[:13], log + cues, False), stills)
        with self.assertRaises(RuntimeError):
            verify_landing(self.frames[:13], log + cues, True)
        with self.assertRaises(RuntimeError):
            verify_landing(self.frames, self.log + self.cues, False)

    def test_bad_chapters(self):
        for cues in (self.cues.replace("orbital | 0", "orbital | 1"), self.cues.replace("1199", "1200"),
                     self.cues.replace("451", "378"), self.cues.replace("flight", "lift"),
                     self.cues.replace("Landing mark | mine | 502\n", ""), self.cues + self.cues):
            with self.subTest(cues=cues), self.assertRaises(RuntimeError):
                verify_landing(self.frames, self.log + cues, True)

    def test_missing_or_ambiguous_result(self):
        for log in (self.log.replace("Success", "Fail"), self.log.replace("Windows.Extraction", "Windows.Core"),
                    self.log.replace("2 crates", "1 crates"), self.log.replace("1 guards", "0 guards"),
                    self.log.replace("1200", "1201"), self.log + self.log):
            with self.subTest(log=log), self.assertRaises(RuntimeError):
                verify_landing(self.frames, log + self.cues, True)

    def test_incomplete_frames(self):
        short = self.log.replace("1200", "1199") + self.cues.replace("1199", "1198")
        with self.assertRaises(RuntimeError):
            verify_landing(self.frames[:-1], short, True)
        with patch.object(Path, "is_symlink", return_value=True), self.assertRaises(RuntimeError):
            verify_landing(self.frames, self.log + self.cues, True)
        self.frames[1] = self.frames[0]
        with self.assertRaises(RuntimeError):
            verify_landing(self.frames, self.log + self.cues, True)
