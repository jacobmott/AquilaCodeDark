"""Import new Aquila crew kits in an isolated Launcher editor or verify them after restart."""
import hashlib
import json
import os
from pathlib import Path
import unreal

root = Path(os.environ["AQUILA_CREW_KIT"]).resolve()
project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.get_project_file_path())).resolve()
assert project == Path(os.environ["AQUILA_CREW_PROJECT"]).resolve() and project.name == "Aquila.uproject"
assert unreal.SystemLibrary.get_engine_version().startswith("5.9.0-61469031")
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
mode = os.environ["AQUILA_CREW_MODE"]
assert mode in ("import", "resume", "verify")
receipt = Path(os.environ["AQUILA_CREW_READBACK"])
assert not receipt.exists()
records = {}
for side in ("Delta","Glacier"):
    kit = side+"Crew"
    glb = root/(kit+".glb")
    manifest = json.loads((root/(kit+".json")).read_bytes())
    assert hashlib.sha256(glb.read_bytes()).hexdigest() == manifest["sha256"]
    base = "/Game/Foundation/CarrierRig/"+side
    path = base+"/"+kit+"/StaticMeshes/"
    if mode == "import" or (mode == "resume" and not assets.does_asset_exist(path+"FighterHull")):
        if (project.parent/"Content"/base[6:]/kit).exists():
            raise RuntimeError("Kit already exists. Never replace an existing kit.")
        task = unreal.AssetImportTask()
        task.filename, task.destination_path = str(glb), base
        task.automated, task.save, task.replace_existing = True, True, False
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    meshes = {}
    for name, expected in manifest["meshes"].items():
        mesh = assets.load_asset(path+name)
        assert isinstance(mesh,unreal.StaticMesh), path+name
        # Conventional LOD 0 preserves the thin glass and small crew geometry in both render paths.
        settings = mesh.get_editor_property("nanite_settings")
        if mode != "verify" and settings.enabled:
            mesh.modify()
            settings.enabled = False
            mesh.set_editor_property("nanite_settings",settings)
            assert assets.save_loaded_asset(mesh,only_if_is_dirty=False)
        assert not mesh.get_editor_property("nanite_settings").enabled, name
        bounds = mesh.get_bounding_box()
        materials = [s.material_interface.get_path_name() for s in mesh.get_editor_property("static_materials")]
        low, high = bounds.min.to_tuple(),bounds.max.to_tuple()
        # Blender +Y is port. Unreal +Y is starboard.
        for i in range(3):
            a,b = expected["low"][i],expected["high"][i]
            if i==1:
                a,b = -b,-a
            assert abs(low[i]-100*a)<1 and abs(high[i]-100*b)<1, (name,i,low,high,a,b)
        if name in ("FighterHull","FighterBody"):
            assert any("FlightGlass" in m for m in materials), materials
        count = mesh.get_num_triangles(0)
        # The commandlet retains the old render buffers until the next process loads the saved asset.
        assert materials and count>0
        if mode=="verify":
            assert count>expected["triangles"]*.96, (name,count,expected)
        meshes[name] = dict(path=mesh.get_path_name(),low=low,high=high,triangles=count,materials=materials)
    records[kit] = meshes
with receipt.open("x",encoding="utf8") as f:
    json.dump(records,f,indent=2)
