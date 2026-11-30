"""Reopen both delivery formats. Check mounts, independent silhouettes, sightlines and draw the same rays."""
from collections import Counter
from pathlib import Path
import json
import struct
import sys
import bpy
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
from paired_hull_review import OUT, ROOT, arch, delta, model, parent, record
from delta_foredeck_and_exhausts import CENTERS, HEIGHTS, INSTRUMENTS
from glacier_bow_verify import FITTING, hull_contacts, mesh_hash, stern_contacts, surface
import glacier_stern_view_check as stern


def first(origin,direction):
    hit,point,normal,face,ob,_=bpy.context.scene.ray_cast(bpy.context.evaluated_depsgraph_get(),origin,direction)
    if not hit:
        return "sky","",None
    mat=ob.data.materials[ob.data.polygons[face].material_index]
    return ob.name,mat.name if mat else "",np.round(point,3).tolist()


def hit(a,b):
    return bool(arch.tree(a).overlap(arch.tree(b)))


def geometry(names):
    return {n:mesh_hash(arch.obj(n)) for n in names}


def visible_meshes():
    return [ob for ob in bpy.context.scene.objects if ob.type=="MESH" and not ob.hide_render]


def delta_check(new):
    feet=delta.physical_seats()
    roofs=[name for name in (ob.name for ob in visible_meshes()) if "bow fitting · " in name or
           (name.startswith(("Port station ","Starboard station ")) and name.split()[-1].isdigit()) or name==delta.INSERTS]
    roof_hits=[delta.first_hit("overhead",mark[:2])[0] for mark in delta.MARKS["inserts"]]
    if roof_hits!=[delta.INSERTS]*12:
        raise ValueError("A brass roof insert is occluded")
    sensors={}
    for i,name in enumerate(INSTRUMENTS):
        others=(*INSTRUMENTS[:i],delta.fit.DECK,"Circular command terraces")
        sensors[name]=[n for n in others if hit(name,n)]
    data=dict(feet=feet,roof_geometry=geometry(roofs),twelve_roof_inserts=roof_hits,instrument_contacts=sensors)
    upstream={}
    for col,y in enumerate((-126.3,-31.8,62.6,157.1),1):
        name,_,_=first((-479,y,420),(0,0,-1))
        upstream[str(col)]=name
    data["four_dorsal_casings"]=upstream
    if len(set(upstream.values()))!=4:
        raise ValueError(f"Upper drive courses coalesced: {upstream}")
    if not new:
        return data
    six={}
    for side,y in CENTERS.items():
        for tier,z in HEIGHTS.items():
            key=f"{side} exhaust {tier}"
            casting=key+" · twin-feed casting"
            lip=key+" · circular rim and recessed vanes"
            core=key+" · recessed amber core"
            name,mat,p=first((-1100,y,z),(1,0,0))
            connections={n:hit(casting,n) for n in [lip,*[f"Drive housing {tier}.{c}" for c in
                         ((1,2) if side=="Starboard" else (3,4))]]}
            six[key]=dict(seated=connections,first_at_center=name,material=mat,point=p,core_to_barrel=hit(core,lip))
            if not all(connections.values()) or name!=core or not mat.endswith("amber exterior finish"):
                raise ValueError(f"Exhaust seat or central lamp failed: {key} {six[key]}")
    data["exhausts"]=six
    # Four independently picked transverse rows on the overhead drawing; exclude the mast and portal.
    plan_probe={}
    for y in (91,113,216,265):
        row=[]
        for x in range(614,686):
            name=delta.first_hit("overhead",np.array((x,y))*1711/990)[0]
            if name.startswith(("Transverse drive shoulder","Drive shoulder · flared")):
                row.append(x)
        plan_probe[str(y)]=[min(row),max(row)] if row else None
    data["overhead_shoulder_rows_at_990px"]=plan_probe
    return data


