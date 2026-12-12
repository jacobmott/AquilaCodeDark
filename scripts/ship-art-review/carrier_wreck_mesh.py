"""Fracture the exact Unreal import hulls. Preserve exterior UVs and build metal inside each tear."""
from datetime import datetime, timezone
from hashlib import file_digest
import json
import os
from pathlib import Path

import numpy as np

from carrier_combat_exchange import ROOT, unpack
from carrier_rig_geometry import Gltf, read_array

ART = ROOT / "Assets/ShipConcepts/carrier-wrecks"
NAMES = ("PortDrive", "StarboardDrive", "AftHull", "Keel", "Bridge", "Foredeck", "Prow")
INTERIOR = (
    ("FractureWeb", (.037, .034, .031), .74),
    ("FractureRib", (.16, .125, .091), .64),
    ("FractureEdge", (.29, .22, .14), .72),
)


class Tear:
    """Work in glTF axes. Two smooth folds and a shorter serration make a shared, irregular tear."""
    def __init__(self, axis, level, slopes, seed):
        self.axis = axis
        self.uv = [i for i in range(3) if i != axis]
        self.level, self.slopes, self.seed = level, np.asarray(slopes), seed

    def height(self, uv):
        u, v = uv[..., 0], uv[..., 1]
        return (self.level + uv @ self.slopes + 13*np.sin(u*.037 + v*.013 + self.seed)
                + 7*np.sin(v*.075 - u*.021 + self.seed*.7) + 3*np.sin(u*.18 + v*.09))

    def distance(self, xyz):
        return xyz[..., self.axis] - self.height(xyz[..., self.uv])

    def points(self, uv):
        p = np.zeros((*uv.shape[:-1], 3))
        p[..., self.uv] = uv
        p[..., self.axis] = self.height(uv)
        return p


def layout(ship):
    glacier = ship == "Glacier"
    engines = (Tear(2, -8 if glacier else 9, (.065, -.14), 5), 0, 1)
    aft = (Tear(0, -427 if glacier else -402, (.21, -.19), 3), engines, 2)
    middle = (Tear(1, 62 if glacier else 55, (.11, -.16), 1), 3, 4)
    nose = (Tear(0, 466 if glacier else 438, (-.34, .21), 3.5), 5, 6)
    return (Tear(0, -155 if glacier else -188, (-.16, .31), 2.4), aft,
            (Tear(0, 218 if glacier else 188, (.3, -.21), 9), middle, nose))


def hull_data(doc, buf):
    all_faces, slots = [], []
    for prim in doc["meshes"][0]["primitives"]:
        attrib = prim["attributes"]
        pos = read_array(doc, buf, attrib["POSITION"])
        values = [pos, read_array(doc, buf, attrib["NORMAL"])]
        for key in ("TEXCOORD_0", "TEXCOORD_1"):
            values.append(read_array(doc, buf, attrib[key]) if key in attrib else np.zeros((len(pos),2),np.float32))
        idx = read_array(doc, buf, prim["indices"]).reshape(-1,3)
        all_faces.append(np.concatenate(values, axis=1)[idx])
        slots.append(np.full(len(idx), prim["material"],np.int32))
    return np.concatenate(all_faces), np.concatenate(slots)


def metal_faces(xyz):
    n = np.cross(xyz[:,1]-xyz[:,0], xyz[:,2]-xyz[:,0])
    n /= np.maximum(1e-9, np.linalg.norm(n,axis=1,keepdims=True))
    result = np.zeros((len(xyz),3,10),np.float32)
    result[:,:,:3] = xyz
    result[:,:,3:6] = n[:,None]
    return result


