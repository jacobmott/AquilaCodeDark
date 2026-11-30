"""Delta 267. Register the owner's view and show the branching deck before and after the courtyard repair."""
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

sys.path.insert(0,str(Path(__file__).resolve().parent))
from hull_surface_study import arch, camera, prior


ROOT=arch.ROOT
OUT=arch.ART/"courtyard-review-r267"
PARENT=arch.read(ROOT/"Docs/Testing/research-battleship-hull-surface-review.json")["ships"]["delta-tree"]
SIDES=("Starboard","Port")
RIBS=[f"{side} courtyard rib {i}" for side in SIDES for i in range(1,10)]
SADDLES="Port courtyard rib · three deck saddles"
SHIP="delta-tree"
SIZE=(636,510)
CAPTURES=("owner","reverse","port-wells","plan","painting")
PLAN=(353,62,915,605)


def model(stage,kind="native"):
    if stage=="before":
        entry=PARENT["model"][kind]; file=ROOT/entry["path"]
        if prior.pair.record(file)["sha256"]!=entry["sha256"]:
            raise ValueError("Round 266 source changed")
        return file
    folder=OUT if stage=="final" else OUT/stage
    return folder/(SHIP+(".blend" if kind=="native" else ".glb"))


def photo_fit():
    points=[]
    for i in (3,2):
        p=arch.points(arch.obj(f"Starboard station antenna {i}"))
        points.append(p[p[:,2]>=p[:,2].max()-.03].mean(0))
    # Four visible cut ends set the pose with the two station tips. Reserve the lower fifth end.
    for index,end in ((5,0),(3,0),(4,0),(4,-1),(2,0)):
        points.append(arch.points(arch.obj(f"Starboard courtyard rib {index}")).reshape(55,8,3)[end].mean(0))
    xyz=np.array(points); pixels=np.array([[78,171],[557,319],[480,184],[359,298],[512,213],[215,208],[433,410]],float)
    start=xyz[:-1].mean(0); middle=pixels[:-1].mean(0)
    p=xyz[:-1]-start; q=pixels[:-1]-middle
    a=np.linalg.lstsq(p,q,rcond=None)[0].T
    u,s,v=np.linalg.svd(a,full_matrices=False)
    plane=u@v
    # Refit a true orthographic camera after enforcing equal scale and perpendicular axes.
    rotation=np.vstack((plane[0],-plane[1],np.cross(plane[0],-plane[1])))
    rate=float(s.mean())
    for _ in range(10):
        current=(p@rotation[:2].T)*np.array([rate,-rate])
        basis=[]
        for axis in np.eye(3):
            shift=np.array([np.cross(axis,r) for r in rotation[:2]])
            basis.append(((p@shift.T)*np.array([rate,-rate])).ravel())
        basis.append((current/rate).ravel())
        step=np.linalg.lstsq(np.stack(basis,axis=1),(q-current).ravel(),rcond=None)[0]
        length=np.linalg.norm(step[:3])
        if length>1.e-10:
            rotation=rotation@np.asarray(Matrix.Rotation(length,3,Vector(step[:3]/length))).T
        rate+=step[3]
        if np.linalg.norm(step)<1.e-7: break
    right,up,back=rotation
    delta=np.asarray(SIZE)/2-middle
    focus=start+right*delta[0]/rate-up*delta[1]/rate
    projected=(xyz-focus)@np.array([right,-up]).T*rate+np.asarray(SIZE)/2
    errors=np.linalg.norm(projected-pixels,axis=1)
    if errors[:-1].max()>5.0 or errors[-1]>7: raise ValueError(("Wrong screenshot registration",errors))
    return dict(focus=focus.tolist(),right=right.tolist(),up=up.tolist(),back=back.tolist(),rate=rate,
                fitted_points=6,held_out="Starboard courtyard rib 2, exposed inboard end",
                labeled_pixels=pixels.tolist(),world=xyz.tolist(),projected_pixels=projected.round(3).tolist(),
                fitted_mean_px=round(float(errors[:-1].mean()),3),held_error_px=round(float(errors[-1]),3))


