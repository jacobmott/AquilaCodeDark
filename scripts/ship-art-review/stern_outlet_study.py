"""Fit the two terminal banks in their registered stern views, keeping their root joints."""
from hashlib import sha256
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0,str(Path(__file__).resolve().parent))
import lower_hull_study as low
import glacier_stern_scale as glacier
from delta_foredeck_and_exhausts import CENTERS, HEIGHTS
from paired_hull_mesh import Part, box, finish, rod, strip

arch,pair=low.arch,low.pair
OUT=arch.ART/"stern-outlet-fit-r264"
PROOF=arch.ROOT/"Docs/Testing/research-battleship-lower-hulls.json"
BASE=arch.read(PROOF)["ships"]
SHIPS=low.SHIPS
REGIONS={"delta-tree":((466,165,1192,634),(-606,2.5,96),"Exhaust bank"),
         "glacier-tongue":((524,177,1204,612),(-588,0,60),"Outlet armor")}


def parent(ship,kind):
    record=BASE[ship]["model"][kind]
    p=arch.ROOT/record["path"]
    if pair.record(p)["sha256"]!=record["sha256"]:
        raise ValueError(f"Reviewed study changed: {p}")
    return p


def drawing(ship):
    return arch.read(OUT/"art-marks.json")["centers"][ship]


def path(ship,kind):
    return OUT/ship/(ship+(".blend" if kind=="native" else ".glb"))


def bright_center(name,point):
    hit=arch.tree(name).ray_cast((-1200,*point),(1,0,0))[0]
    if hit is None:
        raise ValueError("Missing hub "+name)
    return np.asarray(hit)


def original_hubs(ship):
    if ship=="delta-tree":
        return {side+str(t):bright_center(f"{side} exhaust {t} · recessed amber core",(y,z)) for side,y in CENTERS.items()
                for t,z in HEIGHTS.items()}
    return {k:bright_center("Aft housing "+k,r["center_yz_m"]) for k,r in low.prior.stern.MOUNTS.items()}


def offsets(ship,world):
    view=low.stern_view(ship)
    marks=drawing(ship)
    proj={k:np.array(view.project(p)) for k,p in world.items()}
    desired={}
    if ship=="delta-tree":
        # Fit the middle pair. Outer pairs inherit that shift without any use of their centers.
        for side in CENTERS:
            du=marks[side+"2"][0]-proj[side+"2"][0]
            for tier in HEIGHTS:
                k=side+str(tier)
                desired[k]=proj[k]+(du,0)
    else:
        # Three port outlets define the spread at their respective heights.
        # Reflect their distances about the retained central hub. The three
        # starboard points are independent drawings checks.
        axis=proj["2.2"]
        painted_axis=np.array(marks["2.2"])
        for left,right in (("1.2","1.1"),("2.3","2.1"),("3.2","3.1")):
            d=np.asarray(marks[left])-painted_axis
            desired[left]=axis+d
            desired[right]=axis+d*np.array([-1,1])
        desired["2.2"]=axis
    jac=np.array([np.asarray(view.project(p))-view.project((0,0,0)) for p in ((0,1,0),(0,0,1))]).T
    return {k:np.linalg.solve(jac,desired[k]-p) for k,p in proj.items()}


def translate_faces(ship,world,moves,amount):
    updated={}
    for k,change in moves.items():
        shift=change*amount
        updated[k]=world[k]+np.r_[0,shift]
        if np.linalg.norm(shift)<.00001:
            continue
        if ship=="delta-tree":
            prefix=k[:-1]+" exhaust "+k[-1]+" · "
            for role in ("circular rim and recessed vanes","recessed amber core","twin-feed casting"):
                ob=arch.obj(prefix+role)
                xyz=arch.points(ob)
                if role=="twin-feed casting":
                    t=np.clip((-528-xyz[:,0])/68,0,1)
                    weight=t*t*(3-2*t)
                else:
                    weight=np.ones(len(xyz))
                move_vertices(ob,xyz,shift,weight)
        else:
            ob=arch.obj("Aft housing "+k)
            xyz=arch.points(ob)
            root,sleeve,face=glacier.part_masks(ob)
            depths=-xyz[:,0]
            start,end=depths[root&sleeve].mean(),depths[face&sleeve].mean()
            t=np.clip((depths-start)/(end-start),0,1)
            weight=t*t*(3-2*t)
            weight[root],weight[face]=0,1
            move_vertices(ob,xyz,shift,weight)
    bpy.context.view_layer.update()
    return updated


def move_vertices(ob,xyz,shift,weight):
    inv=ob.matrix_world.inverted()
    for i in np.flatnonzero(weight):
        point=xyz[i].copy()
        point[1:]+=weight[i]*shift
        ob.data.vertices[int(i)].co=inv@Vector(point)
    ob.data.update()


def export(ship,file):
    seen={}
    for image in sorted(bpy.data.images,key=lambda i:i.name):
        if image.source!="FILE" or not image.packed_file:
            continue
        key=(sha256(image.packed_file.data).digest(),image.colorspace_settings.name,image.alpha_mode,tuple(image.size))
        if key in seen:
            image.user_remap(seen[key])
        else:
            seen[key]=image
    (low.delta.fit.export_ship if ship=="delta-tree" else arch.export)(file)