def bulkhead(tear, segments, side, first_slot):
    # Scan the actual contour. Separate spans preserve arch openings and the gaps between drives.
    uv = segments[:,:,:3][:,:,tear.uv]
    cell = 7.
    low, high = np.min(uv,axis=(0,1)), np.max(uv,axis=(0,1))
    x = np.arange(np.floor(low[0]/cell), np.ceil(high[0]/cell))*cell
    y = np.arange(np.floor(low[1]/cell), np.ceil(high[1]/cell))*cell
    tiles = []
    for row in y:
        scan = row + cell*.5
        spans = uv[(uv[:,0,1]>scan) != (uv[:,1,1]>scan)]
        if not len(spans):
            continue
        a,b = spans[:,0],spans[:,1]
        hits = np.sort(a[:,0]+(b[:,0]-a[:,0])*(scan-a[:,1])/(b[:,1]-a[:,1]))
        hits = hits[np.r_[True,np.diff(hits)>.12]]
        for left,right in zip(hits[::2],hits[1::2]):
            active=x[(x>=left-.25*cell)&(x+cell<=right+.25*cell)]
            tiles.extend((v,row) for v in active)
    if not tiles:
        return np.empty((0,3,10),np.float32), np.empty(0,np.int32)
    base=np.array(tiles)
    uv4=base[:,None,:]+cell*np.array(((0,0),(1,0),(1,1),(0,1)))
    points=tear.points(uv4)
    # Recess the web. Successive rows of ribs sit proud of its charred interior.
    row_index=np.rint(base[:,1]/cell).astype(int)
    col_index=np.rint(base[:,0]/cell).astype(int)
    ribs=(row_index%5==0)|(col_index%9==0)
    depth=10.+2.5*np.sin(uv4[:,:,0]*.065+uv4[:,:,1]*.078)-ribs[:,None]*4.
    points[:,:,tear.axis]+=side*depth
    tri=points[:,[0,1,2,0,2,3]].reshape(-1,3,3)
    return metal_faces(tri),np.repeat(first_slot+ribs.astype(np.int32),2)


def split(faces, slots, tree, pieces, first_slot):
    if isinstance(tree, int):
        pieces[tree]=(faces,slots)
        return
    tear, low, high=tree
    distance=tear.distance(faces[:,:,:3])
    count=(distance>=0.).sum(axis=1)
    fs=[[faces[count==0]],[faces[count==3]]]
    ms=[[slots[count==0]],[slots[count==3]]]
    cuts=[]
    for positives in (1,2):
        mask=count==positives
        if not np.any(mask):
            continue
        f,d=faces[mask],distance[mask]
        single=(d>=0.).argmax(axis=1) if positives==1 else (d<0.).argmax(axis=1)
        order=(single[:,None]+np.arange(3))%3
        f=f[np.arange(len(f))[:,None],order]
        d=np.take_along_axis(d,order,axis=1)
        a,b,c=f[:,0],f[:,1],f[:,2]
        p=a+(b-a)*(d[:,0]/(d[:,0]-d[:,1]))[:,None]
        q=a+(c-a)*(d[:,0]/(d[:,0]-d[:,2]))[:,None]
        side=int(positives==1)
        fs[side].append(np.stack((a,p,q),axis=1))
        fs[1-side].extend((np.stack((p,b,c),axis=1),np.stack((p,c,q),axis=1)))
        ms[side].append(slots[mask])
        ms[1-side].extend((slots[mask],slots[mask]))
        outside=slots[mask]<first_slot
        cuts.append(np.stack((p[outside],q[outside]),axis=1))
    seam=np.concatenate(cuts)
    for side,child in enumerate((low,high)):
        sign=2*side-1
        shell=seam[:,:,:3]
        normal=seam[:,:,3:6]
        normal=normal/np.maximum(.01,np.linalg.norm(normal,axis=2,keepdims=True))
        depth=9.+3.5*np.sin(shell[:,:,0]*.08+shell[:,:,2]*.16)
        folded=shell-normal*depth[:,:,None]
        folded[:,:,tear.axis]+=sign*(3.+.35*depth)
        edge=shell+(folded-shell)*.26
        for near,far,slot in ((shell,edge,first_slot+2),(edge,folded,first_slot+1)):
            rim=np.concatenate((np.stack((near[:,0],near[:,1],far[:,1]),axis=1),
                                np.stack((near[:,0],far[:,1],far[:,0]),axis=1)))
            fs[side].append(metal_faces(rim))
            ms[side].append(np.full(len(rim),slot,np.int32))
        cap,cap_slots=bulkhead(tear,seam,sign,first_slot)
        fs[side].append(cap)
        ms[side].append(cap_slots)
        split(np.concatenate(fs[side]),np.concatenate(ms[side]),child,pieces,first_slot)