def build(stage):
    source=model("before")
    arch.load(source)
    bpy.context.preferences.filepaths.save_version=0
    pose=photo_fit()
    arch.write(OUT/"owner-view.json",pose)
    previous={o.name for o in bpy.context.scene.objects if o.type=="MESH" and not o.hide_render}
    for name in RIBS+[SADDLES]:
        # Only the separate successor is saved. The parent model and every historical study keep these objects.
        ob=arch.obj(name); bpy.data.objects.remove(ob,do_unlink=True)
    target=model(stage);target.parent.mkdir(parents=True,exist_ok=True)
    after={o.name for o in bpy.context.scene.objects if o.type=="MESH" and not o.hide_render}
    arch.write(target.parent/"layout.json",dict(removed=sorted(previous-after),added=sorted(after-previous),retained=len(after&previous)))
    bpy.ops.wm.save_as_mainfile(filepath=str(target),compress=True,relative_remap=True)
    outputs=[target]
    if stage=="final":
        glb=model(stage,"exchange")
        prior.stern.export(SHIP,glb);outputs.append(glb)
    inputs=[source,Path(__file__),OUT/"owner-courtyard.png",prior.low.art(SHIP,"top"),prior.low.art(SHIP,"painting")]
    prior.low.receipt("courtyard-"+stage,outputs,inputs,dict(removed=len(previous-after),units="m"),
                      directory=target.parent,round_number=267)


def shot(scene,key,p):
    if key=="owner":
        view=arch.orthographic(p["right"],p["up"],p["back"],SIZE,np.asarray(SIZE)/2,p["rate"])
        view.matrix.translation+=Vector(p["focus"])
        view.apply(scene,(0,0,*SIZE),1.7)
        return view
    if key=="reverse":
        camera(scene,(212,-100,89),(-.70,-.68,.44),235,(1040,595))
    elif key=="port-wells":
        camera(scene,(175,106,92),(.41,.85,.54),295,(1100,610))
    elif key=="painting":
        prior.pair.frame(SHIP,"painting",scene,1.05)
    elif key=="plan":
        fit=prior.low.delta.fit
        crop=fit.camera_pixels("overhead",np.reshape(PLAN,(2,2))).flatten()
        arch.View(fit.CAMS["overhead"]).apply(scene,crop,1.6*3504/1440)
    else:
        raise ValueError(key)
    return None


def render(stage,keys):
    file=model(stage);arch.load(file)
    directory=OUT/stage;directory.mkdir(parents=True,exist_ok=True)
    pose=arch.read(OUT/"owner-view.json")
    scene=bpy.context.scene;prior.stern.setup_render(scene,28)
    outputs=[]
    for key in keys:
        shot(scene,key,pose);bpy.context.view_layer.update()
        if key=="owner" and stage=="final":
            half=scene.camera.data.ortho_scale/2;w,h=SIZE
            arch.write(OUT/"detail-view.json",dict(label="Foredeck courtyard",crop=[0,0,w,h],focus=pose["focus"],
                image="media/r267-delta-tree-source.png",reference_label="Jake’s screenshot",
                camera=dict(camera_to_world=[list(r) for r in scene.camera.matrix_world],
                            image_size=[w,h],frame=[-half,half,-half*h/w,half*h/w])))
        dest=directory/(key+".png"); scene.render.filepath=str(dest);bpy.ops.render.render(write_still=True)
        outputs.append(dest)
    prior.low.receipt("views-"+stage,outputs,[file,Path(__file__),OUT/"owner-view.json"],
                      dict(views=list(keys),samples=28),directory=directory,round_number=267)


if __name__=="__main__":
    action,stage,*keys=sys.argv[sys.argv.index("--")+1:]
    if action=="build": build(stage)
    elif action=="render": render(stage,keys or CAPTURES)
