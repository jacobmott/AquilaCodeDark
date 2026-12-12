"""Reopen every playable turret in Blender and glTF and move its authored joints."""
import json
from pathlib import Path
import sys

import bpy
from mathutils import Vector

sys.path.insert(0,str(Path(__file__).resolve().parent))
from turret_concept_blender import ASSETS, SHIPS


def check(folder, family, ext):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if ext=="blend":
        bpy.ops.wm.open_mainfile(filepath=str(folder/"fitted.blend"))
        refs=next(c for c in bpy.data.collections if c.name.startswith("Registered Studio reference"))
        assert refs.hide_render and refs.hide_viewport and any(obj.type=="MESH" for obj in refs.objects)
        assert all(im.packed_file for im in bpy.data.images if im.type=="IMAGE" and im.filepath)
    else:
        bpy.ops.import_scene.gltf(filepath=str(folder/"fitted.glb"))
    objects=bpy.data.objects
    name={"twin-burst":"BurstTurret","kinetic-cannon":"KineticCannon","plasma-caster":"PlasmaCaster","pulse-repeater":"PulseRepeater"}[family]
    ring=objects["DeckRing" if family=="twin-burst" else name+"Ring"]
    hinge,yaw,head=(objects[n] for n in ("Gun hinge","Deck swivel","Head"+name))
    assert hinge.parent==yaw and head.parent==hinge and ring.parent is None
    markers=sorted((o for o in objects if o.name.startswith("Muzzle.") and o.parent),key=lambda o:o.name)
    assert len(markers)=={"twin-burst":2,"kinetic-cannon":1,"plasma-caster":1,"pulse-repeater":3}[family]
    assert all(o.parent.parent==hinge for o in markers)
    assert head.data.uv_layers.active and len(head.data.polygons)>200
    def spot(obj):
        bpy.context.view_layer.update()
        return obj.matrix_world.translation.copy()
    base=ring.matrix_world.copy()
    rest=spot(markers[0])
    yaw.rotation_mode=hinge.rotation_mode="XYZ"
    yaw.rotation_euler.z+=.63
    hinge.rotation_euler.y+=.44
    assert (spot(markers[0])-rest).length>.025
    assert all((ring.matrix_world@Vector(p)-base@Vector(p)).length<1e-5 for p in ring.bound_box)
    positions=[spot(mark) for mark in markers]
    moving=markers[0].parent
    moving.location.x-=.025
    for mark,rest in zip(markers,positions):
        distance=(spot(mark)-rest).length
        assert (abs(distance-.025)<.0001 if mark.parent==moving else distance<.0001)
    return dict(hinge_and_yaw=True,stationary_collar=True,recoil=True,emitter_count=len(markers),
                moving_parts=len({marker.parent.name for marker in markers}),textured_head_faces=len(head.data.polygons))


for slug in SHIPS:
    for family in ("twin-burst","kinetic-cannon","plasma-caster","pulse-repeater"):
        folder=ASSETS/slug/(Path() if family=="twin-burst" else Path(family))/"studio"
        checked={ext:check(folder,family,ext) for ext in ("blend","glb")}
        (folder/"articulation-checks.json").write_text(json.dumps(checked,indent=2)+"\n",encoding="utf8")
        print("Reopened and moved",slug,family,flush=True)
