"""Reopen both Glacier pairs and check the bow, hull attachment and retained stern."""
from collections import Counter
from hashlib import sha256

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

from glacier_bow_fitting import EXCHANGE, FITTING, NATIVE, OUT, OUTLINES, PARENT, VIEWS, arch, bottom, checked_parent, size, stern


def triangle_data(item):
    mesh = item.data
    mesh.calc_loop_triangles()
    world_mm = np.rint(arch.points(item) * 1000).astype("<i4")
    unique, mapped = np.unique(world_mm, axis=0, return_inverse=True)
    source = np.empty(len(mesh.loop_triangles)*3, dtype=np.int32)
    mesh.loop_triangles.foreach_get("vertices", source)
    return unique, mapped[source].reshape(-1, 3).astype("<i4")


def mesh_hash(item):
    vertices, triangles = triangle_data(item)
    triangles.sort(axis=1)
    ordered = triangles[np.lexsort(triangles.T)]
    return sha256(vertices.tobytes() + ordered.tobytes()).hexdigest()


def surface(name):
    item = arch.obj(name)
    item.data.calc_loop_triangles()
    return BVHTree.FromPolygons(arch.points(item).tolist(), [tri.vertices[:] for tri in item.data.loop_triangles], all_triangles=True)


STATIONS = ((448, 66), (448, 76), (469, 66), (469, 76))


def underside(shell):
    return [shell.ray_cast(Vector((x, y, -320)), Vector((0, 0, 1)))[0].z for x, y in STATIONS]


def hull_contacts(shell):
    fitting = surface(FITTING)
    crossings = len(fitting.overlap(shell))
    if not crossings:
        raise ValueError("The fitting misses the hull")
    stations = []
    for x, y in STATIONS:
        below, above = Vector((x, y, -320)), Vector((x, y, 360))
        up, down = Vector((0, 0, 1)), Vector((0, 0, -1))
        skin = shell.ray_cast(below, up)[0]
        low = fitting.ray_cast(below, up)[0]
        high = fitting.ray_cast(above, down)[0]
        if skin is None or low is None or high is None or not low.z < skin.z < high.z:
            raise ValueError(f"Missing attachment at {x}, {y}")
        stations.append(dict(xy_m=[x, y], hull_underneath_z_m=round(skin.z, 3),
                             fitting_below_hull_m=round(skin.z-low.z, 3), fitting_above_skin_m=round(high.z-skin.z, 3)))
    vertices, triangles = triangle_data(arch.obj(FITTING))
    edges = Counter()
    for a, b, c in triangles:
        edges.update(tuple(sorted(pair)) for pair in ((a, b), (b, c), (c, a)))
    neighbors = {i: set() for i in range(len(vertices))}
    for (a, b), faces in edges.items():
        if faces != 2 or a == b:
            raise ValueError("The fitting has a loose or non-manifold edge")
        neighbors[a].add(b)
        neighbors[b].add(a)
    visited, pending = {0}, [0]
    while pending:
        fresh = neighbors[pending.pop()] - visited
        visited.update(fresh)
        pending.extend(fresh)
    if len(visited) != len(vertices):
        raise ValueError("The fitting is disconnected")
    return dict(hull_crossing_pairs=crossings, stations=stations, closed_connected_mesh=True,
                fitting_size_xyz_m=(np.ptp(vertices, axis=0)/1000).tolist())


def stern_contacts(graph):
    shell = arch.tree(arch.SHELL)
    quarter = stern.quarter_view()
    contacts = {}
    for key in stern.GUIDES:
        name = "Aft housing " + key
        housing = arch.obj(name)
        _, _, face = size.part_masks(housing)
        surface = np.unique(arch.points(housing)[face], axis=0)
        center = PARENT["mounts"][key]["center_yz_m"]
        hub = surface[np.linalg.norm(surface[:, 1:] - center, axis=1).argmin()]
        origin = quarter.eye(*quarter.project(hub))
        hit, _, _, poly, first, _ = bpy.context.scene.ray_cast(graph, origin, quarter.direction)
        visible = hit and first == housing and housing.data.materials[housing.data.polygons[poly].material_index].name.endswith("warm recessed hub")
        if not visible or not shell.overlap(arch.tree(name)):
            raise ValueError("Lost hub or hull contact on " + name)
        contacts[key] = dict(hull_intersection=True, rear_quarter_hub_visible=True)
    return contacts


