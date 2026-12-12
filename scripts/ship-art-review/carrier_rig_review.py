"""Save editable animated review scenes and their matched deck views."""

import json
from pathlib import Path
import sys

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from carrier_battery_hull import COLUMN_ART, ROOT
from hull_surface_study import camera, prior, shot


def inspect(scene, ship):
    focus = (218, -93, 87) if ship == "Delta" else (125, -66, 145)
    camera(scene, focus, (0.66, -1, 0.50), 235 if ship == "Delta" else 216, (1200, 700))
    return focus


def render(scene, path):
    bpy.context.view_layer.update()
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)


def review(ship, slug):
    folder = ROOT / "Assets/ShipConcepts/carrier-articulation-r314" / slug
    previous = COLUMN_ART / slug
    bpy.ops.wm.open_mainfile(filepath=str(previous / (slug + ".blend")))
    scene = bpy.context.scene
    bpy.context.preferences.filepaths.save_version = 0
    prior.stern.setup_render(scene, 12)
    focus = inspect(scene, ship)
    render(scene, folder / "before.png")
    previous_guns = [obj for obj in scene.objects if obj.name.startswith(ship + " Gun")]
    assert len(previous_guns) == 60
    for obj in previous_guns:
        bpy.data.objects.remove(obj, do_unlink=True)
    bpy.ops.import_scene.gltf(filepath=str(folder / "fittings.glb"))
    hinges = [o for o in scene.objects if " Center hinge" in o.name]
    assert len(hinges) == 60
    animated = [o for o in scene.objects if o.animation_data and o.name.startswith("Gun")]
    assert len(animated) == 300, len(animated)
    track_names = sorted({t.name for o in animated for t in o.animation_data.nla_tracks})
    actions = sorted({o.animation_data.action.name for o in animated if o.animation_data.action})
    print("ANIMATION_IMPORT", track_names, actions, flush=True)
    scene.frame_start = 1
    scene.frame_end = round(16 * scene.render.fps / scene.render.fps_base) + 1
    scene.frame_set(1)
    shot(slug, "painting", scene)
    bpy.ops.file.pack_all()
    bpy.ops.wm.save_as_mainfile(filepath=str(folder / (slug + ".blend")))
    render(scene, folder / "gallery.png")
    inspect(scene, ship)
    width, height = scene.render.resolution_x, scene.render.resolution_y
    half = scene.camera.data.ortho_scale / 2
    detail = dict(
        label="Turret close-up",
        reference_label="Earlier fixed turrets",
        image=f"media/r314-{slug}-before.webp",
        crop=[0, 0, width, height],
        focus=list(focus),
        camera=dict(
            camera_to_world=[list(r) for r in scene.camera.matrix_world],
            image_size=[width, height],
            frame=[-half, half, -half * height / width, half * height / width],
        ),
    )
    (folder / "detail.json").write_text(json.dumps(detail, indent=2), encoding="utf8")
    scene.frame_set(1)
    render(scene, folder / "inspection.png")
    init = [o.matrix_world.copy() for o in hinges]
    scene.frame_set(scene.frame_end // 4)
    render(scene, folder / "turned.png")
    moving = sum(a != o.matrix_world for a, o in zip(init, hinges))
    assert moving == 60, (moving, track_names, actions)
    info = dict(
        animated_nodes=len(animated),
        moving_heads=moving,
        animations=track_names,
        actions=actions,
        frame_end=scene.frame_end,
        packed_images=[i.name for i in bpy.data.images if i.packed_file],
    )
    (folder / "editable.json").write_text(json.dumps(info, indent=2), encoding="utf8")
    prior.low.receipt(
        "articulated-turrets",
        outputs=[
            folder / (slug + ".blend"),
            folder / (slug + ".glb"),
            folder / "fittings.glb",
            folder / (ship + "Rig.glb"),
            folder / "livery.png",
            *[folder / (v + ".png") for v in ("gallery", "inspection", "before", "turned")],
        ],
        inputs=[
            previous / (slug + ".blend"),
            previous / "collared.glb",
            previous / "fittings.glb",
            ROOT / "Docs/Plans/ShipHulls/carrier-turret-articulation.json",
        ],
        settings=dict(ship=ship, installed=60, clips=["Deck tracking", "Full joint travel"]),
        directory=folder,
        round_number=314,
    )


if __name__ == "__main__":
    review(*sys.argv[sys.argv.index("--") + 1 :])
