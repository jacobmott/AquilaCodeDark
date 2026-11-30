"""Registered whole-ship views and a rear-quarter check for the two local finish studies."""
from datetime import datetime, timezone
from hashlib import sha256
from pathlib import Path
import json
import os
import sys

import bpy
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
import delta_port_roof as delta
import glacier_whole_review as glacier
from glacier_stern_view_check import arch


ROOT = arch.ROOT
ART = arch.ART
OUT = ART / "paired-hull-finish-r261"
PARENTS = {
    "delta-tree": delta.fit.read(ROOT / "Docs/Testing/research-battleship-delta-port-roof.json")["model"],
    "glacier-tongue": arch.read(ROOT / "Docs/Testing/research-battleship-glacier-middle-crossing.json"),
}
NAMES = {"delta-tree": "delta-tree", "glacier-tongue": "glacier-tongue"}
PAINTINGS = {"delta-tree": ART / "sunburst-r144/58-delta-tree.png", "glacier-tongue": ART / "sunburst-r144/41-glacier-tongue.png"}


def record(path):
    return delta.fit.record(path)


def parent(ship, kind="native"):
    rec = PARENTS[ship][kind]
    file = ROOT / rec["path"]
    if record(file)["sha256"] != rec["sha256"]:
        raise ValueError(f"Reviewed source differs: {file}")
    return file


def model(ship, kind):
    return OUT / ship / (ship + (".blend" if kind == "native" else ".glb"))


def receipt(folder, label, provider, version, inputs, outputs, **settings):
    rel = lambda p: Path(os.path.relpath(p, folder)).as_posix()
    digest = sha256(outputs[0].read_bytes()).hexdigest()[:12]
    job = dict(id=f"aquila-261-{folder.name}-{label}-{digest}", provider=provider, model=version,
               created_at=datetime.now(timezone.utc).isoformat(), status="succeeded", prompt=None,
               inputs=[dict(path=rel(p)) for p in inputs], outputs=[rel(p) for p in outputs],
               settings=dict(local=True, credits=0, **settings))
    arch.write(folder / (label + ".ledger-record.json"), dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[job]))


def rear_quarter():
    back = Vector((-.82, .62, .43)).normalized()
    right = Vector((0, 0, 1)).cross(back).normalized()
    view = arch.orthographic(right, back.cross(right), back, (1050, 640), (525, 360), .8)
    view.matrix.translation += Vector((0, 0, 25))
    return view


def frame(ship, key, scene, scale):
    dims = {"delta-tree": (1711, 688), "glacier-tongue": (1706, 633)}[ship]
    if key == "quarter":
        rear_quarter().apply(scene, (0, 0, 1050, 640), scale)
        return
    if key == "painting":
        box = (-60, 100, 1084, 870)
    elif key == "top":
        box = (-24, -34, dims[0] + 24, dims[1] + 34)
    elif key == "port":
        box = (-38, -52, dims[0] + 38, 704)
    else:
        box = (160, -180, 1520, 925)
    if key == "stern":
        if ship=="glacier-tongue":
            view=arch.View(arch.read(ROOT/"Docs/Testing/research-battleship-glacier-stern-view.json")["camera"])
        else:
            # Source hubs at thumbnail rows 154, 223, 292. Match only tier pitch and bank center.
            # Beam and spacing between columns remain independent comparisons.
            source_scale=1711/990
            from delta_foredeck_and_exhausts import HEIGHTS
            rate=(292-154)*source_scale/(HEIGHTS[1]-HEIGHTS[3])
            center=(480*source_scale+2.5*rate,223*source_scale+HEIGHTS[2]*rate)
            view=arch.orthographic((0,-1,0),(0,0,1),(-1,0,0),(1711,678),center,rate)
        view.apply(scene,box,scale)
    elif ship == "glacier-tongue":
        arch.VIEWS[key].apply(scene, box, scale)
    else:
        selected = "overhead" if key == "top" else key
        view = delta.fit.load_camera(delta.fit.CAMS[selected], delta.fit.KIT)
        if key == "top":
            box = delta.fit.camera_pixels(selected, delta.np.reshape(box, (2, 2))).flatten()
            scale *= 3504 / 1440
        if hasattr(view, "pixel_ray"):
            view.apply(scene, box, scale)
        else:
            arch.View(delta.fit.CAMS[selected]).apply(scene, box, scale)


def render(ship, stage, keys, preview=False):
    path = parent(ship) if stage == "before" else model(ship, "native")
    arch.load(path)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 8 if preview else 24
    scene.cycles.use_denoising = True
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.threads_mode, scene.render.threads = "FIXED", 8
    prefs = bpy.context.preferences.addons["cycles"].preferences
    try:
        prefs.compute_device_type = "OPTIX"
        prefs.refresh_devices()
        for device in prefs.devices:
            device.use = device.type == "OPTIX"
        scene.cycles.device = "GPU" if any(device.use for device in prefs.devices) else "CPU"
    except (RuntimeError, TypeError):
        scene.cycles.device = "CPU"
    folder = ROOT / ".runtime/paired-hulls-r261" if preview else OUT / ship
    folder.mkdir(parents=True, exist_ok=True)
    outputs = []
    for key in keys:
        factor = .63 if preview else (1.05 if key in ("painting", "quarter") else .82)
        frame(ship, key, scene, factor)
        name = f"{ship}-{key}-preview.png" if preview else f"{stage}-{key}.png"
        target = folder / name
        scene.render.filepath = str(target)
        bpy.ops.render.render(write_still=True)
        outputs.append(target)
    if not preview:
        receipt(folder, stage + "-views", "blender", bpy.app.version_string, [path, Path(__file__)], outputs,
                engine="Cycles", samples=scene.cycles.samples, same_lights_as_parent=True, views=keys)


if __name__ == "__main__":
    ship, stage, *keys = sys.argv[sys.argv.index("--") + 1:]
    render(ship, stage, keys or ["painting", "top", "port", "stern", "quarter"])
