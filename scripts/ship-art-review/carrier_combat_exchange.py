"""Append the fitted game meshes to each original GLB without re-encoding any hull texture or triangle."""
from datetime import datetime, timezone
from hashlib import file_digest
import json
import os
from pathlib import Path
import struct

from boarding_review_mesh import chunk, ROOT, SOURCES


def unpack(path):
    data = path.read_bytes()
    size, kind = struct.unpack_from("<I4s", data, 12)
    assert kind == b"JSON"
    length, kind = struct.unpack_from("<I4s", data, 20 + size)
    assert kind == b"BIN\0"
    return json.loads(data[20:20 + size]), data[28 + size:28 + size + length]


def combine(source, guns, destination):
    hull, body = unpack(source)
    parts, metal = unpack(guns)
    assert len(hull["buffers"]) == len(parts["buffers"]) == 1
    assert not parts.get("skins")
    offset = {k: len(hull[k]) for k in ("bufferViews", "accessors", "materials", "meshes", "nodes")}
    for key in ("images","textures","samplers","animations"):
        if parts.get(key):
            offset[key] = len(hull.setdefault(key,[]))
    for image in parts.get("images",[]):
        image["bufferView"] += offset["bufferViews"]
    for texture in parts.get("textures",[]):
        texture["source"] += offset["images"]
        if "sampler" in texture:
            texture["sampler"] += offset["samplers"]
    for material in parts["materials"]:
        for properties in (material,material.get("pbrMetallicRoughness",{})):
            for key,value in properties.items():
                if key.endswith("Texture") and isinstance(value,dict):
                    value["index"] += offset["textures"]
    for animation in parts.get("animations",[]):
        for sampler in animation["samplers"]:
            sampler["input"] += offset["accessors"]
            sampler["output"] += offset["accessors"]
        for channel in animation["channels"]:
            channel["target"]["node"] += offset["nodes"]
    for view in parts["bufferViews"]:
        view["byteOffset"] = view.get("byteOffset", 0) + len(body)
    for accessor in parts["accessors"]:
        accessor["bufferView"] += offset["bufferViews"]
    for mesh in parts["meshes"]:
        for primitive in mesh["primitives"]:
            primitive["attributes"] = {k: n + offset["accessors"] for k, n in primitive["attributes"].items()}
            primitive["indices"] += offset["accessors"]
            primitive["material"] += offset["materials"]
    for node in parts["nodes"]:
        if "mesh" in node:
            node["mesh"] += offset["meshes"]
        if "children" in node:
            node["children"] = [n + offset["nodes"] for n in node["children"]]
    for key in offset:
        hull[key].extend(parts[key])
    hull["scenes"][hull["scene"]]["nodes"].extend(n + offset["nodes"] for n in parts["scenes"][parts["scene"]]["nodes"])
    for key in ("extensionsUsed", "extensionsRequired"):
        if parts.get(key):
            hull[key] = sorted(set(hull.get(key, []) + parts[key]))
    binary = body + metal
    hull["buffers"][0]["byteLength"] = len(binary)
    payload = chunk(b"JSON", json.dumps(hull, separators=(",", ":")).encode(), b" ") + chunk(b"BIN\0", binary, b"\0")
    destination.write_bytes(struct.pack("<4sII", b"glTF", 2, len(payload) + 12) + payload)
    doc, new = unpack(destination)
    assert new[:len(body)] == body and len(doc["meshes"]) == offset["meshes"] + len(parts["meshes"])


if __name__ == "__main__":
    for slug, ship in json.loads(SOURCES.read_bytes())["ships"].items():
        folder = ROOT / "Assets/ShipConcepts/carrier-combat-r311" / slug
        hull, guns = ROOT / ship["review_export"]["path"], folder / "fittings.glb"
        output = folder / (slug + ".glb")
        combine(hull, guns, output)
        with output.open("rb") as stream:
            digest = file_digest(stream, "sha256").hexdigest()[:12]
        receipt = folder / f"exchange-{digest}.ledger-record.json"
        if not receipt.exists():
            job = dict(id=f"aquila-311-{slug}-exchange-{digest}", provider="python", model="GLB assembly",
                       prompt=None, status="succeeded", created_at=datetime.now(timezone.utc).isoformat(),
                       settings=dict(local=True, credits=0), note="Original hull and fitted gun buffers joined locally.",
                       inputs=[dict(path=Path(os.path.relpath(hull, folder)).as_posix()), dict(path=guns.name)],
                       outputs=[output.name])
            receipt.write_text(json.dumps(dict(schema="asset-ledger.record/1", project="aquila-code-dark-game",
                                               jobs=[job]), indent=2) + "\n", encoding="utf-8")
