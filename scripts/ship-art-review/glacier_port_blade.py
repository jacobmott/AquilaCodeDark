"""Compare port registration and a local vertical refit of Glacier's forward blade."""
from collections import Counter
from hashlib import sha256
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
import glacier_whole_review as review
from glacier_whole_review import arch, stern
from glacier_bow_verify import mesh_hash, surface


PREVIOUS = review.TESTS / "research-battleship-glacier-middle-crossing.json"
WORKING = arch.read(PREVIOUS)
OUT = arch.ART / "glacier-port-profile-r258/glacier-tongue"
MODEL = OUT / "glacier-port-profile"
VIEWS = {key: arch.VIEWS[review.FRAMES[key][0]] for key in review.FRAMES}
# Upper side of the silver blade, in original full-resolution art pixels.
# Fit the two outer port columns. All other columns remain checks.
EDGES = {
    "port": [(1018, 523), (1030, 520), (1040, 518), (1050, 516), (1060, 512), (1070, 509), (1080, 506)],
    "painting": [(750, 566), (760, 559), (766, 555), (774, 547), (780, 541)],
}
TIP = {"port": [873, 580], "painting": [714, 614]}
PORT_LIMITS = (994, 1091)  # Port pixel columns past the tip and short of the first mount.
STRENGTHS = (0, 25, 50, 75, 100)
# These unlit sky columns sit beneath the blade's lower outline in the painting.
BELOW = [(750, 611, 625), (760, 607, 621), (766, 605, 619), (774, 601, 615), (780, 599, 613)]
STERN_SKY = [(x, 665, 685) for x in (780, 810, 915, 950, 990)]


def checked_source(kind):
    record = WORKING[kind]
    path = arch.ROOT / record["path"]
    if sha256(path.read_bytes()).hexdigest() != record["sha256"]:
        raise ValueError(f"The approved {kind} model has changed")
    return path


def surface_counts(view, columns, dx=0, dy=0):
    graph = bpy.context.evaluated_depsgraph_get()
    return dict(Counter(review.first_surface(view, x + .5 - dx, y + .5 - dy, graph)
                        for x, first, last in columns for y in range(first, last + 1)))


def blade_rows(tree, view_name, dx=0, dy=0):
    view = VIEWS[view_name]
    result = []
    for x, drawn_y in EDGES[view_name]:
        rows = [y for y in range(300, 790)
                if tree.ray_cast(view.eye(x + .5 - dx, y + .5 - dy), view.direction)[3] is not None]
        if not rows or rows[-1] == 789 or rows[0] == 300:
            raise ValueError(f"Blade left the measurement window at {view_name}, {x}")
        result.append(dict(x=x, drawn_top=drawn_y, top=rows[0], bottom=rows[-1], error=rows[0] - drawn_y))
    return result


def bow_foot(view, x, dx=0, dy=0):
    graph = bpy.context.evaluated_depsgraph_get()
    for y in range(680, 489, -1):
        if review.first_surface(view, x + .5 - dx, y + .5 - dy, graph) != "sky":
            return y
    raise ValueError("The bow fitting is outside the check")


def registration():
    port, painting = VIEWS["port"], VIEWS["painting"]
    graph = bpy.context.evaluated_depsgraph_get()
    door = review.arrival("port", port, graph)
    shift = np.rint(-np.asarray(door["offset_px"])).astype(int).tolist()
    tree = surface(arch.BLADE)
    comparison = {}
    fixed_bow = bow_foot(port, 266)
    for name, (dx, dy) in (("whole", (0, 0)), ("door", shift)):
        column_y = bow_foot(port, 266, dx, dy)
        comparison[name] = dict(model_shift_px=[dx, dy], gap=surface_counts(port, review.SKY["port"], dx, dy),
                                blade=blade_rows(tree, "port", dx, dy), bow_y=column_y,
                                surface_in_bow_column=review.first_surface(port,266.5-dx,column_y+.5-dy,graph),
                                tracked_bow_point=[266+dx,fixed_bow+dy])
    # Every world point at the painted tip lies on one orthographic sightline.
    # In port, the same line projects to a line, independent of any blade shape.
    xyz = arch.points(arch.obj(arch.BLADE))
    tip = xyz[xyz[:, 0].argmax()]
    eye = painting.eye(*TIP["painting"])
    near = eye + painting.direction * ((Vector(tip) - eye).dot(painting.direction))
    start = np.array(port.project(near))
    vector = (np.array(port.project(near + 100 * painting.direction)) - start) / 100
    for row in comparison.values():
        origin = start + row["model_shift_px"]
        distance = np.dot(np.asarray(TIP["port"]) - origin, vector) / np.dot(vector, vector)
        closest = origin + distance * vector
        row["nearest_port_tip_holding_painted_tip"] = closest.round(2).tolist()
        row["min_tip_error_px"] = round(float(np.linalg.norm(closest - TIP["port"])), 2)
    return dict(door=door, drawn_tip=TIP, modeled_tip={k:np.round(VIEWS[k].project(tip), 2).tolist() for k in TIP},
                bow_drawn=dict(x=266, y=585), comparison=comparison)


