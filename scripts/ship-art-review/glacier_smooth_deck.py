"""Repair Glacier's exposed crown lining and refinish the command deck on a separate working model."""
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from hull_surface_study import arch, camera, prior


SHIP = "glacier-tongue"
OUT = arch.ART / "glacier-smooth-r269"
PARENT = arch.read(arch.ROOT / "Docs/Testing/research-battleship-hull-surface-review.json")["ships"][SHIP]
CROWN = "Inhabited crown · pressure galleries"
LAMPS = "Inhabited crown · cabin lights"
DECKS = (CROWN, "Inhabited crown · overlapping instrument deck", "Inhabited crown · survey mounting apron")
SIZE = (1040, 808)
MARKS = [
    ("Forward mast tip", [79.86, 3.51, 197.83], [235, 216]),
    ("Command mast tip", [-357.27, -15.14, 269.54], [815, 576]),
    ("Forward dome pedestal", [30.08, -1.89, 157.71], [317, 304]),
    ("Main dome pedestal", [-87.98, -1.39, 164.09], [468, 420]),
    ("Aft dome pedestal", [-164.10, -8.89, 165.09], [582, 483]),
    ("Inner arch foot", [-235.17, -22.75, 163.31], [684, 552]),
    ("Outer arch foot", [-350.72, -99.02, 163.78], [941, 577]),
]


def model(stage, kind="native"):
    if stage == "before":
        row = PARENT["model"][kind]
        file = arch.ROOT / row["path"]
        if prior.pair.record(file)["sha256"] != row["sha256"]:
            raise ValueError(f"Source Glacier changed: {file}")
        return file
    return OUT / stage / (SHIP + (".blend" if kind == "native" else ".glb"))


def owner_pose():
    # The rotating Glacier uses an orthographic lens. Fit one uniform scale and an orthonormal basis.
    points = np.array([p for _, p, _ in MARKS])
    xy = np.array([p for _, _, p in MARKS])
    xyz, uv = points - points.mean(0), xy - xy.mean(0)
    a, singular, b = np.linalg.svd(np.linalg.lstsq(xyz, uv, rcond=None)[0].T, full_matrices=False)
    right, down = a @ b
    rotation = np.array([right, -down, np.cross(right, -down)])
    scale = singular.mean()
    for _ in range(15):
        projected = (xyz @ rotation[:2].T) * [scale, -scale]
        derivatives = []
        for axis in np.eye(3):
            derivative = np.cross(axis, rotation[:2])
            derivatives.append(((xyz @ derivative.T) * [scale, -scale]).ravel())
        derivatives.append((projected / scale).ravel())
        step = np.linalg.lstsq(np.stack(derivatives, axis=1), (uv - projected).ravel(), rcond=None)[0]
        length = np.linalg.norm(step[:3])
        if length > 1.e-9:
            rotation = rotation @ np.asarray(Matrix.Rotation(length, 3, Vector(step[:3]/length))).T
        scale += step[3]
        if np.linalg.norm(step) < 1.e-7:
            break
    right, up, back = rotation
    shift = np.array(SIZE) / 2 - xy.mean(0)
    focus = points.mean(0) + (right * shift[0] - up * shift[1]) / scale
    fitted = ((points - focus) @ np.array([right, -up]).T) * scale + np.array(SIZE) / 2
    error = np.linalg.norm(fitted - xy, axis=1)
    assert error.max() < 9
    return dict(right=right.tolist(), up=up.tolist(), back=back.tolist(), focus=focus.tolist(), rate=float(scale),
                marks=MARKS, mean_error_px=round(float(error.mean()), 3), max_error_px=round(float(error.max()), 3))


def ramp(lo, hi, value):
    t = float(np.clip((value - lo) / (hi - lo), 0, 1))
    return t*t*(3 - 2*t)


