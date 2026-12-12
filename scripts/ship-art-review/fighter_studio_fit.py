"""Fit a downloaded Studio fighter to its registered views. Preserve the paint across three wreck parts."""
from datetime import datetime, timezone
import hashlib
import json
import math
from pathlib import Path
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
from mathutils.geometry import barycentric_transform
import numpy as np

ROOT = Path(__file__).resolve().parents[2]


def split_part(source, collection, name, planes, interior, surface_normal):
    mesh = source.data.copy()
    obj = bpy.data.objects.new(name, mesh)
    mesh.name = name
    collection.objects.link(obj)
    mesh.materials.append(interior)
    bm = bmesh.new()
    bm.from_mesh(mesh)
    # UV borders have duplicated vertices. Join their positions so each cut forms closed edge loops.
    bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=.00001)
    for point, normal in planes:
        cut = bmesh.ops.bisect_plane(bm, geom=list(bm.verts)+list(bm.edges)+list(bm.faces),
                                     plane_co=point, plane_no=normal, clear_outer=True, dist=.00001)
        border = [e for e in cut["geom_cut"] if isinstance(e, bmesh.types.BMEdge) and e.is_valid and e.is_boundary]
        if border:
            faces = bmesh.ops.holes_fill(bm, edges=border, sides=0)["faces"]
            for f in faces:
                f.material_index = len(mesh.materials)-1
                f.smooth = False
                if f.normal.dot(normal)<0:
                    f.normal_flip()
    bm.to_mesh(mesh)
    bm.free()
    assert len(mesh.polygons)>12, name
    assert any(f.material_index==len(mesh.materials)-1 for f in mesh.polygons), (name,"missing cut interior")
    mesh.update()
    normals = [surface_normal(v.co) for v in mesh.vertices]
    corners = [None] * len(mesh.loops)
    for face in mesh.polygons:
        for i in face.loop_indices:
            corners[i] = normals[mesh.loops[i].vertex_index] if face.use_smooth else face.normal.copy()
    mesh.normals_split_custom_set(corners)
    mesh.calc_loop_triangles()
    cut = max((t for t in mesh.loop_triangles if t.material_index==len(mesh.materials)-1), key=lambda t:t.area)
    obj["wreck_heat_m"] = list(sum((mesh.vertices[i].co for i in cut.vertices),Vector())/3)
    return obj


def export(path, objects):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objects:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.export_scene.gltf(filepath=str(path), export_format="GLB", use_selection=True,
                              export_apply=True, export_extras=True)


