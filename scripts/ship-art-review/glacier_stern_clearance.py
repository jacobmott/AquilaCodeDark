"""Measure the reopened Glacier size trial. Distances use actual model triangles."""
from hashlib import sha256
from itertools import combinations

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

from glacier_stern_scale import EXCHANGE, FACE_MATERIALS, NATIVE, OUT, PARENT, SCALE, arch, part_masks, stern


def rounded(point, digits=3):
    return np.asarray(point, dtype=float).round(digits).tolist()


class Surface:
    def __init__(self, xyz, polygons, flat=False):
        vertices = xyz[polygons]
        self.flat = flat
        if flat:
            # Project each real triangle along the straight stern camera. Omit
            # edge-on triangles, whose edges are shared with the adjacent surface.
            vertices[:, :, 0] = 0
            u = vertices[:, 1, 1:] - vertices[:, 0, 1:]
            v = vertices[:, 2, 1:] - vertices[:, 0, 1:]
            vertices = vertices[np.abs(u[:, 0] * v[:, 1] - u[:, 1] * v[:, 0]) > 1e-12]
        self.xyz, indices = np.unique(vertices.reshape(-1, 3), axis=0, return_inverse=True)
        faces = indices.reshape(-1, 3)
        self.tree = BVHTree.FromPolygons(self.xyz.tolist(), faces.tolist(), all_triangles=True)
        if not flat:
            edges = np.concatenate((faces[:, :2], faces[:, 1:], faces[:, [2, 0]]))
            self.edges = np.unique(np.sort(edges, axis=1), axis=0)


def nearest_vertices(source, target, axis, limit, flipped=False):
    # A separating plane gives a conservative lower bound for each vertex.
    # A bounding sphere about the center alone would miss the flared lips.
    target_min = (target.xyz @ axis).min()
    signed = target_min - source.xyz @ axis
    best = limit
    witness = None
    for i in np.argsort(signed):
        if signed[i] > best + .0001:
            break
        p = source.xyz[i]
        q, _, _, distance = target.tree.find_nearest(Vector(p), best + .0001)
        if q is not None and distance < best:
            best = distance
            witness = (q[:], p) if flipped else (p, q[:])
    return best, witness


def nearest_edges(a, b, axis, best, witness):
    # For disjoint triangles an interior edge/edge pair is the only remaining
    # case after testing vertices against the opposite triangles in both directions.
    pa, pb = a.xyz @ axis, b.xyz @ axis
    ea = a.edges[pa[a.edges].max(axis=1) >= pb.min() - best - .0001]
    eb = b.edges[pb[b.edges].min(axis=1) <= pa.max() + best + .0001]
    q, end = b.xyz[eb[:, 0]], b.xyz[eb[:, 1]]
    v = end - q
    vv = np.einsum("ij,ij->i", v, v)
    low, high = np.minimum(q, end), np.maximum(q, end)
    bmin = pb[eb].min(axis=1)
    for first, second in ea:
        p, end = a.xyz[first], a.xyz[second]
        u = end - p
        box_gap = np.maximum(0, np.maximum(low - np.maximum(p, end), np.minimum(p, end) - high))
        mask = ((bmin - max(pa[first], pa[second]) <= best + .0001) &
                (np.einsum("ij,ij->i", box_gap, box_gap) <= (best + .0001) ** 2))
        if not np.any(mask):
            continue
        target = q[mask]
        sides = v[mask]
        w = p - target
        aa, bb, cc = u @ u, sides @ u, vv[mask]
        dd, ee = w @ u, np.einsum("ij,ij->i", sides, w)
        cross = np.cross(u, sides)
        denominator = np.einsum("ij,ij->i", cross, cross)
        # Parallel edge minima are attained by an endpoint, already covered.
        nonparallel = denominator > 1e-22 * aa * cc
        s = np.divide(bb * ee - cc * dd, denominator, out=np.zeros_like(bb), where=nonparallel)
        t = np.divide(aa * ee - bb * dd, denominator, out=np.zeros_like(bb), where=nonparallel)
        valid = nonparallel & (s > 0) & (s < 1) & (t > 0) & (t < 1)
        if valid.any():
            starts = p + s[valid, None] * u
            ends = target[valid] + t[valid, None] * sides[valid]
            gaps = np.linalg.norm(starts - ends, axis=1)
            index = gaps.argmin()
            if gaps[index] < best:
                best, witness = float(gaps[index]), (starts[index], ends[index])
    return best, witness


