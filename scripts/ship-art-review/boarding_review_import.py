"""Run inside the disposable Aquila editor project, using Unreal's built-in glTF material importer."""
import json
from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from carrier_combat_import import export_fittings, install
from carrier_rig_import import install_rigs
from carrier_stow_import import install_hatches
from carrier_volley_import import install as install_volley
from carrier_wreck_import import install_wrecks

asset_subsystem = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)

project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve()
root = Path(__file__).resolve().parents[2]
primary = project == root / "native/Aquila" and "-AquilaPrepareReviewedCarriers" in unreal.SystemLibrary.get_command_line().split()
run = root / ".runtime/native-carrier-prep" if primary else project.parent
hangar_runs = ("hangar-deck-r275", "carrier-hangars-r277", "passenger-flight-r281", "observer-camera-r282", "observer-360-r283", "observer-upright-r284", "shuttle-zoom-r285", "spectator-flight-r286", "player-follow-r291", "shuttle-vertical-orbit-r294", "ship-focus-r295", "orbit-clearance-r296", "peregrine-default-r299", "carrier-camera-r300", "carrier-orbit-stop-r301-final", "carrier-camera-r303", "walking-camera-r306", "walking-mouse-r307", "walking-mouse-r308", "crew-walk-r309")
volley_runs = ("carrier-volley-r319", "carrier-energy-r320", "carrier-impacts-r323")
hangar_runs += ("carrier-guns-r311", "carrier-batteries-r312", "carrier-columns-r313", "carrier-articulation-r314", "carrier-flush-r315", "carrier-stow-r316", *volley_runs, "native-carrier-prep")
if run.name not in ("boarding-review-r273", *hangar_runs) or project.name != "Aquila":
    raise RuntimeError("Select the isolated boarding project")

result = {}
camera_only = "-AquilaCameraHullsOnly" in unreal.SystemLibrary.get_command_line().split()
for name in (() if camera_only else ("Delta", "Glacier")):
    mesh_name = f"SM_{name}Review"
    folder = f"/Game/Foundation/BoardingReview/{name}"
    task = unreal.AssetImportTask()
    task.filename = str(run / (mesh_name + ".glb"))
    task.destination_path = folder
    task.automated = True
    task.replace_existing = True
    task.save = True
    if "-AquilaReviewReuseImport" not in unreal.SystemLibrary.get_command_line().split():
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    assets = [asset_subsystem.load_asset(path)
              for path in asset_subsystem.list_assets(folder, recursive=True, include_folder=False)]
    meshes = [asset for asset in assets if isinstance(asset, unreal.StaticMesh)]
    if len(meshes) != 1 or meshes[0].get_name() != mesh_name:
        raise RuntimeError(f"Unexpected {name} mesh set: {[asset.get_name() for asset in meshes]}")
    mesh = meshes[0]
    # Unreal's glTF axes are X, -Blender Y, Z. Each portal opens onto the ship's positive Blender Y side.
    if run.name in hangar_runs:
        portal = json.loads((run / "port-origins.json").read_bytes())[name]
    else:
        portal = (-220, 199, -22.5) if name == "Delta" else (-137, 130, -23.5)
    socket = mesh.find_socket("BoardingDock")
    if socket is None:
        socket = unreal.new_object(unreal.StaticMeshSocket, outer=mesh)
        socket.set_editor_property("socket_name", "BoardingDock")
        mesh.add_socket(socket)
    socket.set_editor_property("relative_location", unreal.Vector(portal[0]*100, -portal[1]*100, portal[2]*100))
    socket.set_editor_property("relative_rotation", unreal.Rotator(yaw=180))
    if primary or run.name in ("carrier-guns-r311", "carrier-batteries-r312", "carrier-columns-r313", "carrier-articulation-r314", "carrier-flush-r315", "carrier-stow-r316", *volley_runs):
        install(mesh, name, batteries=run.name == "carrier-batteries-r312",
                columns=run.name in ("carrier-columns-r313","carrier-articulation-r314"),
                flush=primary or run.name in ("carrier-flush-r315","carrier-stow-r316", *volley_runs))
    body = mesh.get_editor_property("body_setup")
    body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    body.set_editor_property("double_sided_geometry", True)
    mesh.modify()
    if not asset_subsystem.save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError(f"Unreal could not save {mesh.get_path_name()}")
    bounds = mesh.get_bounding_box()
    rows = mesh.get_editor_property("static_materials")
    materials = [row.material_interface for row in rows]
    if any(material is None for material in materials):
        raise RuntimeError(f"Missing imported {name} material")
    result[name] = dict(mesh=mesh.get_path_name(), min_cm=bounds.min.to_tuple(), max_cm=bounds.max.to_tuple(),
                        slots=len(rows), assigned_materials=len({m.get_path_name() for m in materials}),
                        textures=sum(isinstance(a, unreal.Texture2D) for a in assets),
                        material_instances=sum(isinstance(a, unreal.MaterialInstance) for a in assets),
                        collision=str(body.get_editor_property("collision_trace_flag")), portal_art_m=portal)
    unreal.log(str(result[name]))
if result:
    (run / "unreal-import.json").write_text(json.dumps(result, indent=2) + "\n")
    if primary or run.name in ("carrier-guns-r311", "carrier-batteries-r312", "carrier-columns-r313", "carrier-articulation-r314", "carrier-flush-r315", "carrier-stow-r316", *volley_runs):
        export_fittings(run)

if camera_only or run.name in ("carrier-camera-r300", "carrier-orbit-stop-r301-final", "carrier-camera-r303", "walking-camera-r306", "walking-mouse-r307", "walking-mouse-r308", "crew-walk-r309") or (run/"SM_CameraDelta.glb").is_file() or (run/"SM_CameraGlacier.glb").is_file():
    camera_meshes={}
    for name in ("Delta","Glacier"):
        asset_name=f"SM_Camera{name}"
        folder=f"/Game/Foundation/CarrierCamera/{name}"
        task=unreal.AssetImportTask()
        task.filename=str(run/(asset_name+".glb"))
        task.destination_path=folder
        task.automated=True
        task.replace_existing=True
        task.save=True
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        path=f"{folder}/{asset_name}/StaticMeshes/{asset_name}"
        mesh=asset_subsystem.load_asset(path)
        if not isinstance(mesh,unreal.StaticMesh):
            raise RuntimeError(f"Missing camera pressure hull: {path}")
        body=mesh.get_editor_property("body_setup")
        body.set_editor_property("collision_trace_flag",unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        body.set_editor_property("double_sided_geometry",True)
        mesh.modify()
        if not asset_subsystem.save_loaded_asset(mesh,only_if_is_dirty=False):
            raise RuntimeError(f"Unreal could not save {mesh.get_path_name()}")
        camera_meshes[name]=mesh.get_path_name()
    (run/"camera-hull-import.json").write_text(json.dumps(camera_meshes,indent=2)+"\n")

if not camera_only and (primary or run.name in ("carrier-articulation-r314","carrier-flush-r315","carrier-stow-r316", *volley_runs)):
    install_rigs(flush=primary or run.name in ("carrier-flush-r315","carrier-stow-r316", *volley_runs))

if not camera_only and (primary or run.name in ("carrier-stow-r316",*volley_runs)):
    install_hatches()

if not camera_only and (primary or run.name in volley_runs):
    install_volley()
    if primary or run.name == "carrier-impacts-r323":
        install_volley(energy=True)

if primary and not camera_only:
    install_wrecks()
