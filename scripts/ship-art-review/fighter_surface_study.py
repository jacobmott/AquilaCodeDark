"""Separate fighter shape study. Run in Blender 5.3, background, scripts disabled.

Use -- trial 1100 16 painting,top,port,plain Delta Glacier. No game imports.
Trial baseline, normals and soft are controls. Other alphanumeric names make
fresh shaped hulls. Append the name of a previous trial after a plus sign to
reopen that study and render the saved export, e.g. check+contour.
"""

import hashlib
import json
import math
import os
import sys
from datetime import datetime, timezone
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[2]
BASE = ROOT / "Assets/ShipConcepts/fighter-surface-r37"
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).parent))
read = lambda f: json.loads(f.read_bytes())
ART = read(ROOT / "Docs/Plans/ShipHulls/carrier-fighter-art-sources.json")["ships"]
KIT = read(ROOT / "Docs/Testing/native-crew-runtime.json")["carriers"]


def checked(f, sha):
    p = ROOT / f
    assert hashlib.sha256(p.read_bytes()).hexdigest() == sha, p
    return p


def write(p, v):
    with p.open("x", encoding="utf-8", newline="\n") as f:
        json.dump(v, f, indent=2)


def receipt(folder, tag, sources, outputs, settings):
    relative = lambda f: os.path.relpath(f, folder).replace("\\", "/")
    row = {
        "id": f"aquila-fighter-surface-r37-{folder.parent.name}-{folder.name}-{tag}",
        "provider": "local",
        "model": "Blender " + bpy.app.version_string,
        "prompt": None,
        "settings": settings,
        "status": "succeeded",
        "inputs": [{"path": relative(p), "role": k} for k, p in sources],
        "outputs": [relative(f) for f in outputs],
        "created_at": datetime.now(timezone.utc).isoformat(),
        "note": "Native geometry and studio inspection. No provider request.",
    }
    write(
        folder / (tag + ".ledger-record.json"),
        {"schema": "asset-ledger.record/1", "project": "aquila-code-dark-game", "jobs": [row]},
    )


def load_kit(side, trial):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    source = KIT[side]["kit"]
    path = checked(source["file"], source["sha256"])
    assert "FINISHED" in bpy.ops.import_scene.gltf(filepath=str(path), import_shading="NORMALS")
    shell = bpy.data.objects["FighterHull"]
    pilot = bpy.data.objects["Pilot"]
    # Only the intact visual is under review. Other assets stay in their original kit.
    for o in list(bpy.context.scene.objects):
        if o not in (shell, pilot):
            bpy.data.objects.remove(o, do_unlink=True)
    if trial in ("normals", "soft"):
        from fighter_surface_normals import blend

        blend(shell, trial == "soft")
    elif trial != "baseline":
        import fighter_surface_forms as forms

        # Retain the existing seat, coaming, cabin, glass and seated pilot at their exact transforms.
        bm = bmesh.new()
        bm.from_mesh(shell.data)

        def retained(f):
            name = shell.data.materials[f.material_index].name
            return name.startswith(("Finish_", "FlightGlass", "Inset"))

        bmesh.ops.delete(bm, geom=[f for f in bm.faces if not retained(f)], context="FACES")
        bm.to_mesh(shell.data)
        bm.free()
        shell.name = shell.data.name = "Crew cabin"
        bpy.ops.object.select_all(action="DESELECT")
        shell.select_set(True)
        bpy.context.view_layer.objects.active = shell
        bpy.ops.object.material_slot_remove_unused()
        forms.build(side)
    bpy.context.view_layer.update()
    return path


