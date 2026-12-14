"""Blender 5.3. Stage the reviewed fighter surfaces for the isolated Windows trial.
Run from the repo root with -- TAG [--finish]. Never opens or replaces an Unreal asset.
"""

import hashlib
import json
import os
import sys
from contextlib import nullcontext
from datetime import datetime, timezone
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from mathutils.geometry import barycentric_transform

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).parent))
from fighter_studio_fit import split_part

ROOT = Path(__file__).resolve().parents[2]
SOURCES = json.loads((ROOT / "Docs/Testing/native-fighter-surfaces.json").read_bytes())[
    "carriers"
]
ROOM = ("Cradle", "Guide", "Landing", "Ribs", "ShopLiner")


def sha(p):
    with p.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def save(p, data):
    with p.open("x", encoding="utf-8", newline="\n") as f:
        json.dump(data, f, ensure_ascii=False, indent=2)
        f.write("\n")


def joined(name, objects):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        assert obj.matrix_world.is_identity
        obj.select_set(True)
    dest = objects[0]
    bpy.context.view_layer.objects.active = dest
    if len(objects) > 1:
        assert "FINISHED" in bpy.ops.object.join()
    dest.name = dest.data.name = name
    assert dest.name == name
    bpy.ops.object.material_slot_remove_unused()
    return dest


def duplicate(o):
    n = bpy.data.objects.new("Section", o.data.copy())
    bpy.context.scene.collection.objects.link(n)
    return n


def fittings(cabin, half):
    # The inset lights belong to the wings. Keep glass, seat and both cockpit rims whole.
    part = duplicate(cabin)
    bm = bmesh.new()
    bm.from_mesh(part.data)

    def section(f):
        center = f.calc_center_median()
        if (
            part.data.materials[f.material_index].name.startswith("Inset")
            and abs(center.y) > 5
        ):
            return 1 if center.y > 0 else -1
        return 0

    bmesh.ops.delete(
        bm, geom=[f for f in bm.faces if section(f) != half], context="FACES"
    )
    bm.to_mesh(part.data)
    bm.free()
    return part


def segments(side, shell, cabin):
    mesh = shell.data
    mesh.calc_loop_triangles()
    xyz = [v.co.copy() for v in mesh.vertices]
    tris = [(tuple(t.vertices), tuple(t.loops)) for t in mesh.loop_triangles]
    normals = [v.vector.copy() for v in mesh.corner_normals]
    tree = BVHTree.FromPolygons(xyz, [v for v, _ in tris], all_triangles=True)

    def mapped(p):
        hit, n, i, _ = tree.find_nearest(p)
        vertices, loops = tris[i]
        normal = barycentric_transform(
            hit, *(xyz[k] for k in vertices), *(normals[k] for k in loops)
        )
        return normal.normalized() if normal.length_squared > 0.000001 else n

    # Use the previous shop assembly planes. The complete craft is never bisected.
    reference = SOURCES[side]["original"]["plan"]["boundsM"]
    y = (reference[1][1] - reference[0][1]) * 0.16
    planes = [
        (Vector((0, s * y, 0)), Vector((0.065, s, 0.17)).normalized()) for s in (1, -1)
    ]
    pieces = []
    for name, half in [
        ("FighterBody", 0),
        ("FighterPort", 1),
        ("FighterStarboard", -1),
    ]:
        point, axis = planes[0 if half == 1 else 1]
        part = split_part(
            shell,
            bpy.context.scene.collection,
            "Section",
            planes if not half else [(point, -axis)],
            bpy.data.materials["CutSurface"],
            mapped,
        )
        pieces.append(joined(name, [part, fittings(cabin, half)]))
    return pieces


