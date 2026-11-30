"""Test whether camera elevation explains the broad lower hull seen from astern."""
from math import cos, radians, sin
from pathlib import Path
import sys

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import glacier_port_blade as blade
import glacier_middle_crossing as crossing
from glacier_port_blade import arch, review, stern


OUT = blade.OUT
DATA = OUT / "stern-view.json"
BASE = blade.VIEWS["stern"]
MOUNTS = arch.read(review.TESTS/"research-battleship-glacier-stern-size.json")["mounts"]
FIT = [(772,631),(814,647),(905,646),(963,636)]
HELD = [(748,624),(785,634),(800,645),(874,672),(925,640),(984,623)]
CENTRAL = [(850,685),(860,704),(890,667)]
ANGLES = [i/2 for i in range(-4,25)]


def hub_points():
    graph = bpy.context.evaluated_depsgraph_get()
    points = {}
    for label, mount in MOUNTS.items():
        x,y = BASE.project((0,*mount["center_yz_m"]))
        hit,point,_,_,obj,_ = bpy.context.scene.ray_cast(graph,BASE.eye(x,y),BASE.direction)
        if not hit or obj.name != "Aft housing "+label:
            raise ValueError(f"The source hub {label} is hidden")
        points[label] = np.array(point)
    return points


def tilted(angle, hub):
    if angle == 0:
        return BASE
    s,c = sin(radians(angle)),cos(radians(angle))
    up, right, back = (s,0,c),(0,-1,0),(-c,0,s)
    rate=review.STERN_RATE
    anchor=BASE.project(hub)
    center=(anchor[0]-np.dot(hub,right)*rate,anchor[1]+np.dot(hub,up)*rate)
    return arch.orthographic(right,up,back,(BASE.width,BASE.height),center,rate)


def bottom(view, x, graph):
    for y in range(960, 474, -1):
        if review.first_surface(view,x+.5,y+.5,graph) != "sky":
            return y
    raise ValueError(f"No lower hull at stern column {x}")


def read_view(angle, centers):
    v=tilted(angle,centers["2.2"])
    graph=bpy.context.evaluated_depsgraph_get()
    traces={}
    for name,marks in (("fit",FIT),("held",HELD),("center",CENTRAL)):
        values=[bottom(v,x,graph) for x,_ in marks]
        traces[name]=dict(rows=values,mean_error_px=round(float(np.mean([abs(y-mark[1]) for y,mark in zip(values,marks,strict=True)])),2))
    hubs={}
    for key,point in centers.items():
        xy=v.project(point)
        hubs[key]=dict(xy=np.round(xy,2).tolist(), drawn=stern.GUIDES[key][:2],
                       visible=review.first_surface(v,*xy,graph)=="Aft housing "+key,
                       error_px=round(float(np.linalg.norm(np.asarray(xy)-stern.GUIDES[key][:2])),2))
    return dict(angle=angle,outlines=traces,hubs=hubs,lower_sky=blade.surface_counts(v,blade.STERN_SKY),
                bridge_sky=blade.surface_counts(v,review.SKY["stern"]))


def cutaway():
    surface=blade.surface(arch.SHELL)
    fitting=arch.points(arch.obj("Forward underbody · stepped equipment housing"))
    bow_limits=[float(fitting[:,0].min()), float(fitting[:,0].max())]
    blocked={side:0 for side in ("aft_of_bow", "forward_of_bow")}
    marks=[]
    for x,y0,y1 in blade.STERN_SKY:
        for y in range(y0,y1+1):
            ray=BASE.eye(x+.5,y+.5)
            hits=[]
            for _ in range(50):
                point,_,_,_ = surface.ray_cast(ray,BASE.direction)
                if point is None:
                    break
                hits.append(point.x)
                ray=point+BASE.direction*.02
            else:
                raise ValueError("Shell intersection count exceeded the bound")
            if not hits:
                raise ValueError("Marked line missed the main hull")
            for key,limit in zip(blocked,bow_limits,strict=True):
                blocked[key]+=int(max(hits)>limit)
            marks.append(max(hits))
    return dict(bow_world_x_m=np.round(bow_limits,2).tolist(),rays_still_hitting_shell_forward_of_each_limit=blocked,
                last_shell_world_x_m=np.round([min(marks),max(marks)],2).tolist())


