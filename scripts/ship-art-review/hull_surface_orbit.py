"""Inspect the delivered GLB silhouettes at repeatable bearings, including steep underside views."""
from datetime import datetime, timezone
from pathlib import Path
import io
import json
import os
import struct
import sys

import cv2
import numpy as np
from numba import njit
from PIL import Image, ImageDraw

from paired_hull_evidence import font, read, rec, write
from hull_surface_files import OUT, model


SHIPS = ("delta-tree", "glacier-tongue")
ANGLES = [(a, e) for e in (-42, 0, 36) for a in range(0, 360, 30)] + [(90, -90), (90, 90)]
TYPES = {5121:"u1", 5123:"<u2", 5125:"<u4", 5126:"<f4"}
WIDTHS = {"SCALAR":1, "VEC2":2, "VEC3":3, "VEC4":4}


def receipt(folder, label, provider, version, inputs, outputs, settings):
    relative = lambda p: Path(os.path.relpath(p, folder)).as_posix()
    job = dict(id=f"aquila-266-{folder.name}-{label}-" + rec(outputs[0])["sha256"][:12],
               provider=provider, model=version, prompt=None, status="succeeded",
               created_at=datetime.now(timezone.utc).isoformat(),
               inputs=[{"path":relative(p)} for p in inputs], outputs=[relative(p) for p in outputs],
               settings=dict(local=True, credits=0, **settings))
    file=folder/(label+".ledger-record.json")
    if file.exists():
        existing=read(file)["jobs"]
        if any(all(old.get(k)==v for k,v in job.items() if k!="created_at") for old in existing):
            return
    else:
        existing=[]
    write(file,dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[*existing,job]))


class Hull:
    def __init__(self, file):
        with file.open("rb") as source:
            magic, version, length = struct.unpack("<4sII", source.read(12))
            assert (magic, version, length) == (b"glTF", 2, file.stat().st_size)
            n, kind = struct.unpack("<I4s", source.read(8))
            assert kind == b"JSON"
            self.doc = json.loads(source.read(n))
            n, kind = struct.unpack("<I4s", source.read(8))
            assert kind == b"BIN\0"
            self.binary = source.read(n)
        vertices, coordinates, triangles, ids, materials = [], [], [], [], []
        offset = 0
        self.names = []
        nodes=self.doc["nodes"]
        assert set(self.doc["scenes"][self.doc["scene"]]["nodes"])==set(range(len(nodes)))
        for node in nodes:
            assert set(node) <= {"name","mesh","translation"}
            self.names.append(node["name"])
            for prim in self.doc["meshes"][node["mesh"]]["primitives"]:
                assert prim.get("mode",4) == 4
                xyz = self.array(prim["attributes"]["POSITION"]) + np.array(node.get("translation",(0,0,0)), np.float32)
                world = np.column_stack((xyz[:,0], -xyz[:,2], xyz[:,1]))
                idx = self.array(prim["indices"]).astype(np.int32).reshape(-1,3)
                vertices.append(world)
                attr=prim["attributes"]
                coordinates.append(self.array(attr["TEXCOORD_0"]) if "TEXCOORD_0" in attr else np.zeros((len(world),2),np.float32))
                triangles.append(idx + offset)
                ids.append(np.full(len(idx), len(self.names)-1, np.int16))
                materials.append(np.full(len(idx), prim["material"], np.int16))
                offset += len(world)
        self.xyz, self.tri = np.concatenate(vertices), np.concatenate(triangles)
        self.uv=np.concatenate(coordinates)
        self.ids, self.materials = np.concatenate(ids), np.concatenate(materials)
        p = self.xyz[self.tri]
        normals = np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0])
        length = np.linalg.norm(normals,axis=1)
        self.normals = normals / np.maximum(length[:,None],1e-9)
        self.zero_area = int((length<1e-7).sum())

    def array(self, idx):
        a = self.doc["accessors"][idx]
        v = self.doc["bufferViews"][a["bufferView"]]
        dtype, n = np.dtype(TYPES[a["componentType"]]), WIDTHS[a["type"]]
        return np.ndarray((a["count"],n),dtype, self.binary,
                          v.get("byteOffset",0)+a.get("byteOffset",0),
                          strides=(v.get("byteStride",dtype.itemsize*n),dtype.itemsize))

    def image(self, idx):
        image = self.doc["images"][idx]
        view = self.doc["bufferViews"][image["bufferView"]]
        start = view.get("byteOffset",0)
        return Image.open(io.BytesIO(self.binary[start:start+view["byteLength"]]))


def frame(xyz, az, el, size=(966,622)):
    a,e = np.deg2rad([az,el])
    eye = np.array([np.cos(a)*np.cos(e),np.sin(a)*np.cos(e),np.sin(e)])
    right = np.array([-np.sin(a),np.cos(a),0])
    up = np.cross(eye,right)
    projected=xyz @ np.asarray([right,-up,eye],np.float32).T
    # Fixed zoom across both rounds. Both bounded models fit, including the original aerials.
    rate = min(size[0]/1380, size[1]/(1380*abs(np.sin(e))*abs(np.cos(a)) + 590*abs(np.cos(e)) + 95))
    center = np.array([0.,0.,65.]) @ np.array([right,-up,eye]).T
    projected[:,:2]=(projected[:,:2]-center[:2])*rate + np.array(size)*.5
    return np.ascontiguousarray(projected), eye


