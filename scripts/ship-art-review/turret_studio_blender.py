"""Build articulated twins and a damaged receiver from each actual Studio shape."""
from datetime import datetime, timezone
import json
from math import sin
from pathlib import Path
import sys

import bpy
import bmesh
from mathutils import Matrix
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parent))
from turret_concept_blender import ASSETS, WORK, SHIPS, collection, empty, preserve_parent

def export(path,objects):
    bpy.ops.object.select_all(action='DESELECT')
    for obj in objects:obj.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]
    bpy.ops.export_scene.gltf(filepath=str(path),export_format="GLB",use_selection=True,export_extras=True,export_apply=True)

def support_plate(slug):
    prefix=SHIPS[slug][0]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    path=ASSETS.parent/"carrier-flush-r315"/slug/(prefix+"Flush.glb")
    bpy.ops.import_scene.gltf(filepath=str(path))
    plates=[obj for obj in bpy.context.scene.objects if obj.type=="MESH" and obj.name.startswith("DeckSaddle")]
    leaves=[obj for obj in bpy.context.scene.objects if obj.type=="MESH" and obj.name.startswith("DeckCover")]
    assert len(plates)==len(leaves)==3
    for plate in plates:
        bm=bmesh.new()
        bm.from_mesh(plate.data)
        # Keep all painted coaming triangles. The new housing carries its own hinge.
        sidewalls=[f for f in bm.faces if any(v.co.z>-.01 for v in f.verts)]
        assert sidewalls and len(sidewalls)<len(bm.faces)
        bmesh.ops.delete(bm,geom=sidewalls,context="FACES")
        bm.to_mesh(plate.data)
        bm.free()
    export(ASSETS/slug/"studio/deck-plates.glb",plates+leaves)

