"""Keep Delta's bow seats fixed while comparing fitting positions and tracing the nearby roof."""
from datetime import datetime, timezone
from hashlib import sha256
from pathlib import Path
import os
import sys
from collections import Counter

ROOT = Path(__file__).resolve().parents[2]
OLD = ROOT / "Assets/ShipConcepts/tripo-fit-r240/delta-tree"
OUT = ROOT / "Assets/ShipConcepts/port-roof-r260/delta-tree"
sys.path.insert(0, str(OLD))

import finish as fit
from study import COLL, station_geometry
from save_check import model_hashes
from detail_frame import detail_frame
from mathutils import Vector

bpy, np = fit.bpy, fit.np
PREVIOUS = ROOT / "Docs/Testing/research-battleship-delta-tripo-foredeck.json"
TRACE = ROOT / "Docs/Plans/ShipHulls/delta-port-roof-inserts.json"
HATCH = ROOT / "Assets/ShipConcepts/painting-camera-r231/delta-tree/measurements.json"
ROW = ROOT / "Docs/Plans/ShipHulls/delta-near-platform-row.json"
PARENT = fit.read(PREVIOUS)["study"]
MARKS = fit.read(TRACE)
CABIN = "Forward observatory · glazed vault and plated cabin"
INSERTS = "Port station 1 · framed roof insets"
BRASS = "Delta · brushed brass roof insert"
NATIVE = OUT / "delta-port-roof.blend"
RAW_EXPORT = OUT / "delta-port-roof.glb"
MODELS = {"native": NATIVE, "exchange": OUT / "delta-port-roof-viewer.glb"}
FRAMES = {
    "whole": ("painting", (-60, -60, 1084, 1084), .75),
    "foredeck": ("painting", (45, 505, 460, 718), 1.8),
    "side": ("port", (40, 306, 570, 443), 1.5),
    "plan": ("overhead", (103, 218, 365, 508), 1.55),
    "near": ("painting", (241, 568, 313, 622), 5),
    "cap": ("overhead", (263, 403, 346, 486), 5),
}
BOW = {"bow": ("bow", (450, 295, 1300, 531), 1.3)}


def record_job(name, inputs, outputs, settings):
    digest = fit.record(outputs[0])["sha256"][:12]
    receipt = OUT / f"{name}-{digest}.ledger-record.json"
    if not receipt.exists():
        relative = lambda p: Path(os.path.relpath(p, OUT)).as_posix()
        fit.write(receipt, dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[
            dict(id=f"aquila-260-{name}-{digest}", provider="blender", model=bpy.app.version_string, prompt=None,
                 status="succeeded", created_at=datetime.now(timezone.utc).isoformat(),
                 inputs=[dict(path=relative(p)) for p in inputs], outputs=[relative(p) for p in outputs],
                 settings=dict(credits=0, **settings))]))
    return receipt


def screen(view, xyz):
    return fit.panel_pixels(view, fit.project(fit.CAMS[view], xyz))


def view_ray(view, pixel):
    if hasattr(view, "pixel_ray"):
        return view.pixel_ray(*pixel)
    u, v = pixel
    near, far = view.settings["clipping"]
    eye = view.matrix @ Vector((view.left + (view.right - view.left) * u / view.width,
                                view.top + (view.bottom - view.top) * v / view.height, -near))
    return eye, view.matrix.to_quaternion() @ Vector((0, 0, -1)), far - near


def first_hit(view, xy):
    # Use the actual saved camera, including the sheet-to-panel scale for overhead.
    location = fit.camera_pixels(view, np.asarray(xy)) - .5
    hit = fit.visible_surface(bpy.context.scene, bpy.context.evaluated_depsgraph_get(),
                              fit.load_camera(fit.CAMS[view], fit.KIT), location)
    return (hit["mesh"], hit["material"].split(" · ")[-1].split(".")[0]) if hit else ("sky", "")


