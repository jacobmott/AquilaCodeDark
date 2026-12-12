"""Remove Delta's two sculpted bow fittings from a derived hull. Keep the original plate and image bytes."""
from hashlib import file_digest
import json
from pathlib import Path
import struct

from boarding_review_mesh import ROOT, chunk
from carrier_combat_exchange import unpack
from carrier_battery_layout import PLAN

ART = ROOT / "Assets/ShipConcepts/carrier-batteries-r312"
PREVIOUS = ROOT / "Docs/Testing/research-battleship-delta-clean-finish.json"
COLUMN_ART = ROOT / "Assets/ShipConcepts/carrier-columns-r313"
BOW = {f"{side} bow fitting · {part}" for side in ("Port", "Starboard")
       for part in ("ivory cheeks", "paired spars", "plated pedestal", "roof fittings")}


def record(path):
    with path.open("rb") as f:
        digest = file_digest(f, "sha256").hexdigest()
    return dict(path=path.relative_to(ROOT).as_posix(), sha256=digest, bytes=path.stat().st_size)


def cleaned_delta(source, target):
    doc, binary = unpack(ROOT / source["path"])
    assert record(ROOT / source["path"])["sha256"] == source["sha256"]
    nodes = doc["nodes"]
    assert {n["name"] for n in nodes} >= BOW
    assert len(doc["scenes"]) == 1 and doc["scenes"][0]["nodes"] == list(range(len(nodes)))
    kept = [n for n in nodes if n["name"] not in BOW]
    assert len(kept) == len(nodes) - 8
    used = sorted({n["mesh"] for n in kept})
    index = {old: new for new, old in enumerate(used)}
    for n in kept:
        n["mesh"] = index[n["mesh"]]
    doc["meshes"] = [doc["meshes"][i] for i in used]
    doc["nodes"], doc["scenes"][0]["nodes"] = kept, list(range(len(kept)))
    primitives = [p for m in doc["meshes"] for p in m["primitives"]]
    used = sorted({i for p in primitives for i in (p["indices"], *p["attributes"].values())})
    index = {old: new for new, old in enumerate(used)}
    for p in primitives:
        p["indices"] = index[p["indices"]]
        p["attributes"] = {k: index[i] for k, i in p["attributes"].items()}
    doc["accessors"] = [doc["accessors"][i] for i in used]
    refs = [*doc["accessors"], *doc["images"]]
    views = sorted({r["bufferView"] for r in refs})
    index = {old: new for new, old in enumerate(views)}
    data = bytearray()
    for i in views:
        v = doc["bufferViews"][i]
        old = v.get("byteOffset", 0)
        data.extend(bytes(-len(data) % 4))
        v["byteOffset"] = len(data)
        data.extend(binary[old:old + v["byteLength"]])
    for r in refs:
        r["bufferView"] = index[r["bufferView"]]
    doc["bufferViews"] = [doc["bufferViews"][i] for i in views]
    doc["buffers"][0]["byteLength"] = len(data)
    body = chunk(b"JSON", json.dumps(doc, separators=(",", ":")).encode(), b" ") + chunk(b"BIN\0", bytes(data), b"\0")
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(struct.pack("<4sII", b"glTF", 2, len(body) + 12) + body)
    return record(target)
