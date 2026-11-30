"""Rebuild Glacier 244 from 216 with Blender -- probe, build, render, then render-whole."""
from datetime import datetime, timezone
from hashlib import sha256
from itertools import groupby
from pathlib import Path
import json
import math
import os
import sys

import bpy
import bmesh
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree


ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / "Assets/ShipConcepts"
OUT = ART / "glacier-arch-r244/glacier-tongue"
PRIOR = ART / "glacier-arrival-profile-r216/glacier-tongue"
PANEL = ART / "turnaround-sheets-r190/glacier-tongue"
MANUAL = ROOT / "Docs/Testing/research-battleship-manual-tripo-glacier.json"
REGISTERED = ROOT / "Docs/Testing/research-battleship-whole-hull-rereview.json"
ARCH = "Segmented survey arch"
BLADE = "Separate port blade"
CROSSINGS = ("Midship crossing", "Aft crossing")
HALL = "Port arrival · recessed service hall"
PASSAGE = "Port arrival · glazed connecting passage"
COLLAR = "Port arrival · forged collar and shadow lines"
ROOF = "Inhabited crown · pressure galleries"
SHELL = "Layered shell and recessed port wall"
TURN = 27.0
PLAN_RATE = 1623 / 1280
BASE = PRIOR / "glacier-tongue.blend"
DRAWN = json.loads(MANUAL.read_bytes())["measurements"]
MARKS = json.loads((ART / "door-windows-r197/glacier-tongue/cast/finish.json").read_bytes())


def read(path):
    return json.loads(path.read_bytes())


def write(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def ledger(label, outputs, inputs, settings):
    identity = sha256(outputs[0].read_bytes()).hexdigest()[:12]
    job = dict(id=f"aquila-244-{label}-{identity}", provider="blender", model=bpy.app.version_string,
               prompt=None, status="succeeded", created_at=datetime.now(timezone.utc).isoformat(),
               settings=dict(settings, local=True, credits=0),
               inputs=[dict(path=Path(os.path.relpath(p, OUT)).as_posix()) for p in inputs],
               outputs=[p.name for p in outputs])
    write(OUT / f"{label}.ledger-record.json", dict(schema="asset-ledger.record/1",
          project="aquila-code-dark-game", jobs=[job]))


class View:
    def __init__(self, data):
        self.matrix = Matrix(data["camera_to_world"])
        self.width, self.height = data["image_size"]
        self.left, self.right, self.bottom, self.top = data["frame"]
        self.direction = -self.matrix.to_3x3().col[2]

    def eye(self, x, y):
        return self.matrix @ Vector((self.left + x * (self.right-self.left)/self.width,
                                     self.top - y * (self.top-self.bottom)/self.height, 0))

    def project(self, point):
        p = self.matrix.inverted() @ Vector(point)
        return [(p.x-self.left)*self.width/(self.right-self.left),
                (self.top-p.y)*self.height/(self.top-self.bottom)]

    def apply(self, scene, crop, factor):
        x0, y0, x1, y1 = crop
        camera = scene.camera
        camera.matrix_world = self.matrix.copy()
        camera.location = self.eye((x0+x1)/2, (y0+y1)/2)
        width = (x1-x0) * (self.right-self.left)/self.width
        camera.data.type = "ORTHO"
        camera.data.sensor_fit = "HORIZONTAL"
        camera.data.ortho_scale = width
        camera.data.shift_x = camera.data.shift_y = 0
        camera.data.clip_start, camera.data.clip_end = 0.1, 6500
        scene.render.pixel_aspect_x = scene.render.pixel_aspect_y = 1
        scene.render.resolution_percentage = 100
        scene.render.resolution_x, scene.render.resolution_y = round((x1-x0)*factor), round((y1-y0)*factor)


def orthographic(right, up, back, size, center, rate):
    matrix = np.eye(4)
    matrix[:3,:3] = np.array([right, up, back]).T
    matrix[:3,3] = np.array(back)*2400
    w,h = size
    u,v = center
    return View(dict(camera_to_world=matrix.tolist(), image_size=size,
                     frame=[-u/rate,(w-u)/rate,(v-h)/rate,v/rate]))


source_views = read(REGISTERED)["ships"]["glacier-tongue"]["views"]
VIEWS = {name: View(source_views[name]["camera"]) for name in ("port","painting")}
VIEWS["stern"] = orthographic((0,-1,0),(0,0,1),(-1,0,0),(1152,880),(603,548),1.62)
VIEWS["top"] = orthographic((-1,0,0),(0,-1,0),(0,0,1),(1706,633),(850.5,302),PLAN_RATE)
# Each model uses the identical full-ship frame. Rows flank the earlier Tripo check.
ROWS = {"port": (range(1010,1400),[121,125,129]), "stern": (range(440,880),[198,202,206]),
        "painting": (range(525,825),[270,275,280])}


def obj(name):
    return bpy.context.scene.objects[name]


def points(object_):
    return np.array([(object_.matrix_world @ v.co)[:] for v in object_.data.vertices])


def replace_points(object_, xyz):
    inverse = object_.matrix_world.inverted()
    for vertex, point in zip(object_.data.vertices, xyz, strict=True):
        vertex.co = inverse @ Vector(point)
    object_.data.update()
    bpy.context.view_layer.update()


def section_edges(xyz, edges, station, axis):
    intersections = []
    for ia, ib in edges:
        a,b = xyz[ia],xyz[ib]
        if min(a[axis],b[axis]) < station < max(a[axis],b[axis]):
            intersections.append(a + (b-a)*(station-a[axis])/(b[axis]-a[axis]))
    return np.array(intersections)


def section_center(xyz, edges, y):
    xs = section_edges(xyz,edges,y,1)[:,0]
    return (xs.min()+xs.max())/2


def split_at_passage(item, y):
    # Preserve the original wall and glass joint. Only the outboard section changes course.
    bm = bmesh.new()
    try:
        bm.from_mesh(item.data)
        bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),
                              plane_co=(0,y,0),plane_no=(0,1,0),dist=.0001)
        bm.to_mesh(item.data)
    finally:
        bm.free()
    item.data.update()