def fit(ship):
    folder = ROOT / "Assets/ShipConcepts/fighter-design-r379" / ship
    studio = folder / "studio"
    ref = json.loads((studio / "registration.json").read_bytes())
    job = json.loads((studio / "submission.json").read_bytes())
    bpy.ops.wm.open_mainfile(filepath=str(folder / "fighter-references.blend"))
    guides = bpy.data.collections["Registered fighter drawings"]
    for guide in guides.objects:
        guide.matrix_world = Matrix.Rotation(-math.pi/2, 4, "Z") @ guide.matrix_world
    existing = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(studio / "review.glb"))
    incoming = [o for o in bpy.context.scene.objects if o not in existing and o.type=="MESH"]
    assert len(incoming)==1, [o.name for o in incoming]
    craft = incoming[0]
    coords = np.array([tuple(craft.matrix_world @ v.co) for v in craft.data.vertices])
    lo, hi = coords.min(axis=0), coords.max(axis=0)
    extent = hi-lo
    # Studio front normally faces -Y in Blender. The pointed prow is narrower than the engine end.
    nose_lo = np.ptp(coords[coords[:,1]<lo[1]+extent[1]*.08,0])
    nose_hi = np.ptp(coords[coords[:,1]>hi[1]-extent[1]*.08,0])
    nose = -1 if nose_lo<nose_hi else 1
    length, width = ref["length_m"], ref["beam_m"]
    left = next(v for v in ref["views"] if v["view"]=="left")
    height = length*left["height"]/left["width"]
    centered = coords - (lo+hi)*.5
    aligned = np.column_stack((nose*centered[:,1]*length/extent[1],
                               -nose*centered[:,0]*width/extent[0], centered[:,2]*height/extent[2]))
    # The dense original supplied smooth normals across UV islands. Carry those through the same fit.
    axes = Matrix(((0,nose*length/extent[1],0),(-nose*width/extent[0],0,0),(0,0,height/extent[2])))
    normal_matrix = (axes @ craft.matrix_world.to_3x3()).inverted().transposed()
    smooth = [(normal_matrix @ corner.vector).normalized() for corner in craft.data.corner_normals]
    craft.parent = None
    craft.matrix_world = Matrix.Identity(4)
    craft.data.vertices.foreach_set("co",aligned.astype("f").ravel())
    for face in craft.data.polygons:
        face.use_smooth = True
    craft.data.update()
    craft.data.normals_split_custom_set(smooth)
    craft.data.calc_loop_triangles()
    tri = [(tuple(t.vertices),tuple(t.loops)) for t in craft.data.loop_triangles]
    vertices = [v.co.copy() for v in craft.data.vertices]
    tree = BVHTree.FromPolygons(vertices,[v for v,_ in tri],all_triangles=True)

    def surface_normal(point):
        hit, normal, index, _ = tree.find_nearest(point)
        ids, loops = tri[index]
        value = barycentric_transform(hit, *(vertices[i] for i in ids), *(smooth[i] for i in loops))
        return value.normalized() if value.length_squared>.000001 else normal

    craft.name = craft.data.name = "FighterHull"
    # A clean, unbroken model supplies the full shield and the collision surface.
    hull_collection=bpy.data.collections.new("Flight hull")
    bpy.context.scene.collection.children.link(hull_collection)
    for c in list(craft.users_collection):
        c.objects.unlink(craft)
    hull_collection.objects.link(craft)
    wrecks = bpy.data.collections.new("Breakup sections")
    bpy.context.scene.collection.children.link(wrecks)
    interior = bpy.data.materials.new("Torn fighter alloy")
    interior.use_nodes = True
    base = interior.node_tree.nodes.get("Principled BSDF")
    base.inputs["Base Color"].default_value = (.053,.045,.036,1)
    base.inputs["Roughness"].default_value = .8
    base.inputs["Metallic"].default_value = .65
    cuts = []
    for sign in (1,-1):
        # Cuts cross the structural roots, leaving the nose and cockpit together.
        point = Vector((0,sign*width*.16,0))
        normal = Vector((.065,sign,.17)).normalized()
        cuts.append((point,normal))
    pieces = [split_part(craft,wrecks,"FighterBody",cuts,interior,surface_normal)]
    for label,(point,normal) in zip(("FighterPort","FighterStarboard"),cuts):
        pieces.append(split_part(craft,wrecks,label,[(point,-normal)],interior,surface_normal))
    prefix = "Delta" if ship=="delta-tree" else "Glacier"
    runtime = studio / (prefix+"Fighter.glb")
    export(runtime,[craft,*pieces])
    export(studio/"fitted.glb",[craft])
    wrecks.hide_render = wrecks.hide_viewport = True
    guides.hide_render = guides.hide_viewport = True
    for area in bpy.context.screen.areas:
        if area.type=="VIEW_3D":
            region=area.spaces.active.region_3d
            region.view_rotation=Vector((-.75,.82,-.60)).to_track_quat("-Z","Y")
            region.view_distance=length*1.45
            area.spaces.active.shading.color_type="TEXTURE"
    bpy.context.scene["source_task"] = job["provider_task_id"]
    bpy.context.scene["fit_basis"] = "Registered top and port drawings. Nose and engine end checked against the Studio profile."
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.file.pack_all()
    bpy.ops.wm.save_as_mainfile(filepath=str(studio/"fitted.blend"))
    record = dict(task=job["provider_task_id"],blender=bpy.app.version_string,
                  source_span=extent.tolist(),nasal_widths=[float(nose_lo),float(nose_hi)],nose_axis=nose,
                  length_m=length,beam_m=width,height_m=height,
                  gate_width_m=84,gate_height_m=32,parts={o.name:len(o.data.polygons) for o in [craft,*pieces]},
                  wreck_heat_m={o.name:list(o["wreck_heat_m"]) for o in pieces})
    (studio/"fit.json").write_text(json.dumps(record,indent=2)+"\n",encoding="utf8")
    entry=dict(id="r380-fitted-"+job["provider_task_id"],provider="local",model="Blender "+bpy.app.version_string,
               created_at=datetime.now(timezone.utc).isoformat(),prompt=None,status="succeeded",
               inputs=[dict(path="review.glb",role="Reduced Studio model with original UVs"),dict(path="../fighter-references.blend",role="Registered fighter drawings")],
               outputs=[runtime.name,"fitted.glb","fitted.blend"],sha256=hashlib.sha256(runtime.read_bytes()).hexdigest())
    (studio/"fitted.ledger-record.json").write_text(json.dumps(dict(schema="asset-ledger.record/1",
        project="aquila-code-dark-game",jobs=[entry]),indent=2)+"\n",encoding="utf8")
    print("FIGHTER FIT",json.dumps(record),flush=True)


if __name__ == "__main__":
    fit(sys.argv[sys.argv.index("--")+1])
