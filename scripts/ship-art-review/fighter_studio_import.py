"""Import the fitted Studio fighters, their matching field surfaces and painted breakup sections."""
import json
from pathlib import Path
import sys
import unreal

asset_subsystem = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
sys.path.insert(0,str(Path(__file__).resolve().parent))
from carrier_combat_import import add_socket

ROOT = Path(__file__).resolve().parents[2]
for key, name in (("delta-tree","Delta"),("glacier-tongue","Glacier")):
    folder=ROOT/"Assets/ShipConcepts/fighter-design-r379"/key/"studio"
    fit=json.loads((folder/"fit.json").read_bytes())
    kit=name+"Fighter"
    task=unreal.AssetImportTask()
    task.filename=str(folder/(kit+".glb"))
    task.destination_path="/Game/Foundation/CarrierRig/"+name
    task.automated=task.replace_existing=task.save=True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    result={}
    for part in ("FighterHull","FighterBody","FighterPort","FighterStarboard"):
        mesh=asset_subsystem.load_asset(f"{task.destination_path}/{kit}/StaticMeshes/{part}")
        assert isinstance(mesh,unreal.StaticMesh), (kit,part)
        mesh.modify()
        if part=="FighterHull":
            body=mesh.get_editor_property("body_setup")
            assert body
            body.set_editor_property("collision_trace_flag",unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        else:
            x,y,z=fit["wreck_heat_m"][part]
            add_socket(mesh,"WreckHeat",unreal.Vector(100*x,-100*y,100*z),unreal.Rotator())
        if not asset_subsystem.save_loaded_asset(mesh,only_if_is_dirty=False):
            raise RuntimeError(f"Unreal could not save {mesh.get_path_name()}")
        bounds=mesh.get_bounding_box()
        result[part]=dict(path=mesh.get_path_name(),low=bounds.min.to_tuple(),high=bounds.max.to_tuple(),
                          materials=[slot.material_interface.get_path_name() for slot in mesh.get_editor_property("static_materials")])
        if part!="FighterHull":
            result[part]["heat_socket_cm"]=mesh.find_socket("WreckHeat").get_editor_property("relative_location").to_tuple()
    expected=fit["length_m"]
    hull=result["FighterHull"]
    assert abs(hull["high"][0]-hull["low"][0]-100*expected)<1., (kit,hull)
    (folder/"unreal.json").write_text(json.dumps(result,indent=2)+"\n",encoding="utf8")
    unreal.log("Installed "+kit+" with its textured hull, matching shield surface and three fragments.")
