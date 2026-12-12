"""Author the cruise hull, powered deployment and complete turret travel in both carrier review files."""

import json
import math
import sys

import numpy as np

from carrier_battery_hull import ROOT
from carrier_battery_layout import PLAN
from carrier_combat_exchange import unpack, combine
from carrier_flush_build import ART as FLUSH, SHIPS, angles
from carrier_flush_geometry import cover_scales
from carrier_rig_build import CLIPS, quat
from carrier_rig_geometry import skin
from carrier_stow_deck import TRAVEL, build_deck, gltf, shield_skin

ART = ROOT / "Assets/ShipConcepts/carrier-stow-r316"
CYCLE = "Cruise to combat"


def ease(x):
    t = max(0.0, min(1.0, x))
    return t * t * (3.0 - 2.0 * t)


def timing(p):
    return ease(p / 0.28), ease((p - 0.28) / 0.49), ease((p - 0.77) / 0.23)


def cycle(t):
    return max(0.0, min(1.0, (t - 2.0) / 1.5, (12.0 - t) / 1.5))


def build(ship):
    slug = SHIPS[ship]
    prev = FLUSH / slug
    folder = ART / slug
    folder.mkdir(parents=True, exist_ok=True)
    source = json.loads((prev / "seats.json").read_bytes())
    shield_skin(ship, source["source"], folder)
    stations = source["stations"]
    atlas, rough, _ = skin(ROOT / source["source"]["exchange"]["path"], ship == "Glacier")
    refs = build_deck(ship, folder, stations, source["source"], atlas, rough)
    combine(folder / "deck-and-panels.glb", prev / "fittings.glb", folder / "assembly.glb")
    target = folder / (slug + ".glb")
    combine(folder / "assembly.glb", folder / (ship + "Wells.glb"), target)
    doc, data = unpack(target)
    asset = gltf(doc, data)
    nodes = doc["nodes"]
    scene = doc["scenes"][doc["scene"]]["nodes"]
    names = {n["name"]: i for i, n in enumerate(nodes)}
    layout = json.loads(PLAN.read_bytes())["ships"][ship]["seats"][:60]
    tracks = {}
    for s in layout:
        n = s["name"]
        root = names[ship + " " + n + " " + s["weapon"][3:]]
        swivel = names[n + " Deck swivel"]
        head = names[n + " Center hinge"]
        covers = [names[n + " Forward cover"], names[n + " Aft cover"]]
        well = names["Well" + n[3:]]
        nodes[root]["children"].remove(swivel)
        hardware = asset.node(n + " Inner fitting", root, scale=[0, 0, 0])
        asset.node(n + " Race", hardware, mesh=nodes[root].pop("mesh"))
        scene.remove(well)
        nodes[hardware]["children"].append(well)
        carriage = asset.node(n + " Carriage", hardware, translation=[0, -TRAVEL / 100, 0], children=[swivel])
        panel = asset.node(n + " Hull hatch", root, mesh=refs[n])
        tracks[n] = hardware, carriage, panel, swivel, head, covers

    def curve_builder(clip):
        saved = {}

        def channel(node, path, times, values, interpolation="LINEAR"):
            values = np.asarray(values, dtype="<f4")
            k = times, values.shape, values.tobytes(), interpolation
            j = saved.get(k)
            if j is None:
                idx = asset.array(values, "VEC4" if path == "rotation" else "VEC3")
                j = len(clip["samplers"])
                saved[k] = j
                clip["samplers"].append(dict(input=times, output=idx, interpolation=interpolation))
            clip["channels"].append(dict(sampler=j, target=dict(node=node, path=path)))

        return channel

    time = asset.array([0.0, 16.0], "SCALAR", bounds=True)
    for clip in doc["animations"]:
        add = curve_builder(clip)
        for hardware, carriage, panel, _, _, _ in tracks.values():
            add(hardware, "scale", time, [[1] * 3] * 2)
            add(carriage, "translation", time, [[0] * 3] * 2)
            add(panel, "scale", time, [[0] * 3] * 2)
            add(panel, "translation", time, [[-0.59, -0.12, 0]] * 2)
    clip = dict(name=CYCLE, samplers=[], channels=[])
    add = curve_builder(clip)
    seconds = np.linspace(0, 16, 641)
    times = asset.array(seconds, "SCALAR", bounds=True)
    states = [(cycle(t), *timing(cycle(t))) for t in seconds]
    for s in layout:
        n = s["name"]
        hardware, carriage, panel, swivel, head, covers = tracks[n]
        add(hardware, "scale", times, [[int(p > 0)] * 3 for p, _, _, _ in states], "STEP")
        add(carriage, "translation", times, [[0, -TRAVEL * (1 - r) / 100, 0] for _, _, r, _ in states])
        add(panel, "translation", times, [[-0.59 * o, -0.12 * o, 0] for _, o, _, _ in states])
        add(panel, "scale", times, [[1 - o] * 3 for _, o, _, _ in states])
        aim = [angles(s, CLIPS[0], t / 16) for t in seconds]
        pitch = [v[1] * st[3] for v, st in zip(aim, states)]
        add(
            swivel,
            "rotation",
            times,
            [quat((0, 1, 0), math.remainder(v[0], math.tau) * st[3]) for v, st in zip(aim, states)],
        )
        add(head, "rotation", times, [quat((0, 0, 1), p) for p in pitch])
        ws = [cover_scales(source["geometry"][s["weapon"][3:]], p) for p in pitch]
        for j, cover in enumerate(covers):
            add(cover, "scale", times, [[w[j], 1, 1] for w in ws])
    doc["animations"].insert(0, clip)
    asset.write(target)
    print(ship, len(tracks), "original deck panels fitted, three motion clips", flush=True)


if __name__ == "__main__":
    build(sys.argv[1])
