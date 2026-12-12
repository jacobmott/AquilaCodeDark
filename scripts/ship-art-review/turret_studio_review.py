"""Make browser-sized copies from the downloaded, unmodified Studio models."""
import argparse
import copy
from datetime import datetime, timezone
import hashlib
from io import BytesIO
import json
from pathlib import Path
import subprocess

import numpy as np
from PIL import Image

from carrier_rig_geometry import Gltf, read_array, unpack

ROOT=Path(__file__).resolve().parents[2]
ART=ROOT/"Assets/ShipConcepts/turret-design-r333"


def derive(src, *, scratch_root=None, face_budget=55000, texture_limit=1024, job_prefix="r333-review"):
    folder=src.parent
    out=folder/"review.glb"
    receipt=folder/"review.ledger-record.json"
    if out.exists() and receipt.exists() and out.stat().st_mtime >= max(src.stat().st_mtime,Path(__file__).stat().st_mtime,Path(__file__).with_name("turret_studio_simplify.mjs").stat().st_mtime):
        prior=json.loads(receipt.read_bytes())["jobs"][0]
        if prior.get("face_budget",55000)==face_budget and prior["texture_limit"]==texture_limit:
            return
    metadata=json.loads((folder/"submission.json").read_bytes())
    scratch=(scratch_root or ROOT/".runtime/carrier-turret-design-r333")/metadata["provider_task_id"]
    scratch.mkdir(exist_ok=True,parents=True)
    reduced=scratch/"triangles.bin"
    process=subprocess.run(["node",str(Path(__file__).with_name("turret_studio_simplify.mjs")),str(src),str(reduced),str(face_budget)],
                           capture_output=True,text=True,check=True)
    resolution=json.loads(process.stdout)
    triangles=np.fromfile(reduced,"<u4").reshape(-1,3)
    used,indices=np.unique(triangles,return_inverse=True)
    original,binary=unpack(src)
    prim=original["meshes"][0]["primitives"][0]
    kit=Gltf()
    for key in ["extensionsUsed","materials","textures","samplers"]:
        if key in original: kit.doc[key]=copy.deepcopy(original[key])
    kit.doc["images"]=[]
    for pic in original["images"]:
        view=original["bufferViews"][pic["bufferView"]]
        start=view.get("byteOffset",0)
        with Image.open(BytesIO(binary[start:start+view["byteLength"]])) as img:
            img.thumbnail((texture_limit,texture_limit),Image.Resampling.LANCZOS)
            stream=BytesIO()
            png=pic["mimeType"]=="image/png"
            img.convert("RGB").save(stream,"PNG" if png else "JPEG",**({} if png else {"quality":90}))
            entry=dict(pic,bufferView=kit.blob(stream.getvalue()))
            kit.doc["images"].append(entry)
    attrs={}
    for key,idx in prim["attributes"].items():
        a=original["accessors"][idx]
        attrs[key]=kit.array(read_array(original,binary,idx)[used],a["type"],34962,bounds=key=="POSITION")
    fixed=dict(attributes=attrs,indices=kit.array(indices.ravel(),"SCALAR",34963,True,True),material=prim.get("material",0))
    name=folder.parent.name+" studio shape"
    kit.doc["meshes"].append(dict(name=name,primitives=[fixed]))
    node=original["nodes"][0]
    kit.node(name,mesh=0,**{k:node[k] for k in ("translation","rotation","scale","matrix") if k in node})
    kit.write(out)
    assert len(triangles)<len(read_array(original,binary,prim["indices"]))/4
    job=dict(id=job_prefix+"-"+metadata["provider_task_id"],provider="local",model="meshoptimizer / Pillow",
             status="succeeded",created_at=datetime.now(timezone.utc).isoformat(),prompt=None,
             inputs=[dict(path=src.name,role="Unmodified Tripo Studio original")],outputs=[out.name],
             sha256=hashlib.sha256(out.read_bytes()).hexdigest(),texture_limit=texture_limit,face_budget=face_budget,**resolution)
    receipt.write_bytes((json.dumps(dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]),indent=2)+"\n").encode())
    print(folder.relative_to(ROOT),resolution,out.stat().st_size,flush=True)


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("file",nargs="?")
    args=parser.parse_args()
    for f in ([Path(args.file).resolve()] if args.file else ART.rglob("studio/model.glb")):
        derive(f)
