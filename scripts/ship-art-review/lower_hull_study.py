"""Build, render and reopen the local lower-hull studies against the approved 262 pair."""
from hashlib import sha256
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0,str(Path(__file__).resolve().parent))
import paired_hull_review as pair
import refine_bridge_and_stations as prior
from glacier_stern_study import record as receipt
from paired_hull_mesh import Part, box, finish, rod, strip

arch,delta=pair.arch,pair.delta
ROOT=arch.ROOT
OUT=arch.ART/"lower-hull-structures-r263"
BASE=arch.read(ROOT/"Docs/Testing/research-battleship-stern-detail.json")["ships"]
SHIPS=("delta-tree","glacier-tongue")
FOCUS={"delta-tree":("port",(175,250,950,525),(260,172,47),"Outer deck supports"),
       "glacier-tongue":("stern",(595,445,1120,718),(-492,0,-45),"Lower stern")}
RIM_ELLIPSES={"fit":[(84,13),(80,12),(85,13)],"check":[(66,9),(68,9),(66,9)]}


def station_view():
    # The flat upper edges of the near disks set elevation. Keep scale and the
    # camera's axial position registered to the existing deck datum.
    base=arch.View(delta.fit.CAMS["port"])
    a=float(np.median([np.arcsin(h/w) for w,h in RIM_ELLIPSES["fit"]]))
    c,s=np.cos(a),np.sin(a)
    right,up,back=(-1,0,0),(0,-s,c),(0,c,s)
    anchor=(0,0,85)
    u,v=base.project(anchor)
    rate=base.width/(base.right-base.left)
    return arch.orthographic(right,up,back,(base.width,base.height),
                             (u-np.dot(anchor,right)*rate,v+np.dot(anchor,up)*rate),rate)


def original(ship,kind):
    row=BASE[ship]["model"][kind]
    path=ROOT/row["path"]
    if pair.record(path)["sha256"]!=row["sha256"]:
        raise ValueError(f"Reviewed parent changed: {path}")
    return path


def model(ship,kind):
    return OUT/ship/(ship+(".blend" if kind=="native" else ".glb"))


def art(ship,key):
    return pair.PAINTINGS[ship] if key=="painting" else arch.ART/"turnaround-sheets-r190"/ship/(key+".png")


def palette(ship):
    title="Delta" if ship=="delta-tree" else "Glacier"
    keys=("ivory","slate","bronze","amber","glass") if ship=="delta-tree" else ("silver","blue")
    return {key:bpy.data.materials[f"{title} · {key} exterior finish"] for key in (*keys,"iron","alloy","gasket","dim")}


def stern_view(ship):
    if ship=="glacier-tongue":
        return prior.registered_stern()
    from delta_foredeck_and_exhausts import HEIGHTS
    s=1711/990
    rate=138*s/(HEIGHTS[1]-HEIGHTS[3])
    return arch.orthographic((0,-1,0),(0,0,1),(-1,0,0),(1711,678),
                            (480*s+2.5*rate,223*s+HEIGHTS[2]*rate),rate)


def aft_point(view,u,v,x):
    eye=view.eye(u,v)
    return np.array(eye+view.direction*((x-eye.x)/view.direction.x))


def bevel_loop(cx,cy,hx,hy,cut,z):
    cut=min(cut,hx*.7,hy*.7)
    return [(cx+u,cy+v,z) for u,v in
            ((-hx,-hy+cut),(-hx+cut,-hy),(hx-cut,-hy),(hx,-hy+cut),
             (hx,hy-cut),(hx-cut,hy),(-hx+cut,hy),(-hx,hy-cut))]


def detail(ship,scene):
    view,rect,focus,label=FOCUS[ship]
    cam=stern_view(ship) if view=="stern" else station_view()
    cam.apply(scene,rect,1.75 if ship=="delta-tree" else 2.0)
    bpy.context.view_layer.update()
    lens=scene.camera
    w,h=scene.render.resolution_x,scene.render.resolution_y
    width=lens.data.ortho_scale
    height=width*h/w
    return dict(label=label,crop=[0,0,w,h],focus=list(focus),image=f"media/r263-{ship}-source.webp",
                source_view=view,source_crop=list(rect),camera=dict(camera_to_world=[list(r) for r in lens.matrix_world],
                image_size=[w,h],frame=[-width/2,width/2,-height/2,height/2]))


