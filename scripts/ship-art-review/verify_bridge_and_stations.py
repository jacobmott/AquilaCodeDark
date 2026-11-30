"""Check the delivered geometry after independently reopening both files per ship."""
from collections import Counter
from pathlib import Path
import sys

import bpy
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
from refine_bridge_and_stations import OUT, TARGET, arch, delta, middle, model, parent, registered_stern
import glacier_crossing_verify as bridge
import verify_paired_hulls as saved


def old_meshes():
    return {ob.name:saved.mesh_hash(ob) for ob in saved.visible_meshes()}

def aft_surface():
    item=arch.obj(arch.CROSSINGS[1])
    xyz=arch.points(item)
    item.data.calc_loop_triangles()
    faces=np.array([face.vertices[:] for face in item.data.loop_triangles])
    return arch.tree(item.name),np.vstack((xyz,xyz[faces].mean(axis=1)))


def delta_pins(fitted, new):
    results=[]
    for group in fitted:
        name=group["object"]
        surface=arch.tree(name) if new else None
        roof=arch.tree(group["station"])
        for pin in group["pins"]:
            a,b=np.array(pin["seat"]),np.array(pin["tip"])
            axis=(b-a)/np.linalg.norm(b-a)
            point=b-.7*axis
            screen=delta.screen("overhead",point)
            hit=delta.first_hit("overhead",screen)[0]
            row=dict(station=group["station"],first_at_tip=hit)
            if new:
                cap=float(surface.find_nearest(b)[3])
                cast=roof.ray_cast(a+4*axis,-axis)[0]
                root=float(np.linalg.norm(np.array(cast)-a)) if cast is not None else 999.
                # Probe real geometry on both sides of the independently found roof wall.
                distances=[surface.ray_cast(a+d*axis+np.array((0,0,4)),(0,0,-1))[3] for d in (-1.4,.8)]
                if max(cap,root)>.004 or any(d is None or d<1 or d>6 for d in distances):
                    raise ValueError(f"Rim joint or tip missing on {name}: {cap} {root} {distances}")
                row.update(root_and_tip=True,tip_visible=hit==name)
            results.append(row)
    return results


