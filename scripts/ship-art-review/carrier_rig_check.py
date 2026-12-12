"""Reopen each editable carrier and check the displayed neighboring heads through both motion clips."""

import json
import math
from pathlib import Path
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

folder = Path(bpy.data.filepath).parent
scene = bpy.context.scene
parts = [o for o in scene.objects if o.animation_data and o.name.startswith("Gun")]
heads = sorted((o for o in parts if " Center hinge" in o.name), key=lambda o: o.name)
assert len(parts) == 300 and len(heads) == 60
shape = {}
for o in heads:
    if o.data not in shape:
        o.data.calc_loop_triangles()
        shape[o.data] = (
            [v.co.copy() for v in o.data.vertices],
            [tuple(t.vertices) for t in o.data.loop_triangles],
        )
candidates = []
for i, a in enumerate(heads):
    seat = a.parent.parent.parent.matrix_world.translation
    for j, b in enumerate(heads[:i]):
        other = b.parent.parent.parent.matrix_world.translation
        reach = sum(max(v.length for v in shape[h.data][0]) * h.matrix_world.to_scale().x for h in (a, b))
        if math.hypot(seat.x - other.x, seat.y - other.y) < 1.75 * reach:
            candidates.append((i, j))
near = {i for pair in candidates for i in pair}
result = {}
for clip in ("Deck tracking", "Full joint travel"):
    for o in parts:
        anim = o.animation_data
        anim.action = None
        for track in anim.nla_tracks:
            track.mute = track.name != clip
    positions = []
    smallest_gap = math.inf
    for step in range(41):
        scene.frame_set(1 + round((scene.frame_end - 1) * step / 40))
        transforms = [o.matrix_world.copy() for o in heads]
        positions.append(transforms)
        trees = {}
        for i in near:
            o = heads[i]
            vertices, triangles = shape[o.data]
            trees[i] = BVHTree.FromPolygons(
                [transforms[i] @ v for v in vertices], triangles, all_triangles=True
            )
        for i, j in candidates:
            assert not trees[i].overlap(trees[j]), (clip, step, heads[i].name, heads[j].name)
        for i, o in enumerate(heads):
            # The top of the transverse platform is 9.2 model units above the cap.
            vertices, _ = shape[o.data]
            bottom = min((transforms[i] @ v).z for v in vertices)
            cap = o.parent.matrix_world
            smallest_gap = min(smallest_gap, bottom - (cap @ Vector((0, 0, 0.092))).z)
    assert smallest_gap >= -0.002, (clip, smallest_gap)
    moved = sum(any(at[i] != positions[0][i] for at in positions[1:]) for i in range(60))
    assert moved == 60, (clip, moved)
    result[clip] = dict(
        poses=41,
        heads=moved,
        possible_neighbors=len(candidates),
        neighbor_checks=41 * len(candidates),
        overlaps=0,
        smallest_platform_gap_m=round(smallest_gap, 4),
    )
# A sideways gap alone is insufficient when the two feet sit on different decks.
# Inspect actual animated mesh heights as each gun turns over its assigned partner.
spec_path = Path(__file__).resolve().parents[2] / "Docs/Plans/ShipHulls/carrier-turret-articulation.json"
ship = "Delta" if folder.name == "delta-tree" else "Glacier"
mates = json.loads(spec_path.read_bytes())["ships"][ship]["mates"]
by_name = {o.name.split()[0]: o for o in heads}
strip = next(t for t in heads[0].animation_data.nla_tracks if t.name == "Full joint travel").strips[0]
gaps = []
for station, partner in mates.items():
    gun, neighbor = by_name[station], by_name[partner]
    delta = neighbor.parent.parent.matrix_world.translation - gun.parent.parent.matrix_world.translation
    delta.z = 0
    direction = math.atan2(delta.y, delta.x) % math.tau
    frame = strip.frame_start + 0.5 * (strip.frame_end - strip.frame_start) * direction / math.tau
    scene.frame_set(math.floor(frame), subframe=frame - math.floor(frame))
    facing = (gun.matrix_world.to_quaternion() @ Vector((1, 0, 0))).normalized()
    assert facing.dot(delta.normalized()) > 0.9999, (station, direction, frame, facing)
    top = max((neighbor.matrix_world @ v).z for v in shape[neighbor.data][0])
    gaps.append(gun.matrix_world.translation.z - top)
assert len(gaps) == 60 and min(gaps) > 1.0, (ship, min(gaps))
result["level_pass"] = dict(directions=len(gaps), smallest_gap_m=round(min(gaps), 4))
(folder / "travel-check.json").write_text(json.dumps(result, indent=2), encoding="utf8")
print("TRAVEL CHECK", result)
