"""Build, render and register the local working bridge and survey instruments."""
from pathlib import Path
import sys

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import stern_outlet_study as stern
from paired_hull_mesh import Part, finish, strip


arch, low, pair = stern.arch, stern.low, stern.pair
OUT = arch.ART / "dorsal-instruments-r265"
BASE = arch.read(arch.ROOT / "Docs/Testing/research-battleship-stern-outlets.json")["ships"]
REGIONS = {
    "delta-tree": ((815, 88, 1138, 306), (-104, -5.1, 197), "Command terraces"),
    "glacier-tongue": ((766, 126, 1110, 244), (-83, 0, 174), "Survey domes"),
}
PLANS = {"delta-tree":(817,176,1145,478), "glacier-tongue":(760,195,1130,407)}


def parent(ship, kind):
    row = BASE[ship]["model"][kind]
    file = arch.ROOT / row["path"]
    if pair.record(file)["sha256"] != row["sha256"]:
        raise ValueError("Reviewed model changed: " + str(file))
    return file


def folder(ship, variant):
    return OUT / ship if variant == "final" else OUT / "trials" / ship / variant


def model(ship, kind, variant="final"):
    return folder(ship, variant) / (ship + (".blend" if kind == "native" else ".glb"))


def port_view(ship):
    return low.station_view() if ship == "delta-tree" else arch.VIEWS["port"]


def material(name, color, metal, rough, texture=None, emission=0):
    mat = bpy.data.materials.new(name)
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Metallic"].default_value = metal
    shader.inputs["Roughness"].default_value = rough
    if texture:
        image = bpy.data.images.load(str(OUT / (texture + ".png")), check_existing=True)
        if not image.packed_file:
            image.pack()
        node = mat.node_tree.nodes.new("ShaderNodeTexImage")
        node.image = image
        mat.node_tree.links.new(node.outputs["Color"], shader.inputs["Base Color"])
    if emission:
        shader.inputs["Emission Color"].default_value = (*color, 1)
        shader.inputs["Emission Strength"].default_value = emission
    return mat


def build(ship, variant):
    import delta_command_terraces as delta
    import glacier_survey_domes as glacier
    source = parent(ship, "native")
    arch.load(source)
    bpy.context.preferences.filepaths.save_version = 0
    directory = folder(ship, variant)
    directory.mkdir(parents=True, exist_ok=True)
    previous = {o.name for o in bpy.context.scene.objects if o.type == "MESH"}
    design = delta if ship == "delta-tree" else glacier
    chosen = arch.read(OUT / "selection.json")[ship] if variant == "final" else variant
    layout = design.construct(chosen)
    ceramic=OUT/"ceramic-choice.json"
    if ship=="glacier-tongue" and variant=="final" and ceramic.is_file():
        gain=arch.read(ceramic)["gain"]
        glacier.ceramic_gain(gain)
        layout["ceramic_gain"]=gain
    layout.update(variant=chosen, additions=sorted({o.name for o in bpy.context.scene.objects if o.type == "MESH"} - previous))
    arch.write(directory / "layout.json", layout)
    file = model(ship, "native", variant)
    bpy.ops.wm.save_as_mainfile(filepath=str(file), compress=True, relative_remap=True)
    outputs = [file]
    if variant == "final":
        other = model(ship, "exchange")
        stern.export(ship, other)
        outputs.append(other)
    inputs = [source, Path(__file__), Path(design.__file__), OUT / "art-marks.json",
              *[low.art(ship, v) for v in ("painting", "top", "port")], *sorted(OUT.glob(ship.split("-")[0] + "-*.png"))]
    if ship=="glacier-tongue" and chosen.endswith("-plated"):
        inputs.append(Path(__file__).with_name("glacier_instrument_deck.py"))
    if chosen=="registered-plated":
        inputs.append(OUT/"cap-projections.json")
    if "ceramic_gain" in layout:
        inputs.extend((ceramic,OUT/"ceramic-trials"/f'{layout["ceramic_gain"]:.2f}'/"ceramic.png"))
    if variant == "final":
        inputs.append(OUT / "selection.json")
    low.receipt("models", outputs, inputs, dict(variant=chosen, units="m"), directory=directory, round_number=265)
    print("Built", ship, chosen, len(layout["additions"]), flush=True)


