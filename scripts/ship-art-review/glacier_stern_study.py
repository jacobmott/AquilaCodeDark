"""Glacier 246. Run in Blender with -- build, verify or render."""
from datetime import datetime, timezone
from hashlib import sha256
from pathlib import Path
import math
import os
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
import glacier_arch_study as arch


OUT = arch.ART / "glacier-stern-r246/glacier-tongue"
BASE = arch.OUT / "glacier-arch-only.blend"
NATIVE = OUT / "glacier-stern.blend"
EXCHANGE = NATIVE.with_suffix(".glb")
DRAWING = arch.PANEL / "stern.png"
REFERENCE = arch.DRAWN["stern"]
ORIGINAL = arch.ART / "sunburst-r144/41-glacier-tongue.png"
# Drawn guide centers and casing radii in pixels. World +Y projects left from astern.
GUIDES = {
    "1.1": (987, 296, 46), "1.2": (731, 296, 46),
    "2.1": (1043, 413, 84), "2.2": (860, 413, 97), "2.3": (675, 413, 84),
    "3.1": (970, 531, 51), "3.2": (749, 531, 51),
}
COUNT = 192
CAMERA_RATE = 1.62
REFERENCE_RADIUS = REFERENCE["manual"]["guide_radius_px"] / CAMERA_RATE
BASE_RADIUS = REFERENCE["blend"]["guide_radius_px"] / CAMERA_RATE
SOURCE_RIM = 629.6
# Knots picked from the round 242 center scan, in radius fractions and meters
# toward the viewer. Translate the crest to each existing outlet's end plane.
PROFILE = (
    (1.00, 603.6), (.965, 605.1), (.95, 606.2), (.925, 618.7),
    (.90, 622.5), (.875, 625.2), (.85, 627.9), (.825, SOURCE_RIM),
    (.805, 629.3), (.775, 625.8), (.725, 617.3), (.675, 607.2),
    (.64, 604.7), (.587, 603.6), (.573, 604.1), (.558, 619.0),
    (.548, 621.3), (.522, 621.6), (.51, 620.0), (.484, 600.8),
    (.468, 599.9), (.403, 599.5), (.393, 600.1), (.380, 618.7),
    (.367, 620.6), (.345, 620.3), (.336, 619.1), (.314, 598.8),
    (.298, 598.3), (.23, 598.3), (.218, 599.8), (.203, 609.4),
    (.18, 610.9), (.158, 609.9), (.112, 609.7), (.078, 611.1),
    (.05, 614.2), (.025, 617.8),
)
SAMPLES = tuple(row["radius_fraction"] for row in REFERENCE["manual"]["rings"])
# Additional samples between authored knots, measured on the registered Tripo
# depth image with the same 144 rounded pixel positions as the old review.
CHECK_DEPTHS = {.075: 611.22, .10: 609.90, .275: 598.25, .425: 599.39, .60: 603.73, .75: 621.19}


def record(label, outputs, inputs, settings, *, directory=OUT, round_number=246):
    job = dict(id=f"aquila-{round_number}-{label}-{sha256(outputs[0].read_bytes()).hexdigest()[:12]}",
               provider="blender", model=bpy.app.version_string, status="succeeded", prompt=None,
               created_at=datetime.now(timezone.utc).isoformat(), settings=dict(settings, local=True, credits=0),
               inputs=[dict(path=Path(os.path.relpath(p, directory)).as_posix()) for p in inputs],
               outputs=[p.name for p in outputs])
    arch.write(directory / f"{label}.ledger-record.json",
               dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[job]))


def material(name, color, metallic, roughness, image=None, glow=0):
    m = bpy.data.materials.new("Glacier stern · " + name)
    m.diffuse_color = (*color, 1)
    m.use_nodes = True
    shader = m.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Roughness"].default_value = roughness
    if image:
        texture = m.node_tree.nodes.new("ShaderNodeTexImage")
        texture.image = image
        m.node_tree.links.new(texture.outputs["Color"], shader.inputs["Base Color"])
        if glow:
            m.node_tree.links.new(texture.outputs["Color"], shader.inputs["Emission Color"])
            shader.inputs["Emission Strength"].default_value = glow
    return m


