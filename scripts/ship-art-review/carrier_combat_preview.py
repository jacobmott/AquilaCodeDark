"""Fit exported game meshes to the two carrier scenes. Run in Blender with -- Delta or -- Glacier."""
import json
import math
from pathlib import Path
import sys

import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

sys.path.insert(0, str(Path(__file__).resolve().parent))
from carrier_combat_seats import PLAN, ROOT, SOURCES, surface_tree
from hull_surface_study import camera, prior, shot

ART = ROOT / "Assets/ShipConcepts/carrier-combat-r311"
MODELS = ("SM_BurstTurret", "SM_KineticCannon", "SM_PlasmaCaster", "SM_PulseRepeater")


def materials(cannon):
    palette = [(.27, .35, .44), (.075, .09, .10), (.50, .48, .44),
               (1., .33, .065) if cannon else (.09, .66, .88), (.13, .15, .17)]
    result = []
    for label, rgb in zip(("Plating", "Bearing", "Trim", "Lamp", "Chip"), palette):
        mat = bpy.data.materials.new("Carrier gun · " + label)
        mat.use_nodes = True
        shader = mat.node_tree.nodes.get("Principled BSDF")
        shader.inputs["Base Color"].default_value = (*rgb, 1)
        shader.inputs["Metallic"].default_value = .68 if label != "Lamp" else .27
        shader.inputs["Roughness"].default_value = .33
        if label == "Lamp":
            shader.inputs["Emission Color"].default_value = (*rgb, 1)
            shader.inputs["Emission Strength"].default_value = .55
        result.append(mat)
    return result


def pose(seat, length):
    surface = seat["surface"]
    forward, up = Vector(surface["forward"]), Vector(surface["normal"])
    right = up.cross(forward)
    axes = Matrix((forward, right, up)).transposed().to_4x4()
    units = length / 1360
    scale = .4 * units * 100
    center = Vector((*seat["xy"], surface["z"]))
    axes.translation = center + forward * (.09 * scale) + up * (.08 * scale - .85 * units)
    return axes @ Matrix.Scale(scale, 4)


def inspect(ship):
    run = ROOT / ".runtime/carrier-guns-r311"
    if not (run / (MODELS[0] + ".fbx")).is_file():
        run = ROOT / ".runtime/native-carrier-prep"
    plan = json.loads(PLAN.read_bytes())["ships"][ship]
    slug = plan["model"]
    sources = json.loads(SOURCES.read_bytes())
    source = sources["model" if ship == "Delta" else "glacier"]
    hull, _, _, length = surface_tree(source)
    scene = bpy.context.scene
    folder = ART / slug
    folder.mkdir(parents=True, exist_ok=True)
    installed = {6: 0, 26: 0} if ship == "Delta" else {14: 1}
    fitted, solids, contacts = [], {}, []
    for model, name in enumerate(MODELS):
        bpy.ops.import_scene.fbx(filepath=str(run / (name + ".fbx")))
        obj = next(o for o in bpy.context.selected_objects if o.type == "MESH")
        mesh = obj.data.copy()
        mesh.transform(obj.matrix_world)
        bpy.data.objects.remove(obj, do_unlink=True)
        mesh.calc_loop_triangles()
        triangles = [tuple(t.vertices) for t in mesh.loop_triangles]
        vertices = [v.co.copy() for v in mesh.vertices]
        # The lowest five centimetres of the unscaled game mesh form its mounting flange.
        upper = [max(vertices[i].z for i in tri) > -.029 for tri in triangles]
        for i, mat in enumerate(materials(model == 1)):
            mesh.materials[i] = mat
        for index, seat in enumerate(plan["seats"][:30]):
            transform = pose(seat, length)
            points = [transform @ p for p in vertices]
            tree = BVHTree.FromPolygons(points, triangles, all_triangles=True)
            pairs = tree.overlap(hull)
            if any(upper[face] for face, _ in pairs) or not pairs:
                contacts.append((seat["name"], name, len(pairs), sum(upper[face] for face, _ in pairs)))
            solids[index, model] = tree
            if installed.get(index) == model:
                part = bpy.data.objects.new(f"{ship} {seat['name']} {name[3:]}", mesh)
                scene.collection.objects.link(part)
                part.matrix_world = transform
                fitted.append(part)
    collisions = []
    for i in range(30):
        for j in range(i):
            for a in range(len(MODELS)):
                for b in range(len(MODELS)):
                    if solids[i, a].overlap(solids[j, b]):
                        collisions.append([i + 1, a, j + 1, b])
    checks = dict(hull=source["exchange"]["sha256"], meshes=4, seats=30, hull_pairs=120,
                  neighbor_combinations=math.comb(30, 2) * 16, body_or_contact_failures=contacts,
                  neighbor_overlaps=collisions, visible=[o.name for o in fitted])
    (folder / "intersections.json").write_text(json.dumps(checks, indent=2), encoding="utf-8")
    if contacts or collisions:
        raise ValueError(f"{ship} geometry: {contacts}, neighbors: {collisions[:12]}")

    bpy.ops.object.select_all(action="DESELECT")
    for part in fitted:
        part.select_set(True)
    bpy.ops.export_scene.gltf(filepath=str(folder / "fittings.glb"), use_selection=True, export_format="GLB",
                              export_cameras=False, export_lights=False, export_animations=False)

    prior.stern.setup_render(scene, 20)
    seat = plan["seats"][next(iter(installed))]
    surf = seat["surface"]
    focus = Vector((*seat["xy"], surf["z"])) + Vector(surf["forward"]) * 7 + Vector(surf["normal"]) * 4
    sign = 1 if ship == "Delta" else -1
    for view in ("gallery", "bare", "mounted", "reverse"):
        for part in fitted:
            part.hide_render = view == "bare"
        if view == "gallery":
            shot(slug, "painting", scene)
            bpy.ops.wm.save_as_mainfile(filepath=str(folder / (slug + ".blend")), copy=True)
        else:
            eye = (.48, sign, .61) if view != "reverse" else (-.48, -sign, .52)
            camera(scene, focus, eye, 100, (1000, 600))
        bpy.context.view_layer.update()
        if view == "bare":
            cam = scene.camera
            detail = dict(label="Mounted gun", reference_label="Empty deck", image=f"media/r311-{slug}-bare.webp",
                          crop=[0, 0, 1000, 600], focus=list(focus),
                          camera=dict(camera_to_world=[list(row) for row in cam.matrix_world],
                                      image_size=[1000, 600], frame=[-50, 50, -30, 30]))
            (folder / "detail.json").write_text(json.dumps(detail, indent=2), encoding="utf-8")
        scene.render.filepath = str(folder / (view + ".png"))
        bpy.ops.render.render(write_still=True)
    views = [folder / (name + ".png") for name in ("gallery", "bare", "mounted", "reverse")]
    prior.low.receipt("mounted-gun-review", outputs=[folder / (slug + ".blend"), folder / "fittings.glb", *views],
                      inputs=[ROOT / source["native"]["path"], PLAN, *[run / (n + ".fbx") for n in MODELS]],
                      settings=dict(ship=ship, seats=30), directory=folder, round_number=311)


if __name__ == "__main__":
    inspect(sys.argv[sys.argv.index("--") + 1])