def place_blade_and_crossings():
    drawing = DRAWN["plan_blade"]["drawing"]
    shape = points(obj(BLADE))
    outside_limit = shape[:,1].max()
    x = shape[:,0].copy()
    front, rear = [(850.5-u)/PLAN_RATE for u in drawing["tip_x"]]
    shape[:,0] = rear + (front-rear)*(x-x.min())/np.ptp(x)
    # The top drawing fixes length. The separate port elevation fixes the two tip heights.
    fraction = (front-shape[:,0])/(front-rear)
    z_tip = [VIEWS["port"].eye(874,580).z, VIEWS["port"].eye(1629,390).z]
    # Account for the small tilt in the registered side camera at the blade's actual depth.
    direction = VIEWS["port"].direction
    for i, vertex in enumerate((shape[x.argmax()],shape[x.argmin()])):
        z_tip[i] += (vertex[1]-VIEWS["port"].eye(0,0).y)*direction.z/direction.y
    shape[:,2] += np.interp(fraction,[0,1],np.array(z_tip)-shape[[x.argmax(),x.argmin()],2])
    # Trace the inboard edge away from the bridges. This leaves both measuring rows in clear space.
    edge_marks = [(545,561),(620,551),(677,550),(800,552),(970,556),(1065,547),
                  (1142,543),(1250,549),(1380,528),(1460,519),(1530,518),(1573,521)]
    edges = [e.vertices[:] for e in obj(BLADE).data.edges]
    offsets = []
    for u,v in edge_marks:
        section = section_edges(shape,edges,(850.5-u)/PLAN_RATE,0)
        offsets.append((v-302)/PLAN_RATE-section[:,1].min())
    shape[:,1] += np.interp(850.5-shape[:,0]*PLAN_RATE,[p[0] for p in edge_marks],offsets)
    u = 850.5-shape[:,0]*PLAN_RATE
    inboard = (np.interp(u,[p[0] for p in edge_marks],[p[1] for p in edge_marks])-302)/PLAN_RATE
    across = shape[:,1]-inboard
    outer = across>0.01
    shape[:,1] = inboard + across*np.min((outside_limit-inboard[outer])/across[outer])
    replace_points(obj(BLADE), shape)
    blade = tree(BLADE)
    trace = drawing["crossings"][1]
    station = (trace["row"]-302)/PLAN_RATE
    for name, interval in zip(CROSSINGS, trace["intervals"]):
        bridge = obj(name)
        joint_y = MARKS["maps"]["parts"]["passage_anchors"][1][1]
        if name == "Aft crossing":
            split_at_passage(bridge,joint_y)
        xyz = points(bridge)
        # Both outer ends must reach inside the blade, even where the drawing moves its inboard edge.
        outer = xyz[:,1] > 167
        xyz[outer,1] += max(0, 212-xyz[outer,1].mean())
        if name == "Midship crossing":
            xyz[~outer,1] -= 29
        edges = [edge.vertices[:] for edge in bridge.data.edges]
        shift = (850.5 - np.mean(interval))/PLAN_RATE - section_center(xyz,edges,station)
        if name == "Aft crossing":
            xyz[:,0] += shift*np.maximum(0,xyz[:,1]-joint_y)/(station-joint_y)
            anchor = joint_y
        else:
            # Follow the forward bridge's slant in plan. Preserve its original vertical section.
            old_slope = (section_center(xyz,edges,170) - section_center(xyz,edges,150))/20
            xyz[:,0] += shift + (-0.20-old_slope)*(xyz[:,1]-station)
            anchor = xyz[~outer,1].mean()
        end = xyz[outer].mean(0)
        ceiling = blade.ray_cast(Vector((*end[:2],400)),Vector((0,0,-1)))[0]
        floor = blade.ray_cast(Vector((*end[:2],-400)),Vector((0,0,1)))[0]
        if ceiling is None or floor is None:
            raise ValueError(f"{name} ends outside the blade at {end[:2]}")
        height = (ceiling.z + floor.z)/2
        xyz[:,2] += (height-end[2])*np.maximum(0,xyz[:,1]-anchor)/(end[1]-anchor)
        replace_points(bridge, xyz)


