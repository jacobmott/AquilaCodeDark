"""Replace only cut deck objects in the editable scene and render a matched comparison."""

import json
from pathlib import Path
import shutil
import struct
import sys

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from boarding_review_mesh import chunk
from carrier_battery_hull import ROOT
from carrier_combat_exchange import unpack
from carrier_rig_review import inspect, render
from hull_surface_study import prior, shot

ART = ROOT / "Assets/ShipConcepts/carrier-flush-r315"
RUN = ROOT / ".runtime/carrier-flush-r315"


def edited_objects(original, deck, output):
    old, _ = unpack(original)
    new, binary = unpack(deck)

    def lookup(doc):
        return {n["name"]: doc["meshes"][n["mesh"]]["primitives"] for n in doc["nodes"]}

    a, b = lookup(old), lookup(new)
    changed = {k for k in a.keys() | b.keys() if a.get(k) != b.get(k)}
    nodes = [n for n in new["nodes"] if n["name"] in changed]
    meshes = [new["meshes"][n["mesh"]] for n in nodes]
    for i, n in enumerate(nodes):
        n["mesh"] = i
    new.update(nodes=nodes, meshes=meshes, scenes=[dict(nodes=list(range(len(nodes))))])
    data = chunk(b"JSON", json.dumps(new, separators=(",", ":")).encode(), b" ") + chunk(
        b"BIN\0", binary, b"\0"
    )
    output.write_bytes(struct.pack("<4sII", b"glTF", 2, len(data) + 12) + data)
    return changed.intersection(a)


def review(ship, slug):
    folder = ART / slug
    RUN.mkdir(parents=True, exist_ok=True)
    seats = json.loads((folder / "seats.json").read_bytes())
    source = seats["source"]
    patch = RUN / (slug + "-cut-objects.glb")
    changed = edited_objects(ROOT / source["exchange"]["path"], folder / "deck.glb", patch)
    bpy.ops.wm.open_mainfile(filepath=str(ROOT / source["native"]["path"]))
    scene = bpy.context.scene
    bpy.context.preferences.filepaths.save_version = 0
    for n in changed:
        bpy.data.objects.remove(scene.objects[n], do_unlink=True)
    bpy.ops.import_scene.gltf(filepath=str(patch))
    bpy.ops.import_scene.gltf(filepath=str(folder / "fittings.glb"))
    heads = [o for o in scene.objects if o.name.endswith(" Center hinge")]
    animated = [o for o in scene.objects if o.animation_data and o.name.startswith("Gun")]
    assert len(heads) == 60 and len(animated) == 240
    assert "Modular turret collars" not in scene.objects
    tracks = sorted({t.name for o in animated for t in o.animation_data.nla_tracks})
    prior.stern.setup_render(scene, 12)
    scene.frame_start = 1
    scene.frame_end = round(16 * scene.render.fps / scene.render.fps_base) + 1
    scene.frame_set(1)
    shot(slug, "painting", scene)
    bpy.ops.file.pack_all()
    bpy.ops.wm.save_as_mainfile(filepath=str(folder / (slug + ".blend")))
    render(scene, folder / "gallery.png")
    focus = inspect(scene, ship)
    render(scene, folder / "inspection.png")
    w, h = scene.render.resolution_x, scene.render.resolution_y
    half = scene.camera.data.ortho_scale / 2
    detail = dict(
        label="Turret close-up",
        reference_label="Previous columns",
        image=f"media/r315-{slug}-before.webp",
        crop=[0, 0, w, h],
        focus=list(focus),
        camera=dict(
            camera_to_world=[list(r) for r in scene.camera.matrix_world],
            image_size=[w, h],
            frame=[-half, half, -half * h / w, half * h / w],
        ),
    )
    (folder / "detail.json").write_text(json.dumps(detail, indent=2), encoding="utf8")
    earlier = ROOT / "Assets/ShipConcepts/carrier-articulation-r314" / slug / "inspection.png"
    shutil.copyfile(earlier, folder / "before.png")
    start = [o.matrix_world.copy() for o in heads]
    scene.frame_set(scene.frame_end // 4)
    render(scene, folder / "turned.png")
    moving = sum(
        (m.to_quaternion().rotation_difference(o.matrix_world.to_quaternion()).angle > 0.01)
        for o, m in zip(heads, start)
    )
    shift = max((m.translation - o.matrix_world.translation).length for o, m in zip(heads, start))
    assert moving == 60 and shift < 0.001, (moving, shift)
    (folder / "editable.json").write_text(
        json.dumps(
            dict(
                heads=moving,
                animated_nodes=len(animated),
                clips=tracks,
                max_hinge_motion_m=shift,
                edited_hull_objects=len(changed),
                packed_images=[i.name for i in bpy.data.images if i.packed_file],
            ),
            indent=2,
        ),
        encoding="utf8",
    )
    prior.low.receipt(
        "flush-turrets",
        outputs=[
            folder / (slug + ".blend"),
            folder / (slug + ".glb"),
            folder / "fittings.glb",
            folder / "deck.glb",
            folder / (ship + "Flush.glb"),
            folder / "lining.glb",
            folder / "livery.png",
            *[folder / (n + ".png") for n in ("gallery", "before", "inspection", "turned")],
        ],
        inputs=[
            ROOT / source["native"]["path"],
            ROOT / source["exchange"]["path"],
            earlier,
            ROOT / "Docs/Plans/ShipHulls/carrier-flush-mounts.json",
            ROOT / "Assets/ShipConcepts/carrier-columns-r313/delta-tree/fittings.glb",
        ],
        settings=dict(ship=ship, installed=60, clips=tracks, fixed_hinge=True),
        directory=folder,
        round_number=315,
    )


if __name__ == "__main__":
    review(*sys.argv[sys.argv.index("--") + 1 :])
