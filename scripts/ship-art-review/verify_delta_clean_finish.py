"""Reopen native and exchange Delta models and verify the original seats and visible shapes."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from delta_clean_finish import OUT, SHIP, arch, model
from verify_bridge_and_stations import old_meshes
import verify_dorsal_instruments as dorsal


def checks(layout):
    bank = dorsal.stern.bank(SHIP)
    controls = dorsal.stern.delta_controls(bank)
    return dict(bow_contacts=sum(len(foot["contacts"]) for foot in controls["feet"].values()),
                bearings=controls["bearing_count"], spar_tips=controls["visible_tips"],
                exhaust_castings=len(controls["six_castings"]), controls=controls,
                outlet_drawing_error_px=bank["held_mean_px"], instrument_fit=dorsal.measure(SHIP),
                contacts=dorsal.contacts(SHIP, layout))


def main():
    layout = arch.read(dorsal.study.OUT / SHIP / "layout.json")
    results = {}
    for kind in ("native", "exchange"):
        arch.load(model("before", kind))
        old, reference = old_meshes(), checks(layout)
        arch.load(model("final", kind))
        new, current = old_meshes(), checks(layout)
        assert old == new and len(new) == 213
        assert reference == current
        assert current["bow_contacts"] == 10 and current["bearings"] == 12 and current["spar_tips"] == 44
        print(kind, current["exhaust_castings"], "castings; independent outlet error", current["outlet_drawing_error_px"], flush=True)
        recorded = arch.read(model("before",kind).parent / "reopened.json")["formats"][kind]["outlet_error_px"]
        assert current["exhaust_castings"] == 6 and abs(current["outlet_drawing_error_px"] - recorded) < .0011
        assert all(f"{s} branch {i}" in new for s in ("Port", "Starboard") for i in range(1,7))
        assert not any("courtyard rib" in name for name in new)
        results[kind] = dict(identical_mesh_shapes=len(new), branches=12, **current)
    assert results["native"]["instrument_fit"] == results["exchange"]["instrument_fit"]
    package = dorsal.stern.saved.exchange_package(model("final","exchange"))
    arch.write(OUT / "final/reopened.json", dict(formats=results, package=package))
    print("Reopened both models: 213 matching meshes, 12 branches, 10 bow contacts and 44 spar tips.")


if __name__ == "__main__":
    main()