def physical_seats():
    """Test the deck surface inside the pedestal volume at each original contact."""
    objects = bpy.context.scene.objects
    deck = objects[fit.DECK]
    result = {}
    for side in fit.SIDES:
        foot = objects[side + " bow fitting · plated pedestal"]
        tree = fit.mesh_tree(foot)
        rows = []
        for xy in fit.FORE["plan"][side]["foot_samples"]:
            high = tree.ray_cast((*xy, 200), (0, 0, -1))[0]
            low = tree.ray_cast((*xy, -150), (0, 0, 1))[0]
            deck_z = fit.surface(deck, xy)
            if high is None or low is None or deck_z is None or not low.z <= deck_z <= high.z:
                raise ValueError(f"Lost {side} deck contact at {xy}")
            rows.append([round(x, 3) for x in (*xy, low.z, deck_z, high.z)])
        xyz = fit.vertices(foot)
        base = xyz[xyz[:, 2] <= fit.FORE["plan"][side]["center"][2] + 4]
        result[side] = dict(contacts=rows, fixed_vertices=np.unique(base.round(3), axis=0).tolist(),
                            intersects_deck=bool(tree.overlap(fit.mesh_tree(deck))))
    return result


def cabin_overlap():
    """Count visible fitting pixels covering the actual observatory in the established side-view row."""
    scene = bpy.context.scene
    graph = bpy.context.evaluated_depsgraph_get()
    view = fit.load_camera(fit.CAMS["port"], fit.KIT)
    cabin = fit.mesh_tree(scene.objects[CABIN])
    covered = []
    for x in range(38, 303):
        loc = (x + .5, 388.5)
        if cabin.ray_cast(*view_ray(view, loc))[0] is None:
            continue
        hit = fit.visible_surface(scene, graph, view, (x, 388))
        if hit and hit["mesh"].startswith("Port bow fitting · "):
            covered.append(x)
    return covered


def fitting_positions():
    housing = bpy.context.scene.objects["Port bow fitting · ivory cheeks"]
    points = fit.vertices(housing)
    delta = (points.min(0) + points.max(0)) / 2 - np.mean(fit.BASE[housing.name]["bounds"], axis=0)
    center = np.array(fit.FORE["plan"]["Port"]["points"]["housing"]) + delta
    hatch = fit.read(HATCH)["points"]["Roof hatch"]["xyz_m"]
    roof = station_geometry("Port", 1)[3]
    anchors = fit.read(ROW)["anchors"]
    positions = {}
    for view in ("painting", "port", "overhead"):
        poses = {k: screen(view, v) for k, v in (("housing", center), ("roof", roof), ("hatch", hatch))}
        if view == "overhead":
            art = {"housing": fit.panel_pixels(view, np.array(fit.GUIDE["plan"]["Port"]["housing"])),
                   "roof": fit.panel_pixels(view, np.array(fit.GUIDE["plan"]["Port"]["station"])),
                   "hatch": fit.read(ROW)["overhead_by_feature"]["cabin"]}
        else:
            guide = fit.GUIDE["local"][view]
            art = {"housing": guide["housing"], "roof": guide["station"]}
            if view == "painting":
                art["hatch"] = anchors["cabin"]["paint"]
        error = {k: poses[k] - art[k] for k in art}
        relative = {k: round(float(np.linalg.norm(error["housing"] - error[k])), 2) for k in error if k != "housing"}
        positions[view] = dict(model={k: v.round(3).tolist() for k, v in poses.items()},
                               drawing={k: np.asarray(v).round(3).tolist() for k, v in art.items()},
                               absolute_error=round(float(np.linalg.norm(error["housing"])), 2),
                               relative_error=relative)
    return positions


def try_positions():
    fit.load_model(ROOT, PARENT["native"])
    scene = bpy.context.scene
    points = {n: a for n, a in fit.original_fittings().items() if n.startswith("Port ")}
    base = physical_seats()
    result = []
    for dx in (-24, -16, -8, -4, 0, 4, 8, 12, 16, 20, 24):
        for name, original in points.items():
            xyz = original.copy()
            weight = fit.smooth((xyz[:, 2] - fit.FORE["plan"]["Port"]["center"][2] - 4) / 8) if name.endswith("pedestal") else 1
            xyz[:, 0] += dx * weight
            fit.set_world(scene.objects[name], xyz)
        seats = physical_seats()
        if any(seats[s]["fixed_vertices"] != base[s]["fixed_vertices"] for s in fit.SIDES):
            raise ValueError("A fitting trial moved its mounting foot")
        row = fit.housing_survey()
        result.append(dict(forward_m=dx, views=fitting_positions(), overlap_x_at_side_row_388=cabin_overlap(),
                           actual_contacts=sum(len(s["contacts"]) for s in seats.values()),
                           joins_pedestal=row["sides"]["Port"]["root_to_housing"],
                           independent_plan_body_hits=row["sides"]["Port"]["reserved_hits"]))
    fit.write(OUT / "fitting-options.json", result)


