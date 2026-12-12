"""Import the two sets of retracting hatches and bind each patch to the carrier's original hull materials."""

import json
from pathlib import Path
import re

import unreal

asset_subsystem = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)

from carrier_combat_import import add_socket

ROOT = Path(__file__).resolve().parents[2]


def import_parts(ship, folder, kit):
    task = unreal.AssetImportTask()
    task.filename = str(folder / (ship + kit + ".glb"))
    task.destination_path = f"/Game/Foundation/CarrierRig/{ship}"
    task.automated = task.replace_existing = task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return task.destination_path


def install_shield(ship, folder):
    destination = import_parts(ship, folder, "Shield")
    name = ship + "Shield"
    mesh = asset_subsystem.load_asset(f"{destination}/{name}/StaticMeshes/{name}")
    assert isinstance(mesh, unreal.StaticMesh) and len(mesh.get_editor_property("static_materials")) == 1
    body = mesh.get_editor_property("body_setup")
    body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    body.set_editor_property("double_sided_geometry", True)
    mesh.modify()
    if not asset_subsystem.save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError(f"Unreal could not save {mesh.get_path_name()}")


def install_hatches():
    receipt = {}
    for ship, slug in (("Delta", "delta-tree"), ("Glacier", "glacier-tongue")):
        folder = ROOT / "Assets/ShipConcepts/carrier-stow-r316" / slug
        name = "SM_" + ship + "Review"
        hull = asset_subsystem.load_asset(
            f"/Game/Foundation/BoardingReview/{ship}/{name}/StaticMeshes/{name}"
        )
        materials = {}
        for row in hull.get_editor_property("static_materials"):
            material = row.material_interface
            match = re.search(r"M_" + ship + r"_(\d+)", material.get_name())
            if match:
                materials[int(match[1])] = material
        counts = {}
        for suffix, prefix in (("Panels", "Hatch"), ("Wells", "Well")):
            destination = import_parts(ship, folder, suffix)
            for i in range(1, 61):
                mesh_name = prefix + f"{i:02}"
                mesh = asset_subsystem.load_asset(
                    f"{destination}/{ship}{suffix}/StaticMeshes/{mesh_name}"
                )
                assert isinstance(mesh, unreal.StaticMesh), (ship, mesh_name)
                if suffix == "Panels":
                    slots = list(mesh.get_editor_property("static_materials"))
                    for row in slots:
                        index = int(str(row.material_slot_name).split("PatchSlot")[-1])
                        row.set_editor_property("material_interface", materials[index])
                    mesh.set_editor_property("static_materials", slots)
                body = mesh.get_editor_property("body_setup")
                body.set_editor_property(
                    "collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
                )
                body.set_editor_property("double_sided_geometry", True)
                mesh.modify()
                if not asset_subsystem.save_loaded_asset(mesh, only_if_is_dirty=False):
                    raise RuntimeError(f"Unreal could not save {mesh.get_path_name()}")
            counts[suffix] = 60
        install_shield(ship, folder)
        add_socket(hull, "RetractingHatches", unreal.Vector(), unreal.Rotator())
        hull.modify()
        if not asset_subsystem.save_loaded_asset(hull, only_if_is_dirty=False):
            raise RuntimeError(f"Unreal could not save {hull.get_path_name()}")
        counts["Shield"] = 1
        receipt[ship] = counts
    (ROOT / ".runtime/carrier-stow-r316/hatch-import.json").write_text(
        json.dumps(receipt, indent=2), encoding="utf8"
    )
