"""Verify that each Windows comparison preserves its starting wing and its unselected vacancy."""
import copy
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ship-art-review"))
import shared_parts as parts


class PartsTests(unittest.TestCase):
    def start(self, carrier):
        first = carrier == "Delta"
        return dict(nextDuel=3, carrier=parts.NAMES[carrier], duel=2, partsMask=3, jobMount=0, jobBerth=0,
                    emptyMounts=[60 if first else 1], capacity=2, elapsedMs=0, shop=True,
                    berths=[dict(berth=i, empty=True) if (i == 2) == first else dict(berth=i, empty=False, hull=5)
                            for i in (1, 2)])

    def test_same_three_options(self):
        for side in parts.NAMES:
            start = self.start(side)
            original = copy.deepcopy(start)
            berth, slot = parts.starting_slots(start, side)
            mask = 2 if side == "Delta" else 1
            for choice in ("Fighter", "Turret"):
                job = dict(start, partsMask=mask, jobBerth=berth if choice == "Fighter" else 0,
                           jobMount=slot if choice == "Turret" else 0, elapsedMs=2000)
                self.assertEqual(parts.inspect_choice(start, job, side, choice, False), mask)
                result = copy.deepcopy(job)
                result.update(shop=False, elapsedMs=26000)
                if choice == "Turret":
                    result["emptyMounts"] = []
                else:
                    result["berths"][berth-1] = dict(berth=berth, empty=False, hull=20)
                self.assertEqual(parts.inspect_choice(start, result, side, choice, True), mask)
                for bad in [dict(result, partsMask=0), dict(result, jobMount=slot, jobBerth=berth),
                            dict(result, elapsedMs=25000), dict(result, partsMask=3), dict(result, shop=True)]:
                    with self.assertRaises(RuntimeError):
                        parts.inspect_choice(start, bad, side, choice, True)
                with self.assertRaises(RuntimeError):
                    parts.inspect_choice(start, dict(job, emptyMounts=[]), side, choice, False)
                result["berths"][2-berth]["hull"] = 20
                with self.assertRaises(RuntimeError):
                    parts.inspect_choice(start, result, side, choice, True)
            self.assertEqual(parts.inspect_choice(start, dict(start, shop=False), side, "Keep", True), 3)
            self.assertEqual(start, original)

    def test_reject_uncomparable_saves(self):
        start = self.start("Delta")
        for patch in (dict(partsMask=1), dict(jobBerth=1), dict(nextDuel=2), dict(emptyMounts=[]),
                      dict(emptyMounts=[0]), dict(emptyMounts=[61]), dict(emptyMounts=[1, 2]),
                      dict(duel=3), dict(jobMount=60), dict(elapsedMs=1), dict(carrier="Glacier Tongue")):
            with self.subTest(patch=patch), self.assertRaises(RuntimeError):
                parts.starting_slots(dict(start, **patch), "Delta")


if __name__ == "__main__":
    unittest.main()
