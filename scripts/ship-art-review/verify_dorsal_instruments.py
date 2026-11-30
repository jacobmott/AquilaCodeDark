"""Check independent drawing marks, earlier working parts, real seats and both reopened formats."""
from itertools import permutations
import json
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils.kdtree import KDTree

sys.path.insert(0,str(Path(__file__).resolve().parent))
import dorsal_instrument_study as study
import verify_stern_outlets as stern


arch = study.arch
ORIGINAL = "Circular command terraces"
PORT = "port"


def first(view, u, v):
    hit,_,_,face,ob,_=bpy.context.scene.ray_cast(bpy.context.evaluated_depsgraph_get(),view.eye(u+.5,v+.5),view.direction)
    if not hit:
        return "", ""
    mat=ob.data.materials[ob.data.polygons[face].material_index]
    return ob.name,mat.name if mat else ""


def glazed(obj, material):
    if obj==ORIGINAL:
        return "cabin_amber" in material or " · dim" in material or " · reveal" in material
    return obj in ("Lower command terrace · divided glazing","Upper command terrace · divided glazing")


def command_bands(marks):
    view=study.port_view("delta-tree")
    result={}
    for column in marks["upper"]:
        u=int(column)
        rows=[]
        for y in range(180,287):
            hits=sum(glazed(*first(view,u+d,y)) for d in (-5,-3,-1,1,3,5))
            rows.extend([y]*hits)
        unique=np.unique(rows)
        groups=np.split(unique,np.flatnonzero(np.diff(unique)>5)+1)
        centers=[round(float(np.mean([v for v in rows if group[0]<=v<=group[-1]])),3) for group in groups if len(group)>=2]
        if len(centers)<2:
            raise ValueError(f"Only {centers} illuminated levels at {u}")
        target=[marks[name][column] for name in ("upper","lower")]
        best=min(permutations(centers,2),key=lambda pair:sum(abs(a-b) for a,b in zip(target,pair)))
        result[column]=dict(bands=centers,nearest=list(best),target=target,errors=[round(abs(a-b),3) for a,b in zip(target,best)])
    held=marks["independent_columns"]
    return dict(columns=result,held_count=len(held)*2,
                held_mean_error_px=round(float(np.mean([result[k]["errors"] for k in held])),3),
                held_visible_tiers=[len(result[k]["bands"]) for k in held])


def dome_surface(o,mat):
    return (o=="Tiled survey dome 1" and ("crown_shell" in mat or "bow_plate" in mat or "machined" in mat)
            or o=="Main survey dome · triangular ceramic panels")


def glacier_outline(marks):
    result={}
    for view_name,field in (("port","glacier_port_cap"),("painting","glacier_painted_cap")):
        view=arch.VIEWS[view_name]
        start,end=(119,214) if view_name=="port" else (279,340)
        pts={}
        for u,drawn in marks[field].items():
            y=next((v for v in range(start,end) if dome_surface(*first(view,int(u),v))),None)
            pts[u]=dict(drawn=drawn,model=y,error=None if y is None else y-drawn)
        # A column beyond the cap is an observed miss. Never drop it from the average.
        above=[abs(p["error"]) if p["model"] is not None else end-p["drawn"] for p in pts.values()]
        result[view_name]=dict(points=pts,mean_error_px=round(float(np.mean(above)),3),missed=sum(p["model"] is None for p in pts.values()),
                               missing_penalty="Distance from the drawn edge to the bottom of the fixed search window.")
    top=arch.VIEWS["top"]
    trace=marks["glacier_top"]
    cx,cy=trace["center"]
    spans=[]
    for a in np.arange(32)*np.pi/16:
        found=next((r for r in range(76,28,-1) if dome_surface(*first(top,cx+r*np.cos(a),cy+r*np.sin(a)))),None)
        if found is None:
            raise ValueError("Survey cap missing overhead")
        spans.append(found)
    result["overhead"]=dict(samples=spans,mean_radius_px=round(float(np.mean(spans)),3),drawn_radius_px=trace["visible_ceramic_radius_px"],
                            mean_error_px=round(float(np.mean(np.abs(np.array(spans)-trace["visible_ceramic_radius_px"]))),3))
    return result


def measure(ship):
    marks=arch.read(study.OUT/"art-marks.json")
    return command_bands(marks["delta_port"]) if ship=="delta-tree" else glacier_outline(marks)


def trials(ship):
    rounds={"before":study.parent(ship,"native")}
    rounds.update({p.parent.name:p for p in sorted((study.OUT/"trials"/ship).glob("*/*.blend"))})
    rows={}
    for key,file in rounds.items():
        arch.load(file)
        rows[key]=measure(ship)
    arch.write(study.OUT/ship/"shape-trials.json",rows)
    for k,v in rows.items():
        print(k,(v["held_mean_error_px"],v["held_visible_tiers"]) if ship=="delta-tree" else
              {a:q["mean_error_px"] for a,q in v.items()},flush=True)


