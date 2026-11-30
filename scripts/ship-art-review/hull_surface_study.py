"""Round 266. Inspect and finish the two existing exterior scenes under repeatable cameras."""
from pathlib import Path
import sys

import bpy
from mathutils import Matrix, Vector
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
import dorsal_instrument_study as prior
from hull_surface_contacts import OUT, arch
from hull_surface_files import model


def camera(scene,focus,eye,width,size):
    back=Vector(eye).normalized()
    right=Vector((0,0,1)).cross(back).normalized()
    view=arch.orthographic(right,back.cross(right),back,size,(size[0]/2,size[1]/2),size[0]/width)
    view.matrix.translation+=Vector(focus)
    view.apply(scene,(0,0,*size),1)
    return view


def shot(ship,key,scene):
    delta=ship=="delta-tree"
    if key=="painting":
        prior.pair.frame(ship,key,scene,1.05)
    elif key=="side":
        camera(scene,(0,0,73 if delta else 62),(0,-1,0),1360,(1430,520))
    elif key=="port":
        prior.pair.frame(ship,"port",scene,.85)
    elif key=="rake":
        eye=(.52,-1,-.26) if delta else (-.48,-1,-.24)
        camera(scene,(0,0,55),eye,1300,(1390,630))
    elif key in ("surface","turned-light"):
        if delta:
            camera(scene,(265,-110,10),(.12,-1,-.11),615,(1060,484))
        else:
            camera(scene,(10,-110,65),(.10,-1,-.09),820,(1060,484))
    elif key=="port-surface" and delta:
        camera(scene,(230,114,15),(.15,1,-.10),640,(1060,484))
    elif key=="joint":
        if delta:
            camera(scene,(94,81,102),(.20,.95,.31),149,(910,510))
        else:
            camera(scene,(-292,-64,196),(.29,-1,.095),213,(910,510))
    elif key=="aerial" and delta:
        camera(scene,(506,2,91),(.30,.95,.13),72,(800,414))
    else:
        raise ValueError(key)


def render(ship,stage,keys):
    file=model(ship,stage)
    arch.load(file)
    scene=bpy.context.scene
    prior.stern.setup_render(scene,24)
    directory=OUT/ship/stage
    directory.mkdir(parents=True,exist_ok=True)
    outputs=[]
    for key in keys:
        shot(ship,key,scene)
        bpy.context.view_layer.update()
        light_matrices={}
        if key=="turned-light":
            turn=Matrix.Rotation(np.deg2rad(86.),4,"Z")
            for light in [o for o in scene.objects if o.type=="LIGHT" and not o.hide_render]:
                light_matrices[light]=light.matrix_world.copy()
                light.matrix_world=turn@light.matrix_world
            if not light_matrices: raise ValueError("No studio lights to turn")
        if key=="surface":
            cam=scene.camera; half=cam.data.ortho_scale/2
            w,h=scene.render.resolution_x,scene.render.resolution_y
            delta=ship=="delta-tree"
            arch.write(directory/"detail-view.json",dict(label="Lower hull plating" if delta else "Starboard armor",
                       crop=[0,0,w,h],focus=[265,-110,10] if delta else [10,-110,65],
                       source_view="starboard",source_crop=[790,246,1600,616] if delta else [345,116,1429,611],
                       image=f"media/r266-{ship}-source.webp",camera=dict(camera_to_world=[list(r) for r in cam.matrix_world],
                       image_size=[w,h],frame=[-half,half,-half*h/w,half*h/w])))
        dest=directory/(key+".png")
        scene.render.filepath=str(dest)
        bpy.ops.render.render(write_still=True)
        for light,matrix in light_matrices.items():
            light.matrix_world=matrix
        outputs.append(dest)
    prior.low.receipt("views-" + "-".join(keys),outputs,[file,Path(__file__)],dict(views=keys,samples=24),
                      directory=directory,round_number=266)


def build(ship,stage):
    import hull_surface_refit as refit
    file=model(ship,"before")
    arch.load(file)
    bpy.context.preferences.filepaths.save_version=0
    layout=refit.build(ship)
    if stage in ("seated","final") and ship=="delta-tree":
        layout["passenger_mounts"]=refit.cabin_mounts(.26 if stage=="final" else .045)
    bpy.context.view_layer.update()
    directory=model(ship,stage).parent
    directory.mkdir(parents=True,exist_ok=True)
    arch.write(directory/"layout.json",layout)
    native=model(ship,stage)
    exchange=model(ship,stage,"exchange")
    bpy.ops.wm.save_as_mainfile(filepath=str(native),compress=True,relative_remap=True)
    prior.stern.export(ship,exchange)
    maps=sorted((OUT/"materials").glob(ship.split("-")[0]+"-*.png"))
    prior.low.receipt("model",[native,exchange],[file,Path(__file__),Path(refit.__file__),*maps],
                      dict(units="m",source_round=265),directory=directory,round_number=266)


if __name__=="__main__":
    command,ship,stage,*keys=sys.argv[sys.argv.index("--")+1:]
    if command=="render":
        render(ship,stage,keys)
    elif command=="build":
        build(ship,stage)
