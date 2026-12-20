"""Check matching chapter positions without starting Unreal or encoding media."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
from extraction_film import CHAPTERS, chapters, read_stops


class ExtractionChapters(unittest.TestCase):
    def setUp(self):
        self.log = "".join(f"Extraction stop | {name} | {index * 90}\n"
                           for index, (name, _) in enumerate(CHAPTERS))
        self.log += "Extraction filmed | 1200 frames | 8 crates\n"

    def test_cues_follow_actual_events(self):
        stops = read_stops(self.log.replace("combat | 450", "combat | 468"), 1200)
        self.assertEqual(stops["combat"], 468)
        self.assertEqual(stops["reveal"], 1080)

    def test_modules_between_return_and_corvette(self):
        keys = ("modules", "recycler", "ready", "collect")
        cues = "".join(f"Extraction stop | {key} | {820 + i*20}\n" for i, key in enumerate(keys))
        logged = read_stops(self.log + cues, 1200)
        self.assertEqual(tuple(k for k, _ in chapters(logged)[10:14]), keys)
        self.assertEqual(chapters(read_stops(self.log, 1200)), CHAPTERS)
        for broken in (cues.replace("ready", "other"), cues.replace("880", "910")):
            with self.assertRaises(ValueError):
                read_stops(self.log + broken, 1200)

    def test_station_flight_bounds(self):
        marks = dict(fitting=400, flyport=811, relay=818, modules=828, recycler=844,
                     ready=861, collect=886, dockend=962)
        cues = "".join(f"Extraction stop | {k} | {v}\n" for k, v in marks.items())
        stops = read_stops(self.log + cues, 1200)
        self.assertEqual(stops["dockend"] - stops["flyport"], 151)
        for broken in (cues.replace("dockend", "other"), cues.replace("962", "990"),
                       cues.replace("811", "820"), cues.replace("relay", "other")):
            with self.assertRaises(ValueError):
                read_stops(self.log + broken, 1200)

    def test_pier_is_between_approach_and_freight(self):
        marks = dict(fitting=400, flyport=811, pier=814, relay=818, modules=828, recycler=844,
                     ready=861, collect=886, dockend=962)
        cues = "".join(f"Extraction stop | {k} | {v}\n" for k, v in marks.items())
        labels = chapters(read_stops(self.log + cues, 1200))
        self.assertEqual([name for name, _ in labels[10:13]], ["flyport", "pier", "relay"])
        self.assertEqual(len(labels), 20)
        gantry = self.log + cues + "Extraction stop | gantry | 939\n"
        self.assertEqual(chapters(read_stops(gantry, 1200))[-3], ("gantry", "Inspect the ship"))
        for broken in ("899", "962", "980"):
            with self.assertRaises(ValueError):
                read_stops(gantry.replace("939", broken), 1200)
        for wrong in ("805", "818", "822"):
            with self.assertRaises(ValueError):
                read_stops(self.log + cues.replace("814", wrong), 1200)

    def test_incomplete_or_ambiguous_runs(self):
        for log in (self.log.replace("planet", "missing"), self.log + "Extraction stop | planet | 230",
                    self.log.replace("planet | 270", "planet | 100"), self.log.replace("1200 frames", "1211 frames"),
                    self.log.replace("reveal | 1080", "reveal | 1200")):
            with self.subTest(log=log), self.assertRaises(ValueError):
                read_stops(log, 1200)
