"""Build two editable rigid animations with shared gun shapes, ship liveries and paired lift motion."""

import json
import math

from carrier_battery_hull import ROOT, COLUMN_ART
from carrier_battery_layout import column_layout
from carrier_combat_exchange import combine
from carrier_rig_geometry import Gltf, heads, mechanisms, skin

ART = ROOT / "Assets/ShipConcepts/carrier-articulation-r314"
SPEC = ROOT / "Docs/Plans/ShipHulls/carrier-turret-articulation.json"
CLIPS = ("Deck tracking", "Full joint travel")


def neighbours(seats):
    import networkx as nx

    port = [s for s in seats if s["xy"][1] > 0]
    opposite = {s["pair"]: s for s in seats if s["xy"][1] < 0}
    count = len(port)
    graph = nx.Graph()
    for i, a in enumerate(port):
        # A single mirrored station can lift against its opposite. Two nearby stations
        # can instead pair on each side. Minimize their total deck distance.
        graph.add_edge(i, count + i, weight=round(200 * a["xy"][1]))
        for j, b in enumerate(port[:i]):
            distance = math.dist([*a["xy"], a["surface"]["z"]], [*b["xy"], b["surface"]["z"]])
            graph.add_edge(i, j, weight=round(200 * distance))
            graph.add_edge(count + i, count + j, weight=0)
    mates = {}

    def pair(a, b):
        mates[a["name"]] = b["name"]
        mates[b["name"]] = a["name"]

    for i, j in sorted(tuple(sorted(edge)) for edge in nx.min_weight_matching(graph)):
        if i >= count:
            continue
        a = port[i]
        if j >= count:
            pair(a, opposite[a["pair"]])
        else:
            b = port[j]
            pair(a, b)
            pair(opposite[a["pair"]], opposite[b["pair"]])
    assert len(mates) == len(seats) and all(mates[v] == k for k, v in mates.items())
    return mates


def quat(axis, radians):
    s = math.sin(radians * 0.5)
    return [v * s for v in axis] + [math.cos(radians * 0.5)]


def pose(geometry, yaw, pitch, mate, extra_lift):
    along = 0 if mate is None else math.cos(yaw - mate)
    lift = 23 + 19 * along * abs(along) + extra_lift * max(0, along) ** 2
    # The open center of the fork follows the rotating model's vertical silhouette.
    hinge = 11 + geometry["reach"] * abs(math.sin(pitch)) + geometry["depth"] * abs(math.cos(pitch))
    return lift, hinge


def sample(seat, geometry, mate, clip, t, upper_scale, extra_lift):
    phase = (seat["pair"] % 5 - 2) * 0.13
    if clip == CLIPS[1]:
        heading = math.tau * min(2 * t, 1)
        pitch = math.tau * max(2 * t - 1, 0)
    else:
        heading = math.radians(152) * math.sin(math.tau * t)
        pitch = math.radians(12 + 22 * math.sin(math.tau * t + phase))
    yaw = heading - math.radians(seat["yaw"])
    lift, hinge = pose(geometry, heading, pitch, mate, extra_lift)
    lift /= upper_scale
    return (
        quat((0, 1, 0), yaw),
        [1, lift / 100, 1],
        [0, lift * 0.01, 0],
        [1, hinge / 100, 1],
        [0, hinge * 0.01, 0],
        quat((0, 0, 1), pitch),
    )