def fixed_bases(ship,layout,parent_points):
    out={}
    for name,old in parent_points.items():
        bound=155.47 if ship=="delta-tree" else old[:,2].max()-.86*np.ptp(old[:,0])*.5-1.21
        fixed=np.unique(np.round(old[old[:,2]<=bound],4),axis=0)
        pts=arch.points(arch.obj(name))
        tree=KDTree(len(pts))
        for i,v in enumerate(pts):
            tree.insert(v,i)
        tree.balance()
        err=max(tree.find(v)[2] for v in fixed)
        if err>.001 or len(fixed)<20:
            raise ValueError(f"A foundation shifted on {name}: {err}")
        out[name]=dict(unique_points=len(fixed),max_error_m=round(err,6))
    return out


def contacts(ship,layout):
    test=stern.saved.hit
    rows={}
    if ship=="delta-tree":
        central="Bridge instruments · central drum and two survey pedestals"
        for ob in ("Dish yoke","Tiled survey dome 1","Tiled survey dome 2"):
            rows[central+" / "+ob]=test(central,ob)
        for row in layout["terraces"]:
            name=row["name"]
            shell=name+" · pressure shell and sill"
            for suffix in (" · divided glazing"," · radial roof plates and access covers"):
                rows[shell+" / "+suffix]=test(shell,name+suffix)
    else:
        for row in layout["domes"]:
            name=row["name"]
            drum=name+" · stepped footing and glazed drum"
            for other in (row["original"],name+" · triangular ceramic panels",name+" · divided amber windows"):
                rows[drum+" / "+other]=test(drum,other)
        if layout["gallery"]:
            rows["Service plates meet gallery"]=test("Survey gallery · service plates around three instruments",
                                                     "Survey observation gallery · pressure belt and overhanging roof")
            rows["Mullions meet original windows"]=test("Survey gallery · window frames and cabin lights",
                                                       "Survey observation gallery · divided cabin windows")
    if not all(rows.values()):
        raise ValueError(f"Missing direct seats on {ship}: {[k for k,v in rows.items() if not v]}")
    return rows


def run(ship):
    directory=study.OUT/ship
    layout=arch.read(directory/"layout.json")
    expected=arch.read(arch.ROOT/study.BASE[ship]["checks"]["path"])["formats"]
    reports={}
    for kind in ("native","exchange"):
        arch.load(study.parent(ship,kind))
        old=stern.lower.previous.old_meshes()
        bases={n:arch.points(arch.obj(n)) for n in layout["changed"]}
        orig=measure(ship)
        arch.load(study.model(ship,kind))
        now=stern.lower.previous.old_meshes()
        added=sorted(set(now)-set(old))
        changed=sorted(n for n in old if old[n]!=now.get(n))
        if added!=layout["additions"] or changed!=sorted(layout["changed"]):
            raise ValueError(f"Unaccounted mesh changes: {added}, {changed}")
        bank=stern.bank(ship)
        ctrl=stern.delta_controls(bank) if ship=="delta-tree" else stern.glacier_controls(bank,stern.surfaces(ship))
        # Earlier receipts contain JSON arrays, including fixed vertices returned by Blender as tuples.
        ctrl=json.loads(json.dumps(ctrl))
        if bank!=expected[kind]["after"] or ctrl!=expected[kind]["controls"]:
            changed_checks=[k for k,v in ctrl.items() if v!=expected[kind]["controls"][k]]
            raise ValueError(f"Changed earlier checks for {kind}: {changed_checks}, identical outlet bank {bank==expected[kind]['after']}")
        roots=stern.lower.connections(added,list(old))
        if roots["floating"]:
            raise ValueError(f"Unseated components: {roots['floating']}")
        reports[kind]=dict(before=orig,after=measure(ship),contacts=contacts(ship,layout),bases=fixed_bases(ship,layout,bases),
                           connected=roots,retained_meshes=len(old)-len(changed),changed=changed,added=added,
                           outlet_held_mean_px=bank["held_mean_px"],retained_control_groups=list(ctrl))
    for k in ("before","after","contacts","outlet_held_mean_px"):
        if reports["native"][k]!=reports["exchange"][k]:
            raise ValueError(f"Saved formats disagree for {ship} at {k}")
    arch.write(directory/"reopened.json",dict(formats=reports,package=stern.saved.exchange_package(study.model(ship,"exchange"))))
    print("Verified",ship,flush=True)


if __name__=="__main__":
    job,ship=sys.argv[-2:]
    (trials if job=="trials" else run)(ship)
