"""Resolve the shared battery layout for Blender, Unreal and the cooked review."""
from hashlib import sha256
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PLAN = ROOT / "Docs/Plans/ShipHulls/carrier-batteries.json"
COLUMN_PLAN = PLAN.with_name("carrier-turret-columns.json")


def column_layout(ship):
    """Apply the authored vertical changes to the accepted battery, retaining every fitting ID."""
    raw = PLAN.read_bytes()
    layout = json.loads(raw)["ships"][ship]
    revision = json.loads(COLUMN_PLAN.read_bytes())
    if revision["base_sha256"] != sha256(raw).hexdigest():
        raise ValueError("Turret columns must be remeasured against the changed battery")
    raised = revision["ships"][ship]["pairs"]
    for seat in layout["seats"]:
        column = raised.get(str(seat.get("pair")))
        if column is not None:
            seat["column_from_z"] = seat["surface"]["z"]
            seat["surface"]["z"] = column["top_m"]
            seat["landing"] = column["foot_rings"][seat["name"]]
    return layout
