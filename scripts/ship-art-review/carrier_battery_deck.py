"""Build the removable weapons' permanent deck collars from the measured, paired flange plan."""
import json
import math
import struct

import numpy as np

from boarding_review_mesh import ROOT, chunk
from carrier_battery_hull import ART, PLAN, cleaned_delta, record
from carrier_battery_layout import column_layout
from carrier_combat_exchange import unpack

COLORS = (("Battery socket · skirt", (.105,.139,.16)),
          ("Battery socket · rim", (.38,.46,.52)))


def collar_geometry(seats, length):
    points, faces, slots = [], [], []
    unit = length / 1360
    for seat in seats:
        x,y = seat["xy"]
        z = seat["surface"]["z"]
        start = len(points)
        # Material id belongs to the band rising from this ring.
        levels = [(13, None, 0), (12.7, z-1.25*unit, 1), (12., z-.42*unit, 1), (11.45, z, 1)]
        if "column_from_z" in seat:
            foot = max(seat["landing"])
            # A broad foot follows the pocket floor. A straight round shaft carries the replaceable head.
            levels = [(13, None, 0), (13, foot+.35*unit, 1), (12.25, foot+1.05*unit, 1),
                      (10.85, foot+1.55*unit, 0), (10.85, z-3.4*unit, 0),
                      (12.35, z-2.5*unit, 1), (12.65, z-1.65*unit, 0),
                      (12.65, z-.70*unit, 1), (11.45, z, 1)]
            if levels[4][1] <= levels[3][1]:
                raise ValueError(f"Column is too short for its foot and cap: {seat['name']}")
        count = len(seat["landing"])
        for radius,height,_ in levels:
            for i,ground in enumerate(seat["landing"]):
                angle = math.tau*i/count
                points.append((x+radius*unit*math.cos(angle),y+radius*unit*math.sin(angle),
                               ground-.60*unit if height is None else height))
        center = len(points)
        top_ring = center-count
        points.extend(((x,y,z),(x,y,min(seat["landing"])-.60*unit)))
        for i in range(count):
            j = (i+1)%count
            for k,(_,_,material) in enumerate(levels[:-1]):
                a,b = start+k*count+i,start+k*count+j
                faces.extend(((a,b,b+count),(a,b+count,a+count)))
                slots.extend((material,material))
            faces.extend(((top_ring+i,top_ring+j,center),(start+j,start+i,center+1)))
            slots.extend((1,0))
    return points, faces, slots


def deck(source, layout, path):
    if record(ROOT/source["path"])["sha256"] != source["sha256"]:
        raise ValueError(f"Changed carrier source: {source['path']}")
    doc,original = unpack(ROOT/source["path"])
    binary=bytearray(original)
    points,faces,slots=collar_geometry(layout["seats"][:60],layout["length_m"])
    # Blender Z-up to glTF Y-up. Duplicate face vertices so each bevel has its own normal.
    xyz=np.array(points,dtype="<f4")[:,[0,2,1]]
    xyz[:,2]*=-1
    triangles=xyz[np.array(faces)]
    normals=np.cross(triangles[:,1]-triangles[:,0],triangles[:,2]-triangles[:,0])
    normals/=np.linalg.norm(normals,axis=1)[:,None]
    def accessor(values,kind,component,target):
        binary.extend(bytes(-len(binary)%4))
        view=len(doc["bufferViews"])
        doc["bufferViews"].append(dict(buffer=0,byteOffset=len(binary),byteLength=values.nbytes,target=target))
        binary.extend(values.tobytes())
        item=dict(bufferView=view,componentType=component,type=kind,count=len(values))
        if kind=="VEC3":
            item.update(min=values.min(axis=0).tolist(),max=values.max(axis=0).tolist())
        doc["accessors"].append(item)
        return len(doc["accessors"])-1
    primitives=[]
    for index,(name,color) in enumerate(COLORS):
        material=len(doc["materials"])
        doc["materials"].append(dict(name=name,pbrMetallicRoughness=dict(baseColorFactor=[*color,1],metallicFactor=.65,roughnessFactor=.39)))
        mask=np.array(slots)==index
        pos=triangles[mask].reshape(-1,3)
        primitives.append(dict(attributes=dict(POSITION=accessor(pos,"VEC3",5126,34962),
                                              NORMAL=accessor(np.repeat(normals[mask],3,axis=0),"VEC3",5126,34962)),
                               indices=accessor(np.arange(len(pos),dtype="<u4"),"SCALAR",5125,34963),material=material))
    name="Modular turret collars"
    doc["scenes"][doc["scene"]]["nodes"].append(len(doc["nodes"]))
    doc["nodes"].append(dict(name=name,mesh=len(doc["meshes"])))
    doc["meshes"].append(dict(name=name,primitives=primitives))
    doc["buffers"][0]["byteLength"]=len(binary)
    payload=chunk(b"JSON",json.dumps(doc,separators=(",",":")).encode(),b" ")+chunk(b"BIN\0",bytes(binary),b"\0")
    path.write_bytes(struct.pack("<4sII",b"glTF",2,len(payload)+12)+payload)
    return record(path)


def prepare_decks(output, ships, columns=False):
    plan=json.loads(PLAN.read_bytes())["ships"]
    result={}
    for name,slug in (("Delta","delta-tree"),("Glacier","glacier-tongue")):
        source=ships[slug]["review_export"]
        if name=="Delta":
            source=cleaned_delta(source, output/"delta-no-fixed-bow.glb")
        layout = column_layout(name) if columns else plan[name]
        result[name]=deck(source,layout,output/(slug+"-battery-deck.glb"))
    return result

def save_layout():
    old=json.loads(PLAN.with_name("carrier-combat-mounts.json").read_bytes())["ships"]
    ships={}
    for ship,slug in (("Delta","delta-tree"),("Glacier","glacier-tongue")):
        raw=json.loads((ART/slug/"seats.json").read_bytes())
        seats=raw["seats"][:60]
        # Leave the two former forward starter identifiers on a symmetric pair.
        assigned={6:0,26:30} if ship=="Delta" else {14:0}
        remaining=set(range(60))-set(assigned.values())
        legacy=old[ship]["seats"][:30]
        distances=sorted((math.dist(s["xy"],t["xy"]),i,j) for i,s in enumerate(legacy) for j,t in enumerate(seats))
        for _,i,j in distances:
            if i not in assigned and j in remaining:
                assigned[i]=j
                remaining.remove(j)
        for i,j in enumerate(sorted(remaining),30):
            assigned[i]=j
        families=("SM_BurstTurret","SM_KineticCannon","SM_PlasmaCaster","SM_PulseRepeater")
        # Match type and resting angle across the centerline, with a distinct bow pair for each ship.
        cycle=(0,1,0,3,1,2) if ship=="Delta" else (1,0,1,3,2,0)
        ordered=[]
        for i in range(60):
            seat=seats[assigned[i]]
            ordered.append(dict(seat,name=f"Gun{i+1:02}",weapon=families[cycle[(seat["pair"]-1)%len(cycle)]]))
        ships[ship]=dict(model=slug,length_m=raw["length_m"],seats=ordered+raw["seats"][60:])
    PLAN.write_text(json.dumps(dict(ships=ships),ensure_ascii=False,indent=2)+"\n",encoding="utf-8")


if __name__=="__main__":
    save_layout()
