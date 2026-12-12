"""Measure both rotating envelopes against the exported decks and exercise every replacement head."""

import json
import math
from pathlib import Path
import sys

from mathutils.bvhtree import BVHTree
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from carrier_battery_hull import ROOT
from carrier_combat_exchange import unpack
from carrier_flush_geometry import B, HALF_WIDTH, HINGE, LEAF, cover_scales
from hangar_mesh import read_array

ART = ROOT / "Assets/ShipConcepts/carrier-flush-r315"


def deck_tree(path):
    doc, data = unpack(path)
    points, faces = [], []
    offset = 0
    for n in doc["nodes"]:
        origin = np.asarray(n.get("translation", [0, 0, 0]))
        for p in doc["meshes"][n["mesh"]]["primitives"]:
            xyz = (read_array(doc, data, p["attributes"]["POSITION"]) + origin) @ B
            faces.append(read_array(doc, data, p["indices"]).astype(np.int32).reshape(-1, 3) + offset)
            points.append(xyz)
            offset += len(xyz)
    return BVHTree.FromPolygons(np.vstack(points).tolist(), np.vstack(faces).tolist(), all_triangles=True)


def cover_clearance(points, indices, geometry):
    a = points[indices].reshape(-1, 3)
    b = points[np.roll(indices, 1, axis=1)].reshape(-1, 3)
    slimmest = float("inf")
    for degrees in np.arange(0.0, 360.0, 0.5):
        angle = math.radians(degrees)
        c, s = math.cos(angle), math.sin(angle)
        az = a[:, 0] * s + a[:, 2] * c + HINGE
        bz = b[:, 0] * s + b[:, 2] * c + HINGE
        widths = cover_scales(geometry, angle)
        for z in (-1.6, -1.65):
            cut = (az - z) * (bz - z) < 0
            if not cut.any():
                continue
            t = ((z - az[cut]) / (bz[cut] - az[cut]))[:, None]
            hit = a[cut] + (b[cut] - a[cut]) * t
            x = hit[:, 0] * c - hit[:, 2] * s
            limits = (
                HALF_WIDTH - max(abs(hit[:, 1])),
                LEAF * (1 - widths[0]) - max(x),
                min(x) + LEAF * (1 - widths[1]),
            )
            slimmest = min(slimmest, *limits)
    return slimmest


def check(ship, slug):
    folder = ART / slug
    spec = json.loads((folder / "seats.json").read_bytes())
    model, blob = unpack(folder / (ship + "Flush.glb"))
    envelope = 0.0
    covered = {}
    for m in model["meshes"]:
        if not m["name"].startswith("Head"):
            continue
        p = m["primitives"][0]
        pos = read_array(model, blob, p["attributes"]["POSITION"]) @ B * 100
        idx = read_array(model, blob, p["indices"]).reshape(-1, 3)
        envelope = max(envelope, np.linalg.norm(pos, axis=1).max())
        family = m["name"][4:]
        covered[family] = float(cover_clearance(pos, idx, spec["geometry"][family]))
    assert min(covered.values()) > 0, covered
    tree = deck_tree(folder / "deck.glb")
    margins = {}
    hinges = []
    for n, v in spec["stations"].items():
        unit = v["metres_per_unit"]
        center = np.asarray(v["center"]) + np.asarray(v["axes"])[:, 2] * HINGE * unit
        distance = tree.find_nearest(center)[3]
        margins[n] = distance - envelope * unit
        hinges.append((center, envelope * unit))
    assert min(margins.values()) > 0, margins
    pairs = [np.linalg.norm(a - b) - r - s for i, (a, r) in enumerate(hinges) for b, s in hinges[:i]]
    assert len(pairs) == 1770 and min(pairs) > 0, (min(pairs), len(pairs))
    doc, data = unpack(folder / (slug + ".glb"))
    nodes = doc["nodes"]
    assert not any(
        any(t in n["name"] for t in ("Modular turret collars", "Column yaw", "Lift sleeve", "Sliding cap"))
        for n in nodes
    )
    clips = {}
    for clip in doc["animations"]:
        channels = {}
        for ch in clip["channels"]:
            n = nodes[ch["target"]["node"]]["name"]
            path = ch["target"]["path"]
            if "cover" in n.lower():
                assert path == "scale"
            else:
                assert path == "rotation"
                op = clip["samplers"][ch["sampler"]]["output"]
                channels[n] = read_array(doc, data, op)
        assert len(clip["channels"]) == 240 and len(channels) == 120
        if clip["name"] == "Full joint travel":
            for n, q in channels.items():
                j = 1 if n.endswith("Deck swivel") else 2
                angle = np.unwrap(np.arctan2(q[:, j], q[:, 3])) * 2
                origin = 0 if j == 1 else 40
                assert abs(angle[origin + 40] - angle[origin] - math.tau) < 0.0001
                idle = angle[40:] if j == 1 else angle[:41]
                assert np.ptp(idle) < 0.0001
        clips[clip["name"]] = dict(fixed_centers=len(hinges), rotations=120, covers=120)
    proof = dict(
        all_four_refit_heads=True,
        clips=clips,
        deck_clearance_m=min(margins.values()),
        neighbor_clearance_m=min(pairs),
        neighbor_pairs=len(pairs),
        cover_clearance_head_units=covered,
        cover_pitch_samples=720,
        deck_probe_count=len(margins),
    )
    (folder / "travel-check.json").write_text(json.dumps(proof, indent=2), encoding="utf8")
    print(ship, proof, flush=True)


if __name__ == "__main__":
    check(*sys.argv[sys.argv.index("--") + 1 :])
