"""Lay out mirrored pairs on each actual deck and check each interchangeable game mesh in Blender."""
import json
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

sys.path.insert(0, str(Path(__file__).resolve().parent))
from carrier_battery_hull import ART, BOW, PREVIOUS, ROOT, cleaned_delta, record
from carrier_combat_preview import MODELS, pose
from carrier_combat_seats import PLAN as OLD_PLAN, surface_tree

# Bow first, then alternating outer and inner runs. Positive and negative Y share one station.
ROWS = {
    "Delta": [
        [(519,85),(444,94),(365,112),(300,138),(229,149),(156,166),(79,174),(2,175),(-83,167),(-159,154),(-238,138),(-313,126),(-390,135)],
        [(452,36),(371,51),(294,63),(209,75),(125,84),(43,90),(-45,82),(-126,76),(-266,74),(-349,71),(-439,79),(-502,76)],
        [(254,25),(148,29),(55,28),(-66,29),(-315,30)]],
    "Glacier": [
        [(551,38),(475,66),(395,88),(314,98),(232,108),(146,111),(60,118),(-29,126),(-118,126),(-208,129),(-300,129),(-387,124),(-476,111)],
        [(460,26),(378,38),(296,46),(214,53),(128,64),(45,72),(-50,77),(-142,75),(-225,70),(-309,71),(-394,67),(-480,55)],
        [(550,20),(267,21),(-270,28),(-400,23),(-531,29)]]}

ALLOWED = {
    "Delta": ("Foredeck perimeter", "Recessed deck between branches", "Shallow fan pressure hull",
              "Port outer deck", "Starboard outer deck", "Port branch", "Starboard branch", "Recessed drive service channels",
              "Transverse drive shoulder", "Common aft engine bed", "Lower command terrace", "Upper command terrace",
              "Drive housing", "Armored drive sleeve", "Longitudinal"),
    "Glacier": ("Layered shell", "Overlapping foredeck plate", "Inhabited crown · pressure galleries",
                "Forward observation gallery · pressure belt", "Port stern cowl", "Starboard stern cowl",
                "Survey observation gallery · pressure belt", "Inhabited crown · overlapping instrument deck")}


def source_scene(ship):
    original = json.loads(PREVIOUS.read_bytes())["model" if ship == "Delta" else "glacier"]
    if ship == "Glacier":
        return original
    folder = ART / "delta-tree"
    deck = cleaned_delta(original["exchange"], folder / "deck.glb")
    bpy.ops.wm.open_mainfile(filepath=str(ROOT / original["native"]["path"]))
    for name in sorted(BOW):
        bpy.data.objects.remove(bpy.context.scene.objects[name], do_unlink=True)
    bpy.context.preferences.filepaths.save_version = 0
    path = folder / "deck.blend"
    bpy.ops.wm.save_as_mainfile(filepath=str(path), copy=True)
    return {"native": record(path), "exchange": deck}


def load_meshes():
    folder = ROOT / ".runtime/native-carrier-prep"
    meshes = []
    for name in MODELS:
        bpy.ops.import_scene.fbx(filepath=str(folder / (name + ".fbx")))
        obj = next(o for o in bpy.context.selected_objects if o.type == "MESH")
        obj.data.calc_loop_triangles()
        vertices = [obj.matrix_world @ v.co for v in obj.data.vertices]
        tris = [tuple(t.vertices) for t in obj.data.loop_triangles]
        upper = [max(vertices[i].z for i in t) > -.029 for t in tris]
        meshes.append((vertices, tris, upper))
        bpy.data.objects.remove(obj, do_unlink=True)
    return meshes


