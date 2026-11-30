"""Round 252. Run in Blender with -- build, verify or render."""
from hashlib import sha256
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

sys.path.insert(0, str(Path(__file__).resolve().parent))
import glacier_stern_scale as size
from glacier_stern_scale import arch, stern


ROUND = 252
OUT = arch.ART / "glacier-bow-fitting-r252/glacier-tongue"
FIRST_NATIVE = OUT / "glacier-bow-fitting.blend"
NATIVE = OUT / "glacier-bow-saddle.blend"
EXCHANGE = NATIVE.with_suffix(".glb")
PARENT = arch.read(arch.ROOT / "Docs/Testing/research-battleship-glacier-stern-size.json")
FITTING = "Forward underbody · stepped equipment housing"
PORT_IMAGE = arch.PANEL / "port.png"
VIEWS = {name: arch.View(arch.source_views[name]["camera"]) for name in ("painting", "port", "starboard")}
PRIMARY = {"painting": (218, 706), "port": (266, 585)}
# The old marked columns stay fixed. Neighboring traced edges and starboard are reserved for verification.
OUTLINES = {
    "painting": [(203, 706), (210, 706), (214, 705), (218, 706), (222, 704), (226, 703), (230, 702)],
    "port": [(251, 587), (258, 587), (262, 586), (266, 585), (270, 585), (274, 585)],
    "starboard": [(1441, 585), (1445, 586), (1449, 586), (1453, 586), (1457, 585), (1461, 585)],
}
CROPS = {"painting": ("painting", (140, 604, 294, 730), 4),
         "port": ("port", (182, 484, 344, 610), 4),
         "starboard": ("starboard", (1360, 484, 1522, 610), 4)}

# Port drawing rows define the cast shoulder, recessed joints and narrower lower shoe.
# Each row gives height in the drawing, fore/aft columns, inboard/outboard metres,
# corner cuts in pixels and metres, fraction of the fitted extension, and material below.
ROWS = [
    (514, 228, 310, 44, 79, 6, 5, 0, "steel"),
    (517, 226, 313, 46, 84, 5, 4.5, 0, "plate"),
    (535, 230, 301, 49, 91, 4.5, 4, 0, "steel"),
    (536, 231, 300, 50, 90.3, 4.5, 4, 0, "seal"),
    (537.1, 231, 299.5, 50, 90.4, 4.5, 4, 0, "plate"),
    (557.8, 224, 286.5, 54, 96, 4, 3.5, 0, "plate"),
    (560.8, 221.8, 285, 54, 96.7, 4, 3.4, 0, "steel"),
    (562.4, 223.3, 283.6, 55, 95.7, 4, 3.2, 0, "seal"),
    (562.7, 243.3, 281, 65, 93.7, 2.6, 2, 0, "seal"),
    (564.2, 243.7, 280.5, 65, 94.8, 2.4, 2, 0, "plate"),
    (577.5, 245, 279, 68, 99.3, 2.3, 1.8, .64, "plate"),
    (584.9, 246, 277.7, 69, 100.3, 2.0, 1.8, 1, "steel"),
    (586.2, 247.4, 276.6, 70, 99.3, 1.9, 1.6, 1, "steel"),
]


def collar_rows():
    # Bring the opposite cheek out to its local shell face. Use the actual hull
    # width and the port stand-off; no starboard drawing coordinates enter the fit.
    shell = arch.tree(arch.SHELL)
    rows = []
    for row in ROWS:
        v, fore, aft, inside, outside, *rest = row
        if v <= 564.2:
            eye = VIEWS["port"].eye((fore + aft) / 2, min(v, 560))
            point = eye + VIEWS["port"].direction * ((outside-eye.y) / VIEWS["port"].direction.y)
            ends = [shell.ray_cast(Vector((point.x, sign*400, point.z)), Vector((0, -sign, 0)))[0] for sign in (-1, 1)]
            if any(end is None for end in ends):
                raise ValueError(f"No shoulder bearing at port row {v}")
            stand_off = max(2, min(18, outside - ends[1].y))
            inside = ends[0].y - stand_off + (6 if v >= 562.7 else 0)
        rows.append((v, fore, aft, inside, outside, *rest))
        if v == 564.2:
            # The collar spans the bow. The lower shoe returns to the port side.
            rows.append((570.8, 244.4, 279.8, 48, 97.4, 2.4, 2, .28, "plate"))
    return rows


def loft(rows, drop):
    vertices, uv, faces, surfaces = [], [], [], []
    port = VIEWS["port"]
    for v, fore, aft, inside, outside, dx, dy, weight, _ in rows:
        ring = ((fore+dx, outside), (aft-dx, outside), (aft, outside-dy), (aft, inside+dy),
                (aft-dx, inside), (fore+dx, inside), (fore, inside+dy), (fore, outside-dy))
        for u, lateral in ring:
            origin = port.eye(u, v + drop * weight)
            vertices.append(tuple(origin + port.direction * ((lateral-origin.y) / port.direction.y)))
            # Keep the last texture sample inside the painted metal at the tip.
            uv.append((u / port.width, 1 - min(v, 583.7) / port.height))
    faces.append(tuple(range(8)))
    surfaces.append("case")
    for i, row in enumerate(rows[:-1]):
        for j in range(8):
            a, b = 8*i + j, 8*i + (j+1) % 8
            faces.append((a, a+8, b+8, b))
            surface = row[-1]
            surfaces.append("case" if surface == "plate" and j not in (0, 4) else surface)
    faces.append(tuple(reversed(range(len(vertices)-8, len(vertices)))))
    surfaces.append("case")
    return vertices, faces, uv, surfaces