def tree(name):
    item = obj(name)
    return BVHTree.FromPolygons(points(item).tolist(), [p.vertices[:] for p in item.data.polygons])


def bearing(roof, x, y):
    location = roof.ray_cast(Vector((x,y,410)), Vector((0,0,-1)))[0]
    if location is None:
        raise ValueError(f"No crown surface under arch at {x}, {y}")
    return location.z


def place_arch(yaw, move):
    arch = obj(ARCH)
    xyz = points(arch)
    pivot = (xyz.min(0)+xyz.max(0))[:2]/2
    angle = math.radians(yaw)
    turn = np.array([[math.cos(angle),-math.sin(angle)],[math.sin(angle),math.cos(angle)]])
    xyz[:,:2] = (xyz[:,:2]-pivot) @ turn.T + pivot + move
    # The native arch ends in two five-ring mounting drums, each with 32 vertices per ring.
    # Seat each rim into the sloped deck while keeping its upper ring and the crown intact.
    roof = tree(ROOF)
    for rings in (xyz[-320:-160].reshape(5,32,3),xyz[-160:].reshape(5,32,3)):
        if not np.allclose(np.ptp(rings[:,:,2],axis=1),0,atol=.0001):
            raise ValueError("The source mounting drum topology changed")
        base, top = rings[0,:,2].mean(), rings[-1,:,2].mean()
        new_z = np.array([min(bearing(roof,x,y)-1.2,top-2) for x,y,_ in rings[0]])
        for ring in rings:
            t = (ring[0,2]-base)/(top-base)
            ring[:,2] = (1-t)*new_z + t*top
    replace_points(arch, xyz)


def sky_rows():
    scene = bpy.context.scene
    graph = bpy.context.evaluated_depsgraph_get()
    arch = tree(ARCH)
    readings = {}
    for name,(xs,rows) in ROWS.items():
        view = VIEWS[name]
        readings[name] = []
        for y in rows:
            marks = []
            for x in xs:
                eye = view.eye(x+.5,y+.5)
                if arch.ray_cast(eye,view.direction)[0] is not None:
                    marks.append("arch")
                elif scene.ray_cast(graph,eye,view.direction)[0]:
                    marks.append("ship")
                else:
                    marks.append("sky")
            both = [i for i,kind in enumerate(marks) if kind=="arch"]
            gaps = []
            if both:
                for kind,group in groupby(range(both[0],both[-1]+1),key=marks.__getitem__):
                    run = list(group)
                    if kind == "sky":
                        gaps.append([xs[run[0]],xs[run[-1]]])
            best = max(gaps, key=lambda pair:pair[1]-pair[0], default=None)
            readings[name].append(dict(row=y, clear_px=best[1]-best[0]+1 if best else 0, interval=best))
    return readings


def plan_readings():
    xyz = points(obj(BLADE))
    tips = sorted([850.5-x*PLAN_RATE for x in [xyz[:,0].min(),xyz[:,0].max()]])
    rows = []
    for trace in DRAWN["plan_blade"]["drawing"]["crossings"]:
        y = (trace["row"]-302)/PLAN_RATE
        centers = []
        for name in CROSSINGS:
            bridge = obj(name)
            x = section_center(points(bridge),[edge.vertices[:] for edge in bridge.data.edges],y)
            centers.append(round(850.5-x*PLAN_RATE,2))
        view = VIEWS["top"]
        scene = bpy.context.scene
        graph = bpy.context.evaluated_depsgraph_get()
        visible = []
        for center in centers:
            hit = scene.ray_cast(graph,view.eye(center,trace["row"]),view.direction)
            visible.append(hit[4].name if hit[0] else None)
        rows.append(dict(row=trace["row"],centers_px=centers,visible=visible,
                         spacing_pct=round(100*(centers[1]-centers[0])/1623,3)))
    return dict(tips_px=np.round(tips,2).tolist(),span_pct=round(100*(tips[1]-tips[0])/1623,3),crossings=rows)


