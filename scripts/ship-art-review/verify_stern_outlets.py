"""Check actual hub positions, terminal relief, fixed joints and clearances in both saved formats."""
from collections import Counter
from itertools import combinations
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils.kdtree import KDTree

sys.path.insert(0,str(Path(__file__).resolve().parent))
import stern_outlet_study as study
import verify_lower_hulls as lower
import verify_paired_hulls as saved
import glacier_bow_verify as bow
import glacier_stern_view_check as stern

arch,low=study.arch,study.low


def housing(ship,k):
    return k[:-1]+" exhaust "+k[-1]+" · recessed amber core" if ship=="delta-tree" else "Aft housing "+k


def bank(ship):
    cam=low.stern_view(ship)
    marks=study.drawing(ship)
    fit=arch.read(study.OUT/"art-marks.json")["fit"][ship]
    rows={}
    for k,target in marks.items():
        name=housing(ship,k)
        ob=arch.obj(name)
        xyz=arch.points(ob)
        face=xyz[study.glacier.part_masks(ob)[2]] if ship=="glacier-tongue" else xyz
        yz=(face.max(0)[1:]+face.min(0)[1:])/2
        point=study.bright_center(name,yz)
        u,v=cam.project(point)
        obname,mat,_=saved.first(cam.eye(u,v),cam.direction)
        if obname!=name or not mat.endswith(("warm recessed hub","amber exterior finish","hot terminal light")):
            raise ValueError(f"Hub covered in the registered rear view: {k} {obname} {mat}")
        if ship=="glacier-tongue":
            view=stern.stern.quarter_view()
            obj,material,_=saved.first(view.eye(*view.project(point)),view.direction)
            if obj!=name or not material.endswith("warm recessed hub"):
                raise ValueError(f"Hidden Glacier hub at the rear quarter: {k} {obj} {material}")
        rows[k]=dict(world=point.round(3).tolist(),screen=np.round((u,v),2).tolist(),target=target,
                     error_px=round(float(np.linalg.norm(np.array([u,v])-target)),3))
    mean=lambda ks:round(float(np.mean([rows[k]["error_px"] for k in ks])),3)
    return dict(hubs=rows,fit_mean_px=mean(fit),held_mean_px=mean(set(rows)-set(fit)),all_mean_px=mean(rows))


def surfaces(ship):
    groups={}
    for k in study.drawing(ship):
        if ship=="delta-tree":
            prefix=k[:-1]+" exhaust "+k[-1]+" · "
            ob=arch.obj(prefix+"twin-feed casting")
            points=arch.points(ob)
            groups[k]=dict(root=points[points[:,0]>=-528.001],face=np.vstack([arch.points(arch.obj(prefix+suffix)) for suffix in
                      ("recessed amber core","circular rim and recessed vanes")]))
        else:
            ob=arch.obj(housing(ship,k))
            pts=arch.points(ob)
            roots,_,face=study.glacier.part_masks(ob)
            groups[k]=dict(root=pts[roots],face=pts[face],housing=pts)
    return groups


def nearest_error(a,b):
    tree=KDTree(len(b))
    for i,p in enumerate(b):
        tree.insert(p,i)
    tree.balance()
    return max(tree.find(v)[2] for v in a)


def check_motion(ship,old,new,layout):
    rows={}
    for k,a in old.items():
        b=new[k]
        root_a=np.unique(np.round(a["root"]*1000).astype(np.int64),axis=0)
        root_b=np.unique(np.round(b["root"]*1000).astype(np.int64),axis=0)
        if not np.array_equal(root_a,root_b):
            raise ValueError(f"Fixed root moved: {k}")
        faces_a=np.unique(a["face"],axis=0)
        faces_b=np.unique(b["face"],axis=0)-np.r_[0,layout["shift_yz_m"][k]]
        err=max(nearest_error(faces_a,faces_b),nearest_error(faces_b,faces_a))
        if err>.0015 or ship=="glacier-tongue" and len(root_b)!=168:
            raise ValueError(f"Face or mounting ring deformed: {k} {err} {len(root_b)}")
        rows[k]=dict(fixed_unique_root_vertices=len(root_b),rigid_face_error_m=round(err,6))
    return rows