def verify(ship):
    folder=OUT/ship
    glacier=ship=="glacier-tongue"
    check=saved.glacier_check if glacier else saved.delta_check
    if glacier:
        arch.load(parent(ship,"native"))
        original=arch.points(arch.obj(TARGET)).reshape(-1,8,3)
        ends=original[[0,-1]]
        _,_,stations=middle.trial_mesh(ends,arch.read(middle.OUT/"shape-trials.json")["selected"])
        arch.load(model(ship,"native"))
        design=arch.points(arch.obj(TARGET)).reshape(-1,8,3)
        fitting=arch.read(folder/"bridge-fit.json")
    else:
        fitted=arch.read(folder/"station-spars.json")
    formats={}
    for kind in ("native","exchange"):
        arch.load(parent(ship,kind))
        old=old_meshes()
        before=check(True)
        if glacier:
            plan_before=arch.plan_readings()
            aft_original=aft_surface()
            fixed_vertices=np.unique(arch.points(arch.obj(arch.CROSSINGS[1])),axis=0)
        else:
            pins_before=delta_pins(fitted,False)
        arch.load(model(ship,kind))
        current=old_meshes()
        changed=sorted(n for n,h in old.items() if current.get(n)!=h)
        added=sorted(set(current)-set(old))
        expected=sorted(row["object"] for row in fitted) if not glacier else []
        allowed=[TARGET] if glacier else []
        aft_diagonal_deviation=0.
        if glacier and kind=="exchange" and arch.CROSSINGS[1] in changed:
            # The UV seams can flip a nearly planar quad's exchange diagonal.
            # Verify the complete exterior in both directions independently of that split.
            aft_now=aft_surface()
            current_vertices=np.unique(arch.points(arch.obj(arch.CROSSINGS[1])),axis=0)
            if not np.array_equal(fixed_vertices,current_vertices):
                raise ValueError("An aft bridge vertex moved on exchange")
            for (_,samples),(dest,_) in ((aft_original,aft_now),(aft_now,aft_original)):
                maximum=max(dest.find_nearest(p)[3] for p in samples)
                aft_diagonal_deviation=max(aft_diagonal_deviation,maximum)
                if maximum>.002:
                    raise ValueError(f"Aft span surface moved on exchange by {maximum:.5f} m")
            allowed=sorted([TARGET,arch.CROSSINGS[1]])
        if changed!=allowed or added!=expected:
            raise ValueError(f"Unexpected mesh changes on {ship} {kind}: {changed} {added}")
        after=check(True)
        if glacier:
            for key in ("crossings_and_arch","bow_attachment","seven_hubs","arch_sky","dimensions","physical_galleries","instrument_collars"):
                if before[key]!=after[key]:
                    raise ValueError(f"Glacier lost earlier control: {key}")
            for key in ("painted_door","under_seven_outlets"):
                if before["sky"][key]!=after["sky"][key]:
                    raise ValueError(f"Protected Glacier sky samples differ at {key}")
            rear=after["sky"]["between_bridges"].get("sky",0)
            if rear!=fitting["fields"]["stern"]["after"]:
                raise ValueError(f"Saved front sightline differs from fit: {rear}")
            att=bridge.attachments(ends,design,stations)
            plan=arch.plan_readings()
            if plan["tips_px"]!=plan_before["tips_px"]:
                raise ValueError("The original blade tips moved")
            changes=[round(b["centers_px"][0]-a["centers_px"][0],2) for a,b in zip(plan_before["crossings"],plan["crossings"])]
            # The chosen earlier blade differs from the long-plan alternate. Preserve the
            # working crossings at the original drawing's three independently set rows.
            if max(abs(v) for v in changes)>1.01:
                raise ValueError(f"Middle crossing drifted in the overhead view: {changes}")
            view=registered_stern()
            graph=bpy.context.evaluated_depsgraph_get()
            holdout=dict(Counter(middle.review.first_surface(view,x+.5,y+.5,graph) for x in range(508,568,3)
                                 if x not in (511,526,540) for y in range(483,516,3)))
            if holdout.get("sky",0)!=fitting["fields"]["reserve_stern"]["after"]:
                raise ValueError("Saved model differs on the independent rear field")
            for bridge_name in arch.CROSSINGS:
                ob=arch.obj(bridge_name)
                material=next(m for m in ob.data.materials if m and m.name.startswith("Glacier · framed bridge windows"))
                if not any(n.type=="TEX_IMAGE" and n.image and n.image.packed_file for n in material.node_tree.nodes):
                    raise ValueError(f"Bridge finish missing on {bridge_name}")
            results=dict(middle_bridge=att,aft_diagonal_deviation_m=round(aft_diagonal_deviation,6),
                 plan=plan,plan_center_shift_px=changes,opening=after["sky"],holdout=holdout,
                 old_mesh_count=len(old),unchanged_mesh_count=len(old)-1,other_checks=list(before.keys()))
        else:
            if before!=after:
                raise ValueError("Earlier Delta mounts, roof visibility, drive contacts or shoulder changed")
            pins=delta_pins(fitted,True)
            results=dict(pins=pins,previous_tip_hits=[r["first_at_tip"] for r in pins_before],
                visible_tip_count=sum(r["tip_visible"] for r in pins),rooted_tip_count=len(pins),old_mesh_count=len(old),
                stations=len(fitted),bow_seats=sum(len(s["contacts"]) for s in after["feet"].values()),
                roof_inserts=len(after["twelve_roof_inserts"]),outlet_contacts=len(after["exhausts"]))
        formats[kind]=results
    a,b=formats.values()
    if glacier:
        for key in ("plan","opening","holdout"):
            if a[key]!=b[key]:
                raise ValueError(f"Saved Glacier formats differ at {key}")
    elif a!=b:
        raise ValueError("Saved Delta formats differ on rim and bow geometry")
    arch.write(folder/"reopened.json",dict(formats=formats,package=saved.exchange_package(model(ship,"exchange"))))
    print("VERIFIED",ship, (a["plan_center_shift_px"],a["opening"]) if glacier else (a["visible_tip_count"],a["rooted_tip_count"]),flush=True)


if __name__=="__main__":
    verify(sys.argv[-1])