def blade_contacts(blade):
    tree = arch.tree(arch.BLADE)
    faces = {}
    for item in bpy.context.scene.objects:
        if item.type == "MESH" and not item.hide_render and item != blade:
            intersections = tree.overlap(arch.tree(item.name))
            if intersections:
                faces[item.name] = {face for face, _ in intersections}
    return faces


def depth_change(xyz, edges):
    port = VIEWS["port"]
    columns = np.array([port.project(point)[0] for point in xyz])
    x0, x1 = PORT_LIMITS
    left, right = edges[0], edges[-1]
    # Linear interpolation through the two drawn heights, eased into untouched sections.
    amount = np.interp(columns, [left["x"], right["x"]], [-left["error"], -right["error"]])
    fade = np.clip(np.minimum((columns - x0) / (left["x"] - x0),
                              (x1 - columns) / (x1 - right["x"])), 0, 1)
    pixels_per_metre = port.project((0, 0, 0))[1] - port.project((0, 0, 1))[1]
    return amount * fade**2 * (3 - 2 * fade) / pixels_per_metre


def observe():
    blade = surface(arch.BLADE)
    return dict(port_gap=surface_counts(VIEWS["port"], review.SKY["port"]),
                painting_gap=surface_counts(VIEWS["painting"], review.SKY["painting"]),
                below_painted_blade=surface_counts(VIEWS["painting"], BELOW),
                stern_gap=surface_counts(VIEWS["stern"], review.SKY["stern"]),
                edges={key:blade_rows(blade, key) for key in EDGES})


def stern_outline():
    view = VIEWS["stern"]
    graph = bpy.context.evaluated_depsgraph_get()
    others = {o.name:surface(o.name) for o in bpy.context.scene.objects
              if o.type == "MESH" and not o.hide_render and o.name != arch.SHELL}
    first, behind = Counter(), Counter()
    hits_x = []
    side_locations = []
    for x, low, high in STERN_SKY:
        for y in range(low,high+1):
            eye = view.eye(x+.5,y+.5)
            hit,point,_,_,obj,_ = bpy.context.scene.ray_cast(graph,eye,view.direction)
            first[obj.name if hit else "sky"] += 1
            if hit:
                hits_x.append(point.x)
                side_locations.append(np.round(VIEWS["port"].project(point),2).tolist())
            distances = ((dist,name) for name,tree in others.items()
                         if (dist:=tree.ray_cast(eye,view.direction)[3]) is not None)
            behind[min(distances,default=(None,"sky"))[1]] += 1
    aft = min(float(arch.points(o)[:,0].min()) for o in bpy.context.scene.objects if o.type=="MESH" and not o.hide_render)
    return dict(marks=STERN_SKY,first=dict(first),without_main_shell=dict(behind),
                distance_from_stern_m=[round(min(hits_x)-aft,1),round(max(hits_x)-aft,1)],
                first_world_x_m=[round(min(hits_x),2),round(max(hits_x),2)],
                first_hits_from_port=side_locations)


