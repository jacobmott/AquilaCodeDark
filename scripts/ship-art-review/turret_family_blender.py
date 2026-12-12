"""Finish and articulate single-barrel and energy-family Studio meshes on their carrier seats."""
from datetime import datetime, timezone
import json
from pathlib import Path
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

sys.path.insert(0,str(Path(__file__).resolve().parent))
from turret_concept_blender import ASSETS, SHIPS, WORK, collection, empty, material, preserve_parent
from turret_studio_blender import export


def surface_normals(data):
    # Rebuild the smoothed normals in this mesh's final coordinates. Decimation and
    # cutting change the vertices around which Blender encodes imported split normals.
    data.calc_loop_triangles()
    points=np.empty(len(data.vertices)*3,np.float32)
    data.vertices.foreach_get("co",points)
    points=points.reshape(-1,3)
    triangles=np.asarray([list(tri.vertices) for tri in data.loop_triangles if data.polygons[tri.polygon_index].material_index==0])
    sides=points[triangles]
    cross=np.cross(sides[:,1]-sides[:,0],sides[:,2]-sides[:,0])
    def unit(v):
        return v/np.maximum(np.linalg.norm(v,axis=1,keepdims=True),1e-12)
    total=np.zeros_like(points)
    for column in triangles.T: np.add.at(total,column,cross)
    normals=unit(total)
    edges=np.concatenate((triangles[:,[0,1]],triangles[:,[1,2]],triangles[:,[2,0]]))
    a,b=edges.T
    for _ in range(4):
        # Connect coplanar neighbours. Separate ends and deep engraved breaks stay sharp.
        agreement=(normals[a]*normals[b]).sum(1)
        weights=(np.clip((agreement-.64)/.36,0,1)**3)[:,None]
        accum=normals*2
        np.add.at(accum,a,normals[b]*weights)
        np.add.at(accum,b,normals[a]*weights)
        normals=unit(accum)
    loop_normals=np.empty((len(data.loops),3),np.float32)
    for face in data.polygons:
        ids=list(face.loop_indices)
        loop_normals[ids]=normals[list(face.vertices)] if face.material_index==0 else list(face.normal)
    data.normals_split_custom_set(loop_normals.tolist())


def section(source, name, cuts, target):
    geom=bmesh.new()
    geom.from_mesh(source.data)
    bmesh.ops.remove_doubles(geom,verts=list(geom.verts),dist=.000005)
    for normal, offset, positive in cuts:
        axis=Vector(normal)
        split=bmesh.ops.bisect_plane(geom,geom=[*geom.faces,*geom.edges,*geom.verts],
            dist=.000001,plane_co=axis*offset,plane_no=axis,clear_inner=positive,clear_outer=not positive)
        rims=[e for e in split["geom_cut"] if isinstance(e,bmesh.types.BMEdge) and e.is_valid and e.is_boundary]
        if rims:
            cap=bmesh.ops.triangle_fill(geom,edges=rims,use_beauty=True,
                normal=axis*(-1 if positive else 1))["geom"]
            for f in cap:
                if isinstance(f,bmesh.types.BMFace):
                    f.material_index=1
                    f.smooth=False
    geom.normal_update()
    data=bpy.data.meshes.new(name)
    for surface in source.data.materials: data.materials.append(surface)
    geom.to_mesh(data)
    geom.free()
    data.update()
    surface_normals(data)
    assert len(data.polygons)>100, name
    obj=bpy.data.objects.new(name,data)
    target.objects.link(obj)
    return obj


def build(ship, family):
    folder=ASSETS/ship/family/"studio"
    seat=json.loads((WORK/ship/family/"studio-seat.json").read_bytes())
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(folder/"review.glb"))
    raw=next(o for o in bpy.context.scene.objects if o.type=="MESH")
    raw.data.transform(Matrix(seat["matrix"])@raw.matrix_world)
    raw.matrix_world=Matrix.Identity(4)
    refs=collection("Registered Studio reference · enable for comparison")
    for c in list(raw.users_collection): c.objects.unlink(raw)
    refs.objects.link(raw)
    raw.name="Registered original"
    source=raw.copy()
    source.data=raw.data.copy()
    target=collection("Game fitting")
    target.objects.link(source)
    coat=material("Clean "+SHIPS[ship][0]+" paint",(.64,.63,.61),.40 if ship=="delta-tree" else .54,.39)
    nodes=coat.node_tree.nodes
    color=nodes.new("ShaderNodeTexImage")
    color.image=bpy.data.images.load(str(folder/"clean-color.png"))
    coat.node_tree.links.new(color.outputs["Color"],nodes.get("Principled BSDF").inputs["Base Color"])
    source.data.materials.clear()
    source.data.materials.append(coat)
    source.data.materials.append(material("Graphite inside fitting",(.029,.033,.042),.38,.45))
    for face in source.data.polygons: face.use_smooth=True
    up=(0,0,1)
    fore=(1,0,0)
    z,x=seat["collar_z"],seat["split_x"]
    name=seat["game_family"]
    ring=section(source,name+"Ring",[(up,z,False)],target)
    head=section(source,"Head"+name,[(up,z,True),(fore,x,False)],target)
    slide=section(source,seat["moving"],[(up,z,True),(fore,x,True)],target)
    bpy.data.objects.remove(source,do_unlink=True)
    refs.hide_viewport=refs.hide_render=True
    export(folder/"combat-parts.glb",[head,ring,slide])
    yaw=empty("Deck swivel",target)
    hinge=empty("Gun hinge",target)
    preserve_parent(hinge,yaw)
    preserve_parent(head,hinge)
    preserve_parent(slide,hinge)
    for i,tip in enumerate(seat["muzzles"]):
        marker=empty("Muzzle."+str(i+1),target,(tip["x"],-tip["lateral"],tip["height"]))
        preserve_parent(marker,slide)
    export(folder/"fitted.glb",list(target.objects))
    for file,label in ((folder.parent/"concept.png","Turret concept"),(folder.parent/"orthographic.png","Turret drawings"),
                       (ASSETS.parent/SHIPS[ship][1],"Original ship painting")):
        image=bpy.data.images.load(str(file))
        image.name=label
        image.use_fake_user=True
    for area in bpy.context.screen.areas:
        if area.type=="VIEW_3D":
            area.spaces.active.region_3d.view_distance=1.55
            area.spaces.active.shading.color_type="TEXTURE"
    bpy.context.scene["Source"]="Registered to the Studio surface. Fixed collar, swiveling head, separate recoil assembly and measured emitter positions."
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.file.pack_all()
    bpy.ops.wm.save_as_mainfile(filepath=str(folder/"fitted.blend"))
    record=dict(id="r333-"+ship+"-"+family+"-fitted",provider="local",model="Blender 5.3",prompt=None,
        created_at=datetime.now(timezone.utc).isoformat(),status="succeeded",
        inputs=[dict(path="review.glb",role="Reduced from the preserved original Studio mesh"),
                dict(path="../concept.png",role="Ship-specific design"),dict(path="../orthographic.png",role="Drawings")],
        outputs=["fitted.glb","fitted.blend","combat-parts.glb","clean-color.png"],seat=seat,
        faces={o.name:len(o.data.polygons) for o in (head,ring,slide)})
    (folder/"fitted.ledger-record.json").write_bytes((json.dumps(dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[record]),indent=2)+"\n").encode())


if __name__=="__main__":
    for ship in SHIPS:
        for family in ("kinetic-cannon","plasma-caster","pulse-repeater"):
            path=ASSETS/ship/family/"studio"
            if (path/"clean-color.png").exists(): build(ship,family)
