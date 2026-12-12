"""Cut each swivel socket in the original painted hull, preserving interpolated texture coordinates."""

import json
import struct

import numpy as np

from boarding_review_mesh import chunk
from carrier_combat_exchange import unpack
from carrier_flush_geometry import B, CUT, FLOOR, HINGE, NORMALS, SIDES, rim, strip
from carrier_rig_geometry import Shape
from hangar_mesh import append_array, read_array

PLANES = np.vstack((NORMALS, [[0, 0, -1], [0, 0, 1]]))
IDENTITY = np.identity(3)


class Pocket:
    def __init__(self, station, floor=FLOOR):
        self.limits = np.array([CUT] * SIDES + [-floor, HINGE + 64])
        self.center = np.array(station["center"])
        self.axes = np.array(station["axes"])
        self.unit = station["metres_per_unit"]
        self.surface = Shape()
        self.edges = 0
        self.faces = 0
        # Cut bounding box in hull coordinates, including the tilted top and floor.
        ends = np.vstack((rim(CUT, floor), rim(CUT, HINGE + 64)))
        world = self.world(ends)
        self.lo = world.min(0) - 0.0001
        self.hi = world.max(0) + 0.0001

    def world(self, local):
        return self.center + (local * self.unit) @ self.axes.T

    def subtract(self, poly, coords, capture=None):
        """Clip a source polygon in barycentric coordinates. Reuse its exact cut edge for the pocket lip."""
        distance = coords @ PLANES.T - self.limits
        pd = poly @ distance
        if np.any(pd.min(0) > 1e-8):
            return [poly]
        exterior = []
        for plane in np.flatnonzero(pd.max(0) > 1e-8):
            d = poly @ distance[:, plane]
            if d.max() <= 1e-8:
                continue
            if d.min() >= 0:
                return exterior + [poly]
            inside, outside = [], []
            for i, p in enumerate(poly):
                q = poly[i - 1]
                if d[i] * d[i - 1] < 0:
                    midpoint = q + (p - q) * (d[i - 1] / (d[i - 1] - d[i]))
                    inside.append(midpoint)
                    outside.append(midpoint)
                if d[i] <= 0:
                    inside.append(p)
                if d[i] >= 0:
                    outside.append(p)
            if len(outside) >= 3:
                exterior.append(np.array(outside))
            if len(inside) < 3:
                return exterior
            poly = np.array(inside)
        if capture is not None:
            capture(self, poly)
        self.faces += 1
        local = poly @ coords
        up = np.cross(coords[1] - coords[0], coords[2] - coords[0])[2]
        if up > 0:
            pds = poly @ distance[:, :SIDES]
            for i, a in enumerate(local):
                b = local[i - 1]
                if not np.any((abs(pds[i]) < 1e-5) & (abs(pds[i - 1]) < 1e-5)):
                    continue
                if np.linalg.norm(a[:2] - b[:2]) < 1e-6:
                    continue

                def lip(v):
                    return [v[0] * 62.5 / CUT, v[1] * 62.5 / CUT, -2.05]

                # Two-sided paint at a stepped outer edge also covers the underside of a thin original plate.
                pts = [b, a, lip(a), lip(b)]
                self.surface.face(pts, 0)
                self.surface.face(list(reversed(pts)), 0)
                self.edges += 1
        return exterior

    def lining(self, combined):
        assert self.edges and self.faces
        strip(self.surface, rim(62.5, -2.05), rim(60.3, -2.05), 1)
        strip(self.surface, rim(60.3, -2.05), rim(60.3, FLOOR), 1)
        self.surface.face(rim(60.3, FLOOR), 6)
        for tri, tile in zip(self.surface.triangles, self.surface.tiles):
            # Gltf.mesh writes local units divided by 100. These triangles already occupy hull metres.
            combined.triangle(*(self.world(np.asarray(tri)) * 100), tile)


