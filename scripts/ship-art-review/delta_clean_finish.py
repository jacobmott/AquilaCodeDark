"""Refinish Delta 267 and render comparison views in its original lighting rig."""
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Matrix
from math import radians

sys.path.insert(0, str(Path(__file__).resolve().parent))
import delta_courtyard_review as courtyard
from hull_surface_study import arch, camera, prior, shot as hull_shot


SHIP = "delta-tree"
OUT = arch.ART / "delta-clean-finish-r270"
PARENT = arch.read(arch.ROOT / "Docs/Testing/research-battleship-delta-courtyard-cleanup.json")
VIEWS = ("painting", "close", "turned", "starboard", "engines", "underside", "top")
FOCUS = (175, 106, 92)


def model(stage, kind="native"):
    if stage == "before":
        record = PARENT["model"][kind]
        file = arch.ROOT / record["path"]
        if prior.pair.record(file) != record:
            raise ValueError(f"Delta 267 differs from its recorded {kind} file")
        return file
    if stage != "final":
        raise ValueError(stage)
    return OUT / stage / (SHIP + (".blend" if kind == "native" else ".glb"))


def fit_finish(mat, name):
    tree = mat.node_tree
    shader = next(n for n in tree.nodes if n.type == "BSDF_PRINCIPLED")
    color = shader.inputs["Base Color"].links[0].from_node
    if color.type != "TEX_IMAGE" or shader.inputs["Emission Strength"].default_value:
        raise ValueError(f"Expected painted, unlit metal on {mat.name}")
    used = []

    def assign(node, suffix):
        file = OUT / "maps" / f"{name}-{suffix}.png"
        image = bpy.data.images.load(str(file), check_existing=True)
        image.colorspace_settings.name = "sRGB" if suffix == "color" else "Non-Color"
        if not image.packed_file:
            image.pack()
        node.image = image
        used.append(file)

    def sampler(y):
        node = tree.nodes.new("ShaderNodeTexImage")
        node.location = (color.location.x, y)
        node.extension = color.extension
        for link in color.inputs["Vector"].links:
            tree.links.new(link.from_socket, node.inputs["Vector"])
        return node

    assign(color, "color")
    rough = shader.inputs["Roughness"]
    if rough.is_linked:
        separate = rough.links[0].from_node
        orm = separate.inputs[0].links[0].from_node
    else:
        orm = sampler(color.location.y - 300)
        separate = tree.nodes.new("ShaderNodeSeparateColor")
        separate.location = (orm.location.x+265, orm.location.y)
        tree.links.new(orm.outputs["Color"], separate.inputs["Color"])
        tree.links.new(separate.outputs["Green"], rough)
        tree.links.new(separate.outputs["Blue"], shader.inputs["Metallic"])
    assign(orm, "orm")
    normal = shader.inputs["Normal"]
    if normal.is_linked:
        bump = normal.links[0].from_node
        data = bump.inputs["Color"].links[0].from_node
    else:
        data = sampler(color.location.y - 600)
        bump = tree.nodes.new("ShaderNodeNormalMap")
        bump.location = (data.location.x+265, data.location.y)
        tree.links.new(data.outputs["Color"], bump.inputs["Color"])
        tree.links.new(bump.outputs["Normal"], normal)
    assign(data, "normal")
    bump.inputs["Strength"].default_value = .54
    return used


