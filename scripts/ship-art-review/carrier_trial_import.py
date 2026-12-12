"""Import the local open receiver and bind the same paint used by Delta's intact fitting."""
from pathlib import Path
import sys

import unreal

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from carrier_combat_import import add_socket

FOLDER = "/Game/Foundation/CarrierTrial"
task = unreal.AssetImportTask()
task.filename = str(ROOT/"Assets/ShipConcepts/carrier-turret-trial-r332/TrialReceiver.glb")
task.destination_path = FOLDER
task.automated = task.replace_existing = task.save = True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
library = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
mesh = library.load_asset(FOLDER + "/TrialReceiver/StaticMeshes/TrialReceiver")
base = library.load_asset("/Game/Foundation/CarrierRig/Delta/DeltaVolley/StaticMeshes/HeadBurstTurret")
assert base and mesh
for i, slot in enumerate(mesh.get_editor_property("static_materials")):
    if str(slot.get_editor_property("material_slot_name")) != "TornMetal":
        mesh.set_material(i, base.get_material(0))
for name in ("TipA", "TipB"):
    tip = base.find_socket(name)
    add_socket(mesh, name, tip.relative_location, tip.relative_rotation)
mesh.modify()
if not library.save_loaded_asset(mesh, only_if_is_dirty=False):
    raise RuntimeError(f"Unreal could not save {mesh.get_path_name()}")
unreal.log("Turret trial open receiver: " + mesh.get_path_name())