def materials():
    image = bpy.data.images.load(str(DRAWING), check_existing=True)
    if not image.packed_file:
        image.pack()
    return {
        "case": material("blue steel shell", (.095, .13, .163), .62, .38),
        "gasket": material("graphite gasket", (.033, .045, .051), .28, .52),
        "bead": material("machined titanium edge", (.29, .30, .30), .76, .32),
        "rim": material("drawn steel rim", (.32, .34, .36), .43, .42, image),
        "dish": material("drawn radial vanes", (.36, .23, .10), .30, .41, image, .42),
        "ridge": material("burnished retaining rings", (.43, .26, .10), .50, .32, image, .26),
        "hub": material("warm recessed hub", (.8, .45, .16), .16, .35, image, 2.25),
    }


def analyze_seats():
    seats = {}
    for key in GUIDES:
        item = arch.obj("Aft housing " + key)
        xyz = arch.points(item)
        if len(xyz) != 16 * 24 or len(item.data.polygons) != 362:
            raise ValueError(f"Unexpected parent outlet topology: {item.name}")
        widest, join = xyz[72:96], xyz[144:168]
        cy, cz = ((widest.min(0) + widest.max(0)) / 2)[1:]
        ry, rz = np.ptp(widest, axis=0)[1:] / 2
        seats[key] = dict(cy=cy, cz=cz, ry=ry, rz=rz, rim=-float(xyz[:, 0].min()), join=-float(join[0, 0]))
    for key, data in seats.items():
        data["old_radius"] = BASE_RADIUS * data["ry"] / seats["2.2"]["ry"]
        data["radius"] = BASE_RADIUS * GUIDES[key][2] / GUIDES["2.2"][2]
    return seats


def cut_detail(q, theta):
    # Four thin ties cross the two grooves. Smaller swept flutes catch the
    # light between ties, including when every surface has one gray material.
    tie = max(0., math.cos(4 * theta)) ** 90
    wall = np.interp(q, [.215, .265, .35, .45, .55, .65, .70, .75], [0, 10, 0, 13, 0, 10, 5, 0])
    if not .215 < q < .75:
        wall = 0
    flute = (.5 + .5 * math.cos(32 * theta + 4 * q)) ** 3
    flute_depth = np.interp(q, [.20, .27, .35, .45, .55, .625, .71], [0, 1.75, 0, 2.1, 0, 1.8, 0])
    seam = max(0., math.cos(12 * theta)) ** 21
    joint = np.interp(q, [.70, .78, .825, .90, .966], [0, .8, 1.25, .8, 0])
    return wall * tie + flute * flute_depth - seam * joint


