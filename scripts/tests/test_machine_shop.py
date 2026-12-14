"""Offline validation of both machine shop jobs and their separate visitor saves."""
import json
import struct
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
import machine_shop as shop


class WorkshopTests(unittest.TestCase):
    def job(self, ship):
        target = 1 if ship == "Glacier" else 2
        rows = [dict(berth=i, empty=True) if i == target else dict(berth=i, empty=False, hull=7)
                for i in (1, 2)]
        return dict(nextDuel=2, duel=2, carrier=shop.NAMES[ship], capacity=2, berths=rows, shop=True,
                    elapsedMs=2041, partsMask=target, jobBerth=target)

    def test_carrier_and_empty_slot(self):
        for ship, berth in (("Delta", 2), ("Glacier", 1)):
            data = self.job(ship)
            self.assertEqual(shop.inspect_job(ship, data), berth)
            for field, value in (("partsMask", 3), ("partsMask", 0), ("jobBerth", 3-berth),
                                 ("elapsedMs", 0), ("shop", False), ("duel", 3)):
                with self.subTest(ship=ship, field=field), self.assertRaises(RuntimeError):
                    shop.inspect_job(ship, {**data, field: value})
            data["berths"][berth-1]["empty"] = False
            with self.assertRaises(RuntimeError):
                shop.inspect_job(ship, data)

    def test_route_rejects_missing_returns_jumps_and_swapped_survivors(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            run = root / "first"
            frames = run / "frames"
            frames.mkdir(parents=True)
            job = self.job("Delta")
            (root / "original.json").write_text(json.dumps(job))
            job.update(shop=False, elapsedMs=26000)
            job["berths"][1] = dict(berth=2, empty=False, hull=20)
            snapshot = run / "Delta.json"
            snapshot.write_text(json.dumps(job))
            for name in "station airlock shuttle ramp counter assembly cart crossing berth pilot restored descent home".split():
                (frames / (name + ".png")).write_bytes(b"\x89PNG\r\n\x1a\n" + bytes(8) + struct.pack(">II", 1600, 900))
            legs = [("out", range(1, 7)), ("return", range(6, -1, -1))]
            log = "Shop site | Delta Tree | fits=1\nShop order | Delta\nShop delivered | Delta\n"
            log += "LogAutomationController: Shop graphics ready | meshes 891 polls 5 seconds 0.541\n"
            log += "".join(f"LogAutomationController: Shop graphics visible | {name}\n"
                           for name in "assembly cart crossing berth pilot".split())
            log += "LogAutomationController: Delivery view | 397 clear frames | back on foot\n"
            log += "".join(f"LogTemp: Display: Crew {leg} | Delta Tree | stop {n} | shop 0 0 0\n"
                           for leg, stops in legs for n in stops)
            log += ("LogAutomationController: Display: Test Completed. Result={Success} Name={CrewRoute} Path={Aquila.Windows.CrewRoute}\n"
                    "LogAutomationController: Crew round trip | Delta Tree | distance 619.10 step 0.146 home 0.150 | berth 2\n"
                    "LogAutomationController: Crew launch | total 2 replacement 1\n")

            def verify(text):
                (run / "game.log").write_text(text)
                return shop.inspect_route(run, "Delta", snapshot, False)

            self.assertEqual(verify(log)["home"], .15)
            for token in ("step 0.146", "stop 0", "replacement 1", "home 0.150", "Shop delivered |", "Result={Success}",
                          "graphics ready", "visible | crossing", "visible | pilot", "397 clear"):
                with self.subTest(token=token), self.assertRaises(RuntimeError):
                    verify(log.replace(token, token.split()[0] + " 9"))
            job["berths"][0]["hull"] = 20
            snapshot.write_text(json.dumps(job))
            with self.assertRaises(RuntimeError):
                verify(log)

    def test_seed_is_private_and_never_reset(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(shop, "ROOT", Path(tmp)):
            test = shop.ROOT / "Docs/Testing"
            test.mkdir(parents=True)
            original = test / "Delta.json"
            original.write_bytes(b"earned")
            case = dict(carrier="Delta Tree", survivors=1, checkpoint="Docs/Testing/Delta.json",
                        checkpointHash=shop.digest(original))
            (test / "native-next-duel.json").write_text(json.dumps(dict(cases=[case])))
            player = shop.ROOT / "player"
            shop.seed(player, "Delta")
            private = player / "NextDuel/Delta.json"
            self.assertEqual(private.read_bytes(), b"earned")
            private.write_bytes(b"in progress")
            shop.seed(player, "Delta")
            self.assertEqual(private.read_bytes(), b"in progress")
            self.assertEqual(original.read_bytes(), b"earned")
            original.write_bytes(b"changed")
            with self.assertRaises(RuntimeError):
                shop.seed(shop.ROOT / "other", "Delta")
