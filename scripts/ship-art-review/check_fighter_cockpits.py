"""Read back the two local cockpit studies, checking actual eye positions and lines of sight."""
from pathlib import Path
import hashlib
import json
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from bpy_extras.object_utils import world_to_camera_view

ROOT = Path(__file__).resolve().parents[2]
STUDY = json.loads((ROOT/"Docs/Testing/native-fighter-pilot-study.json").read_bytes())
SOURCES = json.loads((ROOT/STUDY["artManifest"]).read_bytes())["ships"]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def eye_trace(scene, deps, cam, target):
    start = cam.location.copy()
    direction = (target-start).normalized()
    path = []
    for _ in range(4):
        hit, point, _, _, thing, _ = scene.ray_cast(deps, start, direction, distance=(target-start).length+.003)
        if not hit:
            break
        path.append(thing.name)
        if thing.name != "Canopy | port to starboard":
            break
        start = point + .0001*direction
    return path


def validate(key, version):
    source = SOURCES[key]["studio"]
    for item in ("editable","fitted","parts"):
        assert sha(ROOT/source[item]["path"]) == source[item]["sha256"]
    folder = ROOT/"Assets/ShipConcepts/cockpit-study-r22"/key/version
    blend = folder/"cockpit.blend"
    jobs = []
    for file in sorted(folder.glob("*.ledger-record.json")):
        receipt = json.loads(file.read_bytes())
        assert receipt["project"] == "aquila-code-dark-game"
        job, = receipt["jobs"]
        path, = job["outputs"]
        assert sha(folder/path)==job["settings"]["sha256"]
        jobs.append(path)
    assert set(jobs)=={p.name for p in folder.iterdir() if p.suffix in {".png",".blend"}}
    bpy.ops.wm.open_mainfile(filepath=str(blend),load_ui=False,use_scripts=False)
    scene = bpy.context.scene
    deps = bpy.context.evaluated_depsgraph_get()
    station = STUDY['stations'][key]
    center = Vector(station['helmetCenter'])
    crew = bpy.data.collections["03 | Pilot"]
    old = bpy.data.collections["Flight hull"]
    assert old.hide_render and old.hide_viewport and not crew.hide_render
    assert all(i.packed_file for i in bpy.data.images if i.source=="FILE" and i.users)
    shell = bpy.data.objects["Shell | cockpit opening"]
    glass = bpy.data.objects["Canopy | port to starboard"]
    assert glass.active_material.node_tree.nodes.get("Transparent BSDF")
    assert abs(bpy.data.objects["Helmet | shell"].dimensions.z-.3)<.0001
    assert (bpy.data.objects["Helmet | shell"].location-center).length<.0001
    for i in [0,1]:
        assert abs(shell.dimensions[i]-bpy.data.objects["FighterHull"].dimensions[i])<.0001
    # Query the actual evaluated meshes including suit attachments and the helmet trim.
    surface = BVHTree.FromObject(glass, deps)
    minimum = 100.
    for obj in crew.objects:
        ev = obj.evaluated_get(deps)
        geo = ev.to_mesh()
        transform = glass.matrix_world.inverted() @ ev.matrix_world
        for v in geo.vertices:
            point = transform @ v.co
            minimum = min(minimum, surface.find_nearest(point)[3])
        ev.to_mesh_clear()
    assert minimum > .15
    traces = {}
    for name in ("front","side","gallery","detail","window","portrait"):
        camera = bpy.data.objects["View | "+name]
        rays = {}
        for body,off in [("helmet",(0,0,0)),("port",(0,.196,-.286)),("starboard",(0,-.196,-.286))]:
            if body=="starboard" and name!="front":
                continue
            path = eye_trace(scene,deps,camera,center+Vector(off))
            print(key,name,body,path)
            assert len(path)==2 and path[0]==glass.name and path[1] in crew.objects
            rays[body] = path[1]
        if name in ("gallery","detail"):
            assert abs((camera.location-center).length-station["range"]) < .0001
            assert abs(camera.location.y-31)<.00001
            pts=[world_to_camera_view(scene,camera,center+Vector((x,0,0))) for x in (-.15,.15)]
            px = abs(pts[0].x-pts[1].x)*1600
            assert abs(px-station["helmetPixels"][int(name=="detail")])<.005
            rays["nominalPixels"] = round(px,2)
        traces[name] = rays
    return dict(key=key, folder=folder.relative_to(ROOT).as_posix(), blendSha256=sha(blend),
                sourceSha256=source["editable"]["sha256"], blender=bpy.app.version_string,
                galleryRange=station["range"], unchangedTriangles=shell["unaltered_faces"], sourceTriangles=shell["source_faces"],
                pilotVertexClearance=round(minimum,4), pilotObjects=len(crew.objects), hitsBeyondGlass=traces,
                renders={p:sha(folder/p) for p in jobs if p.endswith(".png")})


if __name__ == "__main__":
    version, = sys.argv[sys.argv.index("--")+1:]
    assert version.isalnum()
    results = [validate(k,version) for k in STUDY["stations"]]
    print("COCKPIT RESULT", json.dumps(results))