def choose(ship):
    source = source_scene(ship)
    tree, names, labels, length = surface_tree(source)
    meshes = load_meshes()
    legacy = json.loads(OLD_PLAN.read_bytes())["ships"][ship]
    utility = [s for s in legacy["seats"] if not s["name"].startswith("Gun")]
    used = []
    pairs = []
    down = Vector((0, 0, -1))
    offsets = sorted(((x,y) for x in range(-1056,1057,4) for y in range(-162,163,3)),
                     key=lambda a: a[0]**2 + 1.3*a[1]**2)
    radius = 13 * length / 1360
    def landing(x,y):
        def height(u,v):
            hit, _, idx, _ = tree.ray_cast(Vector((u,v,500)), down, 800)
            if hit is None or hit.z < 0 or not names[labels[idx]].startswith(ALLOWED[ship]):
                return None, None
            return hit.z, names[labels[idx]]
        center, label = height(x,y)
        if center is None:
            return None
        rim = []
        top = center
        for i in range(24):
            a = i*math.tau/24
            u,v = radius*math.cos(a),radius*math.sin(a)
            z,_ = height(x+u,y+v)
            if z is None or abs(z-center)>8:
                return None
            inside,_ = height(x+u*.55,y+v*.55)
            if inside is None or abs(inside-center)>8:
                return None
            rim.append(round(z,5))
            top = max(top,z,inside)
        return label, rim, top

    def trial(x,y,yaw,support,z):
        angle=math.radians(yaw)
        slot=dict(xy=[x,y],yaw=yaw,landing=support[1],deck=support[0],
                  surface=dict(name="Modular turret collars",z=z,normal=[0,0,1],
                               forward=[round(math.cos(angle),8),round(math.sin(angle),8),0]))
        tf=pose(slot,length)
        for verts,tris,_ in meshes:
            body=BVHTree.FromPolygons([tf@v for v in verts],tris,all_triangles=True)
            if body.overlap(tree):
                return None
        return slot
    for row, stations in enumerate(ROWS[ship]):
        for col, (x0,y0) in enumerate(stations):
            yaw = (12, 5, 0)[row] if col or row or ship == "Glacier" else -12
            best=None
            for dx,dy in offsets:
                distance=math.sqrt(dx*dx+1.3*dy*dy)
                if best and distance>=best[0]:
                    break
                x,y=x0+dx,y0+dy
                if x < -605 or x > 595 or y < 18 or y > 206 or any(((x-q[0])/45)**2+((y-q[1])/29)**2 < 1 for q in used):
                    continue
                if any(math.dist((x,sign*y),q["xy"]) < 30 for q in utility for sign in (-1,1)):
                    continue
                a,b=landing(x,y),landing(x,-y)
                if a is None or b is None:
                    continue
                top=[round(side[2]+1.4,5) for side in (a,b)]
                if any(z-min(side[1])>11.5 for z,side in zip(top,(a,b))):
                    continue
                if max(top)-min(*a[1],*b[1])<=8.5:
                    top=[max(top)]*2
                cost=distance+abs(top[0]-top[1])*4+max(z-min(side[1]) for z,side in zip(top,(a,b)))*.4
                if best and cost>=best[0]:
                    continue
                port=trial(x,y,yaw,a,top[0])
                if port is None:
                    continue
                starboard=trial(x,-y,-yaw,b,top[1])
                if starboard is not None:
                    best=(cost,x,y,port,starboard)
            if best is None:
                raise RuntimeError(f"No mirrored fit at {ship} row {row} station {col}: {x0}, {y0}")
            _,x,y,port,starboard=best
            used.append([x,y])
            pairs.append([port,starboard])
            print(ship, len(pairs), (x,y), port["deck"],starboard["deck"],flush=True)
    assert len(pairs) == 30
    # Refine the least level pairs against the completed layout. Avoid a tall skirt on the lower shoulder.
    for reach,max_skirt in ((240,12.),(550,14.5)):
        for idx in sorted(range(30),key=lambda i: -abs(pairs[i][0]["surface"]["z"]-pairs[i][1]["surface"]["z"])):
            port,starboard=pairs[idx]
            current=abs(port["surface"]["z"]-starboard["surface"]["z"])
            if current<.001:
                continue
            x0,y0=used[idx]
            yaw=port["yaw"]
            best=None
            for dx,dy in offsets:
                distance=math.sqrt(dx*dx+1.3*dy*dy)
                if distance>reach or (best and distance>=best[0]):
                    break
                x,y=x0+dx,y0+dy
                if y<18 or y>206 or any(j!=idx and ((x-q[0])/45)**2+((y-q[1])/29)**2<1 for j,q in enumerate(used)):
                    continue
                if any(math.dist((x,sign*y),q["xy"])<30 for q in utility for sign in (-1,1)):
                    continue
                a,b=landing(x,y),landing(x,-y)
                if a is None or b is None:
                    continue
                z=round(max(a[2],b[2])+1.4,5)
                if z-min(*a[1],*b[1])>max_skirt:
                    continue
                left,right=trial(x,y,yaw,a,z),trial(x,-y,-yaw,b,z)
                if left and right:
                    best=(distance,x,y,left,right)
            if best:
                _,x,y,port,starboard=best
                used[idx]=[x,y]
                pairs[idx]=[port,starboard]
    seats = []
    for side in range(2):
        for index,pair in enumerate(pairs):
            number=side*30+index+1
            seats.append(dict(name=f"Gun{number:02}", pair=index+1, **pair[side]))
    folder=ART/legacy["model"]
    folder.mkdir(parents=True, exist_ok=True)
    (folder/"seats.json").write_text(json.dumps(dict(model=legacy["model"], source=source, length_m=length,
        seats=seats+utility), ensure_ascii=False,indent=2),encoding="utf-8")


if __name__ == "__main__":
    choose(sys.argv[sys.argv.index("--")+1])