def rewrite(doc, binary, primitive, translation, pockets, capture=None):
    attr = primitive["attributes"]
    positions = read_array(doc, binary, attr["POSITION"])
    world = (positions + translation) @ B
    idx = read_array(doc, binary, primitive["indices"]).reshape(-1, 3)
    faces = world[idx]
    lo, hi = faces.min(1), faces.max(1)
    possible = {}
    for p in pockets:
        candidates = np.flatnonzero(np.all((hi >= p.lo) & (lo <= p.hi), axis=1))
        for i in candidates:
            possible.setdefault(i, []).append(p)
    if not possible:
        return True
    keep = np.ones(len(idx), bool)
    added = []
    sources = []
    weights = []
    for i, local_pockets in possible.items():
        pieces = [IDENTITY]
        for p in local_pockets:
            coords = (faces[i] - p.center) @ p.axes / p.unit
            sink = (lambda pocket, weights: capture(pocket, idx[i], weights)) if capture is not None else None
            pieces = [fragment for poly in pieces for fragment in p.subtract(poly, coords, sink)]
            if not pieces:
                break
        if len(pieces) == 1 and pieces[0] is IDENTITY:
            continue
        keep[i] = False
        for poly in pieces:
            ids = []
            for w in poly:
                j = w.argmax()
                if w[j] > 1 - 1e-9:
                    ids.append(idx[i, j])
                else:
                    ids.append(len(positions) + len(weights))
                    sources.append(idx[i])
                    weights.append(w)
            added.extend(
                (ids[0], ids[j], ids[j + 1])
                for j in range(1, len(ids) - 1)
                if len({ids[0], ids[j], ids[j + 1]}) == 3
            )
    if keep.all():
        return True
    indices = np.vstack((idx[keep], np.asarray(added, dtype="<u4").reshape(-1, 3))).astype("<u4")
    if not len(indices):
        return False
    primitive["indices"] = append_array(doc, binary, indices.ravel(), "SCALAR", 5125)
    if weights:
        ws = np.asarray(weights)
        ids = np.asarray(sources)
        for name, n in list(attr.items()):
            spec = doc["accessors"][n]
            values = read_array(doc, binary, n)
            extra = np.einsum("ij,ijk->ik", ws, values[ids])
            if name in ("NORMAL", "TANGENT"):
                extra[:, :3] /= np.maximum(1e-12, np.linalg.norm(extra[:, :3], axis=1, keepdims=True))
                if name == "TANGENT":
                    extra[:, 3] = np.sign(extra[:, 3])
            result = np.vstack((values, extra)).astype("<f4")
            attr[name] = append_array(doc, binary, result, spec["type"], 5126)
            if name == "POSITION":
                doc["accessors"][attr[name]].update(min=result.min(0).tolist(), max=result.max(0).tolist())
    return True


def cut(source, stations, dest):
    doc, raw = unpack(source)
    binary = bytearray(raw)
    pockets = [Pocket(s) for s in stations.values()]
    assert len(doc["meshes"]) == len({n["mesh"] for n in doc["nodes"]}) == len(doc["nodes"])
    for node in doc["nodes"]:
        mesh = doc["meshes"][node["mesh"]]
        t = np.asarray(node.get("translation", [0, 0, 0]))
        mesh["primitives"] = [p for p in mesh["primitives"] if rewrite(doc, binary, p, t, pockets)]
    nodes = [n for n in doc["nodes"] if doc["meshes"][n["mesh"]]["primitives"]]
    meshes = [doc["meshes"][n["mesh"]] for n in nodes]
    for i, n in enumerate(nodes):
        n["mesh"] = i
    doc.update(nodes=nodes, meshes=meshes, scenes=[{"nodes": list(range(len(nodes)))}], scene=0)
    doc["buffers"][0]["byteLength"] = len(binary)
    body = chunk(b"JSON", json.dumps(doc, separators=(",", ":")).encode(), b" ") + chunk(
        b"BIN\0", bytes(binary), b"\0"
    )
    dest.write_bytes(struct.pack("<4sII", b"glTF", 2, len(body) + 12) + body)
    lining = Shape()
    for p in pockets:
        p.lining(lining)
    return lining, {name: dict(cut_faces=p.faces, joined_edges=p.edges) for name, p in zip(stations, pockets)}