def framing(scene, side, label):
    # One fixed estimated camera per painting, applied unchanged to all passes.
    delta = side == "Delta"
    data = bpy.data.cameras.new(label)
    camera = bpy.data.objects.new(label, data)
    scene.collection.objects.link(camera)
    scene.camera = camera
    a, e, scale, midx, midy = (33.25, 26.6, 35.0, 520.0, 628.0) if delta else (40.6, 28.55, 36.9, 608.0, 565.0)
    radius = 180.0 if delta else 111.7
    data.type = "ORTHO" if delta else "PERSP"
    data.ortho_scale = 1254.0 / scale
    data.lens = radius * data.sensor_width * scale / 1254.0
    data.shift_x = (627.0 - midx) / 1254.0
    data.shift_y = (midy - 627.0) / 1254.0
    data.clip_end = 1000.0
    cam_target = Vector()
    if label in ("top", "port"):
        data.type = "ORTHO"
        data.shift_x = data.shift_y = 0.0
        data.ortho_scale = (38.0 if delta else 41.0) / 0.8
        if label == "top":
            camera.location = (0, 0, radius)
            camera.rotation_euler = (0, 0, -math.pi / 2)
        else:
            camera.location = (0, radius, 0)
            camera.rotation_euler = (math.pi / 2, 0, math.pi)
    else:
        if label == "crew":
            a, e = 17.0, 35.0
            cam_target = Vector((5.81, 0.0, 4.4) if delta else (0.56, 0.0, 3.83))
            data.shift_x = data.shift_y = 0.0
            data.ortho_scale = 8.7
            data.lens = data.sensor_width * radius / 8.7
        if label in ("rake", "below", "tail"):
            a, e = {"rake": (130.0, 18.0), "below": (32.0, -35.0), "tail": (151.0, 19.0)}[label]
            data.shift_x = data.shift_y = 0.0
            data.ortho_scale = 49.0
            data.lens = data.sensor_width * radius / 49.0
        a, e = math.radians(a), math.radians(e)
        camera.location = (
            cam_target + Vector((math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e))) * radius
        )
        camera.rotation_euler = (cam_target - camera.location).to_track_quat("-Z", "Y").to_euler()
    bpy.context.view_layer.update()
    return camera


def studio(scene, size, samples):
    scene.render.engine = "CYCLES"
    scene.cycles.samples = samples
    scene.cycles.max_bounces = 5
    scene.cycles.transparent_max_bounces = 10
    scene.cycles.use_denoising = True
    devices = bpy.context.preferences.addons["cycles"].preferences
    if any(d.type == "OPTIX" for d in devices.get_devices_for_type("OPTIX")):
        devices.compute_device_type = "OPTIX"
        for d in devices.devices:
            d.use = d.type == "OPTIX"
        scene.cycles.device = "GPU"
    scene.render.resolution_percentage = 100
    scene.render.resolution_x = scene.render.resolution_y = size
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGB"
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    world = scene.world = bpy.data.worlds.new("Slate studio")
    bg = world.node_tree.nodes.get("Background")
    bg.inputs[0].default_value = (0.16, 0.176, 0.22, 1)
    bg.inputs[1].default_value = 0.47

    def light(name, pos, power, extent, width, color):
        light = bpy.data.lights.new(name, "AREA")
        light.shape = "RECTANGLE"
        light.size, light.size_y = extent, width
        light.energy, light.color = power, color
        lamp = bpy.data.objects.new(name, light)
        scene.collection.objects.link(lamp)
        lamp.location = pos
        lamp.rotation_euler = (-Vector(pos)).to_track_quat("-Z", "Y").to_euler()

    light("Key", (19, -22, 35), 31500, 36, 16, (1.0, 0.915, 0.84))
    light("White card", (-5, 24, 26), 15500, 28, 9, (0.82, 0.877, 1))
    light("Rim", (-32, -18, 18), 29500, 30, 4.0, (0.73, 0.82, 1))
    light("Bow", (36, 16, 2), 7000, 19, 9, (1.0, 0.89, 0.76))


def reopen(original, folder, sources):
    import numpy as np

    def inspect():
        result = {}
        for obj in bpy.context.scene.objects:
            if obj.type != "MESH":
                continue
            assert obj.matrix_world.is_identity, obj.name
            m = obj.data
            m.calc_loop_triangles()
            xyz = np.array([v.co[:] for v in m.vertices])
            assert np.isfinite(xyz).all()
            # Re-export can split vertices on material boundaries. Compare the
            # full set of world positions attached to each part, ignoring repeats.
            result[obj.name] = (len(m.loop_triangles), np.unique(xyz, axis=0))
        return result

    native = folder.parent / original / "study.blend"
    export = native.with_suffix(".glb")
    for p, tag in [(native, "native"), (export, "exchange")]:
        assert read(p.with_name(tag + ".ledger-record.json"))["jobs"][0]["outputs"] == [p.name]
        sources.append((tag, p))
    assert "FINISHED" in bpy.ops.wm.open_mainfile(filepath=str(native), load_ui=False, use_scripts=False)
    first = inspect()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    assert "FINISHED" in bpy.ops.import_scene.gltf(filepath=str(export), import_shading="NORMALS")
    second = inspect()
    assert set(first) == set(second)
    for name, (count, positions) in first.items():
        other, coords = second[name]
        assert count == other and np.array_equal(positions, coords), (
            name,
            count,
            other,
            positions.shape,
            coords.shape,
        )
    write(
        folder / "reopened.json",
        {
            "files": {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in (native, export)},
            "sameUniquePositionsByNode": True,
            "triangles": {k: v[0] for k, v in first.items()},
        },
    )


