"""Build the flush, fixed-height fittings and the two complete animated review hulls."""

import json
import math
import sys

import numpy as np

from carrier_battery_hull import ART as DECK_SOURCE, COLUMN_ART, ROOT, record
from carrier_battery_layout import PLAN
from carrier_combat_exchange import combine
from carrier_flush_deck import cut
from carrier_flush_geometry import B, HINGE, LEAF, cover_scales, parts, rotation, station_frames
from carrier_flush_paint import sample_deck
from carrier_rig_build import CLIPS, quat
from carrier_rig_geometry import Gltf, heads, skin

ART = ROOT / "Assets/ShipConcepts/carrier-flush-r315"
SPEC = PLAN.with_name("carrier-flush-mounts.json")
SHIPS = {"Delta": "delta-tree", "Glacier": "glacier-tongue"}


def write(path, data):
    path.write_bytes((json.dumps(data, indent=2, ensure_ascii=False) + "\n").encode())


def angles(seat, clip, t):
    if clip == CLIPS[1]:
        return math.tau * min(2 * t, 1) - math.radians(seat["yaw"]), math.tau * max(2 * t - 1, 0)
    heading = math.radians(152) * math.sin(math.tau * t) - math.radians(seat["yaw"])
    pitch = math.radians(24 * math.sin(math.tau * t) * math.cos((seat["pair"] % 5 - 2) * 0.13))
    return heading, pitch


def build(ship):
    slug = SHIPS[ship]
    folder = ART / slug
    folder.mkdir(parents=True, exist_ok=True)
    layout = json.loads(PLAN.read_bytes())["ships"][ship]
    source = json.loads((DECK_SOURCE / slug / "seats.json").read_bytes())["source"]
    exchange = ROOT / source["exchange"]["path"]
    assert record(exchange) == source["exchange"]
    stations = station_frames(layout, json.loads((folder / "surface.json").read_bytes()))
    deck = folder / "cut.glb"
    lining, changes = cut(exchange, stations, deck)
    atlas, rough, swatches = skin(exchange, ship == "Glacier")
    deck_colors = sample_deck(exchange, stations, atlas)
    atlas.save(folder / "livery.png")
    liner = Gltf()
    liner.material(atlas, rough, ship + "Deck")
    liner.node("Inset deck lining", mesh=liner.mesh("Inset deck lining", lining))
    liner.write(folder / "lining.glb")
    combine(deck, folder / "lining.glb", folder / "deck.glb")
    models, geometry = heads(COLUMN_ART / "delta-tree" / "fittings.glb")
    kit = Gltf()
    kit.material(atlas, rough, ship)
    meshes = parts(0) | parts(1) | parts(2) | models
    ids = {n: kit.mesh(n, m) for n, m in meshes.items()}
    for name, index in ids.items():
        kit.node(name, mesh=index)
    kit.write(folder / (ship + "Flush.glb"))
    kit.doc["nodes"] = []
    kit.doc["scenes"][0]["nodes"] = []
    tracks = []
    for s in layout["seats"][:60]:
        n = s["name"]
        station = stations[n]
        root = kit.node(
            ship + " " + n + " " + s["weapon"][3:],
            mesh=ids["InsetRace"],
            translation=(B @ station["center"]).tolist(),
            rotation=rotation(B @ station["axes"] @ B.T),
            scale=[100 * station["metres_per_unit"]] * 3,
        )
        suffix = str(station["deck_finish"]) if station["deck_finish"] else ""
        yaw, pitch = angles(s, CLIPS[0], 0)
        swivel = kit.node(
            n + " Deck swivel", root, mesh=ids["DeckSaddle" + suffix], rotation=quat((0, 1, 0), yaw)
        )
        head = kit.node(
            n + " Center hinge",
            swivel,
            mesh=ids["Head" + s["weapon"][3:]],
            translation=[0, HINGE / 100, 0],
            rotation=quat((0, 0, 1), pitch),
        )
        covers = []
        widths = cover_scales(geometry[s["weapon"][3:]], pitch)
        for side, width in zip((1, -1), widths):
            cover = kit.node(
                n + (" Forward cover" if side == 1 else " Aft cover"),
                swivel,
                mesh=ids["DeckCover" + suffix],
                translation=[side * LEAF / 100, 0, 0],
                rotation=quat((0, 1, 0), 0 if side == 1 else math.pi),
                scale=[width, 1, 1],
            )
            covers.append(cover)
        tracks.append((s, swivel, head, covers))
    times = np.linspace(0, 16, 81).tolist()
    time_id = kit.array(times, "SCALAR", bounds=True)
    kit.doc["animations"] = []
    dense = np.linspace(0, 16, 641).tolist()
    cover_time = kit.array(dense, "SCALAR", bounds=True)
    for clip in CLIPS:
        channels, samplers = [], []
        for s, swivel, head, covers in tracks:
            poses = [angles(s, clip, t / 16) for t in times]
            for j, (node, axis) in enumerate(((swivel, (0, 1, 0)), (head, (0, 0, 1)))):
                values = [quat(axis, p[j]) for p in poses]
                output = kit.array(values, "VEC4")
                channels.append(dict(sampler=len(samplers), target=dict(node=node, path="rotation")))
                samplers.append(dict(input=time_id, output=output, interpolation="LINEAR"))
            # Dense coverage around the short opening stroke keeps the covers clear between keyframes.
            widths = [cover_scales(geometry[s["weapon"][3:]], angles(s, clip, t / 16)[1]) for t in dense]
            for j, node in enumerate(covers):
                output = kit.array([[w[j], 1.0, 1.0] for w in widths], "VEC3")
                channels.append(dict(sampler=len(samplers), target=dict(node=node, path="scale")))
                samplers.append(dict(input=cover_time, output=output, interpolation="LINEAR"))
        kit.doc["animations"].append(dict(name=clip, channels=channels, samplers=samplers))
    kit.write(folder / "fittings.glb")
    combine(folder / "deck.glb", folder / "fittings.glb", folder / (slug + ".glb"))
    write(
        folder / "seats.json",
        dict(
            geometry=geometry,
            ship=ship,
            stations=stations,
            deck_colors=deck_colors,
            cut=changes,
            skin_sources=swatches,
            source=source,
        ),
    )
    print(
        ship,
        len(stations),
        "flush seats",
        sum(c["cut_faces"] for c in changes.values()),
        "source faces cut",
        flush=True,
    )


if __name__ == "__main__":
    if sys.argv[1] == "plan":
        ships = {s: json.loads((ART / k / "seats.json").read_bytes()) for s, k in SHIPS.items()}
        assert ships["Delta"]["geometry"] == ships["Glacier"]["geometry"]
        write(
            SPEC,
            dict(
                geometry=ships["Delta"]["geometry"],
                hinge_height=HINGE,
                ships={s: v["stations"] for s, v in ships.items()},
            ),
        )
    else:
        build(sys.argv[1])