def survey(kind):
    arch.load(checked_source(kind))
    blade = arch.obj(arch.BLADE)
    before = arch.points(blade)
    control = registration()
    control["lower_stern"] = stern_outline()
    drop = depth_change(before, control["comparison"]["whole"]["blade"])
    contacts = blade_contacts(blade)
    if set(contacts) != set(arch.CROSSINGS):
        raise ValueError("Unexpected original blade contacts")
    stations = {v for faces in contacts.values() for f in faces for v in blade.data.polygons[f].vertices}
    if np.any(drop[sorted(stations)]):
        raise ValueError("The port trial reaches an attachment surface")
    source_hashes = {item.name:mesh_hash(item) for item in bpy.context.scene.objects if item.type == "MESH" and not item.hide_render}
    experiments = {}
    for percent in STRENGTHS:
        if percent:
            shape = before.copy()
            shape[:, 2] -= drop * (percent / 100)
            arch.replace_points(blade, shape)
        experiments[str(percent)] = observe()
        if blade_contacts(blade) != contacts:
            raise ValueError(f"Blade contact faces changed at {percent}%")
    if np.max(np.abs(arch.points(blade)[:, :2] - before[:, :2])) > .0001:
        raise ValueError("The overhead outline moved")
    if np.max(np.abs(arch.points(blade)[drop == 0] - before[drop == 0])) > .0001:
        raise ValueError("A protected vertex moved")
    if kind == "native":
        native, exchange = MODEL.with_suffix(".blend"), MODEL.with_suffix(".glb")
        receipt = OUT / "port-profile-model.ledger-record.json"
        if any(p.exists() for p in (native, exchange, receipt)):
            identity = sha256(native.read_bytes()).hexdigest()[:12]
            if (not exchange.is_file() or arch.read(receipt)["jobs"][0]["id"] != f"aquila-258-port-profile-model-{identity}"):
                raise ValueError("The saved trial has no matching local record")
        else:
            arch.export(exchange)
            bpy.ops.wm.save_as_mainfile(filepath=str(native), compress=True)
            stern.record("port-profile-model", [native, exchange], [checked_source(kind), PREVIOUS],
                         dict(fit_columns=[EDGES["port"][0], EDGES["port"][-1]], limits=PORT_LIMITS,
                              max_drop_m=round(float(drop.max()), 3)), directory=OUT, round_number=258)
    return control, experiments, source_hashes, dict(contact_parts=sorted(contacts), fixed_contact_vertices=len(stations),
            altered_vertices=int(np.count_nonzero(drop)), max_drop_m=round(float(drop.max()),3))


def measure():
    OUT.mkdir(parents=True, exist_ok=True)
    native, exchange = (survey(kind) for kind in ("native", "exchange"))
    if native[0] != exchange[0] or native[1]["0"] != exchange[1]["0"]:
        raise ValueError("The two approved model formats disagree")
    sample_groups = ("port_gap", "painting_gap", "below_painted_blade", "stern_gap")
    for percent, native_reading in native[1].items():
        if any(native_reading[key] != exchange[1][percent][key] for key in sample_groups):
            raise ValueError(f"The two deformation tests disagree on the sky samples at {percent}%")
    # Deforming an already triangulated parent can retain a different diagonal
    # in a bent quad. The deliverable exchange comes from the deformed native.
    saved = {}
    for suffix, result in ((".blend", native), (".glb", exchange)):
        arch.load(MODEL.with_suffix(suffix))
        saved[suffix] = observe()
        reopened = {o.name:mesh_hash(o) for o in bpy.context.scene.objects if o.type == "MESH" and not o.hide_render}
        original = result[2]
        if reopened.keys() != original.keys() or [k for k in original if original[k] != reopened[k]] != [arch.BLADE]:
            raise ValueError(f"Unexpected saved mesh difference in {suffix}")
    if saved[".blend"] != native[1]["100"] or saved[".blend"] != saved[".glb"]:
        arch.write(OUT/"saved-observations.json", saved)
        raise ValueError("The saved native and exported trial differ on their actual sampled surfaces")
    arch.write(OUT/"measurements.json", dict(registration=native[0], strengths=native[1],
               deformed_parent_exchange=exchange[1], saved=saved, sockets={"native":native[3],"exchange":exchange[3]},
               checks=dict(approved_meshes=len(native[2]), changed_mesh=arch.BLADE, saved_formats=["blend","glb"]),
               inputs={k:WORKING[k] for k in ("native","exchange")}, marks=dict(upper=EDGES,painting_sky_below_blade=BELOW)))


if __name__ == "__main__":
    mode = sys.argv[sys.argv.index("--") + 1]
    if mode == "measure":
        measure()
    elif mode == "render":
        stern.render([("profile", MODEL.with_suffix(".blend"))], directory=OUT, round_number=258, crops=review.FRAMES)
    else:
        raise ValueError(mode)