def build(ship, slug):
    folder = ART / slug
    folder.mkdir(parents=True, exist_ok=True)
    previous = COLUMN_ART / slug
    layout = column_layout(ship)
    seats = layout["seats"][:60]
    meshes = mechanisms()
    models, specs = heads(COLUMN_ART / "delta-tree" / "fittings.glb")
    meshes.update(models)
    atlas, rough, swatches = skin(previous / "collared.glb", ship == "Glacier")
    atlas.save(folder / "livery.png")
    kit = Gltf()
    kit.material(atlas, rough, ship)
    ids = {name: kit.mesh(name, form) for name, form in meshes.items()}
    for name, idx in ids.items():
        kit.node(name, mesh=idx)
    kit.write(folder / (ship + "Rig.glb"))
    kit.doc["nodes"] = []
    kit.doc["scenes"][0]["nodes"] = []
    by_name = {s["name"]: s for s in seats}
    mates = neighbours(seats)
    unit = layout["length_m"] / 1360
    # This sphere contains every head at every hinge angle, including its axle.
    sweep_radius = (
        max(math.hypot(*v) for shape in models.values() for tri in shape.triangles for v in tri) * 0.4 * unit
    )
    scales = {}
    for seat in seats:
        nearest = min(math.dist(seat["xy"], other["xy"]) for other in seats if other is not seat)
        scales[seat["name"]] = min(1, nearest * 0.48 / sweep_radius)
    # At level pitch the barrel is centered over the fork. Allow the shortest head on
    # this deck to pass above the tallest interchangeable head on the partner deck.
    lowest_axis = 11 + min(g["depth"] for g in specs.values())
    highest_top = 11 + 2 * max(g["depth"] for g in specs.values())
    extra = {}
    for n, mate in mates.items():
        grade = by_name[mate]["surface"]["z"] - by_name[n]["surface"]["z"]
        needed = (grade + 1.5) / (0.4 * unit) + highest_top * scales[mate] - lowest_axis * scales[n]
        extra[n] = max(0, needed - 38)
    tracks = []
    samples = 81
    for seat in seats:
        n = seat["name"]
        kind = seat["weapon"][3:]
        scale = 40 * unit
        angle = math.radians(seat["yaw"])
        x, y = seat["xy"]
        z = seat["surface"]["z"]
        root = kit.node(
            ship + " " + n + " " + kind,
            mesh=ids["DeckFoot"],
            scale=[scale] * 3,
            rotation=quat((0, 1, 0), angle),
            translation=[
                x + math.cos(angle) * 0.09 * scale,
                z + 0.08 * scale - 0.85 * unit,
                -y - math.sin(angle) * 0.09 * scale,
            ],
        )
        upper_scale = scales[n]
        swivel = kit.node(n + " Column yaw", root, translation=[-0.09, -0.08, 0], scale=[upper_scale] * 3)
        sleeve = kit.node(n + " Lift sleeve", swivel, mesh=ids["LiftSleeve"])
        cap = kit.node(n + " Sliding cap", swivel, mesh=ids["BearingCap"])
        fork = kit.node(n + " Fork", cap, mesh=ids["OpenFork"])
        gun = kit.node(n + " Center hinge", cap, mesh=ids["Head" + kind])
        targets = [
            (swivel, "rotation"),
            (sleeve, "scale"),
            (cap, "translation"),
            (fork, "scale"),
            (gun, "translation"),
            (gun, "rotation"),
        ]
        mate = by_name.get(mates.get(n))
        direction = math.atan2(mate["xy"][1] - y, mate["xy"][0] - x) if mate else None
        tracks.append((seat, specs[kind], direction, targets, upper_scale, extra[n]))
        for (target, prop), value in zip(
            targets, sample(seat, specs[kind], direction, CLIPS[0], 0, upper_scale, extra[n])
        ):
            kit.doc["nodes"][target][prop] = value
    kit.doc["animations"] = []
    times = [16 * i / (samples - 1) for i in range(samples)]
    time_id = kit.array(times, "SCALAR", bounds=True)
    for clip in CLIPS:
        samplers, channels = [], []
        for seat, geometry, mate, targets, upper_scale, extra_lift in tracks:
            poses = [sample(seat, geometry, mate, clip, t / 16, upper_scale, extra_lift) for t in times]
            for k, (node, prop) in enumerate(targets):
                idx = kit.array([p[k] for p in poses], "VEC4" if prop == "rotation" else "VEC3")
                channels.append(dict(sampler=len(samplers), target=dict(node=node, path=prop)))
                samplers.append(dict(input=time_id, output=idx, interpolation="LINEAR"))
        kit.doc["animations"].append(dict(name=clip, channels=channels, samplers=samplers))
    kit.write(folder / "fittings.glb")
    combine(previous / "collared.glb", folder / "fittings.glb", folder / (slug + ".glb"))
    return specs, dict(
        mates=mates,
        upper_scale=scales,
        extra_lift=extra,
        full_turn_radius_m=sweep_radius,
        skin_sources=swatches,
    )


if __name__ == "__main__":
    ships = {}
    prior = None
    for ship, slug in (("Delta", "delta-tree"), ("Glacier", "glacier-tongue")):
        geometry, ships[ship] = build(ship, slug)
        if prior is not None:
            assert geometry == prior
        prior = geometry
    SPEC.write_bytes((json.dumps(dict(geometry=geometry, ships=ships), indent=2) + "\n").encode())
    print({ship: len(s["mates"]) for ship, s in ships.items()}, geometry)
