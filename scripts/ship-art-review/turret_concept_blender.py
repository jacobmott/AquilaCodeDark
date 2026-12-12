"""Build the two Blender fitting studies from the registered images, and export their review meshes."""
from datetime import datetime, timezone
import json
from math import cos, pi, sin
import os
from pathlib import Path

import bpy
import numpy as np
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT/"Assets/ShipConcepts/turret-design-r333"
WORK = ROOT/".runtime/carrier-turret-design-r333"
SHIPS = {
    "delta-tree": ("Delta", "sunburst-r144/58-delta-tree.png", "delta-clean-finish-r270/final/close.png"),
    "glacier-tongue": ("Glacier", "sunburst-r144/41-glacier-tongue.png", "glacier-smooth-r269/final/owner.png"),
}


def collection(name):
    col=bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(col)
    return col


def empty(name, col, location=(0,0,0)):
    obj=bpy.data.objects.new(name,None)
    col.objects.link(obj)
    obj.location=location
    obj.empty_display_size=.03
    return obj


def material(name,color,metal,rough):
    mat=bpy.data.materials.new(name)
    mat.diffuse_color=(*color,1)
    mat.use_nodes=True
    shader=mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value=(*color,1)
    shader.inputs["Metallic"].default_value=metal
    shader.inputs["Roughness"].default_value=rough
    return mat


def preserve_parent(obj,parent):
    bpy.context.view_layer.update()
    world=obj.matrix_world.copy()
    obj.parent=parent
    obj.matrix_world=world


def mesh(name,vertices,faces,materials,col):
    data=bpy.data.meshes.new(name)
    data.from_pydata(vertices,[],faces)
    data.materials.clear()
    for m in materials:
        data.materials.append(m)
    data.update()
    obj=bpy.data.objects.new(name,data)
    col.objects.link(obj)
    for face in data.polygons:
        face.use_smooth=True
    return obj


def strips(rows,cols,loop=True):
    return [(i*cols+j,i*cols+(j+1)%cols,(i+1)*cols+(j+1)%cols,(i+1)*cols+j)
            for i in range(rows-1) for j in range(cols if loop else cols-1)]


def casing(points,paint,col,pitch):
    ntheta,nx=points.shape[:2]
    # Share both end vertices and the longitudinal seam. UVs keep one full turn for texture filtering.
    vertices=[points[0,0].tolist(),points[0,-1].tolist()]
    def index(i,j):
        if j==0: return 0
        if j==nx-1: return 1
        return 2+(i%(ntheta-1))*(nx-2)+j-1
    vertices+=points[:-1,1:-1].reshape(-1,3).tolist()
    faces,uvs=[],[]
    for i in range(ntheta-1):
        for j in range(nx-1):
            corners=[(i,j),(i,j+1),(i+1,j+1),(i+1,j)]
            if j==0: corners.pop()
            if j==nx-2: corners.pop(2)
            faces.append([index(a,b) for a,b in corners])
            uvs.extend([(b/(nx-1),a/(ntheta-1)) for a,b in corners])
    obj=mesh("Painted outer shell",vertices,faces,[paint],col)
    uv=obj.data.uv_layers.new(name="Sheet projection")
    uv.data.foreach_set("uv",np.float32(uvs).ravel())
    preserve_parent(obj,pitch)
    return obj


