"""Read-only comparisons for the fighter study. External Python 3.14, NumPy, OpenCV."""

import hashlib
import itertools
import json
from pathlib import Path

import cv2
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / "Assets/ShipConcepts/fighter-surface-r37"
KEYS = {"Delta": "delta-tree", "Glacier": "glacier-tongue"}


def read(p):
    return json.loads(p.read_bytes())


def glb(path):
    raw = path.read_bytes()
    assert raw[:4] == b"glTF"
    stop = 20 + int.from_bytes(raw[12:16], "little")
    doc = json.loads(raw[20:stop])
    data = memoryview(raw)[stop + 8 :]

    def acc(i):
        a = doc["accessors"][i]
        v = doc["bufferViews"][a["bufferView"]]
        n = {"VEC3": 3, "VEC2": 2, "SCALAR": 1}[a["type"]]
        d = {5126: "<f4", 5125: "<u4", 5123: "<u2", 5121: "u1"}[a["componentType"]]
        assert "byteStride" not in v
        return (
            np.frombuffer(
                data, dtype=d, count=a["count"] * n, offset=v.get("byteOffset", 0) + a.get("byteOffset", 0)
            )
            .reshape(-1, n)
            .astype(float)
        )

    def parts(names):
        for node in doc["nodes"]:
            if "mesh" not in node or node["name"] not in names:
                continue
            assert not set(node) & {"matrix", "translation", "scale", "rotation"}, node
            for p in doc["meshes"][node["mesh"]]["primitives"]:
                at = p["attributes"]
                coords = lambda k, at=at: acc(at[k])[:, [0, 2, 1]] * (1, -1, 1)
                yield (
                    doc["materials"][p["material"]]["name"],
                    coords("POSITION"),
                    acc(p["indices"]).astype(int).reshape(-1, 3),
                    coords("NORMAL"),
                    acc(at["TEXCOORD_0"]) if "TEXCOORD_0" in at else None,
                )

    return doc, parts


def coverage(uv, ids):
    """Pairwise UV intersection in tile space. Exclude slivers under 1e-8 of tile area."""
    from collections import defaultdict

    cells = defaultdict(list)
    overlap = 0.0
    count = 0
    triangles = uv[ids]
    lower, upper = triangles.min(1), triangles.max(1)
    for i, (lo, hi) in enumerate(zip((lower * 64).astype(int), (upper * 64).astype(int))):
        visited = set()
        for u in range(lo[0], hi[0] + 1):
            for v in range(lo[1], hi[1] + 1):
                visited.update(cells[u, v])
                cells[u, v].append(i)
        for j in visited:
            if np.any(upper[i] <= lower[j]) or np.any(upper[j] <= lower[i]):
                continue
            # Local coordinates reduce error on adjacent edges.
            a, b = ((triangles[k] - lower[i]).astype("f") * 4096 for k in (i, j))
            size, _ = cv2.intersectConvexConvex(a, b)
            area = size / (4096**2)
            if area > 1e-8:
                count += 1
                overlap += area
    return {"overlapPairsAbove1e8thTile": count, "sumPairIntersectionsPercentOfTile": round(overlap * 100, 5)}


def skin(path):
    doc, parts = glb(path)
    name, p, ids, normals, uv = next(a for a in parts({"FighterHull"}) if a[0].startswith("tripo_"))
    mat = next(m for m in doc["materials"] if m["name"] == name)
    attrs = mat["pbrMetallicRoughness"]
    tri = p[ids]
    a, b = tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0]
    u, v = uv[ids[:, 1]] - uv[ids[:, 0]], uv[ids[:, 2]] - uv[ids[:, 0]]
    area = np.linalg.norm(np.cross(a, b), axis=1)
    # Principal stretches of the linear map from each local tangent plane to its UV triangle.
    run = np.linalg.norm(a, axis=1)
    keep = area > 1e-8
    along = ((a[keep] * b[keep]).sum(1) / run[keep])[:, None]
    u1 = u[keep] / run[keep, None]
    v1 = (v[keep] - along * u1) * (run[keep] / area[keep])[:, None]
    sv = np.linalg.svd(np.stack((u1, v1), axis=2), compute_uv=False)
    stretch = sv[:, 0] / np.maximum(sv[:, 1], 1e-13)

    def fraction(mask):
        return round(float(area[keep][mask].sum() / area.sum()) * 100, 3)

    # Count split vertices, separating UV cuts from discontinuities in shading.
    from collections import defaultdict

    where = defaultdict(list)
    for i, pos in enumerate(p.round(5)):
        where[tuple(pos)].append(i)
    split = sharp = 0
    for members in where.values():
        if len(members) >= 2 and np.ptp(uv[members], axis=0).max() > 1.0e-5:
            split += 1
            n = normals[members]
            sharp += int((n @ n.T).min() < np.cos(np.deg2rad(20)))
    return dict(
        triangles=len(ids),
        vertices=len(p),
        zeroAreaFaces=int(sum(~keep)),
        nonfiniteUV=int((~np.isfinite(uv)).any(1).sum()),
        outsideTile=int(((uv < -1e-5) | (uv > 1.00001)).any(1).sum()),
        UVSplitPositions=split,
        splitsAbove20Degrees=sharp,
        collapsedUVPercent=fraction(sv[:, 1] < 1e-10),
        stretchAbove4Percent=fraction(stretch > 4),
        stretchAbove2Percent=fraction(stretch > 2),
        **coverage(uv, ids),
        maps=[
            k for k in ("baseColorTexture", "metallicRoughnessTexture", "normalTexture") if k in attrs or k in mat
        ],
    )


