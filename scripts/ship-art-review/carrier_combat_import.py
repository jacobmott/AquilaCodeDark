"""Install the measured fitting sockets on Unreal's reviewed carrier mesh during its import."""
import json
from pathlib import Path

import unreal
from carrier_battery_layout import column_layout

asset_subsystem = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)

PLAN = Path(__file__).resolve().parents[2] / "Docs/Plans/ShipHulls/carrier-combat-mounts.json"


def export_fittings(directory):
    """Blender's review uses the same triangles and material sections as the game."""
    for name in ("SM_BurstTurret", "SM_KineticCannon", "SM_PlasmaCaster", "SM_PulseRepeater"):
        task = unreal.AssetExportTask()
        task.object = asset_subsystem.load_asset("/Game/Foundation/" + name)
        task.filename = str(directory / (name + ".fbx"))
        task.automated, task.prompt, task.replace_identical = True, False, True
        task.exporter = unreal.StaticMeshExporterFBX()
        task.options = unreal.FbxExportOption()
        task.options.set_editor_property("collision", False)
        task.options.set_editor_property("level_of_detail", False)
        if not unreal.Exporter.run_asset_export_task(task):
            raise RuntimeError(f"Cannot export fitted mesh {name}")


def add_socket(mesh, name, location, rotation):
    socket = mesh.find_socket(name)
    if socket is None:
        socket = unreal.new_object(unreal.StaticMeshSocket, outer=mesh)
        socket.set_editor_property("socket_name", name)
        mesh.add_socket(socket)
    socket.set_editor_property("relative_location", location)
    socket.set_editor_property("relative_rotation", rotation)
    return socket


def unreal_vector(xyz):
    return unreal.Vector(xyz[0], -xyz[1], xyz[2])


def install(mesh, ship, batteries=False, columns=False, flush=False):
    path = PLAN.with_name("carrier-batteries.json") if batteries or flush else PLAN
    if columns:
        item = column_layout(ship)
    else:
        item = json.loads(path.read_bytes())["ships"][ship]
    stations = json.loads(PLAN.with_name("carrier-flush-mounts.json").read_bytes())["ships"][ship] if flush else {}
    for seat in item["seats"]:
        surface = seat["surface"]
        position = (*seat["xy"], surface["z"])
        forward, normal = surface["forward"], surface["normal"]
        if seat["name"] in stations:
            station = stations[seat["name"]]
            position = station["center"]
            forward, _, normal = zip(*station["axes"])
        rotation = unreal.MathLibrary.make_rot_from_xz(unreal_vector(forward), unreal_vector(normal))
        socket = add_socket(mesh, seat["name"], unreal_vector([v * 100 for v in position]), rotation)
        if "weapon" in seat:
            socket.set_editor_property("tag", seat["weapon"])

    # Room origins at the forward windows of the two command galleries. The boarding port remains independent.
    if ship == "Delta":
        add_socket(mesh, "CarrierBridge", unreal.Vector(-3400, 500, 19800), unreal.Rotator(yaw=-139.92707282))
    else:
        add_socket(mesh, "CarrierBridge", unreal.Vector(50100, 0, 10600), unreal.Rotator())

    armor, spine = (17, 1) if ship == "Delta" else (12, 2)
    rows = list(mesh.get_editor_property("static_materials"))
    for index, slot in ((armor, "Armor"), (spine, "Spine")):
        row = next(r for r in rows if str(r.material_slot_name) in (f"M_{ship}_{index:03}", slot))
        row.set_editor_property("material_slot_name", slot)
    mesh.set_editor_property("static_materials", rows)
    assert mesh.get_material_index("Armor") >= 0 and mesh.get_material_index("Spine") >= 0
    mesh.modify()