def collar(fit,mats,col,yaw):
    h=fit["collar_height"]
    profile=[(.90,0),(.956,.04),(.994,.25),(1.,.32),(1.,.70),(.989,.79),(.982,.9),
             (.966,1.),(.89,.98),(.89,.56)]
    n=100
    verts=[(fit["collar_rx"]*r*cos(2*pi*j/n),fit["collar_ry"]*r*sin(2*pi*j/n),z*h) for r,z in profile for j in range(n)]
    faces=strips(len(profile),n)
    faces.extend([tuple(reversed(range(n))),tuple(range((len(profile)-1)*n,len(profile)*n))])
    o=mesh("Flush deck collar",verts,faces,mats,col)
    for i,p in enumerate(o.data.polygons):
        p.material_index=([1,1,2,0,0,2,0,0,1][i//n] if i<len(faces)-2 else 1)
    # Keep the deck fitting stationary and fill the space below the movable shell.
    h2=fit["hinge_z"]*.98
    skirt_profile=[(.91,h*.75),(.91,h*.94),(.87,h2),(.83,h2+.008)]
    verts=[(fit["collar_rx"]*r*cos(2*pi*j/n),fit["collar_ry"]*r*sin(2*pi*j/n),z)
           for r,z in skirt_profile for j in range(n)]
    faces=strips(len(skirt_profile),n)+[tuple(range((len(skirt_profile)-1)*n,len(skirt_profile)*n))]
    skirt=mesh("Swivel skirt",verts,faces,[mats[1]],col)
    preserve_parent(skirt,yaw)


def barrel(label,side,fit,mats,col,pitch):
    y=side*fit["muzzle_y_separation"]/2
    z=fit["hinge_z"]
    tip=fit["muzzle_x"]
    start=fit["root_x"]-.018
    length=tip-start
    r=fit["barrel_radius"]
    profile=[(0.,1.17),(.16,1.16),(.19,1.04),(.48,1.03),(.49,.97),(.79,.96),
             (.80,.9),(.835,.90),(.84,.96),(.943,.94),(.948,1.0),(.991,1.),(1.,.95),(1.,.69),(.92,.67)]
    n=48
    verts=[(start+t*length,y+r*rad*cos(2*pi*j/n),z+r*rad*sin(2*pi*j/n)) for t,rad in profile for j in range(n)]
    faces=strips(len(profile),n)+[tuple(range((len(profile)-1)*n,len(profile)*n))]
    obj=mesh("Barrel."+label,verts,faces,mats,col)
    for i,face in enumerate(obj.data.polygons):
        strip=i//n
        face.material_index=2 if strip in (10,11,12) else 1 if strip in (4,6,7,13,14) else 0
    preserve_parent(obj,pitch)
    marker=empty("Muzzle."+label,col,(tip,y,z))
    preserve_parent(marker,obj)
    return y


def delta_sleeve(label,y,fit,mats,col,pitch):
    r=fit["barrel_radius"]
    x0,x1=fit["root_x"]+.003,fit["fairing_end_x"]
    bpy.ops.mesh.primitive_cube_add(size=1,location=((x0+x1)/2,y,fit["hinge_z"]+.003))
    obj=bpy.context.object
    obj.name="Ivory sleeve."+label
    for owner in list(obj.users_collection): owner.objects.unlink(obj)
    col.objects.link(obj)
    obj.dimensions=(x0-x1,r*3.05,r*2.85)
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    obj.data.materials.append(mats[0])
    bevel=obj.modifiers.new("Rolled casing edges","BEVEL")
    bevel.width=r*.65
    bevel.segments=5
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    obj.modifiers.new("Broad faces","WEIGHTED_NORMAL")
    preserve_parent(obj,pitch)


def glacier_brow(label,y,fit,mats,col,pitch):
    r=fit["barrel_radius"]
    n=31
    verts=[]
    for k in range(6):
        t=k/5
        for j in range(n):
            a=pi*j/(n-1)
            radius=r*(1.35+.40*t)
            x=fit["root_x"]+.044-.135*t-.032*sin(a)*(1-t)
            verts.append((x,y+radius*cos(a),fit["hinge_z"]+radius*sin(a)+.012*t))
    obj=mesh("Swept silver brow."+label,verts,strips(6,n,False),[mats[0]],col)
    thick=obj.modifiers.new("Folded edge","SOLIDIFY")
    thick.thickness=.0028
    preserve_parent(obj,pitch)


def photo_guides(folder,fit,col):
    dim=627
    s=fit["scale_per_plan_pixel"]
    top,side=fit["raw_view_bounds"]["top"],fit["raw_view_bounds"]["side"]
    base=side[3]
    zscale=s*fit["side_pixels_to_plan"]
    cy=(top[1]+top[3])/2
    for name in ("top","side","front","rear"):
        box=fit["raw_view_bounds"][name]
        if name in ("front","rear"):
            sign=-1 if name=="front" else 1
            xs=(top[3]-top[1])*s/(box[2]-box[0])
            ys=(base-side[1])*zscale/(box[3]-box[1])
            u,v=(0,sign*dim*xs,0),(0,0,dim*ys)
            pos=(0,sign*(dim/2-(box[0]+box[2])/2)*xs,(box[3]-dim/2)*ys)
        elif name=="side":
            u,v=(-dim*zscale,0,0),(0,0,dim*zscale)
            pos=((fit["pivot_plan_x"]-top[0]-(dim/2-side[0])*fit["side_pixels_to_plan"])*s,0,(base-dim/2)*zscale)
        else:
            u,v=(-dim*s,0,0),(0,dim*s,0)
            pos=((fit["pivot_plan_x"]-dim/2)*s,(cy-dim/2)*s,0)
        o=empty(name.title()+" drawing",col)
        o.empty_display_type="IMAGE"
        o.data=bpy.data.images.load(str(folder/(name+".png")),check_existing=True)
        o.empty_display_size=1
        m=Matrix((Vector(u),Vector(v),Vector(u).cross(Vector(v)).normalized())).transposed().to_4x4()
        m.translation=pos
        o.matrix_world=m
        o.color=(1,1,1,.45)
        o.show_empty_image_perspective=False
    col.hide_viewport=True
    col.hide_render=True


def studio(scene,col,parts):
    eye=bpy.data.cameras.new("Art review")
    cam=bpy.data.objects.new("Review camera",eye)
    col.objects.link(cam)
    cam.location=(1.30,1.32,.85)
    focus=Vector((.035,0,.11))
    cam.rotation_euler=(focus-cam.location).to_track_quat("-Z","Y").to_euler()
    eye.type="ORTHO"
    scene.camera=cam
    bpy.context.view_layer.update()
    local=cam.matrix_world.inverted()
    points=[local@(o.matrix_world@Vector(v)) for o in parts if o.type=="MESH" for v in o.bound_box]
    xmax,xmin=max(p.x for p in points),min(p.x for p in points)
    ymax,ymin=max(p.y for p in points),min(p.y for p in points)
    eye.ortho_scale=max(xmax-xmin,(ymax-ymin)*1.5)*1.12
    cam.location+=cam.rotation_euler.to_quaternion()@Vector(((xmax+xmin)/2,(ymax+ymin)/2,0))
    for name,loc,power,size in [("Softbox",(.7,.3,1.8),40,1.55),("Fill",(-.6,1.4,.8),14,1.4),("Rim",(-.7,-.8,1.4),25,1.2)]:
        light=bpy.data.lights.new(name,"AREA")
        light.energy=power
        light.shape="DISK"
        light.size=size
        o=bpy.data.objects.new(name,light)
        col.objects.link(o);o.location=loc
        o.rotation_euler=(focus-o.location).to_track_quat("-Z","Y").to_euler()
    scene.world=bpy.data.worlds.new("Soft neutral studio")
    scene.world.use_nodes=True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value=(.29,.31,.35,1)
    scene.world.node_tree.nodes["Background"].inputs[1].default_value=.6
    bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.002))
    ground=bpy.context.object
    ground.name="Studio ground"
    ground.data.materials.append(material("Studio slate",(.021,.030,.044),0,.7))
    scene.render.engine="CYCLES"
    scene.cycles.samples=12
    scene.cycles.use_denoising=True
    scene.render.resolution_x=1050
    scene.render.resolution_y=700
    scene.render.resolution_percentage=100
    scene.view_settings.view_transform="AgX"
    return cam


