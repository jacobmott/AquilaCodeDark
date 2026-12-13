"""Bake node translations into one Unreal import mesh without changing the reviewed surfaces."""
import json
import struct
from hashlib import sha256
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / ".runtime/boarding-review-r273"
SOURCES = ROOT / "Docs/Testing/research-battleship-playable-fit-review.json"


def chunk(tag, payload, pad):
    payload += pad * (-len(payload) % 4)
    return struct.pack("<I4s", len(payload), tag) + payload


def prepare(review, name, output=OUT, adapt=None):
    import numpy as np

    source = ROOT / review["path"]
    raw = source.read_bytes()
    if sha256(raw).hexdigest() != review["sha256"]:
        raise ValueError(f"Reviewed export changed: {source}")
    length, tag = struct.unpack_from("<I4s", raw, 12)
    assert tag == b"JSON"
    doc = json.loads(raw[20:20 + length])
    binary = bytearray(raw[28 + length:])
    nodes = doc["nodes"]
    assert set(doc["scenes"][doc["scene"]]["nodes"]) == set(range(len(nodes)))
    primitives = []
    for node in nodes:
        assert set(node) <= {"mesh", "name", "translation"}
        translation = np.array(node.get("translation", [0, 0, 0]), dtype="<f4")
        for original in doc["meshes"][node["mesh"]]["primitives"]:
            primitive = dict(original, attributes=dict(original["attributes"]))
            index = primitive["attributes"]["POSITION"]
            acc = doc["accessors"][index]
            view = doc["bufferViews"][acc["bufferView"]]
            assert acc["type"] == "VEC3" and acc["componentType"] == 5126
            positions = np.ndarray((acc["count"], 3), "<f4", binary,
                                   view.get("byteOffset", 0) + acc.get("byteOffset", 0),
                                   strides=(view.get("byteStride", 12), 4)) + translation
            if adapt is not None:
                positions = adapt(doc, binary, primitive, positions, name)
                if positions is None:
                    continue
            payload = positions.tobytes()
            new_view = len(doc["bufferViews"])
            doc["bufferViews"].append(dict(buffer=0, byteOffset=len(binary), byteLength=len(payload), target=34962))
            binary.extend(payload)
            primitive["attributes"]["POSITION"] = len(doc["accessors"])
            doc["accessors"].append(dict(bufferView=new_view, componentType=5126, type="VEC3",
                                         count=len(positions), min=positions.min(0).tolist(), max=positions.max(0).tolist()))
            primitives.append(primitive)
    # Unique short asset names also keep Windows cook paths short. Original image bytes stay embedded.
    for key, prefix in (("materials", "M"), ("images", "I"), ("textures", "T")):
        for index, item in enumerate(doc[key]):
            item["name"] = f"{prefix}_{name}_{index:03}"
    mesh = f"SM_{name}Review"
    doc.update(meshes=[dict(name=mesh, primitives=primitives)], nodes=[dict(name=mesh, mesh=0)],
               scenes=[dict(nodes=[0])], scene=0, buffers=[dict(byteLength=len(binary))])
    body = chunk(b"JSON", json.dumps(doc, separators=(",", ":")).encode(), b" ") + chunk(b"BIN\0", bytes(binary), b"\0")
    target = output / (mesh + ".glb")
    target.write_bytes(struct.pack("<4sII", b"glTF", 2, len(body) + 12) + body)
    print(mesh, len(nodes), "nodes,", len(primitives), "primitives,", len(doc["materials"]), "materials")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    ships = json.loads(SOURCES.read_bytes())["ships"]
    for ship, name in (("delta-tree", "Delta"), ("glacier-tongue", "Glacier")):
        prepare(ships[ship]["review_export"], name)
