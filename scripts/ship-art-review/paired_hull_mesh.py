"""World-space mesh and packed PBR finishes shared by the two exterior studies."""
from math import cos, sin, tau
from pathlib import Path
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from modeling import Part, strip, box, rod, profile
from paired_hull_review import OUT, arch


def material(name, rgb, metal, rough, texture=None, emission=0):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*rgb, 1)
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*rgb, 1)
    shader.inputs["Metallic"].default_value = metal
    shader.inputs["Roughness"].default_value = rough
    if texture:
        file = OUT / "finishes" / (texture + ".png")
        image = bpy.data.images.load(str(file), check_existing=True)
        image.pack()
        node = mat.node_tree.nodes.new("ShaderNodeTexImage")
        node.image = image
        mat.node_tree.links.new(node.outputs["Color"], shader.inputs["Base Color"])
    if emission:
        shader.inputs["Emission Color"].default_value = (*rgb, 1)
        shader.inputs["Emission Strength"].default_value = emission
    return mat


def palette(ship):
    colors = {
        "silver": ((.43, .46, .5), .54, .47, "glacier-silver"),
        "blue": ((.085, .12, .19), .45, .50, "glacier-blue"),
        "iron": ((.065, .078, .09), .58, .46, "glacier-iron"),
    } if ship == "glacier-tongue" else {
        "ivory": ((.34, .295, .24), .42, .52, "delta-ivory"),
        "slate": ((.105, .11, .13), .48, .55, "delta-shoulder"),
        "floor": ((.23, .205, .18), .36, .61, "delta-floor"),
        "iron": ((.12, .12, .13), .58, .51, "delta-return"),
    }
    colors.update(glass=((.023,.031,.040),.45,.21), alloy=((.21,.22,.235),.76,.34),
                  gasket=((.029,.031,.035),.36,.6), bronze=((.30,.20,.111),.66,.43),
                  amber=((.83,.53,.24),.24,.34,None,.65), dim=((.35,.221,.12),.34,.38,None,.17))
    title = "Glacier" if ship=="glacier-tongue" else "Delta"
    return {k:material(f"{title} · {k} exterior finish",*v) for k,v in colors.items()}


def uv_faces(obj, face_ids, repeat):
    mesh = obj.data
    layer = mesh.uv_layers.active or mesh.uv_layers.new(name="Surface")
    xyz = arch.points(obj)
    for face_id in face_ids:
        face = mesh.polygons[face_id]
        verts = xyz[list(face.vertices)]
        # Newell's normal includes all edges of a chamfered or concave face.
        normal = np.sum(np.cross(verts, np.roll(verts,-1,axis=0)),axis=0)
        axis = int(np.abs(normal).argmax())
        a,b = ((1,2),(0,2),(0,1))[axis]
        for idx,p in zip(face.loop_indices,verts):
            layer.data[idx].uv = (p[a]/repeat,p[b]/repeat)


def artwork_uv(obj, slots, mat, project, size, eligible):
    """Map a masked plate atlas only onto the named physical surfaces and orientations."""
    xyz=arch.points(obj)
    start=bpy.data.meshes.get(obj.data.name)
    choices={i for i,m in enumerate(start.materials) if m and m.name in slots}
    if not choices:
        return
    mat_index=start.materials.find(mat.name)
    if mat_index<0:
        start.materials.append(mat)
        mat_index=len(start.materials)-1
    uv=np.asarray([project(v) for v in xyz],dtype=float)/size
    uv[:,1]=1-uv[:,1]
    layer=start.uv_layers.active or start.uv_layers.new(name="Plate surface")
    for f in start.polygons:
        if f.material_index not in choices:
            continue
        ids=list(f.vertices)
        points=xyz[ids]
        normal=np.sum(np.cross(points,np.roll(points,-1,axis=0)),axis=0)
        normal/=max(float(np.linalg.norm(normal)),1.e-8)
        if eligible(points.mean(axis=0),normal):
            f.material_index=mat_index
            for loop,index in zip(f.loop_indices,ids):
                layer.data[loop].uv=uv[index]


def resurface(obj, changes, repeat=145):
    changed = set()
    for i,old in enumerate(obj.data.materials):
        if old and old.name in changes:
            obj.data.materials[i]=changes[old.name]
            changed.add(i)
    if changed:
        uv_faces(obj,[p.index for p in obj.data.polygons if p.material_index in changed],repeat)


def finish(part, palette, collection, repeat=145):
    part.vertices = [(-x,-y,z) for x,y,z in part.vertices]
    obj = part.bake(palette,0,1)
    if collection not in obj.users_collection:
        for coll in list(obj.users_collection):
            coll.objects.unlink(obj)
        collection.objects.link(obj)
    # Correct separately built ring, plate and casing components in mesh space.
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(obj.data)
    bm.free()
    obj.data.update()
    uv_faces(obj,range(len(obj.data.polygons)),repeat)
    return obj


def ring_x(x,y,z,ry,rz,count=48,exponent=1):
    def signed(v):
        return (1 if v>=0 else -1)*abs(v)**exponent
    return [(x,y+ry*signed(cos(tau*i/count)),z+rz*signed(sin(tau*i/count))) for i in range(count)]


def upper(trees,x,y,fallback=None):
    hits = [p.z for tree in trees if (p:=tree.ray_cast((x,y,380),(0,0,-1))[0]) is not None]
    if hits:
        return max(hits)
    if fallback is None:
        raise ValueError(f"Unseated deck at {(x,y)}")
    return fallback