def contacts():
    parts = (ARCH,ROOF,BLADE,*CROSSINGS,SHELL,"Forward bay · recessed service wall",PASSAGE,COLLAR)
    trees = {name:tree(name) for name in parts}
    def touches(a,b):
        return bool(trees[a].overlap(trees[b]))
    arch = obj(ARCH)
    xyz = points(arch)
    mid = (xyz[:,0].min()+xyz[:,0].max())/2
    feet = {"forward":False,"aft":False}
    for face,_ in trees[ARCH].overlap(trees[ROOF]):
        side = "forward" if xyz[arch.data.polygons[face].vertices[:],0].mean()>mid else "aft"
        feet[side] = True
    return {name:dict(blade=touches(name,BLADE),hull=touches(name,SHELL) or touches(name,"Forward bay · recessed service wall")) for name in CROSSINGS} | {
        "glass_to_aft_crossing": touches(PASSAGE,CROSSINGS[1]), "glass_to_collar": touches(PASSAGE,COLLAR),
        "arch_feet":feet}


def doorway():
    # Replay good interior marks from the painting independently of arch or blade placement.
    source = read(ROOT / "Docs/Testing/research-battleship-arrival-portals.json")
    marks = source["ships"]["glacier-tongue"]["gallery_samples"]["inside"]["samples"]
    view = VIEWS["painting"]
    scene = bpy.context.scene
    graph = bpy.context.evaluated_depsgraph_get()
    result = []
    for mark in marks:
        x,y = mark["pixel"]
        hit,_,_,_,surface,_ = scene.ray_cast(graph,view.eye(x,y),view.direction)
        result.append(surface.name if hit else None)
    return result


def export(path):
    bpy.ops.object.select_all(action="DESELECT")
    modifiers=[]
    try:
        for item in bpy.context.scene.objects:
            if item.type != "MESH" or item.hide_render:
                continue
            item.select_set(True)
            if item.data.uv_layers and any(len(p.vertices)>4 for p in item.data.polygons):
                mod = item.modifiers.new("Exchange cap tessellation","TRIANGULATE")
                mod.min_vertices=5
                modifiers.append((item,mod))
        bpy.ops.export_scene.gltf(filepath=str(path), export_format="GLB", use_selection=True, export_apply=True,
                                  export_tangents=True, export_animations=False, export_cameras=False, export_lights=False)
    finally:
        for item,mod in modifiers:
            item.modifiers.remove(mod)
        bpy.ops.object.select_all(action="DESELECT")


def load(path):
    if path.suffix == ".blend":
        bpy.ops.wm.open_mainfile(filepath=str(path),load_ui=False)
    else:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.gltf(filepath=str(path))


def inspect():
    meshes = [o for o in bpy.context.scene.objects if o.type=="MESH" and not o.hide_render]
    xyz = np.vstack([points(item) for item in meshes])
    blade = points(obj(BLADE))
    tip = blade[np.argmax(blade[:,0])]
    return dict(openings=sky_rows(),plan=plan_readings(),contacts=contacts(),doorway=doorway(),
                mesh_count=len(meshes),dimensions_m=np.ptp(xyz,axis=0).round(3).tolist(),
                painting_blade_tip_px=np.round(VIEWS["painting"].project(tip),2).tolist())


# Locate the arch between the drawn port opening and the stern opening relative to the mast.
# In the stern drawing the mast center lies at 848.5 px; hull width is 808 px.
MOVE = (-18.,-22.)
TRIPO_TURN = DRAWN["arch"]["manual"]["angle_from_bow_stern_axis"][1]["angle_deg"]


