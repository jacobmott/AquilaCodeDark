"""Local follow-on studies. Fit Glacier's bridge return and trace Delta's station spars."""
from hashlib import sha256
from itertools import product
from pathlib import Path
import sys

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import paired_hull_review as pair
import glacier_middle_crossing as middle
import glacier_stern_view_check as stern
from paired_hull_mesh import Part, finish, rod

arch, delta = pair.arch, pair.delta
OUT = pair.ART / "paired-stern-detail-r262"
PARENT_PROOF = pair.ROOT / "Docs/Testing/research-battleship-paired-hulls.json"
PARENTS = arch.read(PARENT_PROOF)["ships"]
PLAN = pair.ART / "turnaround-sheets-r190/delta-tree/top.png"
STERN = pair.ART / "turnaround-sheets-r190/glacier-tongue/stern.png"
TARGET = middle.BRIDGE
DETAIL = {"delta-tree": (330,474,865,687), "glacier-tongue": (395,408,667,581)}

# Offsets from the center of each disk to its visible tips in the 1711 px plan.
# First two point outward. The last two point toward the bow where drawn.
TIPS = {
    "Starboard": [
        [(-9,-42),(5,-47),(-52,0),(-51,10)], [(-6,-45),(10,-49),(-56,-5),(-56,3)],
        [(-8,-44),(8,-47),(-53,-4),(-53,5)], [(-7,-50),(6,-45),(-42,-6),(-42,5)],
        [(-8,-52),(-2,-51),(-36,-5),(-36,6)], [(-11,-53),(0,-60)]],
    "Port": [
        [(-8,42),(6,40),(-54,-2),(-53,10)], [(-6,48),(9,48),(-56,2),(-56,13)],
        [(-6,51),(9,50),(-56,1),(-56,10)], [(-7,49),(8,48),(-52,5),(-52,17)],
        [(-7,51),(7,49),(-38,-3),(-38,8)], [(-6,50),(8,52)]],
}


def parent(ship, kind):
    record = PARENTS[ship]["model"][kind]
    path = pair.ROOT / record["path"]
    if pair.record(path)["sha256"] != record["sha256"]:
        raise ValueError(f"Reviewed source changed: {path}")
    return path


def model(ship, kind):
    return OUT / ship / (ship + (".blend" if kind == "native" else ".glb"))


def registered_stern():
    return arch.View(arch.read(pair.ROOT / "Docs/Testing/research-battleship-glacier-stern-view.json")["camera"])


def ring_stations(rings):
    y = rings.mean(axis=1)[:,1]
    return (y-y[0])/(y[-1]-y[0])


def altered_rings(original, start, peak, height, blend, travel, width, end_limit):
    # Ease the return over its free length. Across the width, blend in a level
    # transverse grade to keep a diagonal floor from appearing as a solid wedge.
    t = ring_stations(original)[:,None]
    y = original[:,:,1]
    c = y.mean(axis=1)
    shifted = t + blend * (y-c[:,None])/(c[-1]-c[0])
    def ease(x):
        x = np.clip(x, 0, 1)
        return x*x*(3-2*x)
    weight = ease((shifted-start)/(peak-start))*ease((.92-shifted)/(.92-peak))
    # A smooth falloff anchored to ring centers fixes both entire end sleeves.
    weight *= ease((.92-t)/.065)*ease((t-.16)/.045)
    trial = original.copy()
    trial[:,:,2] += height*weight
    direction=np.array(arch.VIEWS["painting"].direction)
    trial[:,:,:2] += weight[:,:,None]*travel*direction[:2]/np.linalg.norm(direction[:2])
    # The two end collars accept a wide octagon. Taper only the free end of
    # the span, retaining a solid centerline, full deck depth and closed caps.
    trim=ease((t-.56)/.13)*ease((.92-t)/.085)
    center=trial[:,:,:2].mean(axis=1,keepdims=True)
    trial[:,:,:2]=center+(trial[:,:,:2]-center)*(1+(width-1)*trim[:,:,None])
    if end_limit:
        # Ease back before the three independently traced plan sections.
        return original+(trial-original)*ease((end_limit-y)/12)[:,:,None]
    return trial


def sightlines():
    sets = middle.sample_sets()
    views = {name: arch.VIEWS[key] for name,(key,*_) in middle.review.FRAMES.items()}
    views["stern"] = registered_stern()
    # Independent full-width field in the clear band of the original stern drawing.
    sets["reserve_stern"] = ("stern", [(x+.5,y+.5) for x in range(508,568,3) for y in range(483,516,3)
                                       if x not in (511,526,540)])
    trees = middle.named_trees()
    rays = {}
    for key,(frame,coords) in sets.items():
        v = views[frame]
        entries = []
        for x,y in coords:
            eye = v.eye(x,y)
            depth,name = min(((d,n) for n,tree in trees.items()
                              if (d:=tree.ray_cast(eye,v.direction)[3]) is not None), default=(float("inf"),"sky"))
            entries.append((eye,v.direction,depth,name))
        rays[key]=entries
    return rays, trees


