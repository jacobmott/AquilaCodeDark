"""Cut the fly-through passage and lower hold into local copies of the reviewed port openings."""
import json

import numpy as np

from boarding_review_mesh import ROOT, SOURCES, prepare

OUT = ROOT / ".runtime/hangar-deck-r275"
PORT = {"Delta": (-220., 198.5, -34.), "Glacier": (-137., 123., -25.8)}


def clearances(ship):
    # Metres from the entrance sill. The flight deck extends inward along negative Y.
    boxes = [
        ((-43.2,-59,-.9), (43.2,9,33.1)),
        ((-73.3,-83,-.9), (73.3,-57,34.0)),
        ((-114.5,-193.1,-.9), (114.5,-81,34.0)),
        ((-43.2,-35,30), (43.2,1,40.4)),  # pocket for the overhead door
    ]
    door_y = 155. if ship == "Delta" else 197.
    if ship == "Delta":
        rooms = [((-4.3,-67.5,-.8),(4.3,-36,6)), ((-21.4,-79.7,-.8),(21.4,-64.5,7.0)),
                 ((20,-77,-.9),(32,-68,21)), ((-205,-79,46),(32,-66,60))]
    else:
        rooms = [((-5.5,-21,-.9),(5.5,6,5.6))]
    for low, high in rooms:
        boxes.append((np.array(low)-[0,door_y,0],np.array(high)-[0,door_y,0]))
    return [(np.array(lo),np.array(hi)) for lo,hi in boxes]


def read_array(doc, binary, index):
    entry=doc["accessors"][index]
    view=doc["bufferViews"][entry["bufferView"]]
    dtype=np.dtype({5121:"u1",5123:"<u2",5125:"<u4",5126:"<f4"}[entry["componentType"]])
    width={"SCALAR":1,"VEC2":2,"VEC3":3,"VEC4":4}[entry["type"]]
    return np.ndarray((entry["count"],width),dtype,binary,view.get("byteOffset",0)+entry.get("byteOffset",0),
                      strides=(view.get("byteStride",dtype.itemsize*width),dtype.itemsize)).copy()


def append_array(doc,binary,values,kind,component):
    binary.extend(b"\0"*(-len(binary)%4))
    new_view=len(doc["bufferViews"])
    data=np.ascontiguousarray(values).tobytes()
    doc["bufferViews"].append(dict(buffer=0,byteOffset=len(binary),byteLength=len(data),
                                  target=34963 if kind=="SCALAR" else 34962))
    binary.extend(data)
    doc["accessors"].append(dict(bufferView=new_view,componentType=component,type=kind,count=len(values)))
    return len(doc["accessors"])-1


def subtract(poly, face, low, high):
    """Return exterior polygon pieces. Vertices carry barycentric weights for all source attributes."""
    xyz=poly@face
    if np.any(xyz.max(0)<low) or np.any(xyz.min(0)>high):
        return [poly]
    outside=[]
    for axis in range(3):
        for direction, edge in ((-1,low[axis]),(1,high[axis])):
            distance=direction*((poly@face[:,axis])-edge)
            if np.all(distance<=0): continue
            if np.all(distance>=0): return outside+[poly]
            inside_piece=[]; outside_piece=[]
            for i, point in enumerate(poly):
                prev=poly[i-1]
                if (distance[i-1]<0 and distance[i]>0) or (distance[i-1]>0 and distance[i]<0):
                    cut=prev+(point-prev)*(distance[i-1]/(distance[i-1]-distance[i]))
                    inside_piece.append(cut); outside_piece.append(cut)
                if distance[i]<=0: inside_piece.append(point)
                if distance[i]>=0: outside_piece.append(point)
            if len(outside_piece)>=3: outside.append(np.array(outside_piece))
            if len(inside_piece)<3: return outside
            poly=np.array(inside_piece)
    return outside


def carve(doc,binary,primitive,positions,ship):
    px,py,pz=PORT[ship]
    local=np.column_stack((px-positions[:,0],-positions[:,2]-py,positions[:,1]-pz))
    indices=read_array(doc,binary,primitive["indices"]).reshape(-1,3)
    faces=local[indices]
    low,high=faces.min(1),faces.max(1)
    boxes=clearances(ship)
    touches=np.zeros(len(faces),bool); enclosed=touches.copy()
    for lo,hi in boxes:
        touches |= np.all((high>=lo)&(low<=hi),axis=1)
        enclosed |= np.all((low>=lo)&(high<=hi),axis=1)
    if not touches.any(): return positions
    if enclosed.all(): return None
    remaining=indices[~touches].tolist()
    extra_indices=[]; extra_weights=[]
    original=np.eye(3)
    for i in np.flatnonzero(touches & ~enclosed):
        pieces=[original]
        for lo,hi in boxes:
            if np.any(high[i]<lo) or np.any(low[i]>hi): continue
            pieces=[part for poly in pieces for part in subtract(poly,faces[i],lo,hi)]
            if not pieces: break
        for poly in pieces:
            vertices=[]
            for weights in poly:
                j=weights.argmax()
                if weights[j]>1.-1.e-9: vertices.append(int(indices[i,j]))
                else:
                    vertices.append(len(positions)+len(extra_indices))
                    extra_indices.append(indices[i]); extra_weights.append(weights)
            for j in range(1,len(vertices)-1):
                tri=[vertices[0],vertices[j],vertices[j+1]]
                if len(set(tri))==3: remaining.append(tri)
    if not remaining: return None
    primitive["indices"]=append_array(doc,binary,np.asarray(remaining,dtype="<u4").reshape(-1),"SCALAR",5125)
    if extra_indices:
        ids=np.asarray(extra_indices); weights=np.asarray(extra_weights)
        def extend(values, attribute):
            more=np.einsum("ij,ijk->ik",weights,values[ids])
            if attribute in ("NORMAL","TANGENT"):
                more[:,:3]/=np.maximum(np.linalg.norm(more[:,:3],axis=1)[:,None],1.e-10)
                if attribute=="TANGENT": more[:,3]=np.where(more[:,3]<0,-1.,1.)
            return np.concatenate((values,more.astype("<f4")))
        for attr,idx in list(primitive["attributes"].items()):
            if attr!="POSITION":
                old=doc["accessors"][idx]
                assert old["componentType"]==5126
                data=extend(read_array(doc,binary,idx),attr)
                primitive["attributes"][attr]=append_array(doc,binary,data,old["type"],5126)
        positions=extend(positions,"POSITION")
    return positions


if __name__=="__main__":
    OUT.mkdir(parents=True,exist_ok=True)
    (OUT/"port-origins.json").write_text(json.dumps(PORT,indent=2)+"\n",encoding="utf-8")
    sources=json.loads(SOURCES.read_bytes())["ships"]
    for name,key in (("Delta","delta-tree"),("Glacier","glacier-tongue")):
        prepare(sources[key]["review_export"],name,OUT,carve)
