"""Check Salt Reach recording evidence without starting Unreal or encoding media."""
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
from fighter_arena import launch
from extraction_film import FLEET, fleet_stops
from landing_film import DRILL, FOREST, LOGGING, SECOND, verify_crew, verify_forests, verify_landing
from landing_film import MINE_RETURN, MINE_STAY, mine_chapters, verify_mine


class LandingFilm(unittest.TestCase):
    def setUp(self):
        self.frames = [Path(f"Land{i:04d}.png") for i in range(1200)]
        self.stops = {"orbital": 0, "drop": 62, "ramp": 188, "chase": 253, "field": 378, "sensor": 451,
                      "mine": 502, "city": 655, "flight": 770, "lift": 912, "return": 1032,
                      "jump": 1114, "home": 1199}
        self.log = ("Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}\n"
                    "Landing verified | 1200 frames | 2 crates | 1 guards\n")
        self.cues = "".join(f"Landing mark | {k} | {v}\n" for k, v in self.stops.items())

    def test_battleship_requires_the_same_orders_hull_and_real_wood(self):
        for band, system, cover, lost in [(1, 264, False, 0), (3, 282, False, 2738), (3, 282, True, 0)]:
            labels = mine_chapters(True, band, lost, cover)
            frames = [Path(f"Loop{i:04d}.png") for i in range(len(labels))]
            payout = 0 if lost else 6
            end = "2828 | wave 4 | guards 0 | hull 0" if lost else "3000 | wave 4 | guards 1 | hull 110"
            log = "\n".join([
                self.log.replace("1200", str(len(frames))),
                f"-AquilaMineWatch -AquilaIronMine -AquilaSecondRun -AquilaHoldMine -AquilaMineDanger={band}",
                f"Mine comparison | danger {band} | star {system} | hull 3 | Siege Flight | delay 720",
                "Mine fork | tick 1920 | wave 2 | guards 4 | hull 300 | iron 4 | orders 1090 1550",
                f"Mine outcome | tick {end} | iron {payout} | lost {lost} | recall 0",
                f"Mine delivered | {payout} iron | 2 crates | reloaded",
                *(f"Extraction stop | {k} | {i}" for i, (k, _) in enumerate(labels))])
            if cover:
                log += ("\n-AquilaTimberCover\nMine wood | 3 harvesters | 6 sealed | opened 6 | starting iron 0"
                        "\nMine cover | issued 230 | timber 2 | blocked 80 | walls 12 4")
                for bad in ("opened 6", "blocked 80", "issued 230", "timber 2"):
                    with self.assertRaises(RuntimeError):
                        verify_mine(frames, log.replace(bad, "missing"), True, band, True)
            self.assertEqual(verify_mine(frames, log, True, band, cover)["choice"], 6 if cover else 1)
            for bad in ("hull 3 | Siege Flight", "delay 720", "1090 1550", f"star {system}"):
                with self.assertRaises(RuntimeError):
                    verify_mine(frames, log.replace(bad, "missing"), True, band, cover)

    def test_mine_recall_and_loss_must_match_the_dock(self):
        for stay, labels in ((False, MINE_RETURN), (True, MINE_STAY)):
            iron = 0 if stay else 4
            end = ("2499 | wave 4 | guards 0 | hull 0 | iron 0 | lost 2409 | recall 0" if stay else
                   "2110 | wave 3 | guards 2 | hull 280 | iron 4 | lost 0 | recall 1920")
            frames = [Path(f"Loop{i:04d}.png") for i in range(len(labels))]
            log = "\n".join([
                self.log.replace("1200", str(len(frames))),
                "-AquilaMineWatch -AquilaIronMine -AquilaSecondRun" + (" -AquilaHoldMine" if stay else ""),
                "Mine fork | tick 1920 | wave 3 | guards 4 | hull 300 | iron 4 | orders 1090 1550",
                f"Mine outcome | tick {end}", f"Mine delivered | {iron} iron | 2 crates | reloaded",
                *(f"Extraction stop | {k} | {i}" for i, (k, _) in enumerate(labels))])
            self.assertEqual(verify_mine(frames, log, stay)["home"], len(frames)-1)
            for bad in (log.replace("1090 1550", "1090 1950"), log.replace("home |", "choice |"),
                        log.replace(f"{iron} iron |", "2 iron |"), log.replace("recall ", "recall 5")):
                with self.assertRaises(RuntimeError):
                    verify_mine(frames, bad, stay)
            with self.assertRaises(RuntimeError):
                verify_mine(frames, log, not stay)

    def test_convoy_requires_matching_branches_and_no_reward_for_ship_loss(self):
        keys = ("twins twoTrees fourLogs heavy stronghold threeTrees defend threeCranes choice leave stay "
                "reinforce secondExit lastStand breach lost").split()
        frames = [Path(f"Crew{i:04d}.png") for i in range(len(keys))]
        parts = [self.log, f"Crew filmed | {len(keys)} frames | two dropships | forked landing | no payout",
                 f"Crew split | danger 2 | Cedar | tick 1110 | lost 2150 | {len(keys)} shots"]
        for danger in range(1, 6):
            for n in (2, 3):
                parts.append(f"Crew trial | danger {danger} | machines {n} | first {n*2} | second {n*4} | stayed 0 | waves 4 | lost 2150 | guards 2")
        for i, key in enumerate(keys):
            tick = {"lost": 2150, "leave": 1111, "stay": 1111, "secondExit": 2011, "lastStand": 2011}.get(key, 1110)
            parts.append(f"Crew shot | {key} | {i} | {tick} | {tick+1}")
            state = "4 | 0 | 0 | 0" if key == "lost" else "2 | 2 | 300 | 4" if i<3 else "2 | 2 | 300 | 6"
            if key in ("secondExit", "lastStand"):
                state = "3 | 1 | 158 | 12"
            parts.append(f"Crew state | {i} | {tick} | {2 if i<3 else 3} | {state}")
        log = "\n".join(parts)
        self.assertEqual(verify_crew(frames, log)["lastWave"], 4)
        for altered in (log.replace("10 | 1111 | 3 | 2", "10 | 1111 | 3 | 3"),
                        log.replace("13 | 2011 | 3 | 3 | 1 | 158", "13 | 2011 | 3 | 3 | 1 | 157"),
                        log.replace("158 | 12", "158 | 6"),
                        log.replace("4 | 0 | 0 | 0", "4 | 0 | 0 | 6"),
                        log.replace("danger 3 | machines 2", "danger 3 | machines 3")):
            with self.assertRaises(RuntimeError):
                verify_crew(frames, altered)

    def test_forests_increase_and_restore(self):
        frames = [Path(f"Stand{i:04d}.png") for i in range(36)]
        log = self.log + "Forest views | 36 frames | five systems and pine revisit | no payout\n"
        for i, name in enumerate(("Pine", "Cedar", "Redwood", "Silverwood", "Starwood", "Pine")):
            k = i % 5
            log += (f"Forest world | danger {k+1} | system {k*6} | planet 1 | {name}\n"
                    f"Forest terrain | danger {k+1} | kind {k} | trees {300+k*90} | dry {20000+k*9000}.00 m2\n")
        rows = verify_forests(frames, log)
        self.assertEqual(rows[0], rows[-1])
        for altered in (log.replace("Starwood", "Pine"), log.replace("29000.00", "19500.00"),
                        log.replace("trees 480", "trees 320"), log.replace("system 0", "system 6", 1)):
            with self.assertRaises(RuntimeError):
                verify_forests(frames, altered)
        with self.assertRaises(RuntimeError):
            verify_forests(frames[:-1], log)

    def test_motion_survey_requires_all_five_forests(self):
        frames = [Path(f"Stand{i:04d}.png") for i in range(3000)]
        log = self.log + "Forest film | 3000 frames | five systems | no payout\n"
        for k, name in enumerate(("Pine", "Cedar", "Redwood", "Silverwood", "Starwood")):
            log += (f"Forest world | danger {k+1} | system {k*6} | planet 1 | {name}\n"
                    f"Forest terrain | danger {k+1} | kind {k} | trees {300+k*90} | dry {20000+k*9000}.00 m2\n")
        self.assertEqual(verify_forests(frames, log, film=True)[-1]["wood"], "Starwood")
        for batch, record in ((frames[:-1], log), (frames, log.replace("Silverwood", "Pine")),
                              (frames, log.replace("no payout", "paid"))):
            with self.assertRaises(RuntimeError):
                verify_forests(batch, record, film=True)
        with self.assertRaises(RuntimeError):
            verify_forests(frames, log)

    def test_survey_requires_forest(self):
        with patch("fighter_arena.check", side_effect=AssertionError("Reject before engine checks")):
            for film in (False, True):
                with self.assertRaises(RuntimeError):
                    launch(None, "Menu", "Aquila.Windows.Extraction", landing=True,
                           film=film, forest_survey=True)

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

    def test_logging_unloads_and_checkpoints(self):
        for film in (False, True):
            frames = self.frames if film else self.frames[:len(LOGGING)]
            cues = {key: i * (26 if film else 1) for i, (key, _) in enumerate(LOGGING)}
            log = self.log.replace("1200", str(len(frames))).replace("2 crates", "3 crates")
            log += "-AquilaForest\nTimber delivered | 6 timber | 0 iron | guard crates 3 | forest reload | forester reconnect\n"
            log += "".join(f"Timber replay | {tick} | 3 reserved | no early payout\n" for tick in (1020, 1460, 1960, 2840))
            log += "".join(f"Landing mark | {key} | {at}\n" for key, at in cues.items())
            self.assertEqual(verify_landing(frames, log, film), cues)
            for bad in ("6 timber", "3 crates", "guard crates 3", "1460", "2840", "fullRack", "unload", "nextTree"):
                with self.subTest(film=film, bad=bad), self.assertRaises(RuntimeError):
                    verify_landing(frames, log.replace(bad, "0"), film)

    def test_independent_fleet_pickups(self):
        frames = [Path(f"Loop{i:04d}.png") for i in range(len(FLEET))]
        stops = {key: i for i, (key, _) in enumerate(FLEET)}
        log = "\n".join([
            "-AquilaForest -AquilaHarvestCrew -AquilaFleet",
            *(f"Extraction stop | {key} | {i}" for key, i in stops.items()),
            "Forest fleet | Blue 4 in orbit | Gold active | wave 2 | reloaded",
            "Forest fleet | Blue 4 Gold 8 | 12 logs | wave 4 | 2 guards | hulls 300 282",
            "Forest fleet | 12 sealed | 0 iron | port reload",
            f"Timber opened | {len(frames)} frames | 12 crates | 12 Cedar | stock 17 | sealed 11",
            "Result={Success} Name={Extraction} Path={Aquila.Windows.Extraction}",
        ])
        self.assertEqual(fleet_stops(frames, log), stops)
        for bad in (log.replace("Gold active", "Gold lost"), log.replace("Gold 8", "Gold 4"),
                    log.replace("12 sealed", "6 sealed"), log.replace("12 Cedar", "6 Cedar"),
                    log.replace("secondLift", "lift"), log.replace("Success", "Fail")):
            with self.assertRaises(ValueError):
                fleet_stops(frames, bad)
        with self.assertRaises(ValueError):
            fleet_stops(frames[1:], log)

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
