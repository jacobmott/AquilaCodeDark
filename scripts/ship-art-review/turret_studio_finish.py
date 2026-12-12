"""Conform the clean editable twin shells to the upper surface of their real Studio models."""
import json

import cv2
import numpy as np

from carrier_rig_geometry import read_array, unpack
from turret_concept_fit import ASSETS, WORK, eased


def prepare(slug):
    folder=ASSETS/slug/"studio"
    scratch=WORK/slug
    fit=json.loads((scratch/"fit.json").read_bytes())
    doc,data=unpack(folder/"model.glb")
    attrs=doc["meshes"][0]["primitives"][0]["attributes"]
    raw=read_array(doc,data,attrs["POSITION"])
    lo,hi=raw.min(0),raw.max(0)
    # +Z points forward in Studio, +X in the game. Each end is aligned against the plan.
    front=raw[raw[:,2]>hi[2]-.015*(hi[2]-lo[2])]
    tip_y=float(np.mean([np.median(front[front[:,0]*sign>0,1]) for sign in (1,-1)]))
    mark=fit["raw_view_bounds"]["top"]
    length=(mark[2]-mark[0])*fit["scale_per_plan_pixel"]
    width=(mark[3]-mark[1])*fit["scale_per_plan_pixel"]
    radius=480
    iu=np.clip(np.rint((raw[:,2]-lo[2])/(hi[2]-lo[2])*(radius-1)).astype(int),0,radius-1)
    iv=np.clip(np.rint((raw[:,0]-lo[0])/(hi[0]-lo[0])*(radius-1)).astype(int),0,radius-1)
    heights=np.full((radius,radius),-1,np.float32)
    np.maximum.at(heights,(iv,iu),raw[:,1])
    valid=heights>=0
    _,lab=cv2.distanceTransformWithLabels(np.uint8(~valid),cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL)
    mapping=np.zeros(lab.max()+1,np.float32);mapping[lab[valid]]=heights[valid]
    heights=mapping[lab]
    heights=(heights+heights[::-1,:])*.5
    heights=cv2.GaussianBlur(cv2.medianBlur(heights,5),(0,0),7.4)
    shell=np.load(scratch/"surface.npy")
    old=shell.copy()
    x,y,z=shell.transpose(2,0,1)
    u=np.float32(np.clip(1-(fit["muzzle_x"]-x)/length,0,1)*(radius-1))
    v=np.float32(np.clip(.5+y/width,0,1)*(radius-1))
    drawn_height=(fit["raw_view_bounds"]["side"][3]-fit["raw_view_bounds"]["side"][1])*fit["side_pixels_to_plan"]*fit["scale_per_plan_pixel"]
    sampled=cv2.remap(heights,u,v,cv2.INTER_LINEAR)
    surface=(sampled-tip_y)*drawn_height/(hi[1]-lo[1])+fit["hinge_z"]
    theta=np.linspace(0,2*np.pi,shell.shape[0])[:,None]
    end=np.linspace(0,1,shell.shape[1])[None,:]
    weight=.42*eased(np.sin(theta)/.72)*eased(end/.055)*eased((1-end)/.055)
    z+=np.clip(surface-z,-.040,.040)*weight
    np.save(scratch/"studio-shell.npy",shell)
    # Restore the original deck envelope. The actual drawn muzzle spacing survives the uniform fit.
    scale=min(.884/length,.90/width)
    shift=.442-fit["muzzle_x"]*scale
    half=fit["muzzle_y_separation"]*scale/2
    seat=dict(uniform_scale=scale,shift_x=shift,shift_z=-fit["hinge_z"]*scale,
              muzzles=[dict(x=.442,lateral=k*half,height=0.) for k in (-1,1)],
              matched_samples=len(raw),max_shell_change=float(np.max(np.abs(shell-old))))
    sx,sy,sz=float(length/(hi[2]-lo[2])),float(width/(hi[0]-lo[0])),float(drawn_height/(hi[1]-lo[1]))
    seat["reference_to_drawing"]=[[0,-sx,0,float(fit["muzzle_x"]-hi[2]*sx)],
                                  [sy,0,0,float(-(hi[0]+lo[0])*.5*sy)],
                                  [0,0,sz,float(fit["hinge_z"]-tip_y*sz)],[0,0,0,1]]
    assert .004<seat["max_shell_change"]<.09
    (scratch/"studio-seat.json").write_text(json.dumps(seat,indent=2)+"\n")
    print(slug,seat["matched_samples"],seat["max_shell_change"])


if __name__=="__main__":
    for ship in ("delta-tree","glacier-tongue"):prepare(ship)