def sink_lining(extended=False):
    crown = arch.tree(CROWN)
    skin = arch.tree(arch.SHELL)
    changes = {}
    for name in (CROWN, LAMPS):
        ob = arch.obj(name)
        inv = ob.matrix_world.inverted()
        moved = []
        for index, (x, y, z) in enumerate(arch.points(ob)):
            if extended:
                # The aft command platform is wider than the forward gallery. Preserve its exposed mast deck.
                aft = 1-ramp(-267,-218,x)
                weight = ramp(-480,-345,x) * ramp(38+aft*51,78+aft*33,abs(y+3))
                # Keep the crown under both arch sockets at its recorded mounting height.
                for cx, cy in ((-235.2,-22.7), (-350.7,-99.0)):
                    weight *= ramp(26,47,np.hypot(x-cx,y-cy))
            else:
                weight = ramp(-320, -226, x) * ramp(38, 75, abs(y + 3))
            if not weight:
                continue
            def roof(tree):
                return tree.ray_cast((x, y, 500), (0, 0, -1))[0]
            host, lining = roof(skin), roof(crown)
            if host is None or (lining is None and not extended):
                continue
            top = max(z,lining.z) if lining is not None else z
            if extended:
                # Long folded faces cross the shoulder between native vertices. Leave room beneath the skin for their spans.
                displacement = weight * max(23., top - host.z + 14.)
            else:
                displacement = weight * max(0., top - host.z + 6.)
            if displacement > .001:
                ob.data.vertices[index].co = inv @ Vector((x, y, z - displacement))
                moved.append(displacement)
        ob.data.update()
        changes[name] = dict(moved_vertices=len(moved), max_sink_m=round(max(moved, default=0), 4))
    bpy.context.view_layer.update()
    return changes


def satin_finish():
    # Keep the existing borders and glazing. These finishes belong only to the three crown deck meshes.
    specs = {
        "crown_shell": ("satin silver", (.53, .59, .65), .52, .37),
        "crown_blue": ("blue enamel", (.10, .16, .235), .41, .37),
        "bow_plate": ("pale alloy", (.60, .65, .69), .50, .36),
        "machined": ("brushed rim", (.29, .34, .39), .65, .34),
        "case": ("graphite lining", (.082, .102, .125), .38, .46),
    }
    palette = {k: prior.material("Glacier command deck · " + label, color, metal, rough)
               for k, (label, color, metal, rough) in specs.items()}
    assignments = {}
    for name in DECKS:
        ob = arch.obj(name)
        changed = {}
        for i, slot in enumerate(ob.data.materials):
            base = slot.name.partition(" · ")[2].split(".")[0] if slot else ""
            if base in palette:
                changed[slot.name] = palette[base].name
                ob.data.materials[i] = palette[base]
        assignments[name] = changed
    return assignments


def fair_port(ob):
    xyz = arch.points(ob)
    rings = xyz[:4060].reshape(140, 29, 3)
    inv = ob.matrix_world.inverted()
    fractions = (.09, .22, .39, .57, .68, .78, .89, .97)
    count = 0
    for index, ring in enumerate(rings):
        x = ring[0,0]
        weight = ramp(-410,-295,x) * (1-ramp(120,245,x))
        if not weight or np.all(np.diff(ring[2:12,1]) > .25):
            continue
        inner, outer = ring[2], ring[11]
        for j, t in enumerate(fractions, start=3):
            target = inner + t*(outer-inner)
            target[2] = inner[2]+(outer[2]-inner[2])*t**1.3
            point = (1-weight)*ring[j] + weight*target
            ob.data.vertices[index*29+j].co = inv @ Vector(point)
        count += 1
    ob.data.update()
    return count


