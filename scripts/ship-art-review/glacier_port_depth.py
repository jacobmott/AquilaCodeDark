"""Test a depth adjustment that preserves the blade's projection in the painting."""
from hashlib import sha256
from pathlib import Path
import sys

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import glacier_port_blade as base
from glacier_port_blade import arch, stern
from glacier_bow_verify import mesh_hash, surface


OUT = base.OUT
MODEL = OUT / "glacier-inset-blade"
PLAN_X = (1030, 1050, 1070)
PLAN_EDGE_Y = 602  # Last blade pixel at each marked column of the overhead drawing.
EXTRA_PORT = [(x, 487, 499) for x in (1024, 1036, 1044, 1057, 1064, 1075)]
CAMERAS = base.review.FRAMES | {"top": ("top", (910, 455, 1180, 630), 2)}


def plan_and_port():
    top = arch.VIEWS["top"]
    blade = surface(arch.BLADE)
    rows = []
    for x in PLAN_X:
        ys = [y for y in range(420, 625) if blade.ray_cast(top.eye(x+.5, y+.5), top.direction)[3] is not None]
        if not ys or ys[-1] == 624 or ys[0] == 420:
            raise ValueError("Blade left the overhead comparison")
        rows.append([min(ys), max(ys)])
    return dict(plan_rows=rows, extra_port=base.surface_counts(base.VIEWS["port"], EXTRA_PORT), **base.observe())


def survey(kind):
    arch.load(base.checked_source(kind))
    blade = arch.obj(arch.BLADE)
    xyz = arch.points(blade)
    port, painting = base.VIEWS["port"], base.VIEWS["painting"]
    # Move each vertex along its own painting ray. The port x map stays strictly
    # increasing because its derivative is 1 + 0.8 sin(2πu), and is 1 at both ends.
    direction = np.array(painting.direction)
    rate = port.project(direction)[0] - port.project((0,0,0))[0]
    lo, hi = base.PORT_LIMITS
    x = np.array([port.project(point)[0] for point in xyz])
    u = np.clip((x - lo) / (hi - lo), 0, 1)
    t = u.copy()
    contacts = base.blade_contacts(blade)
    original_hashes = {o.name:mesh_hash(o) for o in bpy.context.scene.objects if o.type == "MESH" and not o.hide_render}
    contact_points = {i for faces in contacts.values() for f in faces for i in blade.data.polygons[f].vertices}
    levels = {}
    for passes in range(6):
        if passes:
            t += .8/(2*np.pi) * (1 - np.cos(2*np.pi*t))
        distance = (t-u) * (hi-lo) / rate
        positions = xyz + distance[:, None] * direction
        if passes:
            arch.replace_points(blade, positions)
        if (base.blade_contacts(blade) != contacts or np.any(distance[sorted(contact_points)]) or
                abs(positions[:,1].max()-xyz[:,1].max()) > .001):
            raise ValueError("A crossing contact or the outermost beam changed")
        values = plan_and_port()
        levels[str(passes)] = dict(**values, max_inward_m=round(float(-distance.max()*direction[1]),2))
    return levels, original_hashes


def measure():
    native, exchange = MODEL.with_suffix(".blend"), MODEL.with_suffix(".glb")
    approved, original_native = survey("native")
    receipt = OUT / "inset-model.ledger-record.json"
    if any(path.exists() for path in (native, exchange, receipt)):
        identity = sha256(native.read_bytes()).hexdigest()[:12]
        if not exchange.exists() or arch.read(receipt)["jobs"][0]["id"] != f"aquila-258-inset-model-{identity}":
            raise ValueError("The saved depth trial has no matching local record")
    else:
        arch.export(exchange)
        bpy.ops.wm.save_as_mainfile(filepath=str(native), compress=True)
        stern.record("inset-model", [native, exchange], [base.checked_source("native"), base.PREVIOUS],
                     dict(passes=5, amplitude=.8, port_limits=base.PORT_LIMITS, direction="painting sightline"),
                     directory=OUT, round_number=258)
    simulated, original_exchange = survey("exchange")
    for key, expected in approved.items():
        for measure in ("port_gap", "extra_port", "painting_gap", "below_painted_blade", "stern_gap", "plan_rows"):
            if simulated[key][measure] != expected[measure]:
                raise ValueError(f"Depth checks differ between the deformed parents at {key} {measure}")
    saved = {}
    for kind, path, original in (("native", native, original_native), ("exchange", exchange, original_exchange)):
        arch.load(path)
        actual = {o.name:mesh_hash(o) for o in bpy.context.scene.objects if o.type == "MESH" and not o.hide_render}
        if actual.keys() != original.keys() or [k for k in original if actual[k] != original[k]] != [arch.BLADE]:
            raise ValueError(f"A different saved mesh changed in {kind}")
        saved[kind] = plan_and_port()
    if saved["native"] != saved["exchange"] or saved["native"] != {k:v for k,v in approved["5"].items() if k != "max_inward_m"}:
        raise ValueError("The delivered depth models differ at the sampled surfaces")
    arch.load(base.MODEL.with_suffix(".blend"))
    vertical = plan_and_port()
    if vertical["plan_rows"] != approved["0"]["plan_rows"]:
        raise ValueError("The vertical trial changed the blade in plan")
    arch.write(OUT/"depth-options.json", dict(levels=approved, saved=saved, vertical=vertical, additional_port=EXTRA_PORT,
               top=dict(x=PLAN_X, drawn_outer_y=PLAN_EDGE_Y), passes=5, paint_ray_amplitude=.8))


if __name__ == "__main__":
    mode = sys.argv[sys.argv.index("--")+1]
    if mode == "measure":
        measure()
    elif mode == "render":
        stern.render([("inset", MODEL.with_suffix(".blend"))], directory=OUT, round_number=258, crops=CAMERAS)
        stern.render([("working", base.checked_source("native"))], directory=OUT, round_number=258,
                     crops={"top": CAMERAS["top"]}, receipt_suffix="-top-renders")
    else:
        raise ValueError(mode)
