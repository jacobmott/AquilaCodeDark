"""Independent painting witnesses, picked on the unmarked 700 px thumbnail of each original."""
from pathlib import Path
import sys
import bpy
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
from paired_hull_review import OUT,arch,delta,model


MARKS={
    "delta-tree":{"drive shoulder":([(466,219),(484,233),(502,248),(520,268)],
                                    ("Transverse drive shoulder", "Drive shoulder · flared"))},
    "glacier-tongue":{"forward gallery":([(113,294),(145,285),(181,278)],("Forward observation gallery",)),
         "survey gallery":([(317,242),(353,237),(390,235)],("Survey observation gallery","Survey gallery · instrument seats"))},
}


def measure(ship,fmt):
    arch.load(model(ship,fmt))
    graph=bpy.context.evaluated_depsgraph_get()
    view=arch.VIEWS["painting"] if ship=="glacier-tongue" else delta.fit.load_camera(delta.fit.CAMS["painting"],delta.fit.KIT)
    def sample(x,y):
        native=(x*1024/700,y*1024/700)
        if ship=="delta-tree":
            a,b,_=delta.view_ray(view,native)
        else:
            a,b=view.eye(*native),view.direction
        ok,_,_,_,ob,_=bpy.context.scene.ray_cast(graph,a,b)
        return ob.name if ok else "sky"
    results={}
    for name,(marks,prefixes) in MARKS[ship].items():
        rows=[]
        for x,y in marks:
            seen=sample(x,y)
            # Minimum distance to the visible physical feature in a +/-36 px box.
            offsets=sorted(((i,j) for i in range(-36,37) for j in range(-36,37)),key=lambda p:p[0]**2+p[1]**2)
            match=next(((dx,dy) for dx,dy in offsets if sample(x+dx,y+dy).startswith(prefixes)),None)
            rows.append(dict(source_px=[x,y],first_at_mark=seen,nearest_visible_px=[x+match[0],y+match[1]] if match else None,
                             distance_px=round(float(np.linalg.norm(match)),2) if match else None))
        results[name]=rows
    return results


if __name__=="__main__":
    ship=sys.argv[sys.argv.index("--")+1]
    checks={fmt:measure(ship,fmt) for fmt in ("native","exchange")}
    if checks["native"]!=checks["exchange"]:
        raise ValueError("The saved formats disagree on an independent painting witness")
    arch.write(OUT/ship/"painting-witnesses.json",dict(size_px=[700,700],search_radius_px=36,saved=checks))