def bridge_fit():
    ob = arch.obj(TARGET)
    rings = arch.points(ob).reshape(-1,8,3)
    faces = [p.vertices[:] for p in ob.data.polygons]
    rays, others = sightlines()
    def check(shape, keys):
        tree = middle.tree(shape,faces)
        return {k:middle.surfaces(tree,rays[k]) for k in keys}
    initial = check(rings,rays)
    baseline = {k:v.count("sky") for k,v in initial.items()}
    rows=[]
    tested=0
    for start,peak,height,blend,travel,width,end_limit in product((.34,.54,.65),(.71,.77,.82),
            (-16,-10,-6,0,7,14,22), (0.,.75),(-21,-10,0,10,21),(.56,.78,1.),(0,179.,184.)):
        tested+=1
        shape = altered_rings(rings,start,peak,height,blend,travel,width,end_limit)
        steps = np.diff(shape.mean(axis=1),axis=0)
        if np.min(steps[:,1]) <= 0:
            continue
        slope = float(np.rad2deg(np.arctan(np.max(abs(steps[:,2])/np.linalg.norm(steps[:,:2],axis=1)))))
        if slope>56:
            continue
        quick=check(shape,("stern","painting"))
        if quick["stern"].count("sky")<=baseline["stern"] or quick["painting"].count("sky")<baseline["painting"]:
            continue
        hits = {**quick,**check(shape,("port","glass","room","fit_field"))}
        sky = {k:v.count("sky") for k,v in hits.items()}
        if (any(sky[k]<baseline[k] for k in ("painting","port","fit_field")) or sky["stern"]<=baseline["stern"]
                or any(a!=b for k in ("glass","room") for a,b in zip(initial[k],hits[k]) if a in
                       (arch.PASSAGE,arch.HALL,"Port arrival · bulkhead lights and approach lamps"))):
            continue
        rows.append(dict(start=start,peak=peak,height=height,blend=blend,travel=travel,width=width,
                         end_limit=end_limit,grade_deg=round(slope,2),sky=sky))
    chosen = None
    edges=[e.vertices[:] for e in ob.data.edges]
    plan_ys=[(trace["row"]-302)/arch.PLAN_RATE for trace in arch.DRAWN["plan_blade"]["drawing"]["crossings"]]
    def plan_positions(shape):
        return np.array([arch.section_center(shape.reshape(-1,3),edges,y)*arch.PLAN_RATE for y in plan_ys])
    original_plan=plan_positions(rings)
    for row in sorted(rows,key=lambda r:(-r["sky"]["stern"],r["grade_deg"],abs(r["height"]))):
        shape=altered_rings(rings,*(row[k] for k in ("start","peak","height","blend","travel","width","end_limit")))
        if np.max(abs(plan_positions(shape)-original_plan))>1:
            continue
        hits=check(shape,("reserve_stern","reserve_field"))
        if any(hits[k].count("sky")<baseline[k] for k in hits):
            continue
        contacts=sorted(n for n,target in others.items() if middle.tree(shape,faces).overlap(target))
        if contacts!=sorted((arch.SHELL,arch.BLADE)):
            continue
        chosen=row
        break
    if chosen is None:
        print("Baseline", baseline, "eligible", len(rows),flush=True)
        raise ValueError("No solid return improved the fixed checks")
    arch.replace_points(ob,shape.reshape(-1,3))
    all_hits=check(shape,rays)
    data=dict(trials=tested,eligible=len(rows),design=chosen,
              fields={k:dict(total=len(h),before=baseline[k],after=h.count("sky"),
                             gained=sum(a!="sky" and b=="sky" for a,b in zip(initial[k],h)),
                             lost=sum(a=="sky" and b!="sky" for a,b in zip(initial[k],h))) for k,h in all_hits.items()},
              socket_shift_m=float(np.max(abs(shape[[0,1,-2,-1]]-rings[[0,1,-2,-1]]))))
    arch.write(OUT/"glacier-tongue/bridge-fit.json",data)
    print("BRIDGE",data,flush=True)