def detail(ship, scene):
    rect, focus, name = REGIONS[ship]
    port_view(ship).apply(scene, rect, 3.5)
    bpy.context.view_layer.update()
    cam = scene.camera
    w, h = scene.render.resolution_x, scene.render.resolution_y
    half = cam.data.ortho_scale / 2
    return dict(label=name, crop=[0, 0, w, h], focus=list(focus), image=f"media/r265-{ship}-source.webp",
                source_view="port", source_crop=list(rect), camera=dict(camera_to_world=[list(r) for r in cam.matrix_world],
                image_size=[w, h], frame=[-half, half, -half*h/w, half*h/w]))


def render(ship, variant, keys):
    before = variant == "before"
    directory = folder(ship, "final" if before else variant)
    directory.mkdir(parents=True, exist_ok=True)
    file = parent(ship, "native") if before else model(ship, "native", variant)
    arch.load(file)
    scene = bpy.context.scene
    stern.setup_render(scene, 24 if variant in ("before", "final") else 12)
    outputs = []
    for key in keys:
        if key == "detail":
            camera = detail(ship, scene)
            if variant == "final":
                arch.write(directory / "detail-view.json", camera)
        elif key=="plan-detail":
            rect=PLANS[ship]
            if ship=="delta-tree":
                crop=low.delta.fit.camera_pixels("overhead",np.reshape(rect,(2,2))).flatten()
                arch.View(low.delta.fit.CAMS["overhead"]).apply(scene,crop,2.7*3504/1440)
            else:
                arch.VIEWS["top"].apply(scene,rect,2.7)
        else:
            pair.frame(ship, key, scene, 1.05 if key in ("painting", "quarter") else .82)
        name = ("before-" if before else "after-" if variant == "final" else "") + key + ".png"
        dest = directory / name
        scene.render.filepath = str(dest)
        bpy.ops.render.render(write_still=True)
        outputs.append(dest)
    low.receipt(variant+"-views", outputs, [file, Path(__file__)], dict(views=keys, samples=scene.cycles.samples),
                directory=directory, round_number=265)


def ceramic_trials(variant,requested):
    from glacier_survey_domes import ceramic_gain
    ship="glacier-tongue"
    src=model(ship,"native",variant)
    arch.load(src)
    main=arch.read(folder(ship,variant)/"layout.json")["domes"][0]
    crops={"port":(878,128,1041,219),"painting":(505,279,624,345),"top":(881,218,1043,377)}
    center=main["center_m"]
    patches={}
    for k in crops:
        v=arch.VIEWS[k]
        p=v.project((*center,main["apex_z_m"]))
        b=v.project((*center,main["equator_z_m"]))
        if k=="top":
            patches[k]=[p[0],p[1],32,30]
        else:
            f=.49 if k=="painting" else .46
            patches[k]=[p[0]*(1-f)+b[0]*f,p[1]*(1-f)+b[1]*f,19 if k=="painting" else 27,6]
    arch.write(OUT/"ceramic-trials/patches.json",patches)
    scene=bpy.context.scene
    stern.setup_render(scene,24)
    gains=[float(x) for x in requested] if requested else [float(p.parent.name) for p in sorted((OUT/"ceramic-trials").glob("*/ceramic.png"))]
    for gain in gains:
        directory=OUT/"ceramic-trials"/f"{gain:.2f}"
        ceramic_gain(gain)
        outputs=[]
        for k,crop in crops.items():
            arch.VIEWS[k].apply(scene,crop,2.8)
            path=directory/(k+".png")
            scene.render.filepath=str(path)
            bpy.ops.render.render(write_still=True)
            outputs.append(path)
        low.receipt("ceramic",outputs,[src,Path(__file__),directory/"ceramic.png"],
                    dict(gain=gain,samples=24),directory=directory,round_number=265)


if __name__ == "__main__":
    action, ship, variant, *keys = sys.argv[sys.argv.index("--") + 1:]
    if action == "build":
        build(ship, variant)
    elif action=="ceramic":
        ceramic_trials(variant,keys)
    else:
        render(ship, variant, keys)