def capture(path, trial):
    arch.load(path)
    scene, graph = bpy.context.scene, bpy.context.evaluated_depsgraph_get()
    meshes = {o.name: mesh_hash(o) for o in scene.objects if o.type == "MESH" and not o.hide_render}
    outlines, shoulders = {}, {}
    for name, columns in OUTLINES.items():
        view = VIEWS[name]
        rows = []
        for x, target in columns:
            edge = bottom(view, x, target, lambda eye, direction: scene.ray_cast(graph, eye, direction)[0])
            owner = scene.ray_cast(graph, view.eye(x+.5, edge+.5), view.direction)[4]
            rows.append(dict(x=x, drawing_y=target, mesh_y=edge, offset_px=edge-target, object=owner.name))
        outlines[name] = rows
        x, y = {"painting": (223, 662), "port": (263, 543), "starboard": (1453, 546)}[name]
        hit = scene.ray_cast(graph, view.eye(x+.5, y+.5), view.direction)[4]
        shoulders[name] = dict(xy=[x, y], object=hit.name if hit else None)
    controls = arch.inspect()
    before = PARENT["retained_arch_and_hull"]
    for key in ("openings", "contacts", "plan", "doorway", "painting_blade_tip_px"):
        if controls[key] != before[key]:
            raise ValueError("Arch, blade or doorway control changed: " + key)
    shell = surface(arch.SHELL)
    result = dict(outlines=outlines, shoulder_rays=shoulders, dimensions_m=controls["dimensions_m"],
                  mesh_count=controls["mesh_count"], hull_station_z_m=[round(z, 3) for z in underside(shell)],
                  retained_arch_blade_doorway=True)
    if trial:
        result.update(attachment=hull_contacts(shell), stern=stern_contacts(graph))
        meshes.pop(FITTING)
    return meshes, result


def verify():
    checked_parent()
    formats, inherited_hashes = {}, {}
    for kind, parent, trial in (("native", size.NATIVE, NATIVE), ("exchange", size.EXCHANGE, EXCHANGE)):
        original, before = capture(parent, False)
        inherited, after = capture(trial, True)
        if original != inherited:
            raise ValueError(f"Inherited {kind} mesh changed: {[k for k in original if original[k] != inherited.get(k)]}")
        if after["mesh_count"] != before["mesh_count"]+1:
            raise ValueError("Unexpected number of trial meshes")
        if after["hull_station_z_m"] != before["hull_station_z_m"]:
            raise ValueError("Approved hull changed at an attachment station")
        inherited_hashes[kind] = inherited
        formats[kind] = dict(approved=before, trial=after)
    for stage in ("approved", "trial"):
        a, b = (formats[k][stage] for k in ("native", "exchange"))
        for field in ("outlines", "shoulder_rays", "dimensions_m"):
            if a[field] != b[field]:
                raise ValueError("Reopened formats disagree on " + field)
    native, exchange = (formats[k]["trial"] for k in ("native", "exchange"))
    differences = [abs(a[key]-b[key]) for a, b in zip(native["attachment"]["stations"], exchange["attachment"]["stations"], strict=True)
                   for key in ("hull_underneath_z_m", "fitting_below_hull_m", "fitting_above_skin_m")]
    def fitting_limits(station):
        z = station["hull_underneath_z_m"]
        return np.array([z-station["fitting_below_hull_m"], z+station["fitting_above_skin_m"]])
    for a, b in zip(native["attachment"]["stations"], exchange["attachment"]["stations"], strict=True):
        if max(abs(fitting_limits(a) - fitting_limits(b))) > .003:
            raise ValueError(f"Reopened fitting surfaces differ: {a}, {b}")
    if native["stern"] != exchange["stern"]:
        raise ValueError("Reopened stern contacts differ")
    depth = arch.read(OUT / "saddle-depth-fit.json")["selected"]
    for name, (x, _) in {"painting": (218, 706), "port": (266, 585), "starboard": (1453, 586)}.items():
        def mark(stage):
            return next(r for r in formats["native"][stage]["outlines"][name] if r["x"] == x)
        pre, post = mark("approved"), mark("trial")
        if post["object"] != FITTING or abs(post["offset_px"]) >= abs(pre["offset_px"]):
            raise ValueError(f"The fitting misses its {name} mark")
        if name in depth["offsets_px"] and post["offset_px"] != depth["offsets_px"][name]:
            raise ValueError("Saved geometry disagrees with depth fitting")
        print(name, pre["offset_px"], post["offset_px"], flush=True)
    arch.write(OUT / "measurements.json", dict(formats=formats, max_contact_difference_m=round(max(differences), 4),
                                               inherited_mesh_sha256=inherited_hashes))
