"""Create the armed editable ships, orbit models and deck views; validate all four swaps on every mount."""
from itertools import combinations
from math import cos, sin, tau
import json
from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

sys.path.insert(0, str(Path(__file__).resolve().parent))
from carrier_battery_deck import COLORS, collar_geometry, deck
from carrier_battery_hull import ART, BOW, COLUMN_ART, PLAN, ROOT
from carrier_battery_layout import COLUMN_PLAN, column_layout
from carrier_combat_exchange import combine
from carrier_combat_preview import MODELS, materials, pose
from carrier_combat_seats import surface_tree
from hull_surface_study import camera, prior, shot


def column_view(scene, ship, other_side=False):
    if ship == "Delta":
        focus, eye, width = (208,-91,86), (.72,-1,.49), 370
    else:
        focus, eye, width = (127,-62,143), (.62,-1,.38), 350
    if other_side:
        focus = (focus[0], -focus[1], focus[2])
        eye = (-eye[0], -eye[1], eye[2]*.85)
    camera(scene,focus,eye,width,(1260,680))
    return focus


def review(ship, columns=False):
    item = column_layout(ship) if columns else json.loads(PLAN.read_bytes())["ships"][ship]
    seats=item["seats"][:60]
    slug=item["model"]
    folder=(COLUMN_ART if columns else ART)/slug
    src=json.loads((ART/slug/"seats.json").read_bytes())["source"]
    hull,_,_,length=surface_tree(src)
    scene=bpy.context.scene
    points,faces,slots=collar_geometry(seats,length)
    collar_mesh=bpy.data.meshes.new("Modular turret collars")
    collar_mesh.from_pydata(points,[],faces)
    for name,rgb in COLORS:
        mat=bpy.data.materials.new(name)
        mat.diffuse_color=(*rgb,1)
        mat.use_nodes=True
        shader=mat.node_tree.nodes.get("Principled BSDF")
        for key,val in (("Base Color",(*rgb,1)),("Roughness",.39),("Metallic",.65)):
            shader.inputs[key].default_value=val
        collar_mesh.materials.append(mat)
    collar_mesh.polygons.foreach_set("material_index",slots)
    collar_mesh.update()
    pads=bpy.data.objects.new("Modular turret collars",collar_mesh)
    scene.collection.objects.link(pads)
    collars=BVHTree.FromPolygons(points,faces,all_triangles=True)
    fitted=[]
    bodies={}
    failures=[]
    native=ROOT/".runtime/native-carrier-prep"
    for modeli,model in enumerate(MODELS):
        bpy.ops.import_scene.fbx(filepath=str(native/(model+".fbx")))
        donor=next(o for o in bpy.context.selected_objects if o.type=="MESH")
        mesh=donor.data.copy()
        mesh.transform(donor.matrix_world)
        bpy.data.objects.remove(donor,do_unlink=True)
        mesh.calc_loop_triangles()
        vertices=[v.co.copy() for v in mesh.vertices]
        triangles=[tuple(t.vertices) for t in mesh.loop_triangles]
        upper=[max(vertices[v].z for v in t)>-.029 for t in triangles]
        palette=materials(modeli==1)
        if modeli>=2:
            lamp=palette[3].node_tree.nodes.get("Principled BSDF")
            color=(.65,.15,1.,1) if modeli==2 else (.05,.8,.58,1)
            lamp.inputs["Base Color"].default_value=color
            lamp.inputs["Emission Color"].default_value=color
        for j,mat in enumerate(palette):
            mesh.materials[j]=mat
        for i,seat in enumerate(seats):
            transform=pose(seat,length)
            tree=BVHTree.FromPolygons([transform@p for p in vertices],triangles,all_triangles=True)
            bodies[i,model]=tree
            contacts=tree.overlap(collars)
            if tree.overlap(hull) or not contacts or any(upper[a] for a,_ in contacts):
                failures.append([seat["name"],model,"hull or collar"])
            if seat["weapon"]==model:
                obj=bpy.data.objects.new(f"{ship} {seat['name']} {model[3:]}",mesh)
                scene.collection.objects.link(obj)
                obj.matrix_world=transform
                fitted.append(obj)
    clashes=[]
    for a,b in combinations(range(len(seats)),2):
        for m in MODELS:
            for n in MODELS:
                if bodies[a,m].overlap(bodies[b,n]):
                    clashes.append([seats[a]["name"],m,seats[b]["name"],n])
    checks=dict(installed=len(fitted),gun_hull_checks=4*len(seats),neighbor_checks=16*len(seats)*(len(seats)-1)//2,
                failures=failures,neighbor_overlaps=clashes,visible=sorted(o.name for o in fitted))
    if columns:
        foot_gaps, shaft_errors = [], []
        unit=length/1360
        for seat in seats:
            if "column_from_z" not in seat:
                continue
            x,y=seat["xy"]
            z=seat["surface"]["z"]
            midpoint=(max(seat["landing"])+1.55*unit+z-3.4*unit)/2
            for i,ground in enumerate(seat["landing"]):
                dx,dy=cos(tau*i/len(seat["landing"])),sin(tau*i/len(seat["landing"]))
                hit=hull.ray_cast(Vector((x+dx*13*unit,y+dy*13*unit,450)),Vector((0,0,-1)),800)[0]
                assert hit is not None
                foot_gaps.append(ground-.60*unit-hit.z)
                # Aim at the middle of a side face. Shared edges have no unique triangle hit.
                mid_angle=tau*(i+.5)/len(seat["landing"])
                radial=Vector((cos(mid_angle),sin(mid_angle),0))
                middle=Vector((x,y,midpoint))
                wall=collars.ray_cast(middle+radial*16*unit,-radial,12*unit)[0]
                assert wall is not None,(seat["name"],i,midpoint)
                apothem=10.85*unit*cos(tau/(2*len(seat["landing"])))
                shaft_errors.append(abs((wall-middle).length-apothem))
        checks["columns"]=len(shaft_errors)//48
        checks["foot_samples"]=len(foot_gaps)
        checks["largest_foot_gap_m"]=round(max(foot_gaps),5)
        checks["max_shaft_radius_error_m"]=round(max(shaft_errors),5)
        assert max(foot_gaps)<=0 and max(shaft_errors)<.002
    (folder/"geometry.json").write_text(json.dumps(checks,indent=2),encoding="utf-8")
    assert len(fitted)==60 and not failures and not clashes,(failures[:6],clashes[:8])
    if ship=="Delta":
        assert not any(o.name in BOW for o in scene.objects)
    bpy.context.preferences.filepaths.save_version=0
    prior.stern.setup_render(scene,14)
    shot(slug,"painting",scene)
    bpy.ops.wm.save_as_mainfile(filepath=str(folder/(slug+".blend")),copy=True)
    bpy.ops.object.select_all(action="DESELECT")
    for obj in fitted:
        obj.select_set(True)
    bpy.ops.export_scene.gltf(filepath=str(folder/"fittings.glb"),use_selection=True,export_format="GLB",
                              export_cameras=False,export_lights=False,export_animations=False)
    path=folder/"collared.glb"
    deck(src["exchange"],item,path)
    combine(path,folder/"fittings.glb",folder/(slug+".glb"))
    views = ("gallery","top","inspection","opposite") if columns else ("gallery","top","bow","reverse","unarmed")
    for view in views:
        if view in ("top","unarmed"):
            camera(scene,(0,0,68),(0,-.16,1),1390,(1560,620))
        elif view in ("inspection","opposite"):
            focus=column_view(scene,ship,view=="opposite")
        elif view=="bow":
            pair=next(s for s in seats if s["pair"]==1)
            camera(scene,(pair["xy"][0],0,pair["surface"]["z"]),(.42,-.72,.88),325,(1050,620))
        elif view=="reverse":
            camera(scene,(-60,0,68),(-.67,.72,.82),1340,(1440,740))
        for obj in fitted:
            obj.hide_render=view=="unarmed"
        bpy.context.view_layer.update()
        if (view=="inspection" and columns) or (view=="top" and not columns):
            w,h=scene.render.resolution_x,scene.render.resolution_y
            half=scene.camera.data.ortho_scale/2
            detail=dict(label="Full upper deck",reference_label="Empty mounting collars",
                        image=f"media/r312-{slug}-unarmed.webp",crop=[0,0,w,h],focus=[0,0,68],
                        camera=dict(camera_to_world=[list(r) for r in scene.camera.matrix_world],
                                    image_size=[w,h],frame=[-half,half,-half*h/w,half*h/w]))
            if columns:
                detail.update(label="Raised deck mounts",reference_label="Before the columns",
                              image=f"media/r313-{slug}-before.webp",focus=list(focus))
            (folder/"detail.json").write_text(json.dumps(detail,indent=2),encoding="utf-8")
        scene.render.filepath=str(folder/(view+".png"))
        bpy.ops.render.render(write_still=True)
    inputs=[ROOT/src["native"]["path"],ROOT/src["exchange"]["path"],PLAN,*[native/(n+".fbx") for n in MODELS]]
    if columns:
        previous=ART/slug/(slug+".blend")
        bpy.ops.wm.open_mainfile(filepath=str(previous))
        comparison=bpy.context.scene
        prior.stern.setup_render(comparison,14)
        column_view(comparison,ship)
        comparison.render.filepath=str(folder/"before.png")
        bpy.ops.render.render(write_still=True)
        inputs.extend((COLUMN_PLAN,previous))
        views=(*views,"before")
    prior.low.receipt("turret-columns" if columns else "carrier-battery",
        outputs=[folder/(slug+".blend"),path,folder/"fittings.glb",folder/(slug+".glb"),
                 *[folder/(v+".png") for v in views]],
        inputs=inputs,settings=dict(ship=ship,installed=60,pairs=30),
        directory=folder,round_number=313 if columns else 312)



if __name__=="__main__":
    args=sys.argv[sys.argv.index("--")+1:]
    review(args[0],columns="--columns" in args)
