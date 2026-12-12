"""Sample the visible deck paint at each seat for the flush covers. Keep the gun liveries intact."""

from io import BytesIO

import numpy as np
from PIL import Image

from carrier_combat_exchange import unpack
from carrier_flush_geometry import B
from hangar_mesh import read_array


def sample_deck(source, stations, atlas):
    doc, data = unpack(source)
    offsets = np.array(
        [
            [0, 0],
            [0.4, 0],
            [-0.4, 0],
            [0, 0.4],
            [0, -0.4],
            [0.28, 0.28],
            [-0.28, 0.28],
            [0.28, -0.28],
            [-0.28, -0.28],
        ]
    )
    probes = np.vstack(
        [np.array(s["center"][:2]) + offsets * 60 * s["metres_per_unit"] for s in stations.values()]
    )
    heights = np.full(len(probes), -1000.0)
    samples = {}
    for n in doc["nodes"]:
        origin = np.array(n.get("translation", [0, 0, 0]))
        for prim in doc["meshes"][n["mesh"]]["primitives"]:
            attrs = prim["attributes"]
            xyz = (read_array(doc, data, attrs["POSITION"]) + origin) @ B
            which = np.flatnonzero(
                np.all((probes >= xyz[:, :2].min(0)) & (probes <= xyz[:, :2].max(0)), axis=1)
            )
            if not len(which):
                continue
            idx = read_array(doc, data, prim["indices"]).reshape(-1, 3)
            verts = xyz[idx]
            lo, hi = verts[:, :, :2].min(1), verts[:, :, :2].max(1)
            uv = read_array(doc, data, attrs["TEXCOORD_0"]) if "TEXCOORD_0" in attrs else None
            for q in which:
                xy = probes[q]
                f = np.flatnonzero(np.all((xy >= lo) & (xy <= hi), axis=1))
                if not len(f):
                    continue
                v = verts[f]
                a = v[:, 0, :2]
                b, c = v[:, 1, :2] - a, v[:, 2, :2] - a
                d = xy - a
                determinant = b[:, 0] * c[:, 1] - b[:, 1] * c[:, 0]
                good = abs(determinant) > 1e-8
                det = np.where(good, determinant, 1.0)
                u = (d[:, 0] * c[:, 1] - d[:, 1] * c[:, 0]) / det
                w = (b[:, 0] * d[:, 1] - b[:, 1] * d[:, 0]) / det
                bary = np.column_stack((1 - u - w, u, w))
                inside = good & (bary.min(1) >= -1e-7)
                if not inside.any():
                    continue
                z = np.where(inside, np.einsum("ij,ij->i", bary, v[:, :, 2]), -1000)
                j = z.argmax()
                if z[j] > heights[q]:
                    heights[q] = z[j]
                    samples[q] = prim["material"], (bary[j] @ uv[idx[f[j]]] if uv is not None else [0.0, 0.0])
    assert len(samples) == len(probes)
    textures = {}
    colors = []
    for q in range(len(probes)):
        material, uv = samples[q]
        pbr = doc["materials"][material]["pbrMetallicRoughness"]
        factor = np.array(pbr.get("baseColorFactor", [1, 1, 1, 1])[:3])
        tex = np.array([1.0, 1.0, 1.0])
        if "baseColorTexture" in pbr:
            image = doc["textures"][pbr["baseColorTexture"]["index"]]["source"]
            if image not in textures:
                view = doc["bufferViews"][doc["images"][image]["bufferView"]]
                start = view.get("byteOffset", 0)
                pic = Image.open(BytesIO(data[start : start + view["byteLength"]])).convert("RGB")
                textures[image] = np.array(pic.resize((96, 96), Image.Resampling.BOX)) / 255.0
            x, y = np.floor((np.asarray(uv) % 1) * 96).astype(int)
            tex = textures[image][y, x]
        linear = np.where(tex <= 0.04045, tex / 12.92, ((tex + 0.055) / 1.055) ** 2.4) * factor
        colors.append(255 * np.where(linear <= 0.0031308, linear * 12.92, 1.055 * linear ** (1 / 2.4) - 0.055))
    rgb = np.median(np.array(colors).reshape(len(stations), len(offsets), 3), axis=1)
    order = np.argsort(rgb.mean(1))
    palette = rgb[order[[5, 30, 54]]].copy()
    for i in range(12):
        choices = np.linalg.norm(rgb[:, None, :] - palette[None, :, :], axis=2).argmin(1)
        palette = np.array(
            [np.median(rgb[choices == j], axis=0) if np.any(choices == j) else p for j, p in enumerate(palette)]
        )
    for station, variant in zip(stations.values(), choices):
        station["deck_finish"] = int(variant)
    for i, color in enumerate(palette):
        tile = 5 + i
        pos = ((tile % 4) * 256, (tile // 4) * 256)
        grey = np.asarray(atlas.crop((*pos, pos[0] + 256, pos[1] + 256)).convert("L"), dtype=float)
        paint = np.clip(color[None, None, :] + (grey - np.median(grey))[:, :, None] * 0.20, 0, 255)
        atlas.paste(Image.fromarray(paint.astype("uint8")), pos)
    return np.rint(palette).astype(int).tolist()
