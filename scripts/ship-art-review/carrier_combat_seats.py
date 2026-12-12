"""Recheck the authored gun positions against the accepted Blender scenes. Run with Blender -b -P."""
from hashlib import file_digest
import json
import math
from pathlib import Path
import struct

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
PLAN = ROOT / "Docs/Plans/ShipHulls/carrier-combat-mounts.json"
SOURCES = ROOT / "Docs/Testing/research-battleship-delta-clean-finish.json"
UP = Vector((0, 0, 1))


def surface_tree(source, include=None):
    paths = {}
    for kind in ("native", "exchange"):
        path = ROOT / source[kind]["path"]
        with path.open("rb") as stream:
            assert file_digest(stream, "sha256").hexdigest() == source[kind]["sha256"], path
        paths[kind] = path
    with paths["exchange"].open("rb") as stream:
        stream.seek(12)
        size, tag = struct.unpack("<I4s", stream.read(8))
        assert tag == b"JSON"
        names = [node["name"] for node in json.loads(stream.read(size))["nodes"]]
    bpy.ops.wm.open_mainfile(filepath=str(paths["native"]))
    graph = bpy.context.evaluated_depsgraph_get()
    vertices, triangles, labels = [], [], []
    offset = 0
    for index, name in enumerate(names):
        if include is not None and not include(name):
            continue
        obj = bpy.data.objects[name].evaluated_get(graph)
        mesh = obj.to_mesh()
        mesh.calc_loop_triangles()
        local = np.empty(len(mesh.vertices) * 3, dtype=np.float32)
        mesh.vertices.foreach_get("co", local)
        matrix = np.asarray(obj.matrix_world)
        vertices.append(local.reshape(-1, 3) @ matrix[:3, :3].T + matrix[:3, 3])
        faces = np.empty(len(mesh.loop_triangles) * 3, dtype=np.int32)
        mesh.loop_triangles.foreach_get("vertices", faces)
        triangles.append(faces.reshape(-1, 3) + offset)
        labels.extend([index] * len(mesh.loop_triangles))
        offset += len(mesh.vertices)
        obj.to_mesh_clear()
    points = np.concatenate(vertices)
    tree = BVHTree.FromPolygons(points.tolist(), np.concatenate(triangles).tolist(), all_triangles=True)
    return tree, names, labels, float(np.ptp(points[:, 0]))


def measure(tree, names, labels, xy, yaw, length, gun):
    def top(x, y):
        pos, _, idx, _ = tree.ray_cast(Vector((x, y, 500)), -UP, 800)
        if pos is None:
            raise ValueError(f"No deck under {x}, {y}")
        return pos, names[labels[idx]]

    x, y = xy
    center, support = top(x, y)
    scale = .40 * length / 1360
    inset = .85 * length / 1360
    angles = [i * math.tau / 32 for i in range(32)]
    rim = [top(x + 25 * scale * math.cos(a), y + 25 * scale * math.sin(a))[0] for a in angles]
    samples = np.array([pt - center for pt in rim])
    dx, dy = np.linalg.lstsq(samples[:, :2], samples[:, 2], rcond=None)[0]
    normal = Vector((-dx, -dy, 1)).normalized()
    heading = Vector((math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), 0))
    forward = (heading - normal * normal.dot(heading)).normalized()
    side = normal.cross(forward)

    def surface_offset(point):
        p, _, _, _ = tree.ray_cast(point + 12 * normal, -normal, 50)
        if p is None:
            raise ValueError(f"Unsupported rim near {xy}")
        return (point - p).dot(normal)

    gaps = [surface_offset(center + 25 * scale * (math.cos(a) * forward + math.sin(a) * side)) - inset
            for a in angles]
    if gun and max(gaps) > .03:
        raise ValueError(f"Floating gun at {xy}: {max(gaps):.3f} m")
    return dict(name=support, z=round(center.z, 5), normal=[round(v, 8) for v in normal],
                forward=[round(v, 8) for v in forward], max_foot_gap_m=round(max(gaps), 4))


if __name__ == "__main__":
    plan = json.loads(PLAN.read_bytes())
    sources = json.loads(SOURCES.read_bytes())
    for ship, item in plan["ships"].items():
        source = sources["model" if ship == "Delta" else "glacier"]
        tree, names, labels, length = surface_tree(source)
        item["hull_sha256"] = source["exchange"]["sha256"]
        item["length_m"] = round(length, 5)
        for seat in item["seats"]:
            seat["surface"] = measure(tree, names, labels, seat["xy"], seat["yaw"], length,
                                      seat["name"].startswith("Gun"))
        print(ship, "gun seats", 30, "worst signed gap",
              max(s["surface"]["max_foot_gap_m"] for s in item["seats"][:30]))
    PLAN.write_bytes((json.dumps(plan, ensure_ascii=False, indent=2) + "\n").encode())