def station_spars():
    palette={k:bpy.data.materials["Delta · "+k+" exterior finish"] for k in ("iron","alloy","bronze","amber")}
    # Project actual centers and individual tip offsets on a horizontal plane
    # through the station's outer tool shelf, using the registered overhead camera.
    def project(p):
        return np.array(delta.screen("overhead",p))
    p0=project((0,0,0))
    axes=np.stack([project(p)-p0 for p in ((1,0,0),(0,1,0))],axis=1)
    fits=[]
    for side, rows in TIPS.items():
        for number, offsets in enumerate(rows,1):
            name=f"{side} station {number}"
            roof=arch.obj(name)
            xyz=arch.points(roof)
            center=(xyz.max(0)+xyz.min(0))/2
            radius=np.ptp(xyz[:,0])/2
            shelf_z=xyz[:,2].min()+np.ptp(xyz[:,2])*.56
            center[2]=shelf_z
            tree=arch.tree(name)
            data=Part(f"{side} station {number} · rim spars and sockets")
            pins=[]
            for i,offset in enumerate(offsets):
                dxy=np.linalg.solve(axes,offset)
                # Root the parallel pair on the rim, like the drawing. The tip
                # offsets are independent so small drawing asymmetries survive.
                run=np.array((0.,1. if dxy[1]>0 else -1.)) if i<2 else np.array((1.,0.))
                length=np.dot(dxy,run)
                lateral=dxy-run*length
                if np.linalg.norm(lateral)>=radius*.82:
                    raise ValueError(f"Tip bearing diverges from roof: {name} {offset}")
                far=center.copy()
                far[:2]+=dxy
                outer=tree.ray_cast((far[0]+run[0]*50,far[1]+run[1]*50,shelf_z),(-run[0],-run[1],0))[0]
                if outer is None:
                    raise ValueError(f"Rim seat missing: {name} {offset}")
                seat=np.array(outer)
                direction=np.r_[run,0.]
                extent=float(np.dot(far-seat,direction))
                if extent<2:
                    raise ValueError(f"Tip inside rim: {name} {offset} {extent}")
                def loc(f):
                    return seat + f*(far-seat)
                rod(data,seat-2.6*direction,loc(.23),1.75,"iron",12,1.47)
                rod(data,loc(.15),loc(.31),1.8,"bronze",12,1.5)
                rod(data,loc(.28),loc(.74),1.05,"alloy",10,.76)
                rod(data,loc(.70),loc(.96),.80,"iron",10,.56)
                rod(data,loc(.91),far,.77,"amber",12,.47)
                pins.append(dict(offset=offset,seat=seat.round(4).tolist(),tip=far.round(4).tolist(),
                                 extension_m=round(extent,2),projected_offset=(project(far)-project(center)).round(3).tolist()))
            obj=finish(data,palette,roof.users_collection[0])
            bpy.context.view_layer.update()
            if not arch.tree(obj.name).overlap(tree):
                raise ValueError(f"Detached spar sockets: {name}")
            fits.append(dict(station=name,object=obj.name,center=center.tolist(),pins=pins))
    arch.write(OUT/"delta-tree/station-spars.json",fits)
    print("STATIONS",len(fits),sum(len(r["pins"]) for r in fits),flush=True)


