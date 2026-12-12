"""Cook the moving barrel parts with the original hull finish and two shared emissive colors."""

import json
from pathlib import Path
import sys

import unreal

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from carrier_combat_import import add_socket


def glow(name, color, strength):
    folder = "/Game/Foundation/CarrierRig"
    lib = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    material = lib.load_asset(f"{folder}/{name}") if lib.does_asset_exist(f"{folder}/{name}") else None
    if not material:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    edit = unreal.MaterialEditingLibrary
    edit.set_material_instance_parent(material, lib.load_asset("/Game/Foundation/M_Glow"))
    edit.set_material_instance_vector_parameter_value(material, "Color", unreal.LinearColor(*color))
    edit.set_material_instance_scalar_parameter_value(material, "Glow", strength)
    if not lib.save_loaded_asset(material, only_if_is_dirty=False):
        raise RuntimeError(f"Unreal could not save {material.get_path_name()}")
    return material


def install(*, energy=False):
    kit = ROOT / "Assets/ShipConcepts" / ("carrier-impacts-r323" if energy else "carrier-volley-r319")
    lib = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    flare = {} if energy else {"FlareGold": glow("MI_MuzzleAmber", (1., .38, .055, 1.), 5.),
             "FlareWhite": glow("MI_MuzzleCore", (1., .88, .62, 1.), 8.)}
    expected = {"HeadPlasmaCaster","HeadPulseRepeater","PlasmaSlide","PulseSlide"} if energy else {
        "BurstBarrelA", "BurstBarrelB", "KineticBarrel", "HeadBurstTurret", "HeadKineticCannon", "MuzzleFlash"}
    for ship, slug in (("Delta", "delta-tree"), ("Glacier", "glacier-tongue")):
        folder = "/Game/Foundation/CarrierRig/" + ship
        filename = ship + ("Emitters" if energy else "Volley")
        task = unreal.AssetImportTask()
        task.filename = str(kit / slug / (filename + ".glb"))
        task.destination_path = folder
        task.automated = task.replace_existing = task.save = True
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        meshes = {n: lib.load_asset(f"{folder}/{filename}/StaticMeshes/{n}") for n in expected}
        assert all(meshes.values()), ship
        paint = lib.load_asset(f"{folder}/{ship}Flush/StaticMeshes/HeadBurstTurret").get_material(0)
        info = {}
        for name, mesh in meshes.items():
            slots = mesh.get_editor_property("static_materials")
            for i, slot in enumerate(slots):
                original = str(slot.get_editor_property("material_slot_name"))
                mesh.set_material(i, flare[original] if name == "MuzzleFlash" else paint)
            if name.startswith("Head"):
                source = lib.load_asset(f"{folder}/{ship}Flush/StaticMeshes/{name}")
                for key in ("TipA", "TipB"):
                    tip = source.find_socket(key)
                    add_socket(mesh, key, tip.relative_location, tip.relative_rotation)
            bounds = mesh.get_bounding_box()
            if name.startswith("BurstBarrel"):
                assert (bounds.max.y < 0) if name.endswith("B") else (bounds.min.y > 0), (name, bounds)
            if name == "MuzzleFlash":
                assert len(slots) == 2 and abs(bounds.max.x - 1) < .01, (name, slots, bounds)
            mesh.modify()
            if not lib.save_loaded_asset(mesh, only_if_is_dirty=False):
                raise RuntimeError(f"Unreal could not save {mesh.get_path_name()}")
            info[name] = {"min": bounds.min.to_tuple(), "max": bounds.max.to_tuple(),
                          "materials": [mesh.get_material(i).get_path_name() for i in range(len(slots))]}
        (kit / slug / "unreal-parts.json").write_text(json.dumps(info, indent=2) + "\n", encoding="utf8")


if __name__ == "__main__":
    install(energy="-AquilaRecoilEmitters" in unreal.SystemLibrary.get_command_line().split())