PLAN = {"Delta": (38, 28.0, 614.0, 314.0), "Glacier": (41, 12.0, 598.0, 314.0)}


def plan(side, source):
    """Sample both edges along the whole length. No fit of width, pitch or camera per trial."""
    length, front, aft, axis = PLAN[side]
    pixels = (aft - front) / length
    doc, parts = glb(source)
    old = any(n["name"] == "FighterHull" for n in doc["nodes"])
    names = {"FighterHull", "Pilot"} if old else {n["name"] for n in doc["nodes"] if "mesh" in n}
    faces = np.concatenate([p[ids] for _, p, ids, _, _ in parts(names)])
    raw = cv2.imread(str(ROOT / "Assets/ShipConcepts/fighter-design-r379" / KEYS[side] / "sheet.png"))
    assert raw.shape == (1254, 1254, 3)
    sheet = cv2.Canny(raw, 12, 33)
    points = faces.reshape(-1, 3)
    # For each projected triangle, collect and merge the intervals it covers at each station.
    starts, ends = faces[:, :, 0].min(1), faces[:, :, 0].max(1)

    def scan(x):
        t = faces[(starts <= x) & (ends > x), :, :2]
        a, b = t, np.roll(t, -1, axis=1)
        i, j = np.nonzero((a[:, :, 0] <= x) != (b[:, :, 0] <= x))
        left, right = a[i, j], b[i, j]
        ys = left[:, 1] + (right[:, 1] - left[:, 1]) * (x - left[:, 0]) / (right[:, 0] - left[:, 0])
        assert len(ys) == 2 * len(t)
        intervals = np.sort(ys.reshape(-1, 2), axis=1)
        line = []
        for low, high in intervals[np.argsort(intervals[:, 0])]:
            if not line or line[-1][1] + 1e-6 < low:
                line.append([low, high])
            else:
                line[-1][1] = max(line[-1][1], high)
        return line

    errors = []
    for y in range(int(front) + 4, int(aft) - 2):
        edge = np.flatnonzero(sheet[y, 10:615]) + 10
        assert len(edge) >= 2 and edge[0] < axis < edge[-1], (side, y, edge)
        line = scan((front - y) / pixels + length / 2)
        errors.append([axis + pixels * line[0][0] - edge[0], axis + pixels * line[-1][-1] - edge[-1]])
    errors = np.array(errors)
    result = {
        "triangles": len(faces),
        "nodes": len(names),
        "boundsM": [points.min(0).round(5).tolist(), points.max(0).round(5).tolist()],
        "planRows": len(errors),
        "edgeMeanPixels": round(float(abs(errors).mean()), 3),
        "edge95Pixels": round(float(np.percentile(abs(errors), 95)), 3),
        "largestErrorRow": int(np.argmax(abs(errors)) // 2 + front + 4),
        "maxPixels": round(float(abs(errors).max()), 3),
    }
    if side == "Glacier":
        windows = {}
        for y, goal in [(397, 45), (429, 52), (456, 48)]:
            line = scan((front - y) / pixels + length / 2)
            gap = next((b[0] - a[1] for a, b in itertools.pairwise(line) if a[1] < 5.54 < b[0]), 0.0)
            windows[str(y)] = {"drawing": goal, "model": round(float(gap * pixels), 2)}
        result["portWindowPixels"] = windows
    return result


def retained(source, revised):
    """Require the occupied cabin, glass, wing seats and pilot to keep their world positions."""
    _, a = glb(source)
    _, b = glb(revised)

    def gather(blocks):
        out = {}
        for tag, xyz, faces, _, _ in blocks:
            if tag.startswith("tripo_"):
                continue
            p = xyz[faces].reshape(-1, 3)
            assert tag not in out
            out[tag] = p[np.lexsort(p.T)]
        return out

    result = {}
    for before, after in [("FighterHull", "Crew cabin"), ("Pilot", "Pilot")]:
        left, right = gather(a({before})), gather(b({after}))
        assert left and left.keys() == right.keys()
        for key in left:
            assert np.array_equal(left[key], right[key]), key
        result[after] = {k: len(v) // 3 for k, v in left.items()}
    return result


def check(side, selected="contour", review="review"):
    source = read(ROOT / "Docs/Testing/native-crew-runtime.json")["carriers"][side]["kit"]
    path = ROOT / source["file"]
    sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
    assert sha(path) == source["sha256"]
    folder = ART / KEYS[side]
    doc = read(folder / review / "reopened.json")
    assert doc["sameUniquePositionsByNode"]
    for file, expected in doc["files"].items():
        assert sha(folder / selected / file) == expected
    restored = folder / selected / "study.glb"
    data = {
        "original": {
            "source": source["file"],
            "sha256": source["sha256"],
            "skin": skin(path),
            "plan": plan(side, path),
        },
        "model": (folder / selected).relative_to(ROOT).as_posix(),
        "files": doc["files"],
        "export": plan(side, restored),
        "exactCornerPositionsByFinish": retained(path, restored),
    }
    assert sum(doc["triangles"].values()) == data["export"]["triangles"]
    for label in ["painting", "plain", "top", "port"]:

        def camera(trial, label=label):
            t = read(folder / trial / (label + ".ledger-record.json"))["jobs"][0]["settings"]
            return [
                t[field]
                for field in ["projection", "lens", "scale", "shift", "worldFromCamera", "neutral", "glass"]
            ]

        assert camera("baseline") == camera(review)
    return data


if __name__ == "__main__":
    print(json.dumps({side: check(side) for side in KEYS}, indent=2, ensure_ascii=False))