def clearance(a, b, center_a, center_b):
    axis = np.array([0., *(np.asarray(center_b) - center_a)])
    axis /= np.linalg.norm(axis)
    gap = (b.xyz @ axis).min() - (a.xyz @ axis).max()
    if gap <= 0:
        raise ValueError("Overlapping support intervals need an intersection check before reporting positive clearance")
    # Disjoint planar polygons attain their minimum at a vertex and an edge.
    # The positive separating interval also excludes containment in both cases.
    best, points = nearest_vertices(a, b, axis, 1e6)
    best, second = nearest_vertices(b, a, -axis, best, flipped=True)
    if second is not None:
        points = second
    if not a.flat:
        best, points = nearest_edges(a, b, axis, best, points)
    witness_distance = np.linalg.norm(np.asarray(points[0]) - points[1])
    if abs(witness_distance - best) > .002 or any(
            surface.tree.find_nearest(Vector(point))[3] > .002 for surface, point in zip((a, b), points)):
        raise ValueError("Closest points must lie on the measured surfaces")
    coords = [rounded(p)[1:] if a.flat else rounded(p) for p in points]
    return dict(gap_m=round(best, 3), nearest_points_m=coords)


def lower_bow():
    # Replay round 242's lower-bow marks, plus one neighboring column on each
    # side. The old measurements used integer pixel centers in these frames.
    scene, graph = bpy.context.scene, bpy.context.evaluated_depsgraph_get()
    result = {}
    for name in ("painting", "port"):
        prior = arch.DRAWN["lower_bow"][name]
        view = arch.VIEWS[name]
        edges = []
        for x in (prior["x"] - 4, prior["x"], prior["x"] + 4):
            for y in range(prior["drawing_y"] + 25, prior["blend_y"] - 70, -1):
                if scene.ray_cast(graph, view.eye(x + .5, y + .5), view.direction)[0]:
                    edges.append([x, y])
                    break
        if len(edges) != 3 or abs(edges[1][1] - prior["blend_y"]) > 1:
            raise ValueError(f"Lower bow contradicts its saved {name} check: {edges}")
        result[name] = dict(model_edges_px=edges, drawing_y_px=prior["drawing_y"])
    return result