def plate_bridges():
    mat=bpy.data.materials.new("Glacier · framed bridge windows and deck plates")
    shader=mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Metallic"].default_value=.47
    shader.inputs["Roughness"].default_value=.46
    texture=mat.node_tree.nodes.new("ShaderNodeTexImage")
    texture.image=bpy.data.images.load(str(OUT/"glacier-tongue/bridge-plate.png"))
    texture.image.pack()
    mat.node_tree.links.new(texture.outputs["Color"],shader.inputs["Base Color"])
    bounds=((12,48),(7,90),(48,12),(104,174),(189,223),(201,245),(223,189),(174,104))
    for name in arch.CROSSINGS:
        obj=arch.obj(name)
        mesh=obj.data
        rings=arch.points(obj).reshape(-1,8,3)
        lengths=np.r_[0,np.cumsum(np.linalg.norm(np.diff(rings.mean(axis=1),axis=0),axis=1))]
        uv=mesh.uv_layers.active or mesh.uv_layers.new(name="Bridge surface")
        mesh.materials.append(mat)
        for face in mesh.polygons:
            ids=list(face.vertices)
            bands={i%8 for i in ids}
            if len(bands)!=2:
                continue
            side=7 if bands=={0,7} else min(bands)
            for idx,vertex in zip(face.loop_indices,ids):
                pos=bounds[side][0 if vertex%8==side else 1]
                uv.data[idx].uv=(lengths[vertex//8]/62,1-pos/256)
            face.material_index=len(mesh.materials)-1
        mesh.update()


def build(ship):
    folder=OUT/ship
    folder.mkdir(parents=True,exist_ok=True)
    source=parent(ship,"native")
    arch.load(source)
    bpy.context.preferences.filepaths.save_version=0
    if ship=="delta-tree":
        station_spars()
    else:
        bridge_fit()
        plate_bridges()
    native,exchange=(model(ship,k) for k in ("native","exchange"))
    bpy.ops.wm.save_as_mainfile(filepath=str(native),compress=True,relative_remap=True)
    seen={}
    for image in sorted(bpy.data.images,key=lambda i:i.name):
        if image.source!="FILE" or not image.packed_file:
            continue
        ident=(sha256(image.packed_file.data).digest(),image.colorspace_settings.name,image.alpha_mode,tuple(image.size))
        if ident in seen:
            image.user_remap(seen[ident])
        else:
            seen[ident]=image
    (delta.fit.export_ship if ship=="delta-tree" else arch.export)(exchange)
    inputs=[source,PLAN if ship=="delta-tree" else STERN,Path(__file__)]
    if ship=="glacier-tongue":
        inputs.append(folder/"bridge-plate.png")
    stern.stern.record("models",[native,exchange],inputs,
                      dict(units="m"),directory=folder,round_number=262)


def detail_camera(ship,scene):
    if ship=="glacier-tongue":
        registered_stern().apply(scene,DETAIL[ship],3.5)
    else:
        rect=delta.fit.camera_pixels("overhead",np.reshape(DETAIL[ship],(2,2))).flatten()
        view=delta.fit.load_camera(delta.fit.CAMS["overhead"],delta.fit.KIT)
        if not hasattr(view,"pixel_ray"):
            view=arch.View(delta.fit.CAMS["overhead"])
        view.apply(scene,rect,2.3*3504/1440)
    bpy.context.view_layer.update()
    lens=scene.camera
    w,h=scene.render.resolution_x,scene.render.resolution_y
    width=lens.data.ortho_scale
    height=width*h/w
    if lens.data.type!="ORTHO" or abs(lens.data.shift_x)+abs(lens.data.shift_y)>.0001:
        raise ValueError("Close-up requires a centered orthographic frame")
    settings=dict(camera_to_world=[list(row) for row in lens.matrix_world],image_size=[w,h],
                  frame=[-width/2,width/2,-height/2,height/2])
    arch.write(OUT/ship/"detail-view.json",dict(camera=settings,crop=[0,0,w,h],
               label="Station rims" if ship=="delta-tree" else "Bridge gap",
               focus=[165,185,97] if ship=="delta-tree" else [-213,170,-36],
               image=f"media/r262-{ship}-source.webp",source_crop=DETAIL[ship]))


def render_views(ship):
    folder=OUT/ship
    for stage,path,keys in (("before",parent(ship,"native"),["detail"]),
            ("after",model(ship,"native"),(["painting","top","stern","detail"] if ship=="delta-tree"
                                          else ["painting","stern","detail"]))):
        arch.load(path)
        scene=bpy.context.scene
        scene.render.engine="CYCLES"
        scene.cycles.samples=24
        scene.cycles.use_denoising=True
        scene.render.film_transparent=True
        scene.render.image_settings.file_format="PNG"
        scene.render.image_settings.color_mode="RGBA"
        scene.render.threads_mode,scene.render.threads="FIXED",8
        prefs=bpy.context.preferences.addons["cycles"].preferences
        try:
            prefs.compute_device_type="OPTIX"
            prefs.refresh_devices()
            for device in prefs.devices:
                device.use=device.type=="OPTIX"
            scene.cycles.device="GPU" if any(d.use for d in prefs.devices) else "CPU"
        except (RuntimeError,TypeError):
            scene.cycles.device="CPU"
        outputs=[]
        for key in keys:
            if key!="detail":
                pair.frame(ship,key,scene,1.05 if key=="painting" else .82)
            else:
                detail_camera(ship,scene)
            output=folder/f"{stage}-{key}.png"
            scene.render.filepath=str(output)
            bpy.ops.render.render(write_still=True)
            outputs.append(output)
        stern.stern.record(stage+"-views",outputs,[path,Path(__file__),Path(pair.__file__)],
                          dict(engine="Cycles",samples=24,detail_native_pixels=DETAIL[ship]),
                          directory=folder,round_number=262)


if __name__=="__main__":
    ship=sys.argv[-1]
    if "camera" in sys.argv:
        arch.load(model(ship,"native"))
        detail_camera(ship,bpy.context.scene)
    else:
        (render_views if "render" in sys.argv else build)(ship)
