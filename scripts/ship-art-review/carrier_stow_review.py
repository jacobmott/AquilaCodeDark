"""Save editable deployments and matched cruise, opening and firing views."""

import json
from pathlib import Path
import sys

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from carrier_battery_hull import ROOT
from carrier_combat_exchange import unpack
from carrier_rig_review import inspect, render
from hull_surface_study import prior, shot


def review(ship, slug):
    folder = ROOT / "Assets/ShipConcepts/carrier-stow-r316" / slug
    source = json.loads((ROOT / "Assets/ShipConcepts/carrier-flush-r315" / slug / "seats.json").read_bytes())[
        "source"
    ]
    bpy.ops.wm.open_mainfile(filepath=str(ROOT / source["native"]["path"]))
    scene = bpy.context.scene
    bpy.context.preferences.filepaths.save_version = 0
    prior.stern.setup_render(scene, 12)
    focus = inspect(scene, ship)
    render(scene, folder / "original.png")
    original, _ = unpack(ROOT / source["exchange"]["path"])
    for n in original["nodes"]:
        bpy.data.objects.remove(scene.objects[n["name"]], do_unlink=True)
    bpy.ops.import_scene.gltf(filepath=str(folder / (slug + ".glb")))
    scene.frame_start = 0
    fps = scene.render.fps / scene.render.fps_base
    scene.frame_end = round(16 * fps)
    scene.frame_set(0)
    covers = [o for o in scene.objects if o.name.endswith(" Hull hatch")]
    hardware = [o for o in scene.objects if o.name.endswith(" Inner fitting")]
    heads = [o for o in scene.objects if o.name.endswith(" Center hinge")]
    assert len(covers) == len(heads) == len(hardware) == 60

    def sample():
        return dict(
            hatches=[round(o.scale.x, 5) for o in covers],
            interiors=[round(o.scale.x, 5) for o in hardware],
            carriages=[round(o.location.z, 5) for o in scene.objects if o.name.endswith(" Carriage")],
        )

    study = {}
    for t, name in ((0, "cruise"), (2.95, "opening"), (4.5, "firing"), (15, "returned")):
        scene.frame_set(round(t * fps))
        study[name] = sample()
        render(scene, folder / (name + ".png"))
    assert max(study["cruise"]["interiors"]) == 0 and min(study["cruise"]["hatches"]) == 1
    assert max(study["firing"]["hatches"]) == 0 and min(study["firing"]["interiors"]) == 1
    assert study["cruise"] == study["returned"]
    w, h = scene.render.resolution_x, scene.render.resolution_y
    half = scene.camera.data.ortho_scale / 2
    detail = dict(
        label="Turret close-up",
        reference_label="Cruising deck",
        image=f"media/r316-{slug}-cruise.webp",
        crop=[0, 0, w, h],
        focus=list(focus),
        camera=dict(
            camera_to_world=[list(r) for r in scene.camera.matrix_world],
            image_size=[w, h],
            frame=[-half, half, -half * h / w, half * h / w],
        ),
    )
    (folder / "detail.json").write_text(json.dumps(detail, indent=2), encoding="utf8")
    scene.frame_set(0)
    shot(slug, "painting", scene)
    render(scene, folder / "gallery.png")
    bpy.ops.file.pack_all()
    bpy.ops.wm.save_as_mainfile(filepath=str(folder / (slug + ".blend")))
    (folder / "editable.json").write_text(json.dumps(study, indent=2), encoding="utf8")
    prior.low.receipt(
        "stowing-turrets",
        outputs=[
            folder / (slug + ".blend"),
            folder / (slug + ".glb"),
            folder / "deck.glb",
            folder / (ship + "Panels.glb"),
            folder / (ship + "Wells.glb"),
            *[
                folder / (v + ".png")
                for v in ("original", "cruise", "opening", "firing", "returned", "gallery")
            ],
        ],
        inputs=[
            ROOT / source["exchange"]["path"],
            ROOT / source["native"]["path"],
            ROOT / "Assets/ShipConcepts/carrier-flush-r315" / slug / "fittings.glb",
            ROOT / "Docs/Plans/ShipHulls/carrier-flush-mounts.json",
        ],
        settings=dict(ship=ship, stations=60, deploy_seconds=1.5),
        directory=folder,
        round_number=316,
    )


if __name__ == "__main__":
    review(*sys.argv[sys.argv.index("--") + 1 :])
