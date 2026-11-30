"""Run inside the disposable Aquila editor project, using Unreal's built-in glTF material importer."""
import json
from pathlib import Path

import unreal

project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve()
run = project.parent
hangar_runs = ("hangar-deck-r275", "carrier-hangars-r277", "passenger-flight-r281", "observer-camera-r282", "observer-360-r283", "observer-upright-r284", "shuttle-zoom-r285", "spectator-flight-r286")
if run.name not in ("boarding-review-r273", *hangar_runs) or project.name != "Aquila":
    raise RuntimeError("Select the isolated boarding project")

result = {}
for name in ("Delta", "Glacier"):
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
    assets = [unreal.EditorAssetLibrary.load_asset(path)
              for path in unreal.EditorAssetLibrary.list_assets(folder, recursive=True, include_folder=False)]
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
    body = mesh.get_editor_property("body_setup")
    body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    body.set_editor_property("double_sided_geometry", True)
    mesh.modify()
    unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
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
(run / "unreal-import.json").write_text(json.dumps(result, indent=2) + "\n")