def build(ship):
    folder=ART/ship
    folder.mkdir(exist_ok=True,parents=True)
    source=ROOT/".runtime/native-carrier-prep"/f"SM_{ship}Review.glb"
    doc,buf=unpack(source)
    faces,slots=hull_data(doc,buf)
    first_slot=len(doc["materials"])
    pieces={}
    split(faces,slots,layout(ship),pieces,first_slot)
    mesh=Gltf()
    mesh.doc["materials"]=[dict(name=f"WreckSlot{i:03}") for i in range(first_slot)]
    for name,color,metallic in INTERIOR:
        mesh.doc["materials"].append(dict(name=name,doubleSided=True,pbrMetallicRoughness=dict(
            baseColorFactor=[*color,1.],metallicFactor=metallic,roughnessFactor=.8)))
    output={}
    for i,name in enumerate(NAMES):
        f,m=pieces[i]
        prims=[]
        for slot in np.unique(m):
            data=f[m==slot].reshape(-1,10)
            vertices,idx=np.unique(data,axis=0,return_inverse=True)
            normals=vertices[:,3:6]
            normals/=np.maximum(1e-8,np.linalg.norm(normals,axis=1,keepdims=True))
            attrs=dict(POSITION=mesh.array(vertices[:,:3],target=34962,bounds=True),
                       NORMAL=mesh.array(normals,target=34962),
                       TEXCOORD_0=mesh.array(vertices[:,6:8],"VEC2",34962),
                       TEXCOORD_1=mesh.array(vertices[:,8:10],"VEC2",34962))
            prims.append(dict(attributes=attrs,indices=mesh.array(idx.ravel(),"SCALAR",34963,True),material=int(slot)))
        mesh.doc["meshes"].append(dict(name=name,primitives=prims))
        mesh.node(name,mesh=i)
        lip=f[m==first_slot+2,:,:3].mean(axis=1)
        assert len(lip)>12 and len(f)>1000,(ship,name)
        a=lip[np.argmax(lip[:,1]-.3*lip[:,2])]
        far=lip[np.linalg.norm(lip-a,axis=1)>np.max(np.linalg.norm(lip-a,axis=1))*.5]
        b=far[np.argmax(.45*far[:,1]+.6*far[:,2])]
        output[name]=dict(triangles=len(f),exterior_triangles=int((m<first_slot).sum()),
                          torn_triangles=int((m>=first_slot).sum()),vents=[a.tolist(),b.tolist()])
    target=folder/(ship+"Wreck.glb")
    mesh.write(target)
    with source.open("rb") as f:
        source_hash=file_digest(f,"sha256").hexdigest()
    (folder/"pieces.json").write_text(json.dumps(dict(source=source.relative_to(ROOT).as_posix(),
        source_sha256=source_hash,pieces=output),indent=2)+"\n",encoding="utf-8")
    (folder/"fracture.ledger-record.json").write_text(json.dumps(dict(schema="asset-ledger.record/1",
        project="aquila-code-dark-game",jobs=[dict(id=f"aquila-carrier-wreck-{ship.lower()}-{source_hash[:12]}",
        provider="local-python",model="Aquila hull fracture",created_at=datetime.now(timezone.utc).isoformat(),
        prompt=None,inputs=[dict(path=os.path.relpath(source,folder),role="reviewed gameplay hull")],
        outputs=[target.name,"pieces.json"],status="succeeded")]),indent=2)+"\n",encoding="utf-8")
    print(ship,[(n,output[n]["triangles"]) for n in NAMES],flush=True)


if __name__=="__main__":
    for ship in ("Delta","Glacier"):
        build(ship)