def add_roof_inserts():
    scene = bpy.context.scene
    roof = scene.objects[fit.FIRST]
    tree = fit.mesh_tree(roof)
    center = station_geometry("Port", 1)[3]
    view = fit.load_camera(fit.CAMS["overhead"], fit.KIT)
    points, faces, materials = [], [], []
    for x, y, width, depth in MARKS["inserts"]:
        uv = fit.camera_pixels("overhead", (x, y))
        hit = tree.ray_cast(*view_ray(view, uv))[0]
        if hit is None:
            raise ValueError(f"Roof missing under {(x, y)}")
        normal = np.asarray(hit)[:2] - center[:2]
        normal /= np.linalg.norm(normal)
        along, across = np.array([-normal[1], normal[0]]), -normal
        # Convert traced panel lengths in each direction to metres at this roof.
        xy = np.asarray(hit)
        meters_u = 1 / np.linalg.norm(screen("overhead", xy + np.r_[along, 0]) - screen("overhead", xy))
        meters_v = 1 / np.linalg.norm(screen("overhead", xy + np.r_[across, 0]) - screen("overhead", xy))
        outline = [(-.76,-1),(.76,-1),(1,-.6),(1,.6),(.76,1),(-.76,1),(-1,.6),(-1,-.6)]
        rings = []
        for scale, z in ((1, -.16), (1, .14), (.88, .26), (.73, .26), (.70, .20)):
            ring = []
            for u, v in outline:
                p = xy[:2] + scale * (u * width * .5 * meters_u * along + v * depth * .5 * meters_v * across)
                top = tree.ray_cast((*p, 160), (0, 0, -1))[0]
                if top is None:
                    raise ValueError("Insert projects outside the roof")
                ring.append(len(points))
                points.append((p[0], p[1], top.z + z))
            rings.append(ring)
        faces.append(tuple(reversed(rings[0])))
        materials.append(0)
        for k, material in enumerate((0, 1, 1, 0)):
            for i in range(8):
                j = (i + 1) % 8
                faces.append((rings[k][i], rings[k][j], rings[k+1][j], rings[k+1][i]))
                materials.append(material)
        # A center vertex makes the face follow the faceted cap across triangle seams.
        center_index = len(points)
        points.append((hit.x, hit.y, hit.z + .20))
        for i in range(8):
            faces.append((rings[-1][i], rings[-1][(i+1)%8], center_index))
            materials.append(2)
    mesh = bpy.data.meshes.new(INSERTS)
    mesh.from_pydata(points, [], faces)
    donor = scene.objects["Port bow fitting · plated pedestal"]
    for suffix in ("machined", "bronze_drive"):
        mesh.materials.append(next(s.material for s in donor.material_slots if s.name.split(" · ")[-1].split(".")[0] == suffix))
    brass = bpy.data.materials.new(BRASS)
    brass.use_nodes = True
    shader = brass.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (.72, .435, .145, 1)
    shader.inputs["Metallic"].default_value = .55
    shader.inputs["Roughness"].default_value = .38
    brass.diffuse_color = (.72, .435, .145, 1)
    mesh.materials.append(brass)
    mesh.polygons.foreach_set("material_index", materials)
    mesh.update()
    obj = bpy.data.objects.new(INSERTS, mesh)
    bpy.data.collections[COLL].objects.link(obj)
    bpy.context.view_layer.update()


def save():
    if any(p.exists() for p in (NATIVE, RAW_EXPORT, MODELS["exchange"])):
        raise FileExistsError("A saved roof study already exists")
    fit.load_model(ROOT, PARENT["native"])
    add_roof_inserts()
    bpy.ops.wm.save_as_mainfile(filepath=str(MODELS["native"]), copy=True, compress=True, relative_remap=True)
    fit.export_ship(RAW_EXPORT)
    record_job("roof-model", [ROOT / PARENT["native"]["path"], TRACE, Path(__file__).resolve()],
               [NATIVE, RAW_EXPORT], dict(inserts=len(MARKS["inserts"]), fitting_shift_m=0, finish="non-emissive brass"))


