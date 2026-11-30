"""Check Glacier's mounts, earlier drawing measurements and untouched hull shapes in both delivery formats."""
import json
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from glacier_smooth_deck import CROWN, DECKS, LAMPS, OUT, SHIP, arch, model
from verify_bridge_and_stations import old_meshes
from verify_hull_surface import dorsal, glacier_seats


def verify(stage):
    parent_folder = model("before").parent / "after"
    original = arch.read(parent_folder / "reopened.json")["formats"]
    roof_layout = arch.read(dorsal.study.OUT / SHIP / "layout.json")
    arch_layout = arch.read(model("before").parent / "layout.json")
    results = {}
    for kind in ("native", "exchange"):
        arch.load(model("before", kind))
        parent = old_meshes()
        if kind == "native":
            original_rings = arch.points(arch.obj(arch.SHELL))[:4060].reshape(140,29,3)
        contacts = dorsal.contacts(SHIP, roof_layout)
        arch.load(model(stage, kind))
        updated = old_meshes()
        changed = sorted(name for name in parent if parent[name] != updated.get(name))
        assert set(parent) == set(updated)
        expected = {CROWN, LAMPS, arch.SHELL} if stage == "final" else {CROWN, LAMPS}
        assert set(changed) == expected, changed
        if kind == "native" and stage == "final":
            rings = arch.points(arch.obj(arch.SHELL))[:4060].reshape(140,29,3)
            outside = (rings[:,0,0] < -410) | (rings[:,0,0] > 245)
            assert np.array_equal(rings[outside],original_rings[outside])
            assert np.array_equal(rings[:,np.r_[0:3,11:29]],original_rings[:,np.r_[0:3,11:29]])
            center = (rings[:,0,0] >= -290) & (rings[:,0,0] <= 118)
            assert np.all(np.diff(rings[center,2:12,1],axis=1) > 0)
        bank = dorsal.stern.bank(SHIP)
        controls = json.loads(json.dumps(dorsal.stern.glacier_controls(bank, dorsal.stern.surfaces(SHIP))))
        previous = original[kind]
        assert controls == previous["retained_controls"], [k for k in controls if controls[k] != previous["retained_controls"].get(k)]
        assert dorsal.measure(SHIP) == previous["retained_instrument_fit"]
        assert dorsal.contacts(SHIP, roof_layout) == contacts
        joints = glacier_seats(arch_layout)
        assert joints == previous["joints"]
        assert bank["held_mean_px"] == previous["outlet_error_px"]
        slots = [slot for name in DECKS for slot in arch.obj(name).data.materials if slot]
        for slot in (s for s in slots if s.name.startswith("Glacier command deck · ")):
            shader = next(n for n in slot.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
            assert not shader.inputs["Normal"].is_linked and not shader.inputs["Roughness"].is_linked
        results[kind] = dict(meshes=len(updated), matching_meshes=len(updated)-len(changed), reshaped=changed,
                             joints=joints, dome_mounts=contacts, independent_outlet_error_px=bank["held_mean_px"],
                             previous_sightlines_and_dome_fit_match=True)
    assert results["native"] == results["exchange"]
    data = dict(formats=results, package=dorsal.stern.saved.exchange_package(model(stage, "exchange")))
    arch.write(OUT / stage / "reopened.json", data)
    print("Both reopened files:", results["native"]["matching_meshes"], "original mesh shapes and", joints, flush=True)


if __name__ == "__main__":
    verify(sys.argv[-1])