@njit(cache=True)
def raster(xyz, tris, w, h):
    depth = np.full((h,w),-1e9,np.float32)
    faces = np.full((h,w),-1,np.int32)
    for i in range(len(tris)):
        ia,ib,ic=tris[i]
        x,y,z=xyz[ia]
        ax,ay,az=xyz[ib]-xyz[ia]
        bx,by,bz=xyz[ic]-xyz[ia]
        det=ax*by-ay*bx
        if abs(det)<1e-7: continue
        for j in range(max(0,int(np.ceil(y+min(0.,ay,by)))),min(h,int(np.floor(y+max(0.,ay,by)))+1)):
            for k in range(max(0,int(np.ceil(x+min(0.,ax,bx)))),min(w,int(np.floor(x+max(0.,ax,bx)))+1)):
                s=((k-x)*by-(j-y)*bx)/det
                t=(ax*(j-y)-ay*(k-x))/det
                if s >= 0 and t >= 0 and s+t <= 1:
                    d=z+s*az+t*bz
                    if d>depth[j,k]:
                        depth[j,k]=d
                        faces[j,k]=i
    return faces


def clay(hull, faces, eye):
    ok=faces>=0
    n=hull.normals[faces[ok]]
    light=np.array([-.25,-.54,.8])
    flipped=np.where((n@eye<0)[:,None],-n,n)
    value=np.clip(121+72*(flipped@light)+30*(flipped@eye),43,231)
    out=np.empty((*faces.shape,3),np.uint8)
    out[:]=(26,32,40)
    out[ok]=np.minimum(255,value[:,None]*np.array([1,.977,.936]))
    return Image.fromarray(out)


def islands(hull, faces):
    mask=(faces>=0).astype("uint8")
    count,labels,stats,_=cv2.connectedComponentsWithStats(mask,8)
    main=1+int(np.argmax(stats[1:,-1]))
    out=[]
    for i in range(1,count):
        x,y,w,h,area=stats[i].tolist()
        if i==main or area<4: continue
        select=labels[y:y+h,x:x+w]==i
        tris=faces[y:y+h,x:x+w][select]
        objs,counts=np.unique(hull.ids[tris],return_counts=True)
        dominant=int(objs[np.argmax(counts)])
        pts=hull.xyz[hull.tri[tris]].mean(axis=(0,1)).round(1)
        out.append(dict(pixels=area,bounds=[x,y,w,h],part=hull.names[dominant],world=pts.tolist()))
    return sorted(out,key=lambda r:-r["pixels"])


def survey(ship, stage):
    folder = OUT/ship/stage
    folder.mkdir(parents=True,exist_ok=True)
    file = model(ship,stage,"exchange")
    hull=Hull(file)
    checks={}
    cols=4
    board=Image.new("RGB",(cols*390, ((len(ANGLES)+cols-1)//cols)*226),(19,24,31))
    d=ImageDraw.Draw(board)
    for i,(az,el) in enumerate(ANGLES):
        projected,eye=frame(hull.xyz,az,el)
        faces=raster(projected,hull.tri,966,622)
        x0,y0,x1,y1=Image.fromarray((faces>=0).astype("uint8")).getbbox()
        assert x0>0 and y0>0 and x1<966 and y1<622,(ship,az,el,(x0,y0,x1,y1))
        title=f"{az:03} / {el:+03}"
        checks[title]=dict(detached=islands(hull,faces),visible_pixels=int((faces>=0).sum()))
        im=clay(hull,faces,eye)
        im=im.crop((max(0,x0-12),max(0,y0-12),min(966,x1+12),min(622,y1+12)))
        im.thumbnail((382,195),Image.Resampling.LANCZOS)
        x=i%cols*390; y=i//cols*226
        board.paste(im,(x+(390-im.width)//2,y+24+(195-im.height)//2))
        d.text((x+8,y+3),title,font=font(15),fill=(188,200,211))
    boardfile=folder/"clay-orbit.webp"
    board.save(boardfile,quality=92,method=4)
    write(folder/"orbit.json",dict(size=[966,622],mesh_count=len(hull.names),triangles=len(hull.tri),
          zero_area_triangles=hull.zero_area,min_island_pixels=4,views=checks))
    receipt(folder,"orbit","local CPU diagnostic rasterizer","flat triangle normals", [file,Path(__file__)],[boardfile],
            dict(bearings=ANGLES,resolution=[966,622],two_sided=True))
    print(ship,stage,"views",len(checks),"detached",sum(len(v["detached"]) for v in checks.values()),flush=True)


if __name__=="__main__":
    for ship in sys.argv[2:] or SHIPS:
        survey(ship,sys.argv[1])
