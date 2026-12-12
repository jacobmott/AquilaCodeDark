"""Import each carrier fitting and attach its measured game sockets."""
import json
from pathlib import Path
import shutil
import sys

import unreal
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from carrier_combat_import import add_socket

ROOT=HERE.parents[1]
FAMILIES = {
    "twin-burst": ("Study", "HeadBurstTurret", "DeckRing", "BurstBarrelA", "BurstBarrelB", "DamagedReceiver"),
    "kinetic-cannon": ("KineticStudy", "HeadKineticCannon", "KineticCannonRing", "KineticBarrel"),
    "plasma-caster": ("PlasmaStudy", "HeadPlasmaCaster", "PlasmaCasterRing", "PlasmaSlide"),
    "pulse-repeater": ("PulseStudy", "HeadPulseRepeater", "PulseRepeaterRing", "PulseSlide"),
}


def install(slug, prefix, family, parts):
    twin=family=="twin-burst"
    tail=Path() if twin else Path(family)
    folder=ROOT/"Assets/ShipConcepts/turret-design-r333"/slug/tail/"studio"
    temp=ROOT/".runtime/carrier-turret-design-r333"/slug/tail
    suffix,*meshes=parts
    kit=prefix+suffix
    path=temp/(kit+".glb")
    shutil.copyfile(folder/"combat-parts.glb",path)
    task=unreal.AssetImportTask()
    task.filename=str(path)
    task.destination_path="/Game/Foundation/CarrierRig/"+prefix
    task.automated=task.replace_existing=task.save=True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    lib=unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    seat=json.loads((temp/"studio-seat.json").read_bytes())
    tips=seat["muzzles"]
    sockets={"TipB":tips[1] if family=="pulse-repeater" else tips[0]}
    if twin: sockets["TipA"]=tips[1]
    if family=="pulse-repeater": sockets.update({f"Port{i+1}":tip for i,tip in enumerate(tips)})
    result={}
    for name in meshes:
        mesh=lib.load_asset(task.destination_path+"/"+kit+"/StaticMeshes/"+name)
        assert mesh,name
        attached={}
        if name in (meshes[0],"DamagedReceiver"):
            for tip,mark in sockets.items():
                location=unreal.Vector(mark["x"]*100,mark["lateral"]*100,mark["height"]*100)
                add_socket(mesh,tip,location,unreal.Rotator())
                actual=mesh.find_socket(tip).relative_location.to_tuple()
                assert max(abs(a-b) for a,b in zip(actual,location.to_tuple()))<.05
                attached[tip]=actual
        mesh.modify()
        if not lib.save_loaded_asset(mesh,only_if_is_dirty=False):
            raise RuntimeError(f"Unreal could not save {mesh.get_path_name()}")
        bounds=mesh.get_bounding_box()
        result[name]=dict(path=mesh.get_path_name(),min=bounds.min.to_tuple(),max=bounds.max.to_tuple(),sockets=attached,
                          materials=[mesh.get_material(i).get_path_name() for i in range(len(mesh.get_editor_property("static_materials")))])
    if twin: assert result["BurstBarrelB"]["max"][1]<0 and result["BurstBarrelA"]["min"][1]>0
    (folder/"unreal-fittings.json").write_bytes((json.dumps(result,indent=2)+"\n").encode())
    unreal.log("Imported "+prefix+" "+family+" with measured sockets and separate moving parts.")


def install_deck(slug,prefix):
    deck=ROOT/".runtime/carrier-turret-design-r333"/slug/(prefix+"StudyDeck.glb")
    shutil.copyfile(ROOT/"Assets/ShipConcepts/turret-design-r333"/slug/"studio/deck-plates.glb",deck)
    task=unreal.AssetImportTask()
    task.filename=str(deck)
    task.destination_path="/Game/Foundation/CarrierRig/"+prefix
    task.automated=task.replace_existing=task.save=True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    lib=unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    for index in ("","1","2"):
        old=lib.load_asset(task.destination_path+"/"+prefix+"Flush/StaticMeshes/DeckCover"+index)
        paint=old.get_material(0)
        for part in ("DeckSaddle","DeckCover"):
            mesh=lib.load_asset(task.destination_path+"/"+deck.stem+"/StaticMeshes/"+part+index)
            assert mesh and paint
            mesh.modify()
            mesh.set_material(0,paint)
            if not lib.save_loaded_asset(mesh,only_if_is_dirty=False):
                raise RuntimeError(f"Unreal could not save {mesh.get_path_name()}")
            assert mesh.get_material(0).get_path_name()==paint.get_path_name()


for slug,prefix in (("delta-tree","Delta"),("glacier-tongue","Glacier")):
    install_deck(slug,prefix)
    if "-AquilaStudyDeckOnly" not in unreal.SystemLibrary.get_command_line().split():
        for family,parts in FAMILIES.items():
            install(slug,prefix,family,parts)
