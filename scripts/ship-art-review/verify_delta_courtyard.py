"""Reopen each Delta file and compare its visible meshes, seats and stations to its own parent."""
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from delta_courtyard_review import OUT, RIBS, SADDLES, SHIP, arch, model
from verify_bridge_and_stations import old_meshes
import verify_dorsal_instruments as dorsal


def verify():
    removed = set(RIBS + [SADDLES])
    parent_check = arch.read(model("before").parent / "reopened.json")["formats"]
    roof_layout = arch.read(dorsal.study.OUT / SHIP / "layout.json")
    results = {}
    for kind in ("native", "exchange"):
        arch.load(model("before", kind))
        parent = old_meshes()
        old_contacts = dorsal.contacts(SHIP, roof_layout)
        arch.load(model("final", kind))
        current = old_meshes()
        assert set(parent) - set(current) == removed
        assert not set(current) - set(parent)
        assert all(value == parent[name] for name, value in current.items())
        assert all(f"{side} branch {i}" in current for side in ("Port", "Starboard") for i in range(1, 7))
        assert "Recessed deck between branches" in current
        bank = dorsal.stern.bank(SHIP)
        controls = json.loads(json.dumps(dorsal.stern.delta_controls(bank)))
        assert controls == parent_check[kind]["retained_controls"]
        assert dorsal.contacts(SHIP, roof_layout) == old_contacts
        assert dorsal.measure(SHIP) == parent_check[kind]["retained_instrument_fit"]
        assert bank["held_mean_px"] == parent_check[kind]["outlet_error_px"]
        results[kind] = dict(parent_meshes=len(parent), identical_retained_meshes=len(current),
                             removed=sorted(removed), branches=12, outer_bearings=controls["bearing_count"],
                             visible_spar_tips=controls["visible_tips"],
                             bow_mounts=sum(len(foot["contacts"]) for foot in controls["feet"].values()),
                             exhaust_castings=len(controls["six_castings"]), outlet_error_px=bank["held_mean_px"])
    assert results["native"] == results["exchange"]
    package = dorsal.stern.saved.exchange_package(model("final", "exchange"))
    arch.write(OUT / "reopened.json", dict(formats=results, package=package))
    print("Both formats retained", results["native"]["identical_retained_meshes"], "matching meshes.", flush=True)


if __name__ == "__main__":
    verify()