def glacier_controls(hubs,geo):
    graph=bpy.context.evaluated_depsgraph_get()
    view=low.stern_view("glacier-tongue")
    hold=Counter(stern.review.first_surface(view,x+.5,y+.5,graph) for x in range(508,568,3)
                 if x not in (511,526,540) for y in range(483,516,3))
    clouds=dict(door=stern.blade.surface_counts(arch.VIEWS["painting"],stern.review.SKY["painting"]),
        stern_below=stern.blade.surface_counts(view,stern.blade.STERN_SKY),
        bridge=stern.blade.surface_counts(view,stern.review.SKY["stern"]),independent_bridge=int(hold["sky"]))
    contour={key:[stern.bottom(view,x,graph) for x,_ in pts] for key,pts in
             (("center",stern.CENTRAL),("held",stern.HELD),("guides",stern.FIT))}
    mounts={k:saved.hit(housing("glacier-tongue",k),arch.SHELL) for k in hubs["hubs"]}
    if not all(mounts.values()):
        raise ValueError("An outlet lost its shell joint")
    sep={}
    for k,l in combinations(geo,2):
        # A positive interval between two complete projected vertex sets bounds
        # the minimum 3D distance from below, including every intervening face.
        a,b=geo[k]["housing"][:,1:],geo[l]["housing"][:,1:]
        center=lambda p:(p.max(0)+p.min(0))*.5
        dirs=[center(b)-center(a),np.array(hubs["hubs"][l]["world"][1:])-hubs["hubs"][k]["world"][1:]]
        dirs.append(center(geo[l]["root"])[1:]-center(geo[k]["root"])[1:])
        gap=max((b@(v/np.linalg.norm(v))).min()-(a@(v/np.linalg.norm(v))).max() for v in dirs)
        if gap<=0:
            raise ValueError(f"No separating interval between {k} and {l}: {gap}")
        sep[k+"/"+l]=round(float(gap),3)
    return dict(openings=clouds,lower_outline=contour,bow=bow.hull_contacts(bow.surface(arch.SHELL))["stations"],
                arch_and_bridges=arch.contacts(),blade=arch.plan_readings(),seven_hull_contacts=mounts,
                housing_separation_lower_bounds_m=sep)


def delta_controls(hubs):
    data=saved.delta_check(False)
    pins=lower.previous.delta_pins(arch.read(low.prior.OUT/"delta-tree/station-spars.json"),True)
    joined={}
    for k in hubs["hubs"]:
        side,t=k[:-1],k[-1]
        prefix=f"{side} exhaust {t} · "
        casing=prefix+"twin-feed casting"
        lip=prefix+"circular rim and recessed vanes"
        owners=[lip,*[f"Drive housing {t}.{col}" for col in ((3,4) if side=="Port" else (1,2))]]
        links=[saved.hit(casing,n) for n in owners]+[saved.hit(lip,prefix+"recessed amber core")]
        if not all(links):
            raise ValueError(f"Lost Delta casting contact: {k} {links}")
        joined[k]=owners
    bearings=[(r["name"],r["roof"]) for r in arch.read(low.OUT/"delta-tree/layout.json")["bearings"]]
    if not all(saved.hit(n,roof) and saved.hit(n,lower.DECK) for n,roof in bearings):
        raise ValueError("A station bearing lost a direct seat")
    return dict(feet=data["feet"],roof_inserts=data["twelve_roof_inserts"],dorsal=data["four_dorsal_casings"],
                visible_tips=sum(r["tip_visible"] for r in pins),bearing_count=len(bearings),six_castings=joined)


def run(ship):
    folder=study.OUT/ship
    layout=arch.read(folder/"layout.json")
    formats={}
    for kind in ("native","exchange"):
        arch.load(study.parent(ship,kind))
        oldmesh=lower.previous.old_meshes()
        oldsurf=surfaces(ship)
        old=bank(ship)
        oldctrl=glacier_controls(old,oldsurf) if ship=="glacier-tongue" else delta_controls(old)
        arch.load(study.path(ship,kind))
        currentmesh=lower.previous.old_meshes()
        geo=surfaces(ship)
        current=bank(ship)
        ctrl=glacier_controls(current,geo) if ship=="glacier-tongue" else delta_controls(current)
        for k,v in oldctrl.items():
            if k not in ("housing_separation_lower_bounds_m",) and ctrl[k]!=v:
                raise ValueError(f"Earlier {ship} control changed: {k} {v} -> {ctrl[k]}")
        added=sorted(set(currentmesh)-set(oldmesh))
        changed=sorted(n for n in oldmesh if oldmesh[n]!=currentmesh.get(n))
        expected=sorted((k[:-1]+" exhaust "+k[-1]+" · "+suffix) for k in old["hubs"] for suffix in
                     ("circular rim and recessed vanes","recessed amber core","twin-feed casting")) if ship=="delta-tree" else sorted(
                     housing(ship,k) for k in old["hubs"] if k!="2.2")
        if added!=sorted(layout["additions"]) or changed!=expected:
            raise ValueError(f"Unexpected mesh change: {ship} {kind} {changed} {added}")
        motion=check_motion(ship,oldsurf,geo,layout)
        joints=lower.connections(added,list(oldmesh))
        if joints["floating"]:
            raise ValueError(f"Unseated new parts: {joints['floating']}")
        if current["held_mean_px"]>=old["held_mean_px"]:
            raise ValueError("The independent hub error did not improve")
        formats[kind]=dict(before=old,after=current,controls=ctrl,unchanged_meshes=len(oldmesh)-len(changed),
            added=added,changed=changed,motion=motion,contacts=joints)
    for key in ("before","after","controls"):
        if formats["native"][key]!=formats["exchange"][key]:
            a,b=formats["native"][key],formats["exchange"][key]
            raise ValueError(f"Saved formats disagree at {ship} {key}: {[(k,a[k],b[k]) for k in a if a[k]!=b[k]]}")
    arch.write(folder/"reopened.json",dict(formats=formats,package=saved.exchange_package(study.path(ship,"exchange"))))
    n=formats["native"]
    print("VERIFIED",ship,n["before"]["held_mean_px"],n["after"]["held_mean_px"],flush=True)


if __name__=="__main__":
    run(sys.argv[-1])
