"""Render and measure two saved Glaciers without saving either scene."""
from collections import Counter
from hashlib import sha256
from itertools import groupby
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
import glacier_stern_study as stern
from glacier_stern_study import arch
from glacier_bow_verify import mesh_hash


TESTS = arch.ROOT / "Docs/Testing"
OUT = arch.ART / "glacier-whole-review-r255/glacier-tongue"
EARLIER = arch.read(TESTS / "research-battleship-glacier-arrival-profile.json")
CURRENT = arch.read(TESTS / "research-battleship-glacier-bow-fitting.json")
SOURCES = {
    "earlier": {"native": EARLIER["blend"], "exchange": EARLIER["glb"]},
    "working": {kind: CURRENT[kind] for kind in ("native", "exchange")},
}

# A straight rear camera has one scale in both axes. Use the drawn full beam
# and center drive, independent of the bay, arch, outer blade and upper deck.
STERN_RATE = 808 / 420.268
CENTER_HEIGHT = arch.read(TESTS / "research-battleship-glacier-stern-size.json")["mounts"]["2.2"]["center_yz_m"][1]
arch.VIEWS["drawing_stern"] = arch.orthographic(
    (0, -1, 0), (0, 0, 1), (-1, 0, 0), (1706, 718),
    (860, 413 + CENTER_HEIGHT * STERN_RATE), STERN_RATE)
FRAMES = {
    "painting": ("painting", (-64, -64, 1088, 1088), 1),
    "port": ("port", (-48, -90, 1754, 690), 1),
    "stern": ("drawing_stern", (300, -190, 1320, 850), 1),
}
# Interior columns of clear space traced on the unmarked artwork, away from
# both edges. Endpoints inclusive, in original artwork pixels. No model refit.
SKY = {
    "painting": ((704, 538, 556), (732, 537, 556), (756, 538, 557)),
    "port": ((1030, 485, 510), (1050, 484, 507), (1070, 483, 501)),
    "stern": ((511, 486, 513), (526, 486, 513), (540, 486, 513)),
}


def check_sources():
    for pair in SOURCES.values():
        for record in pair.values():
            path = arch.ROOT / record["path"]
            if sha256(path.read_bytes()).hexdigest() != record["sha256"]:
                raise ValueError(f"Source differs from the reviewed model: {path.name}")


def render():
    models = [(stage, arch.ROOT / pair["native"]["path"]) for stage, pair in SOURCES.items()]
    stern.render(models, directory=OUT, round_number=255, crops=FRAMES)


def fixed_lights(scene):
    lights = {o.name: [o.data.type, o.data.energy, list(o.data.color), getattr(o.data, "angle", None),
                        getattr(o.data, "size", None), [list(row) for row in o.matrix_world]]
              for o in scene.objects if o.type == "LIGHT" and not o.hide_render}
    backgrounds = [[list(node.inputs["Color"].default_value), node.inputs["Strength"].default_value]
                   for node in scene.world.node_tree.nodes if node.type == "BACKGROUND"]
    return dict(lights=lights, world=scene.world.name, backgrounds=backgrounds, view=scene.view_settings.view_transform,
                look=scene.view_settings.look, exposure=scene.view_settings.exposure, gamma=scene.view_settings.gamma)


def first_surface(view, x, y, graph):
    hit, _, _, _, obj, _ = bpy.context.scene.ray_cast(graph, view.eye(x, y), view.direction)
    return obj.name if hit else "sky"


def scan_openings(view, columns, graph):
    results = []
    for x, start, end in columns:
        samples = [first_surface(view, x + .5, y + .5, graph) for y in range(start, end + 1)]
        runs = []
        for name, group in groupby(enumerate(samples, start), key=lambda pair: pair[1]):
            rows = list(group)
            runs.append(dict(y=[rows[0][0], rows[-1][0]], first_surface=name))
        results.append(dict(x=x, y=[start, end], samples=len(samples), counts=dict(Counter(samples)), runs=runs))
    return results


def surfaces_behind(view_name, view, columns, trees):
    # Interrogate the unmodified meshes. Excluding the nearest part from the
    # query distinguishes open sky behind it from a second blocking surface.
    excluded = {"painting": {arch.CROSSINGS[0]}, "port": {arch.BLADE},
                "stern": {arch.BLADE, arch.CROSSINGS[1]}}[view_name]
    counts = Counter()
    for x, start, end in columns:
        for y in range(start, end + 1):
            eye = view.eye(x + .5, y + .5)
            hits = []
            for name, tree in trees.items():
                if name not in excluded:
                    distance = tree.ray_cast(eye, view.direction)[3]
                    if distance is not None:
                        hits.append((distance, name))
            counts[min(hits)[1] if hits else "sky"] += 1
    return dict(excluded_from_query=sorted(excluded), counts=dict(counts))