def charts(ob):
    xyz = arch.points(ob)
    rings = xyz[:4060].reshape(140,29,3)
    layer = ob.data.uv_layers.active
    spec = {}
    for side, (first_edge,last_edge) in {"port":(2,10), "starboard":(23,26)}.items():
        cells = []
        for poly in ob.data.polygons:
            ids = list(poly.vertices)
            if len(ids) != 4 or max(ids) >= 4060:
                continue
            station = min(ids)//29
            if not -423 < rings[station,0,0] < 258:
                continue
            edge = min(v%29 for v in ids)
            if not first_edge <= edge <= last_edge:
                continue
            corners = [k*29+j for j in (edge,edge+1) for k in (station,station+1)]
            if set(ids) != set(corners):
                continue
            uv = {vert:tuple(layer.uv[loop].vector) for vert,loop in zip(ids,poly.loop_indices)}
            cells.append(dict(face=poly.index,station=station,edge=edge,material=ob.data.materials[poly.material_index].name,
                              normal_z=float(poly.normal.z),points=xyz[corners].tolist(),uv=[uv[i] for i in corners]))
        stations = [c["station"] for c in cells]
        start, end = min(stations), max(stations)
        assert len(cells) == (end-start+1)*(last_edge-first_edge+1)
        spec[side] = dict(first=start,last=end,edges=[first_edge,last_edge],cells=cells)
    return spec


def shoulder_material(side):
    mat = prior.material("Glacier upper shoulder · "+side+" satin plating", (.5,.54,.6), 1, 1)
    tree = mat.node_tree
    shader = tree.nodes.get("Principled BSDF")
    def texture(key):
        photo = bpy.data.images.load(str(OUT/(side+"-"+key+".png")),check_existing=True)
        if key == "orm":
            photo.colorspace_settings.name = "Non-Color"
        photo.pack()
        node = tree.nodes.new("ShaderNodeTexImage")
        node.image = photo
        node.extension = "EXTEND"
        return node.outputs["Color"]
    tree.links.new(texture("color"),shader.inputs["Base Color"])
    tree.links.new(texture("emission"),shader.inputs["Emission Color"])
    shader.inputs["Emission Strength"].default_value = 1
    channels = tree.nodes.new("ShaderNodeSeparateColor")
    tree.links.new(texture("orm"),channels.inputs["Color"])
    tree.links.new(channels.outputs["Green"],shader.inputs["Roughness"])
    tree.links.new(channels.outputs["Blue"],shader.inputs["Metallic"])
    return mat


