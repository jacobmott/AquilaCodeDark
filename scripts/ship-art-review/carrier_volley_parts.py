"""Separate the original carrier barrel triangles at their existing sliding joints."""

from datetime import datetime, timezone
import json
import os
from pathlib import Path

import numpy as np

from carrier_rig_geometry import Gltf, Shape, read_array, unpack

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "Assets/ShipConcepts/carrier-flush-r315"
ART = ROOT / "Assets/ShipConcepts/carrier-volley-r319"
EMITTER_ART = ROOT / "Assets/ShipConcepts/carrier-impacts-r323"
SHIPS = {"Delta": "delta-tree", "Glacier": "glacier-tongue"}


def connected_shells(points, triangles):
    # Faces are flat shaded. Join copies of the same corner to recover the authored solid parts.
    vertices, labels = np.unique(points.round(5), axis=0, return_inverse=True)
    corners = labels.ravel()[triangles]
    parents = list(range(len(vertices)))

    def root(i):
        while parents[i] != i:
            parents[i] = parents[parents[i]]
            i = parents[i]
        return i

    for a, b, c in corners:
        parents[root(a)] = parents[root(b)] = root(c)
    groups = np.array([root(i) for i in corners[:, 0]])
    for group in np.unique(groups):
        faces = np.flatnonzero(groups == group)
        xyz = points[triangles[faces]].reshape(-1, 3) * 100
        yield faces, xyz.min(axis=0), xyz.max(axis=0)


def split(kit, source, binary, mesh):
    (primitive,) = mesh["primitives"]
    attrs = {key: read_array(source, binary, idx) for key, idx in primitive["attributes"].items()}
    triangles = read_array(source, binary, primitive["indices"]).reshape(-1, 3)
    owner = np.full(len(triangles), mesh["name"], dtype=object)
    name = mesh["name"]
    for faces, lo, hi in connected_shells(attrs["POSITION"], triangles):
        if name == "HeadBurstTurret" and lo[0] > 2.7:
            # Unreal imports glTF Z as lateral Y. Barrel zero is the negative-Y muzzle.
            owner[faces] = "BurstBarrelB" if hi[2] < 0 else "BurstBarrelA"
        elif name == "HeadKineticCannon" and hi[0] > 30 and lo[2] > -12 and hi[2] < 12:
            owner[faces] = "KineticBarrel"
        elif name == "HeadPlasmaCaster" and lo[0] > 4:
            owner[faces] = "PlasmaSlide"
        elif name == "HeadPulseRepeater" and lo[0] > 11:
            owner[faces] = "PulseSlide"

    counts = {}
    for name in np.unique(owner):
        faces = triangles[owner == name]
        use, indices = np.unique(faces, return_inverse=True)
        out = {key: kit.array(values[use], source["accessors"][primitive["attributes"][key]]["type"],
                              34962, bounds=key == "POSITION") for key, values in attrs.items()}
        prim = dict(attributes=out, indices=kit.array(indices.ravel(), "SCALAR", 34963, True), material=0)
        kit.node(name, mesh=len(kit.doc["meshes"]))
        kit.doc["meshes"].append(dict(name=name, primitives=[prim]))
        assert np.array_equal(use[indices.ravel()].reshape(faces.shape), faces)
        counts[name] = len(faces)
    expected = {
        "HeadBurstTurret": {"HeadBurstTurret":784,"BurstBarrelA":220,"BurstBarrelB":220},
        "HeadKineticCannon": {"HeadKineticCannon":790,"KineticBarrel":116},
        "HeadPlasmaCaster": {"HeadPlasmaCaster":682,"PlasmaSlide":202},
        "HeadPulseRepeater": {"HeadPulseRepeater":658,"PulseSlide":252},
    }[mesh["name"]]
    assert counts == expected, (counts, expected)
    return counts


def add_flash(kit):
    # Asymmetric tapered silhouette around a hot, narrow core. The origin is the muzzle face.
    halo, core = Shape(), Shape()
    halo.spindle((0, 0, 0), (.19, 0, 0), .065, .17, 0, 12)
    halo.spindle((.19, 0, 0), (.66, 0, 0), .17, .012, 0, 12)
    core.spindle((0, 0, 0), (.20, 0, 0), .055, .115, 0, 12)
    core.spindle((.20, 0, 0), (1, 0, 0), .115, .003, 0, 12)
    for y, z in ((.19, .06), (-.16, -.10), (.04, -.18), (-.05, .16)):
        halo.spindle((.13, 0, 0), (.49, y, z), .054, .004, 0, 6)
    # One unit of native mesh length becomes the requested flash length at runtime.
    ix = kit.mesh("MuzzleFlash", halo)
    cx = kit.mesh("Core", core)
    first = kit.doc["meshes"][ix]["primitives"][0]
    second = kit.doc["meshes"].pop(cx)["primitives"][0]
    first["material"], second["material"] = 1, 2
    kit.doc["meshes"][ix]["primitives"].append(second)
    kit.node("MuzzleFlash", mesh=ix)


def build(*, energy=False):
    output = EMITTER_ART if energy else ART
    kit_name = "Emitters" if energy else "Volley"
    heads = ("HeadPlasmaCaster", "HeadPulseRepeater") if energy else ("HeadBurstTurret", "HeadKineticCannon")
    jobs = []
    created = datetime.now(timezone.utc)
    stamp = created.strftime("%Y%m%dT%H%M%S%fZ")
    for ship, slug in SHIPS.items():
        src = SOURCE / slug / (ship + "Flush.glb")
        doc, binary = unpack(src)
        kit = Gltf()
        kit.doc["materials"] = [dict(name=n) for n in ("CarrierPaint", "FlareGold", "FlareWhite")]
        counts = {}
        for mesh in doc["meshes"]:
            if mesh["name"] in heads:
                counts.update(split(kit, doc, binary, mesh))
        if not energy:
            add_flash(kit)
        folder = output / slug
        folder.mkdir(parents=True, exist_ok=True)
        path = folder / (ship + kit_name + ".glb")
        kit.write(path)
        print(ship, counts)
        jobs.append(dict(id=f"{kit_name.lower()}-carrier-parts-{slug}-{stamp}", provider="local", model="Aquila glTF authoring",
                         prompt=None, note="Separated original gun surfaces at their moving joints.",
                         settings=dict(triangle_counts=counts),
                         inputs=[dict(path=Path(os.path.relpath(src, output)).as_posix(), role="Original textured head geometry")],
                         outputs=[path.relative_to(output).as_posix()], status="succeeded", created_at=created.isoformat()))
    (output / f"parts-{stamp}.ledger-record.json").write_text(json.dumps({"schema": "asset-ledger.record/1",
        "project": "aquila-code-dark-game", "jobs": jobs}, indent=2) + "\n", encoding="utf8")


if __name__ == "__main__":
    build()