def build(ship,variant):
    import stern_service_armor as armor
    source=parent(ship,"native")
    arch.load(source)
    bpy.context.preferences.filepaths.save_version=0
    folder=OUT/ship if variant=="final" else OUT/"trials"/ship/variant
    folder.mkdir(parents=True,exist_ok=True)
    world=original_hubs(ship)
    moves=offsets(ship,world)
    strength={"half":.5,"spread":1.0,"final":1.0}[variant]
    moved=translate_faces(ship,world,moves,strength)
    additions=armor.build(ship,moved) if variant=="final" else []
    choice=OUT/"glacier-vane-choice.json"
    if ship=="glacier-tongue" and variant=="final" and choice.is_file():
        set_vanes(arch.read(choice)["gain"])
    tolist=lambda data:{k:np.asarray(q).round(5).tolist() for k,q in data.items()}
    arch.write(folder/"layout.json",dict(variant=variant,strength=strength,original_hubs=tolist(world),new_hubs=tolist(moved),
                 shift_yz_m=tolist({k:v*strength for k,v in moves.items()}),additions=additions))
    native=folder/(ship+".blend")
    bpy.ops.wm.save_as_mainfile(filepath=str(native),compress=True,relative_remap=True)
    files=[native]
    if variant=="final":
        exchange=path(ship,"exchange")
        export(ship,exchange)
        files.append(exchange)
    inputs=[source,low.art(ship,"stern"),low.art(ship,"painting"),OUT/"art-marks.json",
            OUT/(ship+"-service-metal.png"),Path(__file__),Path(armor.__file__)]
    if ship=="delta-tree" and variant=="final":
        inputs.extend(OUT/f for f in ("delta-core-metal.png","delta-core-light.png"))
    if ship=="glacier-tongue" and variant=="final" and choice.is_file():
        inputs.append(choice)
    low.receipt("models",files,inputs,
                dict(variant=variant,units="m"),directory=folder,round_number=264)
    print("BUILT",ship,variant,tolist(moves),flush=True)


def detail(ship,scene):
    rect,pivot,label=REGIONS[ship]
    view=low.stern_view(ship)
    view.apply(scene,rect,1.75)
    bpy.context.view_layer.update()
    camera=scene.camera
    w,h=scene.render.resolution_x,scene.render.resolution_y
    half=camera.data.ortho_scale/2
    return dict(label=label,crop=[0,0,w,h],focus=pivot,image=f"media/r264-{ship}-source.webp",
                source_view="stern",source_crop=rect,camera=dict(camera_to_world=[list(row) for row in camera.matrix_world],
                    image_size=[w,h],frame=[-half,half,-half*h/w,half*h/w]))


def setup_render(scene,samples):
    scene.render.engine="CYCLES"
    scene.cycles.samples=samples
    scene.cycles.use_denoising=True
    scene.render.film_transparent=True
    scene.render.image_settings.file_format="PNG"
    scene.render.image_settings.color_mode="RGBA"
    scene.render.threads_mode,scene.render.threads="FIXED",8
    prefs=bpy.context.preferences.addons["cycles"].preferences
    try:
        prefs.compute_device_type="OPTIX"
        prefs.refresh_devices()
        for dev in prefs.devices:
            dev.use=dev.type=="OPTIX"
        scene.cycles.device="GPU" if any(d.use for d in prefs.devices) else "CPU"
    except (RuntimeError,TypeError):
        scene.cycles.device="CPU"


def set_vanes(gain):
    for name,original in (("drawn radial vanes",.42),("burnished retaining rings",.26)):
        mat=bpy.data.materials["Glacier stern · "+name]
        mat.node_tree.nodes.get("Principled BSDF").inputs["Emission Strength"].default_value=original*gain


def lamp_trials(gains):
    ship="glacier-tongue"
    source=path(ship,"native")
    arch.load(source)
    scene=bpy.context.scene
    setup_render(scene,24)
    detail(ship,scene)
    for item in gains:
        gain=float(item)
        folder=OUT/"lamp-trials"/("gain-"+item)
        folder.mkdir(parents=True,exist_ok=True)
        set_vanes(gain)
        dest=folder/"detail.png"
        scene.render.filepath=str(dest)
        bpy.ops.render.render(write_still=True)
        low.receipt("lamp",[dest],[source,Path(__file__)],dict(gain=gain,samples=24,original_camera=True),
                    directory=folder,round_number=264)


def render(ship,stage,keys):
    trial=stage in ("half","spread")
    folder=OUT/"trials"/ship/stage if trial else OUT/ship
    source=parent(ship,"native") if stage=="before" else folder/(ship+".blend")
    folder.mkdir(parents=True,exist_ok=True)
    arch.load(source)
    scene=bpy.context.scene
    setup_render(scene,12 if trial else 24)
    files=[]
    for key in keys:
        if key=="detail":
            camera=detail(ship,scene)
            if not trial:
                arch.write(folder/"detail-view.json",camera)
        else:
            pair.frame(ship,key,scene,1.05 if key in ("painting","quarter") else .82)
        dest=folder/(stage+"-"+key+".png")
        scene.render.filepath=str(dest)
        bpy.ops.render.render(write_still=True)
        files.append(dest)
    low.receipt(stage+"-views",files,[source,Path(__file__)],dict(views=keys,samples=scene.cycles.samples),
                directory=folder,round_number=264)


if __name__=="__main__":
    mode,ship,*args=sys.argv[sys.argv.index("--")+1:]
    if mode=="build":
        build(ship,args[0])
    elif mode=="lamps" and ship=="glacier-tongue":
        lamp_trials(args)
    else:
        render(ship,args[0],args[1:])
