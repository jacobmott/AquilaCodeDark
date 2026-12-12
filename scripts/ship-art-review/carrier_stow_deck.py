"""Keep the original painted triangles removed from each socket as its closing hatch."""

from collections import defaultdict
import json

import numpy as np

from carrier_battery_hull import ROOT, record
from carrier_combat_exchange import unpack
from carrier_flush_deck import Pocket, rewrite
from carrier_flush_geometry import B, rim, strip
from carrier_rig_geometry import Gltf
from hangar_mesh import carve, read_array

FLOOR = -78.0
TRAVEL = 68.0


def gltf(doc, data):
    result = Gltf()
    result.doc, result.data = doc, bytearray(data)
    return result


def clean_buffers(asset):
    """Retain used binary views, including the original embedded images."""
    doc = asset.doc
    used = set()
    for mesh in doc["meshes"]:
        for p in mesh["primitives"]:
            used.update([p["indices"], *p["attributes"].values()])
    for clip in doc.get("animations", []):
        for s in clip["samplers"]:
            used.update([s["input"], s["output"]])
    order = sorted(used)
    lookup = {n: i for i, n in enumerate(order)}
    for m in doc["meshes"]:
        for p in m["primitives"]:
            p["indices"] = lookup[p["indices"]]
            p["attributes"] = {k: lookup[n] for k, n in p["attributes"].items()}
    for clip in doc.get("animations", []):
        for s in clip["samplers"]:
            for k in ("input", "output"):
                s[k] = lookup[s[k]]
    doc["accessors"] = [doc["accessors"][n] for n in order]
    refs = [*doc["accessors"], *doc.get("images", [])]
    order = sorted({r["bufferView"] for r in refs})
    lookup = {n: i for i, n in enumerate(order)}
    out = bytearray()
    for n in order:
        v = doc["bufferViews"][n]
        start = v.get("byteOffset", 0)
        out.extend(bytes(-len(out) % 4))
        v["byteOffset"] = len(out)
        out.extend(asset.data[start : start + v["byteLength"]])
    for r in refs:
        r["bufferView"] = lookup[r["bufferView"]]
    doc["bufferViews"] = [doc["bufferViews"][n] for n in order]
    asset.data = out


def surface_mesh(asset, name, chunks):
    primitives = []
    for (material, attrs), groups in chunks.items():
        attributes = {}
        for key in attrs:
            values = np.concatenate([entry[key] for entry in groups])
            kind = {2: "VEC2", 3: "VEC3", 4: "VEC4"}[values.shape[1]]
            attributes[key] = asset.array(values, kind, 34962, bounds=key == "POSITION")
        primitives.append(
            dict(
                attributes=attributes,
                material=material,
                indices=asset.array(np.arange(len(values)), "SCALAR", 34963, True),
            )
        )
    mesh = len(asset.doc["meshes"])
    asset.doc["meshes"].append(dict(name=name, primitives=primitives))
    return mesh


def shield_skin(ship, source, folder):
    """The force field follows the intact exterior, across every open or closed turret hatch."""
    path = ROOT / source["exchange"]["path"]
    assert record(path) == source["exchange"]
    doc, payload = unpack(path)
    binary = bytearray(payload)
    vertices, normals, indices = [], [], []
    offset = 0
    for node in doc["nodes"]:
        translation = np.asarray(node.get("translation", [0, 0, 0]), dtype="<f4")
        for original in doc["meshes"][node["mesh"]]["primitives"]:
            part = dict(original, attributes=dict(original["attributes"]))
            positions = read_array(doc, binary, part["attributes"]["POSITION"]) + translation
            positions = carve(doc, binary, part, positions, ship)
            if positions is None:
                continue
            vertices.append(positions)
            normals.append(read_array(doc, binary, part["attributes"]["NORMAL"]))
            indices.append(read_array(doc, binary, part["indices"]).ravel().astype("<u4") + offset)
            offset += len(positions)
    shell = Gltf()
    name = ship + "Shield"
    shell.doc["materials"].append(dict(name="ShieldSurface"))
    attributes = dict(
        POSITION=shell.array(np.concatenate(vertices), bounds=True, target=34962),
        NORMAL=shell.array(np.concatenate(normals), target=34962),
    )
    faces = shell.array(np.concatenate(indices), "SCALAR", integer=True, target=34963)
    shell.doc["meshes"].append(
        dict(name=name, primitives=[dict(attributes=attributes, indices=faces, material=0)])
    )
    shell.node(name, mesh=0)
    shell.write(folder / (name + ".glb"))


