"""Use the same outlet scale for parallel and perspective views of the actual parent geometry."""
from pathlib import Path
from math import cos,radians,sin
import sys

import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0,str(Path(__file__).resolve().parent))
import stern_outlet_study as study
import verify_stern_outlets as verify


def compare(ship):
    study.arch.load(study.parent(ship,"native"))
    parent=verify.bank(ship)
    world={k:np.array(r["world"]) for k,r in parent["hubs"].items()}
    anchor=world["2.2"] if ship=="glacier-tongue" else (world["Port2"]+world["Starboard2"])/2
    registered=study.low.stern_view(ship)
    center=np.array(registered.project(anchor))
    scale=registered.width/(registered.right-registered.left)
    points=np.vstack([study.arch.points(m) for m in verify.saved.visible_meshes()])
    marks=study.drawing(ship)
    fit=study.arch.read(study.OUT/"art-marks.json")["fit"][ship]
    held=[k for k in marks if k not in fit]
    rows=[]
    graph=bpy.context.evaluated_depsgraph_get()
    for degrees in ((2.5,3.5,4.5) if ship=="glacier-tongue" else (-1,0,1)):
        a=radians(degrees)
        right,up,back=np.array((0.,-1,0)),np.array((sin(a),0,cos(a))),np.array((-cos(a),0,sin(a)))
        for distance in (None,5000,2500,1250,750):
            def project(p):
                dis=p-anchor
                factor=1 if distance is None else distance/(distance-dis@back)
                return center+np.stack((dis@right,-(dis@up)),axis=-1)*np.asarray(factor)[...,None]*scale
            def ray(u,v):
                plane=anchor+(u-center[0])*right/scale-(v-center[1])*up/scale
                if distance is None:
                    return Vector(plane+back*2400),Vector(-back)
                return Vector(anchor+back*distance),Vector(plane-anchor-back*distance).normalized()
            row=dict(elevation_degrees=degrees,distance_m=distance,
                     unused_hub_error_px=round(float(np.mean([np.linalg.norm(project(world[k])-marks[k]) for k in held])),3))
            if ship=="delta-tree":
                row["outer_spar_width_px"]=round(float(np.ptp(project(points)[:,0])),2)
            else:
                edges=[]
                for u,v in verify.stern.HELD:
                    bottom=next((y for y in range(738,469,-1) if bpy.context.scene.ray_cast(graph,*ray(u+.5,y+.5))[0]),None)
                    if bottom is None:raise ValueError("Stern column missed the hull")
                    edges.append(bottom)
                row["unused_outline_error_px"]=round(float(np.mean([abs(y-p[1]) for y,p in zip(edges,verify.stern.HELD)])),2)
            rows.append(row)
    study.arch.write(study.OUT/ship/"camera-test.json",dict(parent=study.BASE[ship]["model"]["native"]["sha256"],scale_pixels_per_m=scale,
          original_elevation_degrees=3.5 if ship=="glacier-tongue" else 0,anchor_world_m=anchor.tolist(),
          unused_hubs=held,rows=rows,method="Scale and center held at the middle outlets. Nearer lenses shrink distant hull features."))
    print(ship, parent["held_mean_px"],min(r["unused_hub_error_px"] for r in rows),flush=True)


if __name__=="__main__":
    compare(sys.argv[-1])