def compare_reviewed_crossings(view, actual):
    archive = arch.read(crossing.OUT/"shape-trials.json")
    arch.load(arch.ROOT/blade.WORKING["working"]["native"]["path"])
    ends, others = crossing.parent_ends(), crossing.named_trees()
    rays = []
    for x,y in crossing.column_points(review.SKY["stern"]):
        eye = view.eye(x,y)
        depths = ((d,name) for name,tree in others.items() if (d:=tree.ray_cast(eye,view.direction)[3]) is not None)
        limit,other = min(depths,default=(float("inf"),"sky"))
        rays.append((eye,view.direction,limit,other))
    results = []
    for row in archive["options"]:
        if row["valid"]:
            shape,faces,_ = crossing.trial_mesh(ends,row)
            clear = crossing.surfaces(crossing.tree(shape,faces),rays).count("sky")
            results.append(dict(painted=row["sky"]["painting"],stern=clear,approved=row==archive["selected"]))
    chosen=next(r for r in results if r["approved"])
    if chosen["stern"]!=actual:
        raise ValueError("The screen misses the visible sky count on the saved Glacier")
    frontier = {}
    for threshold in (58,57,55,53,51,48,45):
        subset = [r for r in results if r["painted"]>=threshold]
        frontier[str(threshold)] = dict(shapes=len(subset),most_stern_sky=max(r["stern"] for r in subset))
    return dict(considered=len(results),approved=chosen,limits=frontier)


def measure():
    arch.load(blade.checked_source("native"))
    centers=hub_points()
    cuts=cutaway()
    trials=[read_view(a,centers) for a in ANGLES]
    permitted=[t for t in trials if all(h["visible"] for h in t["hubs"].values())]
    best=min(permitted,key=lambda t:(t["outlines"]["fit"]["mean_error_px"],abs(t["angle"])))
    level=next(t for t in trials if t["angle"]==0)
    parent=blade.WORKING["working"]
    stages = {"working":dict(cutaway=cuts,level=level,tilted=best)}
    for stage, path in (("working",blade.checked_source("exchange")),("earlier",arch.ROOT/parent["native"]["path"]),
                        ("earlier",arch.ROOT/parent["exchange"]["path"])):
        arch.load(path)
        old=hub_points()
        values=dict(cutaway=cutaway(),level=read_view(0,old),tilted=read_view(best["angle"],old))
        if stage in stages and stages[stage]!=values:
            raise ValueError(f"The saved formats disagree on {stage} rear checks: {path.name}")
        stages[stage]=values
    view=tilted(best["angle"],centers["2.2"])
    crossings=compare_reviewed_crossings(view,best["bridge_sky"].get("sky",0))
    camera=dict(camera_to_world=[list(row) for row in view.matrix],image_size=[view.width,view.height],
                frame=[view.left,view.right,view.bottom,view.top])
    arch.write(DATA,dict(fit_marks=FIT,held_marks=HELD,central_marks=CENTRAL,trials=trials,selected=best,level=level,
                         cutaway=cuts,camera=camera,working=blade.WORKING["native"],earlier=parent,comparison=stages,
                         earlier_crossing_screen=crossings,
                         beam_rate=review.STERN_RATE))


if __name__=="__main__":
    mode=sys.argv[sys.argv.index("--")+1]
    if mode=="measure":
        measure()
    elif mode=="render":
        data=arch.read(DATA)
        arch.VIEWS["stern_fitted"]=arch.View(data["camera"])
        stern.render([("rear-view",blade.checked_source("native")),("straight-rear-view",arch.ROOT/data["earlier"]["native"]["path"])],
                     directory=OUT,round_number=258,
                     crops={"stern":("stern_fitted",review.FRAMES["stern"][1],1)},receipt_suffix="-renders")
    else:
        raise ValueError(mode)
