"""Blender background build of the open receiver used by the Delta simulator exercise."""
from datetime import datetime, timezone
import json
from pathlib import Path

import bpy
import bmesh
from mathutils.bvhtree import BVHTree

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "Assets/ShipConcepts/carrier-volley-r319/delta-tree/DeltaVolley.glb"
OUT = ROOT / "Assets/ShipConcepts/carrier-turret-trial-r332"


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(SOURCE))
    head = bpy.data.objects["HeadBurstTurret"]
    bpy.ops.object.select_all(action="DESELECT")
    head.select_set(True)
    bpy.context.view_layer.objects.active = head
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.remove_doubles(threshold=0.000001)
    bpy.ops.mesh.separate(type="LOOSE")
    bpy.ops.object.mode_set(mode="OBJECT")
    islands = list(bpy.context.selected_objects)

    # A torn reveal in the game model. Keep the outer shoulders, pivot and lower skin.
    edge = [(-.398,-.185),(-.345,-.204),(-.282,-.189),(-.221,-.212),
            (-.151,-.196),(-.082,-.203),(-.029,-.142),(-.042,-.062),
            (-.021,.017),(-.045,.093),(-.033,.157),(-.097,.197),
            (-.178,.183),(-.241,.211),(-.325,.186),(-.374,.195),
            (-.397,.118),(-.381,.032),(-.402,-.042),(-.385,-.104)]
    n = len(edge)
    points = [(x,y,z) for z in (-.145,.4) for x,y in edge]
    faces = [tuple(reversed(range(n))), tuple(range(n,2*n))]
    faces += [(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
    mesh = bpy.data.meshes.new("Opening")
    mesh.from_pydata(points, [], faces)
    mesh.update()
    cutter = bpy.data.objects.new("Opening", mesh)
    bpy.context.collection.objects.link(cutter)
    raw_metal = bpy.data.materials.new("TornMetal")
    raw_metal.diffuse_color = (.27,.19,.12,1)
    cutter.data.materials.append(raw_metal)
    for obj in islands:
        bpy.context.view_layer.objects.active = obj
        cut = obj.modifiers.new("Open casing", "BOOLEAN")
        cut.operation = "DIFFERENCE"
        cut.solver = "EXACT"
        cut.object = cutter
        cut.material_mode = "TRANSFER"
        bpy.ops.object.modifier_apply(modifier=cut.name)
    bpy.data.objects.remove(cutter, do_unlink=True)
    bpy.ops.object.select_all(action="DESELECT")
    pieces = [obj for obj in islands if obj.data.polygons]
    for obj in pieces:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = pieces[0]
    bpy.ops.object.join()
    result = bpy.context.object
    result.name = result.data.name = "TrialOpenReceiver"
    bm = bmesh.new()
    bm.from_mesh(result.data)
    tree = BVHTree.FromBMesh(bm)
    for x,y in ((-.23,0),(-.23,.1),(-.23,-.1)):
        hit,_,_,_ = tree.ray_cast((x,y,.35),(0,0,-1))
        assert hit is not None and hit.z < -.12, (x,y,hit)
    bm.free()
    OUT.mkdir(parents=True, exist_ok=True)
    asset = OUT / "TrialReceiver.glb"
    bpy.ops.export_scene.gltf(filepath=str(asset), use_selection=True, export_format="GLB", export_yup=True)
    now = datetime.now(timezone.utc)
    record = dict(id="delta-trial-open-receiver", provider="local", model="Blender 5.3",
                  prompt=None, note="Cut the local Delta twin receiver, keeping its original UVs and lower skin.",
                  inputs=[dict(path="../carrier-volley-r319/delta-tree/DeltaVolley.glb",role="Original fitted receiver")],
                  outputs=[asset.name], status="succeeded", created_at=now.isoformat())
    (OUT/"receiver.ledger-record.json").write_text(json.dumps(dict(schema="asset-ledger.record/1",
        project="aquila-code-dark-game", jobs=[record]),indent=2)+"\n",encoding="utf8")


if __name__ == "__main__":
    build()
