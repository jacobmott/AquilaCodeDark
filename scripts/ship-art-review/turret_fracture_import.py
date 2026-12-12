"""Install the native fracture kits beside the approved healthy fittings."""
from pathlib import Path
import unreal


ROOT = Path(__file__).resolve().parents[2]
lib = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
for slug, ship in (("delta-tree", "Delta"), ("glacier-tongue", "Glacier")):
    kit = ship + "Fracture"
    task = unreal.AssetImportTask()
    task.filename = str(ROOT / "Assets/ShipConcepts/carrier-barrel-fracture-r339" / slug / (kit + ".glb"))
    task.destination_path = "/Game/Foundation/CarrierRig/" + ship
    task.automated = task.replace_existing = task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    study = task.destination_path + "/" + ship + "Study/"
    for side in ("B", "A"):
        intact = lib.load_asset(study + "StaticMeshes/BurstBarrel" + side).get_bounding_box()
        for name in (["Stump" + side] + [f"Shard{side}{i}" for i in range(3)] + [f"Chip{side}{i}" for i in range(2)]):
            mesh = lib.load_asset(f"{task.destination_path}/{kit}/StaticMeshes/{name}")
            assert mesh, name
            for i, slot in enumerate(mesh.get_editor_property("static_materials")):
                original = study + "Materials/" + slot.material_interface.get_name()
                if lib.does_asset_exist(original):
                    mesh.set_material(i, lib.load_asset(original))
            if name.startswith("Stump"):
                bounds = mesh.get_bounding_box()
                assert intact.min.x < bounds.max.x < intact.max.x - 4, (name, bounds.max.x, intact.max.x)
            if not lib.save_loaded_asset(mesh, only_if_is_dirty=False):
                raise RuntimeError(f"Unreal could not save {mesh.get_path_name()}")