def glacier_check(new):
    graph=bpy.context.evaluated_depsgraph_get()
    protected=(arch.ARCH,arch.BLADE,*arch.CROSSINGS,FITTING,arch.PASSAGE,arch.COLLAR,*["Aft housing "+k for k in stern.MOUNTS])
    mounts=arch.contacts()
    stern_cam=arch.View(arch.read(ROOT/"Docs/Testing/research-battleship-glacier-stern-view.json")["camera"])
    sky=dict(painted_door=stern.blade.surface_counts(arch.VIEWS["painting"],stern.review.SKY["painting"]),
             under_seven_outlets=stern.blade.surface_counts(stern_cam,stern.blade.STERN_SKY),
             between_bridges=stern.blade.surface_counts(stern_cam,stern.review.SKY["stern"]))
    data=dict(protected_geometry=geometry(protected),crossings_and_arch=mounts,
              bow_attachment=hull_contacts(surface(arch.SHELL))["stations"],seven_hubs=stern_contacts(graph),
              sky=sky,arch_sky=arch.sky_rows(),dimensions=np.round(np.ptp(np.vstack([arch.points(o) for o in visible_meshes()]),axis=0),3).tolist())
    if not new:
        return data
    decks={}
    for name,x in (("Forward observation gallery",365),("Survey observation gallery",-80)):
        shell=name+" · pressure belt and overhanging roof"
        contacts=[n for n in (arch.SHELL,*[f"Overlapping foredeck plate {i}" for i in (1,2,3)]) if hit(shell,n)]
        if not contacts:
            raise ValueError("Floating observation deck: "+name)
        view=arch.VIEWS["top"]
        u,v=view.project((x,0,0))
        # Count actual roof span seen overhead at the same axial station, including dome occlusion.
        row=Counter()
        for py in range(round(v)-120,round(v)+121):
            ob=first(view.eye(u,py),view.direction)[0]
            if ob.startswith(name) or ob.startswith("Tiled survey dome") or ob.startswith("Survey gallery · instrument seats"):
                row[ob]+=1
        decks[name]=dict(seated_on=contacts,station_x_m=x,visible_overhead_px=dict(row))
    data["physical_galleries"]=decks
    data["instrument_collars"]=[hit("Survey gallery · instrument seats and hold-downs","Tiled survey dome "+str(i)) for i in (1,2,3)]
    if not all(data["instrument_collars"]):
        raise ValueError("Unseated survey dome collar")
    return data


def exchange_package(path):
    data=path.read_bytes()
    ident,version,total,n,kind=struct.unpack_from("<4s4I",data)
    info=json.loads(data[20:20+n])
    if ident!=b"glTF" or total!=len(data) or any("uri" in im for im in info["images"]+info["buffers"]):
        raise ValueError("Exchange asset is not a standalone GLB")
    return dict(meshes=len(info["meshes"]),embedded_images=len(info["images"]),size_bytes=total)


def run(ship):
    fn=delta_check if ship=="delta-tree" else glacier_check
    results={}
    parity={}
    for kind in ("native","exchange"):
        stages={}
        for stage,path in (("before",parent(ship,kind)),("after",model(ship,kind))):
            arch.load(path)
            stages[stage]=fn(stage=="after")
            stages[stage]["visible_meshes"]=len(visible_meshes())
        a,b=stages.values()
        keys=("feet","roof_geometry","twelve_roof_inserts","instrument_contacts","four_dorsal_casings") if ship=="delta-tree" else (
             "protected_geometry","crossings_and_arch","bow_attachment","seven_hubs","sky","arch_sky","dimensions")
        for k in keys:
            if k=="instrument_contacts":
                for name,old in a[k].items():
                    if set(old)-set(b[k][name]):
                        raise ValueError(f"Lost instrument mount: {name} {a[k]} {b[k]}")
            elif a[k]!=b[k]:
                raise ValueError(f"Protected {ship} {kind} check changed: {k} {a[k]} {b[k]}")
        results[kind]=stages
    n,e=[s["after"] for s in results.values()]
    keys=("feet","twelve_roof_inserts","four_dorsal_casings","exhausts","overhead_shoulder_rows_at_990px") if ship=="delta-tree" else (
        "crossings_and_arch","bow_attachment","seven_hubs","sky","arch_sky","physical_galleries","instrument_collars")
    for k in keys:
        parity[k]=n[k]==e[k]
        if not parity[k]:
            raise ValueError(f"Formats disagree at {ship} {k}: {n[k]} {e[k]}")
    result=dict(formats=results,format_agreement=parity,package=exchange_package(model(ship,"exchange")))
    arch.write(OUT/ship/"reopened.json",result)


if __name__=="__main__":
    run(sys.argv[sys.argv.index("--")+1])
