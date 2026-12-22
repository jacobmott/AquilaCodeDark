"""Check Salt Reach recording evidence without starting Unreal or encoding media."""
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
from fighter_arena import launch
from landing_film import DRILL, FOREST, SECOND, verify_landing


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

    def test_drill_and_delivery(self):
        cues = {name: i * 35 for i, (name, _) in enumerate(DRILL)}
        receipt = "Iron delivered | 2 iron | underground reload | guard crates 2 | miner reconnect"
        log = self.log + "-AquilaIronMine\n" + receipt + "\n"
        log += "".join(f"Landing mark | {key} | {at}\n" for key, at in cues.items())
        self.assertEqual(verify_landing(self.frames, log, True), cues)
        for missing in (receipt, "-AquilaIronMine", "Landing mark | optic", "Landing mark | back"):
            with self.subTest(missing=missing), self.assertRaises(RuntimeError):
                verify_landing(self.frames, log.replace(missing, ""), True)

    def test_second_requires_landing_and_drill(self):
        with patch("fighter_arena.check", side_effect=AssertionError("Order must fail before engine checks")):
            for landing, drill in ((False, False), (False, True), (True, False)):
                with self.subTest(landing=landing, drill=drill), self.assertRaises(RuntimeError):
                    launch(None, "Menu", "Aquila.Windows.Extraction", landing=landing, drill=drill, second=True)

    def test_second_trip_and_counterattack(self):
        keys = [key for key, _ in SECOND]
        self.assertEqual(keys[:19], [key for key, _ in DRILL[:19]])
        self.assertEqual(keys[19:], [
            "commit", "back", "rear", "loaded", "out", "daylight", "returning", "counter", "guard", "again",
            "secondface", "secondcut", "secondbin", "secondback", "secondout", "board", "lift", "return", "jump", "home",
        ])
        receipt = "Iron delivered | 4 iron | second load | counterattack reload | guard crates 2"
        single = "Iron delivered | 2 iron | underground reload | guard crates 2 | miner reconnect"
        for film in (False, True):
            cues = {key: i * (30 if film else 1) for i, key in enumerate(keys)}
            frames = self.frames if film else self.frames[:len(keys)]
            log = self.log.replace("1200", str(len(frames))) + "-AquilaIronMine -AquilaSecondRun\n" + receipt + "\n"
            log += "".join(f"Landing mark | {key} | {at}\n" for key, at in cues.items())
            self.assertEqual(verify_landing(frames, log, film), cues)
            for bad in (log.replace("-AquilaSecondRun", ""), log.replace("-AquilaIronMine", ""),
                        log.replace(receipt, single), log + single, log.replace("counterattack reload", ""),
                        log.replace("Landing mark | counter", ""), log.replace("secondcut", "cut")):
                with self.subTest(film=film, bad=bad), self.assertRaises(RuntimeError):
                    verify_landing(frames, bad, film)

    def test_forest_requires_its_own_landing(self):
        with patch("fighter_arena.check", side_effect=AssertionError("Order must fail before engine checks")):
            for landing, drill, second in ((False, False, False), (True, True, False),
                                            (True, True, True), (True, False, True)):
                with self.subTest(landing=landing, drill=drill, second=second), self.assertRaises(RuntimeError):
                    launch(None, "Menu", "Aquila.Windows.Extraction", landing=landing,
                           drill=drill, second=second, forest=True)

    def test_forest_cameras_and_delivery(self):
        keys = [key for key, _ in FOREST]
        self.assertEqual(keys[:10], [key for key, _ in DRILL[:10]])
        self.assertEqual(keys[10:], [
            "forester", "turn", "grove", "clearing", "saw", "fall", "trim", "grip", "stack", "haul",
            "rack", "trail", "board", "lift", "return", "jump", "home",
        ])
        receipt = "Timber delivered | 2 timber | 0 iron | guard crates 2 | forest reload | forester reconnect"
        for film in (False, True):
            frames = self.frames if film else self.frames[:len(keys)]
            cues = {key: i * (40 if film else 1) for i, key in enumerate(keys)}
            log = self.log.replace("1200", str(len(frames))) + "-AquilaForest\n" + receipt + "\n"
            log += "".join(f"Landing mark | {key} | {at}\n" for key, at in cues.items())
            self.assertEqual(verify_landing(frames, log, film), cues)
            for bad in (log.replace("-AquilaForest", ""), log + "-AquilaIronMine", log + "-AquilaSecondRun",
                        log.replace("2 timber", "1 timber"), log.replace("0 iron", "2 iron"),
                        log + "Iron delivered | 2 iron", log.replace(receipt, ""), log + receipt,
                        log.replace("forest reload", ""), log.replace("saw", "rack"), log.replace("rack", "grip"),
                        log.replace("Landing mark | fall", ""), log.replace("Landing mark | haul", "")):
                with self.subTest(film=film, bad=bad), self.assertRaises(RuntimeError):
                    verify_landing(frames, bad, film)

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
