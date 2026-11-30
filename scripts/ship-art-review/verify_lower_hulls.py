"""Ray-test both studies and compare the reimported meshes with their matching parent."""
from collections import Counter
from pathlib import Path
import sys

import bpy
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
import lower_hull_study as study
import verify_bridge_and_stations as previous
import verify_paired_hulls as saved
import glacier_stern_view_check as stern
from delta_foredeck_and_exhausts import HULL, DECK
from delta_station_supports import RIM


def glacier():
    view=study.stern_view("glacier-tongue")
    graph=bpy.context.evaluated_depsgraph_get()
    contours={}
    for label,marks in (("fit",stern.FIT),("held",stern.HELD),("center",stern.CENTRAL)):
        values=[stern.bottom(view,x,graph) for x,_ in marks]
        contours[label]=dict(marks=marks,rows=values,mean_error_px=round(float(
            np.mean([abs(y-p[1]) for y,p in zip(values,marks,strict=True)])),2))
    holdout=Counter(stern.review.first_surface(view,x+.5,y+.5,graph) for x in range(508,568,3)
                    if x not in (511,526,540) for y in range(483,516,3))
    check=saved.glacier_check(True)
    lower=Counter(saved.first((x,y,-350),(0,0,1))[0] for x in range(-445,496,81) for y in (-105,-79,-47,-13,19,47))
    return dict(outline=contours,independent_bridge_sky=holdout["sky"],sky=check["sky"],
                underside_samples=dict(lower),
                protected={k:v for k,v in check.items() if k!="sky"})


def delta():
    cam=study.station_view()
    check=saved.delta_check(True)
    fitting=study.arch.read(study.prior.OUT/"delta-tree/station-spars.json")
    pins=previous.delta_pins(fitting,True)
    seen=Counter()
    for u in range(190,951,5):
        for v in range(263,514,4):
            name=saved.first(cam.eye(u+.5,v+.5),cam.direction)[0]
            if "flared bearing" in name or "outer deck ·" in name or "station subdeck" in name:
                seen[name]+=1
    return dict(visible_support_samples=dict(seen),rooted_tips=len(pins),
                visible_tips=sum(r["tip_visible"] for r in pins),protected=check)


def connections(names,old):
    """Test actual mesh intersections. Each new object needs a path to older hull structure."""
    arch=study.arch
    trees={n:arch.tree(n) for n in names+old}
    boxes={n:(a.min(0),a.max(0)) for n in trees if (a:=arch.points(arch.obj(n))).size}
    links={n:[] for n in names}
    for n in names:
        lo,hi=boxes[n]
        for m in trees:
            if n==m or (m in links and n in links[m]):
                continue
            ml,mh=boxes[m]
            if (hi<ml).any() or (mh<lo).any():
                continue
            if trees[n].overlap(trees[m]):
                links[n].append(m)
                if m in links:
                    links[m].append(n)
    rooted=set(old)
    while found:={n for n,v in links.items() if n not in rooted and rooted.intersection(v)}:
        rooted.update(found)
    return dict(links=links,floating=sorted(set(names)-rooted))


def run(ship,mode):
    folder=study.OUT/ship
    check=glacier if ship=="glacier-tongue" else delta
    if mode=="trials":
        results={}
        paths={"parent":study.original(ship,"native")}
        paths.update({p.parent.name:p for p in sorted((study.OUT/"trials"/ship).glob("*/*.blend"))})
        for key,path in paths.items():
            study.arch.load(path)
            val=check()
            val.pop("protected")
            results[key]=val
            print("READ",key,val,flush=True)
        study.arch.write(study.OUT/"trials"/(ship+"-checks.json"),results)
        return
    formats={}
    for kind in ("native","exchange"):
        study.arch.load(study.original(ship,kind))
        old=previous.old_meshes()
        base=check()
        study.arch.load(study.model(ship,kind))
        current=previous.old_meshes()
        changed=[n for n in old if old[n]!=current.get(n)]
        new=sorted(set(current)-set(old))
        if changed:
            raise ValueError(f"Previous meshes changed: {changed}")
        after=check()
        if base["protected"]!=after["protected"]:
            different=[k for k,v in base["protected"].items() if after["protected"][k]!=v]
            raise ValueError(f"Protected model checks changed: {different}")
        del base["protected"]
        controls=after.pop("protected")
        seats=connections(new,list(old))
        if seats["floating"]:
            raise ValueError(f"Unattached assemblies: {seats['floating']}")
        if ship=="glacier-tongue":
            if base["sky"]!=after["sky"] or base["independent_bridge_sky"]!=after["independent_bridge_sky"]:
                raise ValueError(f"Rear or painted opening changed: {base} {after}")
            if after["outline"]["held"]["mean_error_px"]>=base["outline"]["held"]["mean_error_px"] or after["outline"]["center"]["mean_error_px"]>=base["outline"]["center"]["mean_error_px"]:
                raise ValueError("Saved lower stern misses the independent contour or keel")
            retained=dict(rear_hubs=controls["seven_hubs"],bow=controls["bow_attachment"],
                          arch_and_bridges=controls["crossings_and_arch"])
        else:
            for row in study.arch.read(folder/"layout.json")["bearings"]:
                peers=seats["links"][row["name"]]
                if row["roof"] not in peers or DECK not in peers:
                    raise ValueError("Bearing missed roof or pressure deck at "+row["roof"])
            if after["visible_tips"]!=44 or after["rooted_tips"]!=44:
                raise ValueError("Station rim tips changed")
            for side in ("Port","Starboard"):
                frame=side+" drive frame · swept stern arch and feet"
                if not any("twin-feed casting" in n for n in seats["links"][frame]):
                    raise ValueError("Stern arch missed the exhaust castings at "+side)
            retained=dict(bow_seats=sum(len(r["contacts"]) for r in controls["feet"].values()),
                          roof_inserts=len(controls["twelve_roof_inserts"]),exhausts=len(controls["exhausts"]),
                          dorsal_cases=len(controls["four_dorsal_casings"]))
        formats[kind]=dict(previous_meshes_preserved=len(old),new_meshes=len(new),before=base,after=after,
                           retained=retained,contacts=seats)
    for key in ("before","after","retained"):
        if formats["native"][key]!=formats["exchange"][key]:
            raise ValueError(f"Saved file formats disagree at {key}")
    study.arch.write(folder/"reopened.json",dict(formats=formats,package=saved.exchange_package(study.model(ship,"exchange"))))
    print("PASSED",ship,formats["native"]["new_meshes"],flush=True)


if __name__=="__main__":
    run(*sys.argv[sys.argv.index("--")+1:])