def underside(ship,scene,scale,oblique=False):
    # Camera looks at the stern and underside from the port quarter.
    if not oblique:
        size,center,rate=((1711,688),(844,344),1.287) if ship=="delta-tree" else ((1706,633),(849.5,332),1.27)
        cam=arch.orthographic((-1,0,0),(0,1,0),(0,0,-1),size,center,rate)
        cam.apply(scene,(0,0,*size),scale)
        return
    back=Vector((-.80,.82,-.47)).normalized()
    right=Vector((0,0,1)).cross(back).normalized()
    up=back.cross(right)
    center=Vector((0,0,35 if ship=="delta-tree" else 0))
    v=arch.orthographic(right,up,back,(1450,800),(725,400),1.0)
    v.matrix.translation+=center
    v.apply(scene,(0,0,1450,800),scale)


def render(ship,stage,path,folder,keys,preview=False):
    arch.load(path)
    scene=bpy.context.scene
    scene.render.engine="CYCLES"
    scene.cycles.samples=8 if preview else 24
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
        scene.cycles.device="GPU" if any(dev.use for dev in prefs.devices) else "CPU"
    except (RuntimeError,TypeError):
        scene.cycles.device="CPU"
    outputs=[]
    for key in keys:
        if key=="detail":
            settings=detail(ship,scene)
            if not preview:
                arch.write(folder/"detail-view.json",settings)
        elif key in ("under","lower-quarter"):
            underside(ship,scene,.6 if preview else .9,key=="lower-quarter")
        else:
            pair.frame(ship,key,scene,(.57 if preview else 1.05 if key=="painting" else .82))
        if preview and key=="detail":
            scene.render.resolution_percentage=65
        target=folder/f"{stage}-{key}.png"
        scene.render.filepath=str(target)
        bpy.ops.render.render(write_still=True)
        outputs.append(target)
    receipt(stage+"-views",outputs,[path,Path(__file__)],dict(views=keys,engine="Cycles",samples=scene.cycles.samples),
            directory=folder,round_number=263)


def build(ship,variant,deliver):
    if ship=="delta-tree":
        import delta_station_supports as design
    else:
        import glacier_stern_keel as design
    source=original(ship,"native")
    arch.load(source)
    bpy.context.preferences.filepaths.save_version=0
    folder=OUT/ship if deliver else OUT/"trials"/ship/variant
    folder.mkdir(parents=True,exist_ok=True)
    stats=design.build(variant)
    bpy.context.view_layer.update()
    arch.write(folder/"layout.json",stats)
    target=folder/(ship+".blend")
    bpy.ops.wm.save_as_mainfile(filepath=str(target),compress=True,relative_remap=True)
    files=[target]
    if deliver:
        seen={}
        for image in sorted(bpy.data.images,key=lambda im:im.name):
            if image.source!="FILE" or not image.packed_file:
                continue
            fingerprint=(sha256(image.packed_file.data).digest(),image.colorspace_settings.name,image.alpha_mode,tuple(image.size))
            if fingerprint in seen:
                image.user_remap(seen[fingerprint])
            else:
                seen[fingerprint]=image
        exchange=model(ship,"exchange")
        (delta.fit.export_ship if ship=="delta-tree" else arch.export)(exchange)
        files.append(exchange)
    inputs=[source,Path(__file__),Path(design.__file__),Path(__file__).with_name("lower_pressure_plates.py"),
            art(ship,"painting"),art(ship,"stern"),art(ship,"port"),art(ship,"underside")]
    if ship=="glacier-tongue":
        inputs.extend([OUT/"materials"/name for name in ("glacier-stern-plate.png","plate-layout.json","glacier-keel-plates.png","glacier-belly-armor.png")
                       if (OUT/"materials"/name).exists()])
    elif variant=="windowed":
        inputs.extend(OUT/"materials"/name for name in ("delta-deck-windows.png","delta-deck-window-light.png"))
    receipt("models",files,inputs,dict(variant=variant,units="m"),directory=folder,round_number=263)
    print("BUILT",ship,variant,stats.get("summary"),flush=True)


if __name__=="__main__":
    mode,ship,*args=sys.argv[sys.argv.index("--")+1:]
    if mode in ("trial","final"):
        build(ship,args[0],mode=="final")
    elif mode=="preview":
        folder=OUT/"trials"/ship/args[0]
        render(ship,"trial",folder/(ship+".blend"),folder,args[1:] or ["detail","lower-quarter"],True)
    else:
        stage=args[0]
        path=original(ship,"native") if stage=="before" else model(ship,"native")
        render(ship,stage,path,OUT/ship,args[1:] or ["painting","port","stern","detail","lower-quarter","under"])