def export_viewer():
    """Share identical packed textures for the public-facing local viewer export."""
    if MODELS["exchange"].exists():
        raise FileExistsError("The viewer export already exists")
    fit.load_model(ROOT, fit.record(NATIVE))
    seen = {}
    remapped = 0
    for image in sorted(bpy.data.images, key=lambda im: im.name):
        if image.source != "FILE" or not image.packed_file:
            continue
        key = (sha256(image.packed_file.data).digest(), image.colorspace_settings.name,
               image.alpha_mode, tuple(image.size))
        if key in seen:
            image.user_remap(seen[key])
            remapped += 1
        else:
            seen[key] = image
    fit.export_ship(MODELS["exchange"])
    record_job("roof-viewer", [NATIVE, Path(__file__).resolve()], [MODELS["exchange"]],
               dict(shared_packed_images=remapped))


def inspect():
    sides = {}
    for side in fit.SIDES:
        roof = station_geometry(side, 1)[3]
        sides[side] = {v: first_hit(v, screen(v, roof))[0] for v in ("bow", "painting", "overhead")}
    surfaces = {k: [list(first_hit("overhead", p[:2])) for p in MARKS[k]] for k in ("inserts", "untouched_roof")}
    plate = fit.mesh_tree(bpy.context.scene.objects[fit.FIRST])
    insets = bpy.context.scene.objects.get(INSERTS)
    seats = []
    if insets:
        tree = fit.mesh_tree(insets)
        view = fit.load_camera(fit.CAMS["overhead"], fit.KIT)
        for x, y, _, _ in MARKS["inserts"]:
            ray = view_ray(view, fit.camera_pixels("overhead", (x, y)))
            p = tree.ray_cast(*ray)[0]
            if p is None:
                raise ValueError("Missing inset at traced point")
            base = plate.ray_cast((p.x, p.y, 160), (0, 0, -1))[0]
            bottom = tree.ray_cast((p.x, p.y, 0), (0, 0, 1))[0]
            if bottom is None or base is None or not bottom.z < base.z < p.z:
                raise ValueError(f"Inset misses the cap at {(x,y)}")
            seats.append(round(p.z - base.z, 2))
    return dict(feet=physical_seats(), roof_first_hits=sides, surfaces=surfaces, roof_contacts=fit.contacts(),
                insert_face_above_cap_m=seats, fitting=fitting_positions(), cabin_overlap_x=cabin_overlap(),
                walkway=fit.tile_survey()["painting"])


def verify():
    results = {}
    for fmt in MODELS:
        fit.load_model(ROOT, PARENT[fmt])
        old_hashes, before = model_hashes(), inspect()
        record = fit.record(MODELS[fmt])
        fit.load_model(ROOT, record)
        new_hashes, after = model_hashes(), inspect()
        extra = set(new_hashes) - set(old_hashes)
        changed = [k for k, digest in old_hashes.items() if new_hashes.get(k) != digest]
        if changed or extra != {INSERTS}:
            raise ValueError(f"Original meshes differ in {fmt}: {changed}, {extra}")
        for key in ("feet", "roof_first_hits", "roof_contacts", "fitting", "cabin_overlap_x", "walkway"):
            if before[key] != after[key]:
                raise ValueError(f"Roof revision changed {key} in {fmt}")
        if after["surfaces"]["untouched_roof"] != before["surfaces"]["untouched_roof"]:
            raise ValueError("An inset covers an independent roof gap")
        if any(s != [INSERTS, "brushed brass roof insert"] for s in after["surfaces"]["inserts"]):
            raise ValueError(f"An overhead mark is hidden in {fmt}: {after['surfaces']['inserts']}")
        results[fmt] = dict(source=PARENT[fmt], model=record, originals=len(old_hashes), changed=changed,
                            added=sorted(extra), before=before, after=after)
    # Interchange formats can triangulate surface faces differently. Compare actual measurements.
    a, b = [r["after"] for r in results.values()]
    for key in a:
        if key == "fitting":
            for view in a[key]:
                for mark in a[key][view]["model"]:
                    if not np.allclose(a[key][view]["model"][mark], b[key][view]["model"][mark], atol=.002, rtol=0):
                        raise ValueError(f"Format mismatch at {view} {mark}")
        elif a[key] != b[key]:
            raise ValueError(f"Formats disagree on {key}")
    fit.write(OUT / "saved-checks.json", results)


