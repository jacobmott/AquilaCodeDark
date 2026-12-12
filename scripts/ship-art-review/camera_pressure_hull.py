"""Extract the intact authored pressure hull for camera queries, keeping the visible port mesh separate."""
from hashlib import file_digest
import json
import struct

import numpy as np

from boarding_review_mesh import ROOT, chunk
from hangar_mesh import read_array

CORES = {"Delta": "Shallow fan pressure hull", "Glacier": "Layered shell and recessed port wall"}


def pressure_geometry(ship, record):
    path=ROOT/record["path"]
    with path.open("rb") as stream:
        if file_digest(stream,"sha256").hexdigest()!=record["sha256"]:
            raise ValueError(f"Changed pressure hull source: {path}")
    raw=path.read_bytes()
    length,=struct.unpack_from("<I",raw,12)
    doc=json.loads(raw[20:20+length])
    binary=memoryview(raw)[28+length:]
    node,=(n for n in doc["nodes"] if n["name"]==CORES[ship])
    vertices=[]
    indices=[]
    offset=0
    for part in doc["meshes"][node["mesh"]]["primitives"]:
        points=read_array(doc,binary,part["attributes"]["POSITION"])+node.get("translation",(0,0,0))
        vertices.append(points)
        indices.append(read_array(doc,binary,part["indices"]).ravel().astype("<u4")+offset)
        offset+=len(points)
    return np.concatenate(vertices).astype("<f4"),np.concatenate(indices).astype("<u4")


def prepare_pressure_hull(ship, record, output):
    pos,idx=pressure_geometry(ship,record)
    name=f"SM_Camera{ship}"
    size=pos.nbytes+idx.nbytes
    doc=dict(asset=dict(version="2.0"),scene=0,scenes=[dict(nodes=[0])],nodes=[dict(name=name,mesh=0)],
             meshes=[dict(name=name,primitives=[dict(attributes=dict(POSITION=0),indices=1,mode=4)])],
             buffers=[dict(byteLength=size)],
             bufferViews=[dict(buffer=0,byteOffset=0,byteLength=pos.nbytes,target=34962),
                          dict(buffer=0,byteOffset=pos.nbytes,byteLength=idx.nbytes,target=34963)],
             accessors=[dict(bufferView=0,componentType=5126,count=len(pos),type="VEC3",min=pos.min(0).tolist(),max=pos.max(0).tolist()),
                        dict(bufferView=1,componentType=5125,count=len(idx),type="SCALAR")])
    body=chunk(b"JSON",json.dumps(doc,separators=(",",":")).encode(),b" ")+chunk(b"BIN\0",pos.tobytes()+idx.tobytes(),b"\0")
    (output/(name+".glb")).write_bytes(struct.pack("<4sII",b"glTF",2,len(body)+12)+body)
