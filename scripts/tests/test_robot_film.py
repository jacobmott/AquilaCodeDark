"""Exercise robot film boundaries without an engine, renderer or image library."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
from robot_film import chapter_marks


class RobotSurvey(unittest.TestCase):
    def setUp(self):
        self.frames = [Path(f"Drive{i:04d}.png") for i in range(16)]
        self.views = [f"{s}-{v}" for s in ("Glacier", "Delta") for v in ("ramp", "aisle", "post")]
        self.log = "Robot at post | Delta | 231 m\nRobot at post | Glacier | 219 m\n"
        self.movie = self.log + "Robot survey returned | 16 film frames\n" + "".join(
            f"Robot frame | {label.replace('-', ' | ')} | {i*3}\n" for i, label in enumerate(self.views))

    def test_complete(self):
        self.assertEqual(chapter_marks(self.frames, self.movie, True)["Delta-post"], 15)
        self.assertEqual(chapter_marks([Path(v+".png") for v in self.views], self.log, False), {})

    def test_frame_missing(self):
        with self.assertRaises(RuntimeError):
            chapter_marks(self.frames[1:], self.movie, True)

    def test_crossed_destinations(self):
        changed = self.movie.replace("Delta | post", "Other | post").replace(
            "Glacier | post", "Delta | post").replace("Other | post", "Glacier | post")
        with self.assertRaises(RuntimeError):
            chapter_marks(self.frames, changed, True)

    def test_missing_arrival(self):
        with self.assertRaises(RuntimeError):
            chapter_marks(self.frames, self.movie.replace("at post | Delta", "at post | Glacier"), True)