def nearby_sightlines():
    """Count exposed roof pixels head-on and trace the last courtyard column past the near roof."""
    scene = bpy.context.scene
    graph = bpy.context.evaluated_depsgraph_get()
    bow = fit.load_camera(fit.CAMS["bow"], fit.KIT)
    coverage = {}
    for side in fit.SIDES:
        name = f"{side} station 1"
        obj = scene.objects[name]
        disk = fit.mesh_tree(obj)
        xy = screen("bow", fit.vertices(obj))
        lo, hi = np.floor(xy.min(0)).astype(int), np.ceil(xy.max(0)).astype(int)
        hits = Counter()
        for x in range(lo[0], hi[0] + 1):
            for y in range(lo[1], hi[1] + 1):
                ray = view_ray(bow, (x + .5, y + .5))
                if disk.ray_cast(*ray)[0] is not None:
                    hit, _, _, _, surface, _ = scene.ray_cast(graph, ray[0], ray[1], distance=ray[2])
                    hits[surface.name if hit else "sky"] += 1
        own = {name, f"{side} station antenna 1", f"{side} station outrigger 1",
               f"{side} station 1 · amber rim insets", f"{side} station 1 · framed roof insets"}
        coverage[side] = dict(silhouette=sum(hits.values()), own_surfaces=sum(n for k, n in hits.items() if k in own),
                              first=dict(hits), bounds=[lo.tolist(), hi.tolist()])
    painting = fit.load_camera(fit.CAMS["painting"], fit.KIT)
    _, tile = fit.first_floor(scene.objects[fit.DECK], fit.CAMS, with_faces=True)
    omitted = {fit.FIRST, "Port station antenna 1", "Port station 1 · amber rim insets", INSERTS}
    behind = Counter()
    x, lo, hi = fit.MARKS["painting"]["widths"][-1]
    for y in range(lo, hi):
        eye, direction, distance = view_ray(painting, (x + .5, y + .5))
        for _ in range(120):
            hit, point, _, face, obj, _ = scene.ray_cast(graph, eye, direction, distance=distance)
            if not hit:
                behind["sky"] += 1
                break
            if obj.name not in omitted:
                label = "tile" if obj.name == fit.DECK and face in tile else obj.name
                behind[label] += 1
                break
            eye = point + direction * .025
        else:
            raise ValueError("Unresolved ray behind roof")
    return dict(bow_roofs=coverage, behind_near_roof=dict(behind), last_column=[x, lo, hi])


def check_neighbors():
    results = {}
    for fmt, path in MODELS.items():
        fit.load_model(ROOT, fit.record(path))
        results[fmt] = nearby_sightlines()
    for side in fit.SIDES:
        a, b = [r["bow_roofs"][side] for r in results.values()]
        if a["silhouette"] != b["silhouette"] or abs(a["own_surfaces"] - b["own_surfaces"]) > 1:
            raise ValueError(f"Disagreement on the projected {side} roof")
    if results["native"]["behind_near_roof"] != results["exchange"]["behind_near_roof"]:
        raise ValueError("The saved models disagree behind the near roof")
    fit.write(OUT / "adjacent-sightlines.json", results)


def render(bow_only=False):
    frames = BOW if bow_only else FRAMES
    for stage, path in (("before", PARENT["native"]), ("after", fit.record(MODELS["native"]))):
        fit.load_model(ROOT, path)
        scene = bpy.context.scene
        scene.render.engine = "CYCLES"
        scene.cycles.device = "CPU"
        scene.cycles.samples = 20
        scene.cycles.use_denoising = True
        scene.render.threads_mode = "FIXED"
        scene.render.threads = 6
        scene.render.use_persistent_data = True
        scene.render.image_settings.file_format = "PNG"
        paths = []
        for key, (view_name, box, scale) in frames.items():
            target = OUT / f"{stage}-{key}.png"
            view = fit.load_camera(fit.CAMS[view_name], fit.KIT)
            if view_name == "overhead":
                box = fit.camera_pixels(view_name, np.reshape(box, (2, 2))).flatten()
                scale *= 3504 / 1440
            if hasattr(view, "pixel_ray"):
                view.apply(scene, box, scale)
            else:
                detail_frame(view, box, scale).apply(scene)
            scene.render.filepath = str(target)
            bpy.ops.render.render(write_still=True)
            paths.append(target)
        label = "bow" if bow_only else "renders"
        record_job(f"roof-{stage}-{label}", [ROOT / path["path"], Path(__file__).resolve()], paths,
                   dict(engine="Cycles", samples=20, frames=frames))


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    actions = {"compare": try_positions, "save": save, "export": export_viewer, "verify": verify, "neighbors": check_neighbors,
               "render": render, "bow": lambda: render(bow_only=True)}
    for operation in sys.argv[sys.argv.index("--") + 1:]:
        actions[operation]()