def fit_outlet(key, seat, palette):
    item = arch.obj("Aft housing " + key)
    mesh = item.data
    mat = {}
    for label, entry in palette.items():
        mat[label] = len(mesh.materials)
        mesh.materials.append(entry)
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bm.verts.ensure_lookup_table()
    # Ring six is the last inboard casing ring. Keep the mounting cap and all
    # original faces from it to that ring, including their UVs and finishes.
    last = list(bm.verts[144:168])
    bmesh.ops.delete(bm, geom=list(bm.verts[168:]), context="VERTS")
    layer = bm.loops.layers.uv.active or bm.loops.layers.uv.new("UVMap")
    inverse = item.matrix_world.inverted()
    cx, cy, image_radius = GUIDES[key]
    image_width, image_height = (1706, 718)
    uv = {}

    def coordinates(q, theta):
        return ((cx - image_radius * q * math.cos(theta)) / image_width,
                1 - (cy + image_radius * q * math.sin(theta)) / image_height)

    for i, vertex in enumerate(last):
        uv[vertex] = coordinates(.87, i * math.tau / len(last))

    def vertex(q, theta, depth, scale_y, scale_z):
        pos = (-depth, seat["cy"] + scale_y * math.cos(theta), seat["cz"] - scale_z * math.sin(theta))
        v = bm.verts.new(inverse @ Vector(pos))
        uv[v] = coordinates(q, theta)
        return v

    def face(verts, label):
        f = bm.faces.new(verts)
        f.material_index = mat[label]
        f.smooth = True
        for loop in f.loops:
            loop[layer].uv = uv[loop.vert]

    def bridge(previous, following, label):
        stride = len(following) // len(previous)
        for i, start in enumerate(previous):
            end = previous[(i + 1) % len(previous)]
            j = i * stride
            if stride == 1:
                face([start, end, following[(j + 1) % COUNT], following[j]], label)
            else:
                face([start, end, following[(j + stride) % COUNT]], label)
                for k in range(j, j + stride):
                    face([start, following[(k + 1) % COUNT], following[k]], label)

    angles = np.arange(COUNT) * math.tau / COUNT
    r = seat["radius"]
    ratio = r / seat["old_radius"]
    face_outer = seat["rim"] + (PROFILE[0][1] - SOURCE_RIM) * r / REFERENCE_RADIUS
    # A projecting segmented band and a gasket lead from the old shell up
    # to the mouth. Both sides share vertices at every seam.
    for t, q, label in ((.16, .90, "case"), (.33, .965, "case"), (.44, .979, "bead"),
                        (.51, .976, "case"), (.58, .935, "gasket"), (.74, .934, "gasket"),
                        (.83, .979, "bead"), (.95, .987, "case")):
        taper = min(1., t / .83)
        width = (1 - taper) * .87 + taper * q * ratio
        ring = [vertex(q, a, seat["join"] + t * (face_outer - seat["join"]),
                       width * seat["ry"], width * seat["rz"]) for a in angles]
        bridge(last, ring, label)
        last = ring
    for q, reference_depth in PROFILE:
        oval = float(np.clip((q - .86) / .14, 0., 1.))
        sy = q * ((1 - oval) * r + oval * seat["ry"] * ratio * .986)
        sz = q * ((1 - oval) * r + oval * seat["rz"] * ratio * .986)
        ring = [vertex(q, a, seat["rim"] + (min(SOURCE_RIM, reference_depth + cut_detail(q, a)) - SOURCE_RIM)
                       * r / REFERENCE_RADIUS, sy, sz) for a in angles]
        if q >= .7:
            label = "rim"
        elif .505 <= q <= .56 or .335 <= q <= .38 or .16 <= q <= .205:
            label = "ridge"
        else:
            label = "hub" if q < .15 else "dish"
        bridge(last, ring, label)
        last = ring
    tip = vertex(0, 0, seat["rim"] + (618.4 - SOURCE_RIM) * r / REFERENCE_RADIUS, 0, 0)
    for i, v in enumerate(last):
        face([v, last[(i + 1) % COUNT], tip], "hub")
    if any(not edge.is_manifold for edge in bm.edges):
        raise ValueError(f"Open or multiply joined edge in {item.name}")
    bm.normal_update()
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()


def build():
    parent = arch.read(arch.ROOT / "Docs/Testing/research-battleship-glacier-diagonal-arch.json")["studies"]["arch"]
    if sha256(BASE.read_bytes()).hexdigest() != parent["native"]["sha256"]:
        raise ValueError("Selected parent differs from the reviewed Blender file")
    if NATIVE.exists() or EXCHANGE.exists():
        raise FileExistsError("The local stern study already exists")
    OUT.mkdir(parents=True, exist_ok=True)
    arch.load(BASE)
    seats = analyze_seats()
    palette = materials()
    for key, seat in seats.items():
        fit_outlet(key, seat, palette)
    bpy.context.view_layer.update()
    arch.export(EXCHANGE)
    bpy.ops.wm.save_as_mainfile(filepath=str(NATIVE), compress=True)
    record("collar-model", [NATIVE, EXCHANGE], [BASE, DRAWING, arch.MANUAL],
           dict(method="Mesh and UV editing in Blender", rows=[2, 3, 2], central_profile="round 242 manual Glacier"))