def build():
    source = model("before")
    arch.load(source)
    bpy.context.preferences.filepaths.save_version = 0
    material_file = OUT / "maps/assignments.json"
    config = arch.read(material_file)
    mapping = config["materials"]
    inputs = {source, Path(__file__), material_file}
    surfaces = {}
    for name, key in mapping.items():
        mat = bpy.data.materials[name]
        inputs.update(fit_finish(mat, key))
        surfaces[name] = sorted(o.name for o in bpy.context.scene.objects if o.type == "MESH"
                                and not o.hide_render and any(slot.material == mat for slot in o.material_slots))
        if not surfaces[name]:
            raise ValueError(f"Unused finish: {name}")
    old = bpy.data.materials["Delta · warm alloy deck plates"]
    cover = old.copy()
    cover.name = "Delta · satin station covers"
    inputs.update(fit_finish(cover, config["station_finish"]))
    tree = cover.node_tree
    uv_source = tree.nodes.new("ShaderNodeUVMap")
    uv_source.uv_map = "Station covers"
    for node in tree.nodes:
        if node.type == "TEX_IMAGE":
            tree.links.new(uv_source.outputs["UV"], node.inputs["Vector"])
    stations = []
    for side in ("Port", "Starboard"):
        for index in range(1,7):
            ob = arch.obj(f"{side} station {index}")
            mesh = ob.data
            slot = next(i for i, mat in enumerate(mesh.materials) if mat == old)
            footprint = {v for face in mesh.polygons if face.material_index == slot for v in face.vertices}
            xyz = arch.points(ob)
            roof = xyz[sorted(footprint),:2]
            center, span = (roof.max(0)+roof.min(0))*.5, np.ptp(roof,axis=0)
            if not np.all((span>25) & (span<80)):
                raise ValueError((ob.name, span))
            source_layer = mesh.uv_layers.active.name
            layer = mesh.uv_layers.new(name=uv_source.uv_map, do_init=True)
            uv = ((xyz[:,:2]-center) / span * .92 + .5).astype(np.float32)
            indices = np.array([loop.vertex_index for loop in mesh.loops])
            layer.data.foreach_set("uv", uv[indices].ravel())
            mesh.uv_layers.active = mesh.uv_layers[source_layer]
            mesh.uv_layers[source_layer].active_render = True
            mesh.materials[slot] = cover
            stations.append(ob.name)
    insets = ["Port station 1 · amber rim insets", "Port station 1 · framed roof insets"]
    # These small stampings never had UVs. Solid metal preserves their original triangulation.
    inset_finishes = {}
    for old_name, new_name, srgb, roughness, metallic in (
        ("delta-tree · machined", "Delta · machined inset steel", (111,113,113), .36, .67),
        ("delta-tree · bronze_drive", "Delta · satin inset bronze", (159,132,93), .35, .73)):
        plain = bpy.data.materials.new(new_name)
        plain.use_nodes = True
        shader = plain.node_tree.nodes.get("Principled BSDF")
        linear = [((v/255+.055)/1.055)**2.4 for v in srgb]+[1.]
        shader.inputs["Base Color"].default_value = plain.diffuse_color = linear
        shader.inputs["Roughness"].default_value = roughness
        shader.inputs["Metallic"].default_value = metallic
        inset_finishes[new_name] = dict(parent=old_name, color=linear, roughness=roughness, metallic=metallic)
    for name in insets:
        ob = arch.obj(name)
        if len(ob.data.uv_layers):
            raise ValueError(f"An existing UV map needs review on {name}")
        for i, original in enumerate(ob.data.materials):
            for new_name, values in inset_finishes.items():
                if original.name == values["parent"]:
                    ob.data.materials[i] = bpy.data.materials[new_name]
    native, glb = model("final"), model("final", "exchange")
    native.parent.mkdir(parents=True, exist_ok=True)
    layout = native.parent / "layout.json"
    arch.write(layout, dict(materials=mapping, objects=surfaces, mesh_count=len(set().union(*map(set, surfaces.values()))),
                           station_material=cover.name, station_covers=stations, station_uv=uv_source.uv_map,
                           inset_parts=insets, inset_finishes=inset_finishes))
    bpy.ops.wm.save_as_mainfile(filepath=str(native), compress=True, relative_remap=True)
    prior.stern.export(SHIP, glb)
    prior.low.receipt("clean-model", [native,glb,layout], sorted(inputs),
                      dict(source_round=267, units="m", materials=len(mapping)), directory=native.parent, round_number=270)


def render(stage, keys):
    source = model(stage)
    arch.load(source)
    folder = OUT / stage
    folder.mkdir(parents=True, exist_ok=True)
    scene = bpy.context.scene
    prior.stern.setup_render(scene, 28)
    outputs = []
    for key in keys:
        if key in ("close", "turned"):
            camera(scene, FOCUS, (.41, .85, .54), 295, (1100, 610))
        elif key == "starboard":
            courtyard.shot(scene, "owner", arch.read(courtyard.OUT / "owner-view.json"))
        elif key == "engines":
            camera(scene, (-416, 0, 85), (-.93, -.60, .51), 580, (1100, 700))
        elif key == "underside":
            hull_shot(SHIP, "rake", scene)
        elif key in ("painting", "top"):
            prior.pair.frame(SHIP, key, scene, 1.05)
        else:
            raise ValueError(key)
        bpy.context.view_layer.update()
        lights = {}
        if key == "turned":
            turn = Matrix.Rotation(radians(86), 4, "Z")
            for light in (o for o in scene.objects if o.type == "LIGHT" and not o.hide_render):
                lights[light] = light.matrix_world.copy()
                light.matrix_world = turn @ light.matrix_world
        if key == "close" and stage == "final":
            cam = scene.camera
            w, h = scene.render.resolution_x, scene.render.resolution_y
            half = cam.data.ortho_scale / 2
            arch.write(folder / "detail-view.json", dict(label="Foredeck finish", reference_label="Earlier Delta",
                       image="media/r270-delta-tree-source.webp", crop=[0, 0, w, h], focus=FOCUS,
                       camera=dict(camera_to_world=[list(row) for row in cam.matrix_world], image_size=[w, h],
                                   frame=[-half, half, -half*h/w, half*h/w])))
        dest = folder / (key + ".png")
        scene.render.filepath = str(dest)
        bpy.ops.render.render(write_still=True)
        for light, transform in lights.items():
            light.matrix_world = transform
        outputs.append(dest)
    prior.low.receipt("views-" + "-".join(keys), outputs, [source, Path(__file__)],
                      dict(views=keys, samples=28), directory=folder, round_number=270)


if __name__ == "__main__":
    action, stage, *keys = sys.argv[sys.argv.index("--")+1:]
    if action == "render":
        render(stage, keys or VIEWS)
    elif action == "build" and stage == "final":
        build()