def apply_charts(ob):
    meta = arch.read(OUT/"shoulders.json")
    layer = ob.data.uv_layers.active
    rows = {}
    for side, chart in meta.items():
        ob.data.materials.append(shoulder_material(side))
        slot = len(ob.data.materials)-1
        left, top = chart["first"], chart["edges"][0]
        width, height = chart["last"]+1-left, chart["edges"][1]+1-top
        for cell in chart["cells"]:
            poly = ob.data.polygons[cell["face"]]
            assert ob.data.materials[poly.material_index].name == cell["material"]
            poly.material_index = slot
            for index, loop in zip(poly.vertices,poly.loop_indices):
                layer.uv[loop].vector = ((index//29-left)/width, 1-(index%29-top)/height)
        rows[side] = len(chart["cells"])
    return rows


def clean_dorsal():
    old = bpy.data.materials["Glacier · traced dorsal plating"]
    clean = old.copy()
    clean.name = "Glacier upper deck · clean drawn plating"
    shader = next(n for n in clean.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    texture = shader.inputs["Base Color"].links[0].from_node
    assert texture.type == "TEX_IMAGE"
    image = bpy.data.images.load(str(OUT/"dorsal-satin.png"),check_existing=True)
    image.pack()
    texture.image = image
    changed = []
    for ob in bpy.context.scene.objects:
        if ob.type == "MESH" and not ob.hide_render:
            for i,slot in enumerate(ob.data.materials):
                if slot == old:
                    ob.data.materials[i] = clean
                    changed.append(ob.name)
    return sorted(changed)


def prepare():
    arch.load(model("before"))
    shell = arch.obj(arch.SHELL)
    fair_port(shell)
    arch.write(OUT/"shoulders.json",charts(shell))


def build(stage):
    file = model("before")
    arch.load(file)
    bpy.context.preferences.filepaths.save_version = 0
    folder = model(stage).parent
    folder.mkdir(parents=True, exist_ok=True)
    pose = owner_pose()
    arch.write(OUT / "owner-pose.json", pose)
    layout = dict(sink=sink_lining(extended=stage=="final"), finish=satin_finish())
    if stage == "final":
        shell = arch.obj(arch.SHELL)
        layout["faired_port_rings"] = fair_port(shell)
        layout["upper_shoulder_faces"] = apply_charts(shell)
        layout["clean_dorsal_finish"] = clean_dorsal()
    arch.write(folder / "layout.json", layout)
    native, exchange = model(stage), model(stage, "exchange")
    bpy.ops.wm.save_as_mainfile(filepath=str(native), compress=True, relative_remap=True)
    prior.stern.export(SHIP, exchange)
    inputs = [file, Path(__file__), OUT/"owner-top.png", prior.low.art(SHIP, "painting"), prior.low.art(SHIP, "top")]
    if stage == "final":
        inputs += [OUT/"shoulders.json", OUT/"dorsal-satin.png", Path(__file__).with_name("glacier_shoulder_maps.py")]
        inputs += [OUT/f"{side}-{key}.png" for side in ("port","starboard") for key in ("color","orm","emission")]
    prior.low.receipt("smooth-model", [native, exchange], inputs,
                      dict(source_round=266, units="m"), directory=folder, round_number=269)


def shot(scene, key):
    if key in ("owner", "turned"):
        p = arch.read(OUT / "owner-pose.json")
        ref = arch.orthographic(p["right"], p["up"], p["back"], SIZE, np.array(SIZE)/2, p["rate"])
        ref.matrix.translation += Vector(p["focus"])
        ref.apply(scene, (0, 0, *SIZE), 1)
    elif key == "reverse":
        camera(scene, (-190, -5, 162), (.4, -.77, .78), 700, (1020, 628))
    elif key == "plan":
        camera(scene, (-170, 0, 130), (.00001, 0, 1), 480, (760, 970))
    elif key == "painting":
        prior.pair.frame(SHIP, key, scene, 1.05)
    else:
        raise ValueError(key)


def render(stage, keys):
    file = model(stage)
    arch.load(file)
    folder = OUT / stage
    folder.mkdir(parents=True, exist_ok=True)
    scene = bpy.context.scene
    prior.stern.setup_render(scene, 24)
    outputs = []
    for key in keys:
        shot(scene, key)
        bpy.context.view_layer.update()
        lights = {}
        if key == "turned":
            turn = Matrix.Rotation(np.deg2rad(86), 4, "Z")
            for lamp in (o for o in scene.objects if o.type == "LIGHT" and not o.hide_render):
                lights[lamp] = lamp.matrix_world.copy()
                lamp.matrix_world = turn @ lamp.matrix_world
        if key == "owner" and stage == "final":
            w, h = SIZE
            half = scene.camera.data.ortho_scale / 2
            arch.write(folder / "detail-view.json", dict(label="Upper deck finish", crop=[0,0,w,h],
                       focus=arch.read(OUT / "owner-pose.json")["focus"], reference_label="Jake’s marked view",
                       image="media/r269-glacier-tongue-source.png",
                       camera=dict(camera_to_world=[list(r) for r in scene.camera.matrix_world], image_size=[w,h],
                                   frame=[-half,half,-half*h/w,half*h/w])))
        dest = folder / (key + ".png")
        scene.render.filepath = str(dest)
        bpy.ops.render.render(write_still=True)
        for lamp, matrix in lights.items():
            lamp.matrix_world = matrix
        outputs.append(dest)
    prior.low.receipt("views-" + "-".join(keys), outputs, [file, Path(__file__), OUT / "owner-pose.json"],
                      dict(views=keys, samples=24), directory=folder, round_number=269)


if __name__ == "__main__":
    action, stage, *keys = sys.argv[sys.argv.index("--") + 1:]
    if action == "build":
        build(stage)
    elif action == "prepare":
        prepare()
    elif action == "render":
        render(stage, keys or ["owner", "turned", "reverse", "painting"])
