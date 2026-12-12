"""Fit the gun seats to the lips of their local deck recesses, using the original hull triangles."""
import json
import math
from pathlib import Path
import sys

from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from carrier_battery_hull import ART, COLUMN_ART, record
from carrier_battery_layout import COLUMN_PLAN, PLAN
from carrier_combat_seats import surface_tree

# Each shelf has its own rim. Observation domes and the command tower are separate structures.
SHELVES = {
    "courtyards": ("Foredeck perimeter", "Port branch", "Starboard branch", "Port outer deck · stepped",
                   "Starboard outer deck · stepped", "Recessed deck between branches"),
    "engine beds": ("Drive housing", "Armored drive sleeve", "Common aft engine bed", "Shallow fan pressure hull",
                    "Transverse drive shoulder", "Recessed drive service channels"),
    "survey decks": ("Layered shell", "Overlapping foredeck plate", "Forward observation gallery · pressure belt",
                     "Survey observation gallery · pressure belt"),
    "instrument deck": ("Inhabited crown",),
    "stern deck": ("Port stern cowl", "Starboard stern cowl"),
}
DOWN = Vector((0, 0, -1))
LONGITUDINAL = 44.
TRANSVERSE = 65.


def shelf_for(ship, x):
    if ship == "Delta":
        return "courtyards" if x > -180 else "engine beds"
    if x > -275:
        return "survey decks"
    return "stern deck" if x < -510 else "instrument deck"


def directions(count):
    for i in range(count):
        angle = math.tau * i / count
        dx, dy = math.cos(angle), math.sin(angle)
        distance = 1 / math.hypot(dx / LONGITUDINAL, dy / TRANSVERSE)
        yield dx, dy, distance


def highest_lip(tree, names, labels, x, y):
    height, feature = -1000., ""
    for dx, dy, distance in directions(160):
        for j in range(23):
            r = 12 + (distance - 12) * j / 22
            point, _, face, _ = tree.ray_cast(Vector((x + r*dx, y + r*dy, 450)), DOWN, 800)
            if point is not None and point.z > height:
                height, feature = point.z, names[labels[face]]
    return height, feature


def blocked_views(tree, xy, height):
    start = Vector((*xy, height))
    return sum(tree.ray_cast(start, Vector((dx,dy,0)), distance)[0] is not None
               for dx,dy,distance in directions(360))


def survey(ship):
    base = json.loads(PLAN.read_bytes())["ships"][ship]
    seats = base["seats"][:60]
    folder = COLUMN_ART / base["model"]
    folder.mkdir(parents=True, exist_ok=True)
    src = json.loads((ART / base["model"] / "seats.json").read_bytes())["source"]
    original, _, _, length = surface_tree(src)
    unit = length / 1360
    # The lowest of the four game barrel centers in the shared installed pose.
    barrel = ((19 + 8) * .40 - .85) * unit
    groups = {}
    for shelf in {shelf_for(ship, s["xy"][0]) for s in seats}:
        groups[shelf] = surface_tree(src, lambda name: name.startswith(SHELVES[shelf]))[:3]
    measured = {}
    for seat in seats:
        x, y = seat["xy"]
        shelf = shelf_for(ship, x)
        tree, names, labels = groups[shelf]
        height, feature = highest_lip(tree, names, labels, x, y)
        old = seat["surface"]["z"]
        pair = measured.setdefault(seat["pair"], dict(x=x, y=abs(y), shelf=shelf, old=old, lip=-1000., sides={}))
        if height > pair["lip"]:
            pair.update(lip=height, feature=feature)
        pair["sides"][seat["name"]] = dict(xy=seat["xy"], lip_m=round(height,3),
                                          before=blocked_views(tree,seat["xy"],old+barrel))
    for pair in measured.values():
        pair["raise"] = (pair["lip"] + 1.5*unit > pair["old"] + barrel or
                         any(s["before"] for s in pair["sides"].values()))
        pair["target"] = max(pair["old"], math.ceil((pair["lip"]+1.4*unit)*2)/2)
    for pair in measured.values():
        # A lower member of a cross-deck row shares the elevation of its nearby exposed guns.
        for other in measured.values():
            if other["shelf"] != pair["shelf"] or abs(other["y"]-pair["y"]) > 105:
                continue
            dx = abs(other["x"]-pair["x"])
            same_row = dx <= 10 and other["old"]-pair["old"] >= barrel
            if (pair["raise"] and dx <= 38 or same_row) and pair["target"] < other["old"] <= pair["lip"]+10:
                pair["target"] = other["old"]
                pair["raise"] = True
    for pair in measured.values():
        if pair["raise"]:
            nearby = [o["target"] for o in measured.values() if o["raise"] and o["shelf"] == pair["shelf"]
                      and abs(o["x"]-pair["x"]) <= 10 and abs(o["y"]-pair["y"]) <= 86
                      and abs(o["target"]-pair["target"]) < 6]
            pair["target"] = max(nearby)
        else:
            pair["target"] = pair["old"]
    columns = {}
    for number, pair in measured.items():
        tree = groups[pair["shelf"]][0]
        if pair["raise"]:
            assert pair["target"] > pair["old"] and pair["target"] > pair["lip"]
            rims = {}
            for name, side in pair["sides"].items():
                x,y = side["xy"]
                foot = []
                for dx,dy,_ in directions(48):
                    hit = original.ray_cast(Vector((x+dx*13*unit, y+dy*13*unit, 450)), DOWN, 800)[0]
                    assert hit is not None
                    foot.append(round(hit.z,5))
                rims[name] = foot
            columns[number] = dict(top_m=round(pair["target"],5),foot_rings=rims)
        for side in pair["sides"].values():
            side["after"] = blocked_views(tree, side["xy"], pair["target"]+barrel)
            assert side["after"] == 0, (ship, number, side)
    def save(file, data):
        file.write_bytes((json.dumps(data, ensure_ascii=False, indent=2)+"\n").encode())
    save(folder/"survey.json",dict(pairs=measured, lowest_barrel_above_seat_m=round(barrel,5),
         sight_samples_per_mount=360, footprint_m=[LONGITUDINAL,TRANSVERSE]))
    save(folder/"columns.json",dict(pairs=dict(sorted(columns.items()))))
    print(ship, len(columns)*2, "raised of 60", flush=True)


if __name__ == "__main__":
    arg = sys.argv[sys.argv.index("--")+1]
    if arg == "plan":
        ships = {s:json.loads((COLUMN_ART/slug/"columns.json").read_bytes())
                 for s,slug in (("Delta","delta-tree"),("Glacier","glacier-tongue"))}
        COLUMN_PLAN.write_bytes((json.dumps(dict(base_sha256=record(PLAN)["sha256"],ships=ships),indent=2)+"\n").encode())
    else:
        survey(arg)