def capture(seats, parent=False):
    graph = bpy.context.evaluated_depsgraph_get()
    scene = bpy.context.scene
    rows = {}
    direction = Vector((1, 0, 0))
    angles = np.arange(144) * math.tau / 144
    for key, s in seats.items():
        item = arch.obj("Aft housing " + key)
        xyz = arch.points(item)
        # glTF can split vertices along normals, material seams and UV seams.
        fixed = np.unique(xyz[xyz[:, 0] >= -s["join"] - .002].round(3), axis=0)
        crest = np.unique(xyz[xyz[:, 0] <= -s["rim"] + .002, 1:].round(4), axis=0)
        crest_radius = float(np.median(np.linalg.norm(crest - [s["cy"], s["cz"]], axis=1)))
        radius = s["old_radius"] if parent else s["radius"]
        depths, visible = [], []
        for q in SAMPLES:
            hits = []
            for a in angles:
                origin = Vector((-2400, s["cy"] + radius * q * math.cos(a),
                                 s["cz"] + radius * q * math.sin(a)))
                hit, loc, _, _, first, _ = scene.ray_cast(graph, origin, direction)
                if hit and first == item:
                    hits.append(-loc.x)
            visible.append(len(hits))
            if not hits:
                raise ValueError(f"Outlet hidden: {item.name}")
            depths.append(round(float(np.median(hits)), 2))
        d = np.array(depths)
        ridges = (d[[1, 3]] - (d[[0, 2]] + d[[2, 4]]) / 2).round(2).tolist()
        rows[key] = dict(center_yz_m=np.round([s["cy"], s["cz"]], 3).tolist(), guide_radius_m=round(radius, 4),
                         measured_crest_radius_m=round(crest_radius, 3),
                         base_vertex_count=len(fixed), base_sha256=sha256(fixed.astype("<f4").tobytes()).hexdigest(),
                         visible_of_144=visible, six_depths_m=depths, ridge_height_over_adjacent_troughs_m=ridges)
    return rows


def fixed_camera():
    view = arch.VIEWS["stern"]
    center = REFERENCE["blend"]["center_px"]
    radius = REFERENCE["blend"]["guide_radius_px"]
    scene = bpy.context.scene
    graph = bpy.context.evaluated_depsgraph_get()
    results = {}
    for q in (*SAMPLES, *CHECK_DEPTHS):
        depths = []
        for a in np.arange(144) * math.tau / 144:
            x = round(center[0] + radius * q * math.cos(a))
            y = round(center[1] + radius * q * math.sin(a))
            hit, loc, _, _, first, _ = scene.ray_cast(graph, view.eye(x + .5, y + .5), view.direction)
            if not hit or first.name != "Aft housing 2.2":
                raise ValueError(f"Center ring hidden at pixel {x}, {y}")
            depths.append(-loc.x)
        results[q] = round(float(np.median(depths)), 2)
    return results