def build(folder, side, refine=False):
    src = SOURCES[side]
    model = ROOT / src["model"] / "study.blend"
    kit = ROOT / src["original"]["source"]
    assert (
        sha(model) == src["files"][model.name] and sha(kit) == src["original"]["sha256"]
    )
    assert "FINISHED" in bpy.ops.wm.open_mainfile(
        filepath=str(model), load_ui=False, use_scripts=False
    )
    scene = bpy.context.scene
    cabin = bpy.data.objects["Crew cabin"]
    pilot = bpy.data.objects["Pilot"]
    outer = [o for o in scene.objects if o.type == "MESH" and o not in (cabin, pilot)]
    skipped = 0
    extra = []
    if refine:
        from fighter_surface_finish import export_extension, finish

        outer, skipped = finish(side, outer)
        extra.append(Path(__file__).with_name("fighter_surface_finish.py").resolve())
    shell = joined("Shaped panels", outer)
    assert "FINISHED" in bpy.ops.import_scene.gltf(
        filepath=str(kit), import_shading="NORMALS"
    )
    # Only use the existing room pieces. Keep all previous source files intact.
    for name in ["FighterHull", "FighterBody", "FighterPort", "FighterStarboard"]:
        bpy.data.objects[name].name = "Prior " + name
        bpy.data.objects["Prior " + name].data.name = "Prior " + name
    cabin.data.name = "Crew cabin"
    original_meshes = [bpy.data.objects[n] for n in ROOM]
    # Blender also loads unused kit materials with the study. Keep room slot names stable.
    for obj in original_meshes:
        for material in obj.data.materials:
            if material.name.endswith(".001"):
                wanted = material.name[:-4]
                old = bpy.data.materials[wanted]
                assert all(
                    old.name not in o.data.materials for o in [shell, cabin, pilot]
                )
                old.name = "Inactive " + wanted
                material.name = wanted
                assert material.name == wanted
    pieces = segments(side, shell, cabin)
    hull = joined("FighterHull", [shell, cabin])
    assert pilot.name == "Pilot"
    objects = [hull, pilot, *pieces, *original_meshes]
    bpy.context.view_layer.update()
    bpy.ops.object.select_all(action="DESELECT")
    info = {}
    for o in objects:
        o.select_set(True)
        m = o.data
        m.calc_loop_triangles()
        info[o.name] = {
            "triangles": len(m.loop_triangles),
            "low": list(o.bound_box[0]),
            "high": list(o.bound_box[6]),
        }
    assert (
        info["FighterHull"]["triangles"] + info["Pilot"]["triangles"]
        == src["export"]["triangles"] - skipped
    )
    target = folder / (side + "Crew.glb")
    assert not target.exists()
    with export_extension() if refine else nullcontext():
        assert "FINISHED" in bpy.ops.export_scene.gltf(
            filepath=str(target),
            export_format="GLB",
            use_selection=True,
            export_apply=True,
            export_extras=False,
            export_cameras=False,
            export_lights=False,
            export_animations=False,
        )
    raw = target.read_bytes()
    doc = json.loads(raw[20 : 20 + int.from_bytes(raw[12:16], "little")])
    assert len(doc["meshes"]) == 10 and {v["name"] for v in doc["nodes"]} == set(info)
    assert any(
        m["name"] == "FlightGlass" and m.get("alphaMode") == "BLEND"
        for m in doc["materials"]
    )
    if refine:
        materials = {m["name"]: m for m in doc["materials"]}
        assert not materials["FlightGlass"].get("doubleSided", False)
        assert "baseColorTexture" in materials["Porcelain"]["pbrMetallicRoughness"]
        assert len(doc["images"]) == (2 if side == "Delta" else 1)
        assert len(doc["textures"]) == len(doc["images"])
    assert (
        sha(model) == src["files"][model.name] and sha(kit) == src["original"]["sha256"]
    )
    save(
        target.with_suffix(".json"),
        {
            "sha256": sha(target),
            "meshes": info,
            "sources": {
                p.relative_to(ROOT).as_posix(): sha(p)
                for p in (
                    model,
                    kit,
                    Path(__file__).resolve(),
                    Path(__file__).with_name("fighter_studio_fit.py").resolve(),
                    *extra,
                )
            },
        },
    )
    inputs = [
        {"path": os.path.relpath(p, folder).replace("\\", "/"), "role": role}
        for role, p in [
            ("Shaped fighter and pilot", model),
            ("Room geometry", kit),
            ("Export script", Path(__file__).resolve()),
        ]
    ]
    for module in extra:
        inputs.append(
            {
                "path": os.path.relpath(module, folder).replace("\\", "/"),
                "role": "Surface markings and glass",
            }
        )
    job = {
        "id": f"aquila-fighter-{39 if refine else 38}-{side}-{folder.name}",
        "provider": "local",
        "model": "Blender " + bpy.app.version_string,
        "inputs": inputs,
        "outputs": [target.name],
        "prompt": None,
        "status": "succeeded",
        "created_at": datetime.now(timezone.utc).isoformat(),
    }
    save(
        target.with_suffix(".ledger-record.json"),
        {
            "schema": "asset-ledger.record/1",
            "project": "aquila-code-dark-game",
            "jobs": [job],
        },
    )
    print(
        "STAGED", side, [(name, i["triangles"]) for name, i in info.items()], flush=True
    )


if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--") + 1 :]
    tag = args[0]
    assert tag.isalnum() and args[1:] in ([], ["--finish"])
    refine = len(args) == 2
    destination = (
        ROOT
        / "Assets/ShipConcepts"
        / ("fighter-finish-r39" if refine else "fighter-trial-r38")
        / tag
    )
    destination.mkdir(parents=True, exist_ok=False)
    for ship in SOURCES:
        build(destination, ship, refine)
