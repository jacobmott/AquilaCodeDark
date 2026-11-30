"""Compare real alt-azimuth reflector poses against the three original rim traces."""
from hashlib import sha256
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from dorsal_instrument_study import OUT, arch, low, port_view


def rotation(axis, degrees):
    a=np.asarray(axis,float)
    a/=np.linalg.norm(a)
    x,y,z=a
    skew=np.array(((0,-z,y),(z,0,-x),(-y,x,0)))
    angle=np.deg2rad(degrees)
    return np.eye(3)+np.sin(angle)*skew+(1-np.cos(angle))*(skew@skew)


def sweep():
    parent=arch.read(arch.ROOT/"Docs/Testing/research-battleship-reflector-mount.json")
    entry=parent["recipe"]["delta_reflector_traces.json"]
    file=Path(parent["pipeline_root"])/entry["path"]
    if sha256(file.read_bytes()).hexdigest()!=entry["sha256"]:
        raise ValueError("The measured original rim traces changed")
    marks=arch.read(file)["views"]
    pose=parent["pose"]
    rim,axis,foot,n,h=[np.array(pose[k]) for k in ("rim","axle_m","footing_m","normal","hinge_axis")]
    across=np.cross(n,[0,0,1]);across/=np.linalg.norm(across)
    a=np.arange(180)*np.pi/90
    circle=rim+pose["radius_m"]*(np.cos(a)[:,None]*across+np.sin(a)[:,None]*np.cross(n,across))
    port=port_view("delta-tree")
    pm=np.array(port.matrix)
    pdict=dict(camera_to_world=pm.tolist(),image_size=[port.width,port.height],frame=[port.left,port.right,port.bottom,port.top])
    cameras=dict(painting=low.delta.fit.CAMS["painting"],overhead=low.delta.fit.CAMS["overhead"],port=pdict)
    observations={k:np.array(marks[k]["rim"],float) for k in cameras}
    variants=[]
    for yaw in range(-180,180,5):
        turn=rotation([0,0,1],yaw)
        for pitch in range(-50,56,5):
            tilt=rotation(h,pitch)
            points=foot+((circle-axis)@tilt.T+axis-foot)@turn.T
            normal=turn@tilt@n
            if normal[2]<.10:
                continue
            screens={}
            for key,cam in cameras.items():
                trace=observations[key]
                pixels=low.delta.fit.project(cam,points)
                if key=="overhead":
                    pixels=low.delta.fit.panel_pixels(key,pixels)
                    trace=low.delta.fit.panel_pixels(key,trace)
                error=np.linalg.norm(trace[:,None]-pixels,axis=2).min(axis=1)
                screens[key]=dict(fit=round(float(error[::2].mean()),3),held=round(float(error[1::2].mean()),3))
            dot=float(normal@pm[:3,2])
            cost=2*screens["painting"]["fit"]+screens["overhead"]["fit"]+screens["port"]["fit"]
            variants.append(dict(yaw=yaw,pitch=pitch,faces_port=round(dot,4),errors=screens,fit_cost=round(cost,3)))
    original=next(v for v in variants if v["pitch"]==v["yaw"]==0)
    face=[v for v in variants if v["faces_port"]>=.15]
    comparable=[v for v in face if all(v["errors"][k]["held"]<=original["errors"][k]["held"]+.3 for k in cameras)]
    result=dict(poses_tested=len(variants),port_readable_poses=len(face),tolerance_per_view_px=.3,
                equal_or_better_in_each_view=len(comparable),baseline=original,
                best_overall=min(variants,key=lambda v:v["fit_cost"]),best_facing_port=min(face,key=lambda v:v["fit_cost"]),
                best_comparable=min(comparable,key=lambda v:v["fit_cost"]) if comparable else None,
                source_receipt=entry,source_root=parent["pipeline_root"],
                method="Rotate around the saved base and axle. Alternate rim marks fit the pose. Score the other marks separately in native pixels.")
    arch.write(OUT/"dish-poses.json",result)
    print(result,flush=True)


if __name__=="__main__":
    sweep()