def verify():
    arch.load(BASE)
    seats = analyze_seats()
    baseline = capture(seats, parent=True)
    pixel_checks = {"parent": fixed_camera()}
    old = [row["median_front_m"] for row in REFERENCE["blend"]["rings"]]
    if max(abs(pixel_checks["parent"][q] - z) for q, z in zip(SAMPLES, old)) > .15:
        raise ValueError(f"Parent disagrees with the round 242 fixed camera: {pixel_checks['parent']}")
    unchanged = arch.read(arch.OUT / "arch-only-measurements.json")["blend"]
    measurements = {}
    for path in (NATIVE, EXCHANGE):
        arch.load(path)
        housings = capture(seats)
        checks = arch.inspect()
        if checks != unchanged:
            raise ValueError(f"Earlier hull or arch check changed in {path.name}: {checks}")
        for key, row in housings.items():
            if row["base_sha256"] != baseline[key]["base_sha256"] or row["base_vertex_count"] != 168:
                raise ValueError(f"Mount changed in {key}: {row}")
            if min(row["visible_of_144"]) != 144 or min(row["ridge_height_over_adjacent_troughs_m"]) / seats[key]["radius"] < .29:
                raise ValueError(f"Hidden or shallow ridge in {key}: {row}")
            drawn = GUIDES[key][2] / GUIDES["2.2"][2]
            measured = row["measured_crest_radius_m"] / housings["2.2"]["measured_crest_radius_m"]
            if abs(drawn - measured) > .002:
                raise ValueError(f"Crest ratio misses the drawing in {key}: {measured}")
        measurements[path.suffix[1:]] = housings
        pixel_checks[path.suffix[1:]] = fixed_camera()
    if measurements["blend"] != measurements["glb"] or pixel_checks["blend"] != pixel_checks["glb"]:
        raise ValueError("Reopened Blender and glTF outlet readings differ")
    ref_rim = REFERENCE["manual"]["rings"][-1]["median_front_m"]
    residuals = {key: {q: round(abs(z[q] - z[.8] - (d - ref_rim) * BASE_RADIUS / REFERENCE_RADIUS), 2)
                       for q, d in CHECK_DEPTHS.items()} for key, z in pixel_checks.items()}
    if max(residuals["blend"].values()) > 2:
        raise ValueError(f"Center profile outside the independent reference samples: {residuals}")
    arch.write(OUT / "measurements.json", dict(samples_per_radius=144, fractions=SAMPLES, parent=baseline,
               candidate=measurements, retained_arch_and_hull=unchanged, source_center=REFERENCE["manual"],
               fixed_pixel_camera=pixel_checks, extra_tripo_depths_m=CHECK_DEPTHS, extra_differences_m=residuals))


def quarter_view():
    back = Vector((-.93, .32, .20)).normalized()
    right = Vector((0, 0, 1)).cross(back).normalized()
    oblique = arch.orthographic(right, back.cross(right), back, (630, 392), (315, 196), 2)
    oblique.matrix.translation += Vector((-620, 0, 51))
    return oblique


def render(models=None, *, directory=OUT, round_number=246, crops=None, receipt_suffix="-renders"):
    views = {**arch.VIEWS, "quarter": quarter_view()}
    if crops is None:
        crops = {"bank": ("stern", (349, 315, 851, 601), 2), "close": ("stern", (529, 398, 677, 542), 3),
                 "stern": ("stern", (190, 78, 944, 809), 1), "quarter": ("quarter", (0, 0, 630, 392), 1.5),
                 "whole": ("painting", (-64, -64, 1088, 1088), 1)}
    if models is None:
        models = (("parent", BASE), ("study", NATIVE))
    for label, path in models:
        arch.load(path)
        scene = bpy.context.scene
        scene.render.engine = "CYCLES"
        scene.cycles.samples = 24
        scene.render.film_transparent = True
        scene.render.image_settings.file_format = "PNG"
        scene.render.image_settings.color_mode = "RGBA"
        prefs = bpy.context.preferences.addons["cycles"].preferences
        try:
            prefs.compute_device_type = "OPTIX"
            prefs.refresh_devices()
            for device in prefs.devices:
                device.use = device.type == "OPTIX"
            scene.cycles.device = "GPU" if any(device.use for device in prefs.devices) else "CPU"
        except (RuntimeError, TypeError):
            scene.cycles.device = "CPU"
        gray = material("neutral review", (.31, .34, .37), .14, .46)
        frames = []
        for name, (view, crop, factor) in crops.items():
            views[view].apply(scene, crop, factor)
            for clay in ((False, True) if name == "close" else (False,)):
                bpy.context.view_layer.material_override = gray if clay else None
                frame = directory / f"{label}-{name}{'-gray' if clay else ''}.png"
                scene.render.filepath = str(frame)
                bpy.ops.render.render(write_still=True)
                frames.append(frame)
        record(label + receipt_suffix, frames, [path], dict(engine="Cycles", samples=24, crops=crops, gray="material override"),
               directory=directory, round_number=round_number)


if __name__ == "__main__":
    {"build": build, "verify": verify, "render": render}[sys.argv[sys.argv.index("--") + 1]]()
