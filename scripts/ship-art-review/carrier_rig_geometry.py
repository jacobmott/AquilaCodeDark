"""Shared mechanical parts and two finishes taken from the local carrier artwork."""

from io import BytesIO
import math
import struct

import numpy as np
from PIL import Image, ImageDraw

from boarding_review_mesh import chunk
from carrier_combat_exchange import unpack

NAMES = ("BurstTurret", "KineticCannon", "PlasmaCaster", "PulseRepeater")
TIPS = ((57.4, 15, 19), (69, 0, 21), (39, 0, 23), (40, 0, 19))


def hull_tile(doc, binary, material):
    slot = doc["materials"][material]["pbrMetallicRoughness"]["baseColorTexture"]["index"]
    image = doc["images"][doc["textures"][slot]["source"]]
    view = doc["bufferViews"][image["bufferView"]]
    start = view.get("byteOffset", 0)
    return Image.open(BytesIO(binary[start : start + view["byteLength"]])).convert("RGB"), image["name"]


def skin(source, glacier):
    hull, binary = unpack(source)
    plate, name = hull_tile(hull, binary, 12 if glacier else 17)
    dark, detail = hull_tile(hull, binary, 38 if glacier else 8)
    atlas = Image.new("RGB", (1024, 512))
    rough = Image.new("RGB", atlas.size)
    colors = (
        [
            (207, 219, 225),
            (45, 64, 83),
            (125, 160, 186),
            (109, 222, 239),
            (68, 105, 150),
            (214, 232, 237),
            (84, 109, 129),
            (53, 75, 99),
        ]
        if glacier
        else [
            (220, 208, 181),
            (55, 52, 48),
            (167, 128, 83),
            (252, 184, 83),
            (101, 91, 75),
            (223, 201, 159),
            (126, 102, 72),
            (71, 66, 61),
        ]
    )
    # Each tile retains recognizable hull panel work; only the plate gets an asymmetrical livery stripe.
    for i, color in enumerate(colors):
        ref = plate if i in (0, 4, 5) else dark
        raw = ref.resize((256, 256), Image.Resampling.LANCZOS).convert("L")
        lum = np.asarray(raw, dtype=float)
        grain = lum - np.median(lum)
        img = Image.fromarray(
            np.clip(
                np.asarray(color)[None, None, :] + grain[:, :, None] * (0.57 if i in (0, 4) else 0.30), 0, 255
            ).astype("uint8")
        )
        pen = ImageDraw.Draw(img)
        if i == 0:
            if glacier:
                pen.polygon([(158, 0), (188, 0), (80, 255), (50, 255)], fill=colors[4])
                pen.line([(194, 0), (86, 255)], fill=colors[5], width=4)
            else:
                pen.line([(28, 0), (28, 116), (69, 145), (69, 255)], fill=colors[2], width=9)
                pen.line([(38, 0), (38, 111), (79, 140), (79, 255)], fill=colors[1], width=3)
        elif i == 4:
            for x in (38, 90, 142):
                pen.line([(x, 218), (x + 18, 191)], fill=colors[5], width=4)
        x = (i % 4) * 256
        y = (i // 4) * 256
        atlas.paste(img, (x, y))
        rough.paste(
            (255, (120, 149, 91, 93, 131, 112, 92, 156)[i], (148, 181, 212, 27, 135, 181, 208, 149)[i]),
            (x, y, x + 256, y + 256),
        )
    return atlas, rough, [name, detail]


def read_array(doc, binary, index):
    a = doc["accessors"][index]
    v = doc["bufferViews"][a["bufferView"]]
    dtype = {5126: "<f4", 5125: "<u4", 5123: "<u2", 5121: "u1"}[a["componentType"]]
    width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[a["type"]]
    return np.frombuffer(
        binary, dtype=dtype, count=a["count"] * width, offset=v.get("byteOffset", 0) + a.get("byteOffset", 0)
    ).reshape((-1, width))


class Shape:
    def __init__(self):
        self.triangles = []
        self.tiles = []

    def triangle(self, a, b, c, tile):
        self.triangles.append((a, b, c))
        self.tiles.append(tile)

    def face(self, points, tile):
        for i in range(1, len(points) - 1):
            self.triangle(points[0], points[i], points[i + 1], tile)

    def spindle(self, a, b, r0, r1, tile, sides=32):
        a, b = np.array(a, float), np.array(b, float)
        axis = (b - a) / np.linalg.norm(b - a)
        right = np.cross(axis, [1, 0, 0] if abs(axis[0]) < 0.8 else [0, 1, 0])
        right /= np.linalg.norm(right)
        up = np.cross(axis, right)
        ring = np.array(
            [right * math.cos(math.tau * i / sides) + up * math.sin(math.tau * i / sides) for i in range(sides)]
        )
        low, high = a + r0 * ring, b + r1 * ring
        self.face(low[::-1], tile)
        self.face(high, tile)
        for i in range(sides):
            j = (i + 1) % sides
            self.face([low[i], low[j], high[j], high[i]], tile)

    def panel(self, x, y, z, sx, sy, sz, tile):
        r = min(sx, sy) * 0.19
        outline = [
            (-sx / 2 + r, -sy / 2),
            (sx / 2 - r, -sy / 2),
            (sx / 2, -sy / 2 + r),
            (sx / 2, sy / 2 - r),
            (sx / 2 - r, sy / 2),
            (-sx / 2 + r, sy / 2),
            (-sx / 2, sy / 2 - r),
            (-sx / 2, -sy / 2 + r),
        ]
        lo = [(x + a, y + b, z - sz / 2) for a, b in outline]
        hi = [(x + a, y + b, z + sz / 2) for a, b in outline]
        self.face(lo[::-1], tile)
        self.face(hi, tile)
        for i in range(8):
            j = (i + 1) % 8
            self.face([lo[i], lo[j], hi[j], hi[i]], tile)


def mechanisms():
    base, piston, cap, fork = (Shape() for _ in range(4))
    # Fixed base shares the original fitting pivot (-9,0,-8). The sliding parts use its center.
    base.spindle((-9, 0, -8), (-9, 0, -6.6), 25, 25, 1)
    base.spindle((-9, 0, -6.6), (-9, 0, -5.4), 25, 23.8, 2)
    for a, b, r, t in (
        (0, 7, 20.5, 2),
        (7, 70, 19.8, 6),
        (70, 74, 20.2, 4),
        (74, 96, 19.8, 6),
        (96, 100, 20.5, 2),
    ):
        piston.spindle((0, 0, a), (0, 0, b), r, r, t)
    cap.spindle((0, 0, 0), (0, 0, 4), 24, 25, 1)
    cap.spindle((0, 0, 4), (0, 0, 6), 25, 22.8, 2)
    cap.panel(0, 0, 6.6, 24, 89, 5.2, 0)
    for side in (-1, 1):
        # The center stays open. The axle ends sit outside the rotating gun.
        fork.panel(0, side * 41, 48, 13, 6, 96, 0)
        fork.panel(0, side * 44.2, 47, 5, 1.2, 72, 2)
        fork.panel(0, side * 41, 92, 15, 8, 16, 4)
    return {"DeckFoot": base, "LiftSleeve": piston, "BearingCap": cap, "OpenFork": fork}


def heads(source):
    doc, binary = unpack(source)
    result = {}
    specs = {}
    for mesh in doc["meshes"]:
        name = next(name for name in NAMES if name in mesh["name"])
        shape = Shape()
        for primitive in mesh["primitives"]:
            original = read_array(doc, binary, primitive["attributes"]["POSITION"]).astype(float)
            points = original[:, [0, 2, 1]] * 100
            points[:, 1] *= -1
            tris = read_array(doc, binary, primitive["indices"]).reshape(-1, 3)
            finish = doc["materials"][primitive["material"]]["name"].split("·")[-1].strip().split(".")[0]
            tile = {"Plating": 0, "Bearing": 1, "Trim": 2, "Lamp": 3, "Chip": 4}[finish]
            for ids in tris:
                tri = points[ids]
                # Only the three complete circular mounting rings move to the new bearing.
                heights = np.min(np.abs(tri[:, 2, None] - np.array([-8, -3, 0, 6])), axis=1)
                radii = np.hypot(tri[:, 0] + 9, tri[:, 1])
                rings = np.min(np.abs(radii[:, None] - np.array([21, 22, 25, 28])), axis=1)
                if np.max(heights) < 0.01 and np.max(rings) < 0.025:
                    continue
                shape.triangle(*tri, tile)
        xyz = np.asarray(shape.triangles)
        idx = NAMES.index(name)
        pivot = np.array([0.5 * (xyz[:, :, 0].min() + xyz[:, :, 0].max()), 0, TIPS[idx][2]])
        xyz -= pivot
        extent = np.abs(xyz).max(axis=(0, 1))
        shape.triangles = xyz.tolist()
        assert extent[1] < 37, (name, extent)
        for side in (-1, 1):
            shape.spindle((0, side * (min(15, extent[1] - 2)), 0), (0, side * 45, 0), 6.5, 6.5, 1, 24)
            shape.spindle((0, side * 45, 0), (0, side * 46.5, 0), 8, 7.4, 2, 24)
            shape.spindle((0, side * 46.5, 0), (0, side * 47, 0), 4.8, 4.8, 4, 20)
        result["Head" + name] = shape
        specs[name] = dict(
            reach=round(extent[0], 5),
            depth=round(extent[2], 5),
            tip=[round(TIPS[idx][0] - pivot[0], 5), TIPS[idx][1], 0],
            center=pivot.tolist(),
        )
    return result, specs


class Gltf:
    def __init__(self):
        self.doc = dict(
            asset={"version": "2.0", "generator": "Aquila carrier art"},
            scene=0,
            scenes=[{"nodes": []}],
            nodes=[],
            meshes=[],
            materials=[],
            buffers=[{}],
            bufferViews=[],
            accessors=[],
        )
        self.data = bytearray()

    def blob(self, raw, target=None):
        self.data.extend(bytes(-len(self.data) % 4))
        v = {"buffer": 0, "byteOffset": len(self.data), "byteLength": len(raw)}
        if target:
            v["target"] = target
        self.doc["bufferViews"].append(v)
        self.data.extend(raw)
        return len(self.doc["bufferViews"]) - 1

    def array(self, values, kind="VEC3", target=None, integer=False, bounds=False):
        a = np.asarray(values, dtype="<u4" if integer else "<f4")
        v = self.blob(a.tobytes(), target)
        item = dict(bufferView=v, componentType=5125 if integer else 5126, type=kind, count=len(a))
        if bounds:
            item.update(min=np.atleast_1d(a.min(axis=0)).tolist(), max=np.atleast_1d(a.max(axis=0)).tolist())
        self.doc["accessors"].append(item)
        return len(self.doc["accessors"]) - 1

    def material(self, atlas, rough, name):
        self.doc.update(
            images=[], textures=[], samplers=[dict(magFilter=9729, minFilter=9987, wrapS=33071, wrapT=33071)]
        )
        for pic, label in ((atlas, "Plating"), (rough, "Surface")):
            stream = BytesIO()
            pic.save(stream, format="PNG")
            self.doc["images"].append(
                dict(name=name + label, bufferView=self.blob(stream.getvalue()), mimeType="image/png")
            )
            self.doc["textures"].append(dict(sampler=0, source=len(self.doc["images"]) - 1))
        self.doc["materials"].append(
            dict(
                name=name + "Finish",
                pbrMetallicRoughness=dict(
                    baseColorTexture={"index": 0},
                    metallicRoughnessTexture={"index": 1},
                    metallicFactor=0.78,
                    roughnessFactor=0.92,
                ),
            )
        )

    def mesh(self, name, shape):
        tri = np.asarray(shape.triangles, dtype=float)
        tiles = np.asarray(shape.tiles)
        norm = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
        length = np.linalg.norm(norm, axis=1)
        keep = length > 1e-7
        tri = tri[keep]
        tiles = tiles[keep]
        norm = norm[keep] / length[keep, None]
        uv = np.empty((*tri.shape[:2], 2))
        for i, (face, n, tile) in enumerate(zip(tri, norm, tiles)):
            axis = int(np.argmax(abs(n)))
            ij = ((1, 2), (0, 2), (0, 1))[axis]
            local = face[:, ij]
            # One intact panel shows continuous markings across its triangulated faces.
            coords = np.clip(0.5 + local / (160 if np.max(abs(local)) > 68 else 90), 0.015, 0.985)
            uv[i, :, 0] = (tile % 4 + coords[:, 0]) / 4
            uv[i, :, 1] = (tile // 4 + coords[:, 1]) / 2
        xyz = tri[:, :, [0, 2, 1]] * 0.01
        xyz[:, :, 2] *= -1
        no = norm[:, [0, 2, 1]].copy()
        no[:, 2] *= -1
        count = len(tri) * 3
        attributes = {
            "POSITION": self.array(xyz.reshape(-1, 3), target=34962, bounds=True),
            "NORMAL": self.array(np.repeat(no, 3, axis=0), target=34962),
            "TEXCOORD_0": self.array(uv.reshape(-1, 2), "VEC2", 34962),
        }
        primitive = dict(
            attributes=attributes, indices=self.array(np.arange(count), "SCALAR", 34963, True), material=0
        )
        self.doc["meshes"].append(dict(name=name, primitives=[primitive]))
        return len(self.doc["meshes"]) - 1

    def node(self, name, parent=None, **props):
        i = len(self.doc["nodes"])
        self.doc["nodes"].append(dict(name=name, **props))
        if parent is None:
            self.doc["scenes"][0]["nodes"].append(i)
        else:
            self.doc["nodes"][parent].setdefault("children", []).append(i)
        return i

    def write(self, path):
        import json

        self.doc["buffers"][0]["byteLength"] = len(self.data)
        payload = chunk(b"JSON", json.dumps(self.doc, separators=(",", ":")).encode(), b" ") + chunk(
            b"BIN\0", self.data, b"\0"
        )
        path.write_bytes(struct.pack("<4sII", b"glTF", 2, len(payload) + 12) + payload)