def arrival(view_name, view, graph):
    previous = arch.read(arch.ROOT / EARLIER["measurements"]["path"])["editable"]["views"][view_name]
    corners = np.array(arch.MARKS["maps"]["parts"]["lip_world"])
    # The corner marks describe a quadrilateral around a rounded mouth.
    # Its four straight edge midpoints lie on the inner face of the collar.
    collar = arch.tree(arch.COLLAR)
    edges = (corners + np.roll(corners, 1, axis=0)) / 2
    matches = [collar.find_nearest(Vector(point)) for point in edges]
    if max(hit[3] for hit in matches) > .03:
        raise ValueError("Inner doorway rim moved away from its registered edge marks")
    center = np.array(view.project(np.array([hit[0][:] for hit in matches]).mean(axis=0)))
    offset = center - previous["source_mouth"]
    rows = []
    for mark in previous["rows"]:
        x, y = mark["source_x"], (mark["source_roof"] + mark["source_floor"]) / 2
        rows.append(dict(xy=[x, y], at_drawing=first_surface(view, x, y, graph),
                         aligned_at_door=first_surface(view, x+offset[0], y+offset[1], graph)))
    return dict(center=center.round(2).tolist(), artwork=previous["source_mouth"],
                offset_px=offset.round(2).tolist(), passage=rows)


def capture(path, native):
    arch.load(path)
    scene, graph = bpy.context.scene, bpy.context.evaluated_depsgraph_get()
    control = arch.inspect()
    view_results = {}
    blade = arch.points(arch.obj(arch.BLADE))
    trees = {o.name: arch.tree(o.name) for o in scene.objects if o.type == "MESH" and not o.hide_render}
    for name, (view_key, _, _) in FRAMES.items():
        view = arch.VIEWS[view_key]
        result = dict(clear_space=scan_openings(view, SKY[name], graph),
                      behind=surfaces_behind(name, view, SKY[name], trees))
        neighbors = [(x+shift, start, end) for x, start, end in SKY[name] for shift in (-2, 2)]
        result["neighbor_space"] = scan_openings(view, neighbors, graph)
        if name in ("port", "painting"):
            result["door"] = arrival(name, view, graph)
            result["blade_tip"] = np.round(view.project(blade[blade[:, 0].argmax()]), 2).tolist()
        else:
            mounts = arch.read(TESTS / "research-battleship-glacier-stern-size.json")["mounts"]
            result["outlet_centers"] = {}
            for key, mount in mounts.items():
                xy = view.project((-640, *mount["center_yz_m"]))
                result["outlet_centers"][key] = first_surface(view, *xy, graph)
        view_results[name] = result
    meshes = {o.name: mesh_hash(o) for o in scene.objects if o.type == "MESH" and not o.hide_render}
    return dict(views=view_results, controls=control, mesh_sha256=meshes,
                lighting=fixed_lights(scene) if native else None)


def measure():
    formats = {}
    changes = {}
    for kind in ("native", "exchange"):
        pair = {stage: capture(arch.ROOT / files[kind]["path"], kind == "native") for stage, files in SOURCES.items()}
        earlier, current = (pair[stage]["mesh_sha256"] for stage in ("earlier", "working"))
        changes[kind] = dict(added=sorted(current.keys()-earlier.keys()), removed=sorted(earlier.keys()-current.keys()),
                             changed=sorted(name for name in earlier.keys() & current.keys() if current[name] != earlier[name]))
        formats[kind] = pair
    for stage in SOURCES:
        for key in ("views", "controls"):
            if formats["native"][stage][key] != formats["exchange"][stage][key]:
                raise ValueError(f"Reopened formats differ in {stage} {key}")
    if changes["native"] != changes["exchange"]:
        raise ValueError("Different meshes changed between formats")
    if formats["native"]["earlier"]["lighting"] != formats["native"]["working"]["lighting"]:
        raise ValueError("Native lighting differs")
    cameras = {}
    for name, (key, _, _) in FRAMES.items():
        view = arch.VIEWS[key]
        cameras[name] = dict(camera_to_world=[list(row) for row in view.matrix],
                             image_size=[view.width, view.height], frame=[view.left, view.right, view.bottom, view.top])
    arch.write(OUT / "measurements.json", dict(formats=formats, changes=changes, frames=FRAMES, cameras=cameras))


if __name__ == "__main__":
    check_sources()
    OUT.mkdir(parents=True, exist_ok=True)
    mode = sys.argv[sys.argv.index("--") + 1]
    if mode == "render":
        render()
    elif mode == "measure":
        measure()
    else:
        raise ValueError(mode)