def run(side, trial, labels, size, samples):
    trial, _, original = trial.partition("+")
    key = "delta-tree" if side == "Delta" else "glacier-tongue"
    folder = BASE / key / trial
    folder.mkdir(parents=True, exist_ok=False)
    sources = [("Study recipe", Path(__file__).resolve())]
    if original:
        reopen(original, folder, sources)
    else:
        sources.append(("Installed kit source", load_kit(side, trial)))
    for tag in ("concept", "sheet"):
        ref = ART[key][tag]
        sources.append((tag, checked(ref["path"], ref["sha256"])))
    if not original and trial != "baseline":
        module = "fighter_surface_normals" if trial in ("normals", "soft") else "fighter_surface_forms"
        sources.append(("Surface recipe", Path(__file__).resolve().with_name(module + ".py")))
    scene = bpy.context.scene
    studio(scene, size, samples)
    framing(scene, side, "painting")
    if not original and trial != "baseline":
        objects = [o for o in scene.objects if o.type == "MESH"]
        bpy.ops.object.select_all(action="DESELECT")
        for o in objects:
            o.select_set(True)
        out = folder / "study.glb"
        assert "FINISHED" in bpy.ops.export_scene.gltf(
            filepath=str(out),
            use_selection=True,
            export_format="GLB",
            export_apply=True,
            export_texcoords=True,
            export_normals=True,
            export_animations=False,
            export_cameras=False,
            export_lights=False,
        )
        receipt(
            folder,
            "exchange",
            sources,
            [out],
            {"units": "m", "forward": "X", "port": "Y", "objects": len(objects)},
        )
        native = folder / "study.blend"
        assert "FINISHED" in bpy.ops.wm.save_as_mainfile(filepath=str(native), compress=True, check_existing=False)
        receipt(folder, "native", sources, [native], {"units": "m"})
    # Matched presentation only. The stored glass uses the original material.
    glass = bpy.data.materials["FlightGlass"].node_tree.nodes.get("Principled BSDF").inputs
    glass["Alpha"].default_value = 0.41
    glass["Base Color"].default_value = (0.055, 0.088, 0.137, 1)
    glass["Metallic"].default_value = 0.35
    clay = bpy.data.materials.new("Neutral test surface")
    c = clay.node_tree.nodes.get("Principled BSDF").inputs
    c["Base Color"].default_value = (0.34, 0.37, 0.41, 1)
    c["Metallic"].default_value = 0.32
    c["Roughness"].default_value = 0.28
    for name in labels:
        cam = framing(scene, side, name)
        scene.view_layers[0].material_override = clay if name in ("plain", "rake") else None
        path = folder / (name + ".png")
        scene.render.filepath = str(path)
        assert "FINISHED" in bpy.ops.render.render(write_still=True)
        receipt(
            folder,
            name,
            sources,
            [path],
            {
                "samples": samples,
                "width": size,
                "lens": cam.data.lens,
                "scale": cam.data.ortho_scale,
                "projection": cam.data.type,
                "shift": [cam.data.shift_x, cam.data.shift_y],
                "worldFromCamera": [list(s) for s in cam.matrix_world],
                "neutral": bool(scene.view_layers[0].material_override),
                "glass": "Same studio tint and opacity for each lit preview",
            },
        )
        print("Rendered", path, flush=True)


if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--") + 1 :]
    name, size, samples, labels, *sides = args
    assert len(name.split("+")) <= 2 and all(n.isalnum() for n in name.split("+"))
    assert sides and set(sides) <= {"Delta", "Glacier"}
    for side in sides:
        run(side, name, labels.split(","), int(size), int(samples))