def pairs_and_mounts(scale):
    shell = arch.tree(arch.SHELL)
    quarter = stern.quarter_view()
    graph = bpy.context.evaluated_depsgraph_get()
    scene = bpy.context.scene
    regions, centers, seats, mounts = {}, {}, {}, {}
    for key in stern.GUIDES:
        item = arch.obj("Aft housing " + key)
        mesh = item.data
        mesh.calc_loop_triangles()
        xyz = arch.points(item)
        triangles = np.array([p.vertices[:] for p in mesh.loop_triangles])
        faces = np.array([mesh.materials[p.material_index].name in FACE_MATERIALS for p in mesh.loop_triangles])
        root, _, mouth = part_masks(item)
        positions = xyz[root]
        center = (positions[:, 1:].min(0) + positions[:, 1:].max(0)) / 2
        centers[key] = center
        seats[key] = dict(cy=center[0], cz=center[1], rim=-xyz[:, 0].min(), join=-positions[:, 0].min(),
                          radius=PARENT["proof"]["candidate"]["blend"][key]["guide_radius_m"] * scale)
        regions[key] = dict(housing=Surface(xyz, triangles), rim=Surface(xyz, triangles[faces]),
                            stern_rim=Surface(xyz, triangles[faces], flat=True))
        hit_shell = bool(regions[key]["housing"].tree.overlap(shell))
        front = np.unique(xyz[mouth], axis=0)
        radial = np.linalg.norm(front[:, 1:] - center, axis=1)
        hub = front[radial.argmin()]
        eye = quarter.eye(*quarter.project(hub))
        hit, _, _, polygon, first, _ = scene.ray_cast(graph, eye, quarter.direction)
        hub_visible = hit and first == item and mesh.materials[mesh.polygons[polygon].material_index].name.endswith("warm recessed hub")
        crest = front[np.abs(radial - .825 * seats[key]["radius"]) < .001]
        if len(crest) != stern.COUNT:
            raise ValueError(f"Cannot identify the entire crest on {item.name}")
        crest_hits = {}
        for view_name, view in (("stern", arch.VIEWS["stern"]), ("quarter", quarter)):
            visible = 0
            for point in crest:
                eye = view.eye(*view.project(point))
                first = scene.ray_cast(graph, eye, view.direction)[4]
                visible += first == item
            crest_hits[view_name] = visible
        mounts[key] = dict(hull_intersection=hit_shell, center_yz_m=rounded(center),
                           face_span_xyz_m=rounded(np.ptp(xyz[mouth], axis=0), 5),
                           hub_visible_at_quarter=bool(hub_visible), crest_hits_of_192=crest_hits,
                           front_intersects_main_shell=bool(regions[key]["rim"].tree.overlap(shell)))
        if not hit_shell or not mounts[key]["hub_visible_at_quarter"]:
            raise ValueError(f"Lost hull contact or hidden quarter-view hub: {key} {mounts[key]}")
    pairs = {}
    for left, right in combinations(centers, 2):
        pairs[f"{left}/{right}"] = {name: clearance(region, regions[right][name], centers[left], centers[right])
                                   for name, region in regions[left].items()}
    profiles = stern.capture(seats)
    for key, row in profiles.items():
        parent = PARENT["proof"]["candidate"]["blend"][key]
        if row["base_sha256"] != parent["base_sha256"] or row["base_vertex_count"] != 168:
            raise ValueError(f"Root moved: {key}")
        if min(row["visible_of_144"]) != 144 or max(abs(np.array(row["six_depths_m"]) - parent["six_depths_m"])) > .025:
            raise ValueError(f"Face obscured or relief changed: {key}")
        mounts[key]["fixed_vertices"] = row["base_vertex_count"]
        mounts[key]["base_sha256"] = row["base_sha256"]
    if arch.inspect() != PARENT["proof"]["retained_arch_and_hull"]:
        raise ValueError("Hull dimensions, arch, port blade, crossings or doorway changed")
    return dict(pairs=pairs, mounts=mounts, profiles=profiles, lower_bow=lower_bow())


def verify():
    results = {}
    for name, path, scale in (("approved", stern.NATIVE, 1.), ("approved_exchange", stern.EXCHANGE, 1.),
                              ("native", NATIVE, SCALE), ("exchange", EXCHANGE, SCALE)):
        arch.load(path)
        results[name] = pairs_and_mounts(scale)
        print(f"Measured {name}, all 21 pairs", flush=True)
    a, a_glb, n, e = results.values()
    comparisons = {}
    for key in stern.GUIDES:
        base = a["mounts"][key]
        trial = n["mounts"][key]
        if base != a_glb["mounts"][key] or trial != e["mounts"][key] or trial["center_yz_m"] != base["center_yz_m"]:
            raise ValueError(f"Reopened widths or centers differ: {key}")
        if trial["front_intersects_main_shell"] != base["front_intersects_main_shell"]:
            raise ValueError(f"New rim/hull intersection: {key}")
        if not np.allclose(trial["face_span_xyz_m"], np.array(base["face_span_xyz_m"]) * [1., SCALE, SCALE], atol=.0002):
            raise ValueError(f"Incorrect face scaling: {key}")
        comparisons[key] = rounded(np.array(trial["face_span_xyz_m"]) / base["face_span_xyz_m"], 5)
    for native, exchange in ((a, a_glb), (n, e)):
        for pair, metrics in native["pairs"].items():
            for metric, measured in metrics.items():
                if abs(measured["gap_m"] - exchange["pairs"][pair][metric]["gap_m"]) > .003:
                    raise ValueError(f"Saved files disagree: {pair}, {metric}")
        if native["profiles"] != exchange["profiles"] or not a["lower_bow"] == native["lower_bow"] == exchange["lower_bow"]:
            raise ValueError("Reopened profiles or lower bow differ")
    for label in ("native", "exchange"):
        source = PARENT[label]
        if sha256((arch.ROOT / source["path"]).read_bytes()).hexdigest() != source["sha256"]:
            raise ValueError("Approved source changed")
    arch.write(OUT / "measurements.json", dict(formats=results, actual_span_factors_xyz=comparisons,
               inherited_controls=PARENT["proof"]["retained_arch_and_hull"]))