def build(slug):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    folder=ASSETS/slug
    fit=json.loads((WORK/slug/"fit.json").read_text())
    kind,original,detail=SHIPS[slug]
    is_delta=kind=="Delta"
    col=collection("Turret study")
    yaw=empty("Deck swivel",col)
    pitch=empty("Gun hinge",col,(0,0,fit["hinge_z"]))
    preserve_parent(pitch,yaw)
    silver=material("Ivory casing" if is_delta else "Silver armor",(.66,.58,.46) if is_delta else (.56,.61,.68),.42 if is_delta else .64,.32)
    graphite=material("Graphite",(.05,.055,.067),.66,.31)
    dark=material("Dark seam",(.014,.017,.022),.37,.43)
    trim=material("Champagne bronze" if is_delta else "Polished alloy",(.55,.37,.19) if is_delta else (.42,.47,.53),.74,.27)
    paint=material("Paint traced from registered drawings",(.54,.54,.54),.29,.38)
    node=paint.node_tree.nodes.new("ShaderNodeTexImage")
    node.image=bpy.data.images.load(str(folder/"shell-color.png"))
    paint.node_tree.links.new(node.outputs["Color"],paint.node_tree.nodes.get("Principled BSDF").inputs["Base Color"])
    casing(np.load(WORK/slug/"surface.npy"),paint,col,pitch)
    collar(fit,[silver,dark,trim],col,yaw)
    for label,side in (("L",1),("R",-1)):
        y=barrel(label,side,fit,[graphite,dark,trim],col,pitch)
        (delta_sleeve if is_delta else glacier_brow)(label,y,fit,[silver,dark],col,pitch)
    photo_guides(folder,fit,collection("Registered drawing planes · enable for tracing"))
    for path,name in [(folder/"concept.png","Original turret concept"),(ASSETS.parent/original,"Original ship painting"),
                      (ASSETS.parent/detail,"Accepted ship finish")]:
        source_image=bpy.data.images.load(str(path))
        source_image.name=name
        source_image.use_fake_user=True
    marker=collection("Original game fitting · enable for comparison")
    src=ASSETS.parent/"carrier-volley-r319"/slug/(kind+"Volley.glb")
    prior=set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(src))
    for o in set(bpy.data.objects)-prior:
        if o.name not in ("HeadBurstTurret","BurstBarrelA","BurstBarrelB"):
            bpy.data.objects.remove(o,do_unlink=True)
            continue
        for c in list(o.users_collection):c.objects.unlink(o)
        marker.objects.link(o)
        o.location.z+=.28
    marker.hide_viewport=marker.hide_render=True
    scene=bpy.context.scene
    scene["Role"]="Reference-derived shape and fit study for the game. Recess depth and hidden surfaces are inferred."
    cam=studio(scene,collection("Studio"),list(col.objects))
    for area in bpy.context.screen.areas:
        if area.type=="VIEW_3D":
            space=area.spaces.active
            space.region_3d.view_perspective="CAMERA"
            space.shading.color_type="TEXTURE"
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.file.pack_all()
    scene.render.filepath=str(folder/"blender-review.png")
    bpy.ops.wm.save_as_mainfile(filepath=str(folder/"fitting-study.blend"))
    bpy.ops.object.select_all(action="DESELECT")
    for o in col.objects:o.select_set(True)
    bpy.context.view_layer.objects.active=yaw
    bpy.ops.export_scene.gltf(filepath=str(folder/"fitting-study.glb"),export_format="GLB",use_selection=True,
                              export_extras=True,export_apply=True)
    bpy.ops.render.render(write_still=True)
    stamp=datetime.now(timezone.utc).isoformat()
    job=dict(id="r333-"+slug+"-blender-fitting",provider="local",model="Blender 5.3",prompt=None,created_at=stamp,
             status="succeeded",inputs=[dict(path="orthographic.png",role="Four source elevations"),
             dict(path="concept.png",role="Three-quarter concept"),dict(path=os.path.relpath(src,folder).replace(os.sep,"/"),
             role="Earlier game rig in separate reference collection")],outputs=["fitting-study.blend","fitting-study.glb","blender-review.png"],
             note="Local reference-derived fitting mesh. Inferred shell depth and clean drawn pigment regions; no Tripo job.")
    (folder/"fitting.ledger-record.json").write_text(json.dumps(dict(schema="asset-ledger.record/1",
        project="aquila-code-dark-game",jobs=[job]),indent=2)+"\n",encoding="utf8")


if __name__=="__main__":
    for ship in SHIPS:
        build(ship)
