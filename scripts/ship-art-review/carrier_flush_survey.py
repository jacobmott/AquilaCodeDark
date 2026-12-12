"""Keep mirrored deck openings on their own plate, clear of adjacent trim, windows and raised ribs."""

import json
import math
from pathlib import Path
import sys

import numpy as np
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from carrier_battery_hull import ART as SOURCE, ROOT
from carrier_battery_layout import PLAN
from carrier_battery_seats import ALLOWED
from carrier_combat_seats import surface_tree
from carrier_flush_geometry import CUT, SIDES

OUT = ROOT / "Assets/ShipConcepts/carrier-flush-r315"
DOWN = Vector((0, 0, -1))


def survey(ship, slug):
    plan = json.loads(PLAN.read_bytes())["ships"][ship]
    previous = json.loads(PLAN.with_name("carrier-turret-articulation.json").read_bytes())["ships"][ship][
        "upper_scale"
    ]
    source = json.loads((SOURCE / slug / "seats.json").read_bytes())["source"]
    tree, names, labels, length = surface_tree(source)
    unit = length / 1360
    seats = plan["seats"][:60]
    utilities = plan["seats"][60:]
    occupied = {}
    loc = np.concatenate(
        [
            np.array([[math.cos(a), math.sin(a)] for a in np.arange(n) * math.tau / n]) * r
            for n, r in ((1, 0), (8, 0.38), (16, 0.69), (32, 1.07))
        ]
    )
    cache = {}

    def sample(x, y):
        key = round(x, 3), round(y, 3)
        if key not in cache:
            hit, _, face, _ = tree.ray_cast((x, y, 480), DOWN, 850)
            cache[key] = None if hit is None else (hit.z, names[labels[face]])
        return cache[key]

    def measure(x, y, r):
        xy = np.array([x, y]) + loc * r
        hits = [sample(*p) for p in xy]
        if any(v is None or not v[1].startswith(ALLOWED[ship]) for v in hits):
            return None
        z = np.asarray([v[0] for v in hits])
        a = np.column_stack((xy[:, 0] - x, xy[:, 1] - y, np.ones(len(xy))))
        plane = np.linalg.lstsq(a, z, rcond=None)[0]
        error = max(abs(a @ plane - z))
        slope = math.hypot(*plane[:2])
        return plane.tolist(), float(error), slope

    pairs = sorted(
        {s["pair"] for s in seats}, key=lambda p: min(previous[s["name"]] for s in seats if s["pair"] == p)
    )
    for pair in pairs:
        sides = sorted((s for s in seats if s["pair"] == pair), key=lambda s: -s["xy"][1])
        x0, y0 = sides[0]["xy"]
        nearest = min(math.dist(sides[0]["xy"], s["xy"]) for s in seats if s is not sides[0])
        start = min(
            previous[sides[0]["name"]],
            previous[sides[1]["name"]],
            0.47 * nearest / (0.4 * unit * CUT / math.cos(math.pi / SIDES)),
        )
        offsets = sorted(
            ((a, b) for a in range(-32, 33, 3) for b in range(-32, 33, 3)), key=lambda p: math.hypot(*p)
        )
        offsets = [(0, 0)] + offsets
        best = None
        for ratio in (1.0, 0.88, 0.76, 0.68, 0.60):
            scale = start * ratio
            radius = 0.4 * unit * scale * CUT / math.cos(math.pi / SIDES)
            for dx, dy in offsets:
                distance = math.hypot(dx, dy)
                price = distance * 0.105 + (1.0 - ratio) * 11
                if best and price >= best[0]:
                    continue
                x, y = x0 + dx, y0 + dy
                if y < radius + 1:
                    continue
                points = [(x, y), (x, -y)]
                if any(
                    math.dist(pt, q["xy"]) < radius + q["radius"] + 1
                    for q in occupied.values()
                    for pt in points
                ):
                    continue
                if any(math.dist(pt, u["xy"]) < radius + 9 for u in utilities for pt in points):
                    continue
                # Reserve space for stations that have yet to be fitted.
                if any(
                    math.dist(pt, s["xy"]) < radius + 0.4 * unit * CUT * previous[s["name"]] * 0.76
                    for s in seats
                    if s["pair"] != pair and s["name"] not in occupied
                    for pt in points
                ):
                    continue
                fits = [measure(*pt, radius) for pt in points]
                if any(v is None for v in fits):
                    continue
                error = max(v[1] for v in fits)
                slope = max(v[2] for v in fits)
                score = price + error * 1.8 + max(0, slope - 0.28) * 15
                if not best or score < best[0]:
                    best = score, points, fits, scale, radius
            if best and best[0] < 3:
                break
        assert best, (ship, pair)
        for s, xy, fit in zip(sides, best[1], best[2]):
            occupied[s["name"]] = dict(
                xy=xy, plane=fit[0], max_error_m=fit[1], upper_scale=best[3], radius=best[4]
            )
    (OUT / slug).mkdir(parents=True, exist_ok=True)
    (OUT / slug / "surface.json").write_text(json.dumps(occupied, indent=2), encoding="utf8")
    print(
        ship, "highest departure from local plate", max(q["max_error_m"] for q in occupied.values()), flush=True
    )


if __name__ == "__main__":
    survey(*sys.argv[sys.argv.index("--") + 1 :])