def main():
    mode = sys.argv[sys.argv.index("--")+1]
    if mode in ("render","render-arch-only"):
        render_comparisons(("arch-only",) if mode=="render-arch-only" else ("baseline","tripo-turn","study","arch-only"))
        return
    if mode=="render-whole":
        render_comparisons(("baseline","study","arch-only"),whole=True)
        return
    if mode=="arch-only":
        build_arch_only()
        return
    if mode == "probe":
        results = {}
        for yaw in [0,TRIPO_TURN,-TRIPO_TURN,TURN]:
            load(BASE)
            if yaw:
                place_arch(yaw,MOVE)
                place_blade_and_crossings()
            results[str(yaw)] = inspect()
        OUT.mkdir(parents=True,exist_ok=True)
        write(OUT/"angle-trials.json",results)
        return
    if mode != "build":
        raise ValueError("Choose probe, build or render")
    OUT.mkdir(parents=True,exist_ok=True)
    native, exchange = OUT/"glacier-tongue.blend", OUT/"glacier-tongue.glb"
    if native.exists() or exchange.exists():
        raise FileExistsError("The local study already exists")
    parent = read(MANUAL)["editable"]
    for kind in ("blend","glb"):
        file = ROOT/parent[kind]["path"]
        if sha256(file.read_bytes()).hexdigest()!=parent[kind]["sha256"]:
            raise ValueError(f"The round 216 {kind} differs from the inspected baseline")
    load(BASE)
    place_arch(TURN,MOVE)
    place_blade_and_crossings()
    export(exchange)
    bpy.ops.wm.save_as_mainfile(filepath=str(native),compress=True)
    ledger("model",[native,exchange],[BASE,MANUAL,PANEL/"port.png",PANEL/"stern.png",PANEL/"top.png"],
           dict(round=244,arch_yaw_deg=TURN,translation_xy_m=MOVE))
    saved={}
    for path in (native,exchange):
        load(path)
        saved[path.suffix[1:]] = inspect()
    write(OUT/"measurements.json",saved)
    if saved["blend"]!=saved["glb"]:
        raise ValueError("The reopened native and exchange checks differ; inspect the measurement record")
    for hits in saved["blend"]["contacts"].values():
        if not (all(hits.values()) if isinstance(hits,dict) else hits):
            raise ValueError("A physical joint is open")
    build_arch_only()


def build_arch_only():
    native = OUT/"glacier-arch-only.blend"
    exchange = OUT/"glacier-arch-only.glb"
    if native.exists() or exchange.exists():
        raise FileExistsError("The local arch-only comparison already exists")
    load(BASE)
    place_arch(TURN,MOVE)
    export(exchange)
    bpy.ops.wm.save_as_mainfile(filepath=str(native),compress=True)
    ledger("arch-only-model",[native,exchange],[BASE,MANUAL,PANEL/"port.png",PANEL/"stern.png"],
           dict(round=244,arch_yaw_deg=TURN,translation_xy_m=MOVE))
    readings={}
    for path in (native,exchange):
        load(path)
        readings[path.suffix[1:]]=inspect()
    write(OUT/"arch-only-measurements.json",readings)
    fitted = read(OUT/"measurements.json")["blend"]
    if readings["blend"]!=readings["glb"] or readings["blend"]["openings"]!=fitted["openings"]:
        raise ValueError("Arch-only comparison disagrees with the reopened study")


def render_comparisons(labels,whole=False):
    crops = {"port": (1000,62,1400,230), "stern": (485,116,877,336),
             "painting": (554,203,805,341), "top": (0,0,1706,633), "gallery": (0,0,1024,1024)}
    if whole:
        crops = {"whole": (-64,-64,1088,1088)}
    for label in labels:
        path = {"study":OUT/"glacier-tongue.blend","arch-only":OUT/"glacier-arch-only.blend"}.get(label,BASE)
        load(path)
        if label=="tripo-turn":
            place_arch(TRIPO_TURN,MOVE)
        scene = bpy.context.scene
        scene.render.engine="CYCLES"
        scene.cycles.samples=18
        scene.render.film_transparent=True
        scene.render.image_settings.file_format="PNG"
        scene.render.image_settings.color_mode="RGBA"
        prefs=bpy.context.preferences.addons["cycles"].preferences
        try:
            prefs.compute_device_type="OPTIX"
            prefs.refresh_devices()
            for device in prefs.devices:
                device.use = device.type=="OPTIX"
            scene.cycles.device="GPU" if any(device.use for device in prefs.devices) else "CPU"
        except (TypeError,RuntimeError):
            scene.cycles.device="CPU"
        outputs=[]
        for name,crop in crops.items():
            if label=="tripo-turn" and name in ("top","gallery"):
                continue
            if label=="arch-only" and name not in ("gallery","whole"):
                continue
            view=VIEWS["painting" if name in ("gallery","whole") else name]
            view.apply(scene,crop,2 if name in ROWS else 1)
            frame=OUT/f"{label}-{name}.png"
            scene.render.filepath=str(frame)
            bpy.ops.render.render(write_still=True)
            outputs.append(frame)
        ledger(label+("-whole" if whole else "-views"),outputs,[path],dict(engine="Cycles",samples=18,crops=crops))


if __name__ == "__main__":
    main()
