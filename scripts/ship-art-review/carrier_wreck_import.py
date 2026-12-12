"""Bind prefractured sections to the in-game carrier paint and attach two vents to each torn rim."""
import json
from pathlib import Path
import re

import unreal

ROOT=Path(__file__).resolve().parents[2]
LIB=unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)


def install_wrecks():
    for ship in ("Delta","Glacier"):
        folder=ROOT/"Assets/ShipConcepts/carrier-wrecks"/ship
        kit=ship+"Wreck"
        name=f"SM_{ship}Review"
        hull=LIB.load_asset(f"/Game/Foundation/BoardingReview/{ship}/{name}/StaticMeshes/{name}")
        finishes={}
        for slot in hull.get_editor_property("static_materials"):
            match=re.search(rf"M_{ship}_(\d+)",slot.material_interface.get_name())
            if match:
                finishes[int(match[1])]=slot.material_interface
        assert finishes, ship
        task=unreal.AssetImportTask()
        task.filename=str(folder/(kit+".glb"))
        task.destination_path="/Game/Foundation/CarrierRig/"+ship
        task.automated=task.replace_existing=task.save=True
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        records=json.loads((folder/"pieces.json").read_bytes())["pieces"]
        for part,record in records.items():
            mesh=LIB.load_asset(f"{task.destination_path}/{kit}/StaticMeshes/{part}")
            assert isinstance(mesh,unreal.StaticMesh), (ship,part)
            slots=list(mesh.get_editor_property("static_materials"))
            for slot in slots:
                match=re.fullmatch(r"WreckSlot(\d+)",str(slot.material_slot_name))
                if match:
                    slot.set_editor_property("material_interface",finishes[int(match[1])])
                else:
                    assert str(slot.material_slot_name).startswith("Fracture"), slot.material_slot_name
            mesh.set_editor_property("static_materials",slots)
            for i,p in enumerate(record["vents"]):
                key="Tear"+str(i+1)
                socket=mesh.find_socket(key)
                if not socket:
                    socket=unreal.new_object(unreal.StaticMeshSocket,outer=mesh)
                    socket.set_editor_property("socket_name",key)
                    mesh.add_socket(socket)
                # glTF (X, up, side) becomes Unreal (X, side, up), expressed in centimetres.
                socket.set_editor_property("relative_location",unreal.Vector(p[0]*100.,p[2]*100.,p[1]*100.))
            mesh.modify()
            if not LIB.save_loaded_asset(mesh,only_if_is_dirty=False):
                raise RuntimeError(f"Unreal could not save {mesh.get_path_name()}")
        unreal.log(f"Aquila wreck kit {ship}: {len(records)} bound sections, {len(records)*2} tear vents")


if __name__ == "__main__":
    install_wrecks()
