"""Round 249. Run in Blender with -- build, verify or render."""
from hashlib import sha256
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
import glacier_stern_study as stern
from glacier_stern_study import arch


ROUND = 249
SCALE = 1.15
OUT = arch.ART / "glacier-stern-size-r249/glacier-tongue"
NATIVE = OUT / "glacier-stern-115.blend"
EXCHANGE = NATIVE.with_suffix(".glb")
PARENT = arch.read(arch.ROOT / "Docs/Testing/research-battleship-glacier-stern-collars.json")
FACE_MATERIALS = {"Glacier stern · " + name for name in
                  ("drawn steel rim", "drawn radial vanes", "burnished retaining rings", "warm recessed hub")}


def part_masks(item):
    root, sleeve, face = [np.zeros(len(item.data.vertices), dtype=bool) for _ in range(3)]
    for p in item.data.polygons:
        material = item.data.materials[p.material_index].name
        if material in FACE_MATERIALS:
            mask = face
        elif material.startswith("Glacier stern ·"):
            mask = sleeve
        else:
            mask = root
        mask[list(p.vertices)] = True
    return root, sleeve, face


def fit_faces():
    for key in stern.GUIDES:
        item = arch.obj("Aft housing " + key)
        xyz = arch.points(item)
        root, sleeve, face = part_masks(item)
        joins = root & sleeve
        lip = face & sleeve
        if root.sum() != 168 or joins.sum() != 24 or lip.sum() != stern.COUNT:
            raise ValueError(f"Unexpected approved shell seams on {item.name}")
        center = (xyz[root, 1:].max(0) + xyz[root, 1:].min(0)) * .5
        depth = -xyz[:, 0]
        start, end = depth[joins].mean(), depth[lip].mean()
        t = np.clip((depth - start) / (end - start), 0, 1)
        weight = t * t * (3 - 2 * t)
        weight[root], weight[face] = 0, 1
        inverse = item.matrix_world.inverted()
        # Keep the original mount vertices byte-identical, including their local coordinates.
        for i in np.flatnonzero(~root):
            point = xyz[i].copy()
            point[1:] += (point[1:] - center) * ((SCALE - 1) * weight[i])
            item.data.vertices[int(i)].co = inverse @ Vector(point)
        item.data.update()
    bpy.context.view_layer.update()


def build():
    for label in ("native", "exchange"):
        file = PARENT[label]
        if sha256((arch.ROOT / file["path"]).read_bytes()).hexdigest() != file["sha256"]:
            raise ValueError(f"Approved {label} file changed")
    if NATIVE.exists() or EXCHANGE.exists():
        raise FileExistsError("The local 15% study already exists")
    OUT.mkdir(parents=True, exist_ok=True)
    arch.load(stern.NATIVE)
    fit_faces()
    arch.export(EXCHANGE)
    bpy.ops.wm.save_as_mainfile(filepath=str(NATIVE), compress=True)
    stern.record("size-test", [NATIVE, EXCHANGE], [stern.NATIVE],
                 dict(diameter_factor=SCALE, depth_factor=1, mount_rings_fixed=7, casing_transition="smoothstep"),
                 directory=OUT, round_number=ROUND)


def render():
    stern.render((("study", NATIVE),), directory=OUT, round_number=ROUND)


if __name__ == "__main__":
    mode = sys.argv[sys.argv.index("--") + 1]
    if mode == "build":
        build()
    elif mode == "render":
        render()
    elif mode == "render-bow":
        stern.render((("approved", stern.NATIVE), ("study", NATIVE)), directory=OUT, round_number=ROUND,
                     crops={"bow-port": ("port", (95, 490, 360, 610), 2)}, receipt_suffix="-bow-review")
    elif mode == "verify":
        from glacier_stern_clearance import verify
        verify()
    else:
        raise ValueError(f"Unknown mode {mode}")
