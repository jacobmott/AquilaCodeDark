"""Import the same textured movement parts used in the rotating report into Unreal."""

import json
from pathlib import Path
import sys

import unreal

asset_subsystem = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from carrier_combat_import import add_socket


def install_rigs(flush=False):
    study = "carrier-flush-r315" if flush else "carrier-articulation-r314"
    spec_name = "carrier-flush-mounts.json" if flush else "carrier-turret-articulation.json"
    suffix = "Flush" if flush else "Rig"
    spec = json.loads((ROOT / "Docs/Plans/ShipHulls" / spec_name).read_bytes())
    receipts = {}
    for ship, slug in (("Delta", "delta-tree"), ("Glacier", "glacier-tongue")):
        directory = f"/Game/Foundation/CarrierRig/{ship}"
        task = unreal.AssetImportTask()
        task.filename = str(ROOT / "Assets/ShipConcepts" / study / slug / (ship + suffix + ".glb"))
        task.destination_path = directory
        task.automated = True
        task.replace_existing = True
        task.save = True
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        paths = asset_subsystem.list_assets(f"{directory}/{ship}{suffix}", recursive=True, include_folder=False)
        assets = [asset_subsystem.load_asset(path) for path in paths]
        meshes = {m.get_name(): m for m in assets if isinstance(m, unreal.StaticMesh)}
        supports = ({"InsetRace"} | {base+suffix for base in ("DeckCover","DeckSaddle") for suffix in ("","1","2")}
                    if flush else {"DeckFoot","LiftSleeve","BearingCap","OpenFork"})
        expected = supports | {
            "Head" + key for key in spec["geometry"]
        }
        assert meshes.keys() == expected, (ship, meshes.keys(), expected)
        for family, g in spec["geometry"].items():
            head = meshes["Head" + family]
            for side, n in ((1, "TipA"), (-1, "TipB")):
                x, y, z = g["tip"]
                add_socket(head, n, unreal.Vector(x, y * side, z), unreal.Rotator())
            head.modify()
            if not asset_subsystem.save_loaded_asset(head, only_if_is_dirty=False):
                raise RuntimeError(f"Unreal could not save {head.get_path_name()}")
        hull_name = "SM_" + ship + "Review"
        hull = asset_subsystem.load_asset(
            f"/Game/Foundation/BoardingReview/{ship}/{hull_name}/StaticMeshes/{hull_name}"
        )
        stations = spec["ships"][ship]
        for i in range(1, 61):
            gun = f"Gun{i:02}"
            if flush:
                socket = add_socket(hull, f"FlushSeat{i:02}", unreal.Vector(), unreal.Rotator())
                scale = stations[gun]["upper_scale"]
                socket.set_editor_property("tag",str(stations[gun]["deck_finish"]))
            else:
                socket = add_socket(hull, f"RigMate{i:02}", unreal.Vector(), unreal.Rotator())
                mate = int(stations["mates"][gun][3:])
                extra = stations["extra_lift"][gun]
                socket.set_editor_property("tag", f"{mate}|{extra:.8f}")
                scale = stations["upper_scale"][gun]
            socket.set_editor_property("relative_scale", unreal.Vector(scale, scale, scale))
        hull.modify()
        if not asset_subsystem.save_loaded_asset(hull, only_if_is_dirty=False):
            raise RuntimeError(f"Unreal could not save {hull.get_path_name()}")
        receipts[ship] = dict(
            parts={n: m.get_path_name() for n, m in meshes.items()},
            textures=[a.get_path_name() for a in assets if isinstance(a, unreal.Texture2D)],
            material=meshes["HeadBurstTurret"].get_material(0).get_path_name(),
            mounted=60, fixed_hinge=flush,
        )
        unreal.log(f"Carrier articulation {ship}: {receipts[ship]}")
    out = ROOT / ".runtime" / study
    out.mkdir(parents=True, exist_ok=True)
    (out / "rig-import.json").write_text(json.dumps(receipts, indent=2), encoding="utf8")


if __name__ == "__main__":
    install_rigs()