def fit(slug):
    folder=ASSETS/slug/"studio"
    scratch=WORK/slug
    seat=json.loads((scratch/"studio-seat.json").read_bytes())
    bpy.ops.wm.open_mainfile(filepath=str(folder.parent/"fitting-study.blend"))
    origin=bpy.data.collections["Turret study"]
    for col in bpy.data.collections:
        if col.name.startswith("Original game fitting"):
            for obj in col.objects:
                obj.name="Earlier "+obj.name
                if obj.data:obj.data.name="Earlier "+obj.data.name
    shell=bpy.data.objects["Painted outer shell"]
    surface=np.load(scratch/"studio-shell.npy")
    points=np.concatenate((surface[0,:1,:],surface[0,-1:,:],surface[:-1,1:-1].reshape(-1,3)))
    assert len(points)==len(shell.data.vertices)
    shell.data.vertices.foreach_set("co",points.astype("f").ravel());shell.data.update()
    move=collection("Fitted twin")
    scale=seat["uniform_scale"]
    transform=Matrix.Translation((seat["shift_x"],0,seat["shift_z"])) @ Matrix.Scale(scale,4)
    parts={}
    for source in origin.objects:
        if source.type!="MESH":continue
        snapshot=source.evaluated_get(bpy.context.evaluated_depsgraph_get())
        data=bpy.data.meshes.new_from_object(snapshot,preserve_all_data_layers=True,depsgraph=bpy.context.evaluated_depsgraph_get())
        matrix=source.matrix_world.copy()
        if source.name.startswith("Ivory sleeve."):
            matrix=Matrix.Translation((.035,0,.009))@matrix
        data.transform(transform@matrix)
        copy=bpy.data.objects.new("New "+source.name,data);move.objects.link(copy)
        parts[source.name]=copy
    foot=parts.pop("Flush deck collar");foot.name=foot.data.name="DeckRing"
    side=[parts.pop("Barrel.L"),parts.pop("Barrel.R")]
    for o,label in zip(side,("B","A")):o.name=o.data.name="BurstBarrel"+label
    bpy.ops.object.select_all(action="DESELECT")
    for o in parts.values():o.select_set(True)
    head=parts["Painted outer shell"];bpy.context.view_layer.objects.active=head;bpy.ops.object.join()
    head.name=head.data.name="HeadBurstTurret"
    # Preserve the original guides without displaying duplicate surfaces.
    for obj in list(origin.objects):bpy.data.objects.remove(obj,do_unlink=True)
    origin.hide_render=origin.hide_viewport=True
    bpy.context.scene.camera=None
    for col in list(bpy.data.collections):
        if col.name not in (move.name,origin.name):col.hide_render=col.hide_viewport=True
    for obj in list(bpy.data.objects):
        if obj.name=="Studio ground":bpy.data.objects.remove(obj,do_unlink=True)
    wrecks=collection("Damage state")
    wreck=bpy.data.objects.new("DamagedReceiver",head.data.copy())
    wreck.data.name=wreck.name
    wrecks.objects.link(wreck)
    bm=bmesh.new();bm.from_mesh(wreck.data)
    gone=[]
    for f in bm.faces:
        x,y,z=f.calc_center_median()
        width=.158+.009*sin(127*x)+.006*sin(219*x)
        if -.378+.009*sin(y*106)<x<-.062+.011*sin(y*87) and abs(y)<width and z>-.087:
            gone.append(f)
    assert len(gone)>120
    bmesh.ops.delete(bm,geom=gone,context="FACES")
    bm.to_mesh(wreck.data);bm.free()
    # The interchange file contains world-origin mesh parts, as expected by the native fitting.
    export(folder/"combat-parts.glb",[head,foot,*side,wreck])
    wrecks.hide_render=wrecks.hide_viewport=True
    yaw=empty("Deck swivel",move)
    pitch=empty("Gun hinge",move);preserve_parent(pitch,yaw)
    preserve_parent(head,pitch)
    for i,(mesh,socket) in enumerate(zip(side,seat["muzzles"])):
        preserve_parent(mesh,pitch)
        k="B" if i==0 else "A"
        marker=empty("Muzzle."+k,move,(socket["x"],-socket["lateral"],socket["height"]))
        preserve_parent(marker,mesh)
    bpy.context.view_layer.update()
    export(folder/"fitted.glb",list(move.objects))
    refs=collection("Registered Studio reference · enable for comparison")
    existing=set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(folder/"review.glb"))
    for ref in set(bpy.data.objects)-existing:
        if not ref.parent:
            ref.matrix_world=transform@Matrix(seat["reference_to_drawing"])@ref.matrix_world
        for col in list(ref.users_collection):col.objects.unlink(ref)
        refs.objects.link(ref)
    refs.hide_viewport=refs.hide_render=True
    for area in bpy.context.screen.areas:
        if area.type=="VIEW_3D":
            space=area.spaces.active
            space.region_3d.view_perspective="PERSP"
            space.region_3d.view_distance=1.35
            space.shading.color_type="TEXTURE"
    bpy.context.scene["Source"]="Clean drawing-derived surface conformed to the actual Tripo profile. The original is in the comparison collection."
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.file.pack_all()
    bpy.ops.wm.save_as_mainfile(filepath=str(folder/"fitted.blend"))
    faces={p.name:len(p.data.polygons) for p in [head,foot,*side,wreck]}
    record=dict(id="r333-"+slug+"-fitted-studio-twin",provider="local",model="Blender 5.3",
        created_at=datetime.now(timezone.utc).isoformat(),prompt=None,status="succeeded",
        inputs=[dict(path="model.glb",role="Original Tripo surface measurements"),dict(path="../fitting-study.blend",role="Clean editable geometry and material regions"),
                dict(path="../orthographic.png",role="Clean color regions")],
        outputs=["combat-parts.glb","fitted.glb","fitted.blend"],seat=seat,faces=faces,
        notes="Game rig has a stationary base, paired moving barrels and separate damage state.")
    (folder/"fitted.ledger-record.json").write_bytes((json.dumps(dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[record]),indent=2)+"\n").encode())

if __name__=="__main__":
    for slug in SHIPS:
        fit(slug)
        support_plate(slug)