def bottom(view, x, target, cast):
    for y in range(target + 32, target - 82, -1):
        hit = cast(view.eye(x + .5, y + .5), view.direction)
        if hit:
            return y
    raise ValueError(f"No surface in bow column {x}")


def fit_depth(rows):
    options = []
    for drop in range(17):
        vertices, faces, _, _ = loft(rows, drop)
        tree = BVHTree.FromPolygons(vertices, faces)
        offsets = {name: bottom(VIEWS[name], x, y, lambda eye, direction: tree.ray_cast(eye, direction)[0] is not None) - y
                   for name, (x, y) in PRIMARY.items()}
        options.append(dict(extra_port_px=drop, offsets_px=offsets))
    def error(option):
        values = option["offsets_px"].values()
        return max(map(abs, values)), sum(e*e for e in values), option["extra_port_px"]
    return min(options, key=error), options


def add_fitting(rows, drop):
    vertices, faces, uv, surfaces = loft(rows, drop)
    mesh = bpy.data.meshes.new("Stepped bow housing and chamfered shoe")
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    item = bpy.data.objects.new(FITTING, mesh)
    arch.obj(arch.SHELL).users_collection[0].objects.link(item)
    plate = bpy.data.materials.new("Glacier bow · equipment plate from port drawing")
    plate.use_nodes = True
    shader = plate.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Metallic"].default_value = .44
    shader.inputs["Roughness"].default_value = .55
    paint = plate.node_tree.nodes.new("ShaderNodeTexImage")
    paint.image = bpy.data.images.load(str(PORT_IMAGE), check_existing=True)
    if not paint.image.packed_file:
        paint.image.pack()
    plate.node_tree.links.new(paint.outputs["Color"], shader.inputs["Base Color"])
    mats = {"plate": plate, "case": bpy.data.materials["glacier-tongue · case"],
            "steel": bpy.data.materials["glacier-tongue · machined"], "seal": bpy.data.materials["Glacier stern · graphite gasket"]}
    for mat in mats.values():
        mesh.materials.append(mat)
    indices = {key: idx for idx, key in enumerate(mats)}
    mapped = mesh.uv_layers.new(name="Port equipment plate")
    for polygon, surface in zip(mesh.polygons, surfaces, strict=True):
        polygon.material_index = indices[surface]
        for loop in polygon.loop_indices:
            mapped.data[loop].uv = uv[mesh.loops[loop].vertex_index]
    bpy.context.view_layer.update()


def checked_parent():
    for name in ("native", "exchange"):
        record = PARENT[name]
        if sha256((arch.ROOT / record["path"]).read_bytes()).hexdigest() != record["sha256"]:
            raise ValueError("The selected stern model changed: " + name)


def build(wrap=True):
    checked_parent()
    native = NATIVE if wrap else FIRST_NATIVE
    exchange = native.with_suffix(".glb")
    if native.exists() or exchange.exists():
        raise FileExistsError("The local bow trial already exists")
    OUT.mkdir(parents=True, exist_ok=True)
    arch.load(size.NATIVE)
    rows = collar_rows() if wrap else ROWS
    selected, options = fit_depth(rows)
    add_fitting(rows, selected["extra_port_px"])
    arch.export(exchange)
    bpy.ops.wm.save_as_mainfile(filepath=str(native), compress=True)
    stern.record("bow-saddle" if wrap else "bow-fitting", [native, exchange], [size.NATIVE, stern.ORIGINAL, PORT_IMAGE],
                 dict(selected=selected, fitting=FITTING, finish="Packed port drawing on the two broad plates",
                      method="Minimize the larger absolute error at the painting and port marks", full_width_collar=wrap),
                 directory=OUT, round_number=ROUND)
    arch.write(OUT / ("saddle-depth-fit.json" if wrap else "depth-fit.json"), dict(selected=selected, options=options, rows=rows))
    print("Bow depth fit", selected, flush=True)


def render(wrap=True):
    arch.VIEWS["starboard"] = VIEWS["starboard"]
    if not (OUT / "approved-renders.ledger-record.json").is_file():
        stern.render((("approved", size.NATIVE),), directory=OUT, round_number=ROUND, crops=CROPS)
    views = dict(CROPS, whole=("painting", (-64, -64, 1088, 1088), 1))
    models = (("saddle", NATIVE),) if wrap else (("trial", FIRST_NATIVE),)
    stern.render(models, directory=OUT, round_number=ROUND, crops=views)


if __name__ == "__main__":
    mode = sys.argv[sys.argv.index("--") + 1]
    if mode in ("build", "build-first"):
        build(wrap=mode == "build")
    elif mode in ("render", "render-first"):
        render(wrap=mode == "render")
    elif mode == "verify":
        from glacier_bow_verify import verify
        verify()
    else:
        raise ValueError(mode)