def build_deck(ship, folder, stations, source, atlas, rough):
    path = ROOT / source["exchange"]["path"]
    assert record(path) == source["exchange"]
    doc, buf = unpack(path)
    hull = gltf(doc, buf)
    patches = {name: defaultdict(list) for name in stations}
    pockets = {n: Pocket(s, floor=FLOOR) for n, s in stations.items()}
    names = {p: n for n, p in pockets.items()}
    area = [0.0, 0.0, 0.0]

    def area_of(v):
        return 0.5 * np.linalg.norm(np.cross(v[:, 1] - v[:, 0], v[:, 2] - v[:, 0]), axis=1).sum()

    for node in doc["nodes"]:
        t = np.array(node.get("translation", [0, 0, 0]))
        m = doc["meshes"][node["mesh"]]
        kept = []
        for prim in m["primitives"]:
            attrs = {k: read_array(doc, hull.data, n) for k, n in prim["attributes"].items()}
            positions = (attrs["POSITION"] + t) @ B
            ids = read_array(doc, hull.data, prim["indices"]).reshape(-1, 3)
            area[0] += area_of(positions[ids])
            captured = defaultdict(lambda: [[], []])

            def store(pocket, ids, poly):
                data = captured[pocket]
                for j in range(1, len(poly) - 1):
                    data[0].extend((ids, ids, ids))
                    data[1].extend((poly[0], poly[j], poly[j + 1]))

            if rewrite(doc, hull.data, prim, t, pockets.values(), store):
                kept.append(prim)
                xyz = read_array(doc, hull.data, prim["attributes"]["POSITION"])
                tris = read_array(doc, hull.data, prim["indices"]).reshape(-1, 3)
                area[1] += area_of(xyz[tris].astype(float))
            for pocket, (indices, weights) in captured.items():
                ids = np.asarray(indices)
                weights = np.asarray(weights)

                def blend(values):
                    return np.einsum("ij,ijk->ik", weights, values[ids])

                world = blend(positions)
                area[2] += area_of(world.reshape(-1, 3, 3))
                local = (world - pocket.center) @ pocket.axes / pocket.unit
                mesh = {"POSITION": local @ B.T * 0.01}
                for k, v in attrs.items():
                    if k == "POSITION":
                        continue
                    values = blend(v)
                    if k in ("NORMAL", "TANGENT"):
                        direction = values[:, :3] @ B @ pocket.axes @ B.T
                        values[:, :3] = direction / np.maximum(
                            1e-12, np.linalg.norm(direction, axis=1, keepdims=True)
                        )
                        if k == "TANGENT":
                            values[:, 3] = np.where(values[:, 3] < 0, -1.0, 1.0)
                    mesh[k] = values
                patches[names[pocket]][prim["material"], tuple(attrs)].append(mesh)
        m["primitives"] = kept
    nodes = [n for n in doc["nodes"] if doc["meshes"][n["mesh"]]["primitives"]]
    meshes = [doc["meshes"][n["mesh"]] for n in nodes]
    for i, n in enumerate(nodes):
        n["mesh"] = i
    doc.update(nodes=nodes, meshes=meshes, scenes=[dict(nodes=list(range(len(nodes))))], scene=0)
    clean_buffers(hull)
    hull.write(folder / "deck.glb")
    # The review uses the hull's original paint. Unreal links the hatch slots to its existing imported materials.
    panels = Gltf()
    panels.doc["materials"] = [dict(name=f"PatchSlot{i:03}") for i in range(len(doc["materials"]))]
    wells = Gltf()
    wells.material(atlas, rough, ship + "Well")
    refs = {}
    for n, p in pockets.items():
        panel_name = "Hatch" + n[3:]
        refs[n] = surface_mesh(hull, panel_name, patches[n])
        panels.node(panel_name, mesh=surface_mesh(panels, panel_name, patches[n]))
        # The operating turntable descends into this bore. Its mouth fits the previously accepted flush fit.
        strip(p.surface, rim(62.5, -2.05), rim(60.3, -2.05), 1)
        strip(p.surface, rim(60.3, -2.05), rim(63.0, -3.2), 1)
        strip(p.surface, rim(63.0, -3.2), rim(63.0, FLOOR), 1)
        p.surface.face(rim(63.0, FLOOR), 6)
        meshname = "Well" + n[3:]
        wells.node(meshname, mesh=wells.mesh(meshname, p.surface))
    panels.write(folder / (ship + "Panels.glb"))
    wells.write(folder / (ship + "Wells.glb"))
    assert abs(area[0] - area[1] - area[2]) / area[0] < 5e-7, area
    (folder / "surface-check.json").write_text(
        json.dumps(
            dict(
                original_m2=area[0],
                outside_m2=area[1],
                hatches_m2=area[2],
                error_fraction=abs(area[0] - area[1] - area[2]) / area[0],
                hatches=len(refs),
            ),
            indent=2,
        ),
        encoding="utf8",
    )
    hull.write(folder / "deck-and-panels.glb")
    return refs
