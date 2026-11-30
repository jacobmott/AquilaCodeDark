"""Build Glacier's stepped rear pressure housings and narrow central keel from two drawings."""
from math import sin,pi

import bpy
import numpy as np
from lower_hull_study import OUT, Part, aft_point, arch, bevel_loop, box, finish, palette, stern_view, strip
from paired_hull_mesh import artwork_uv
from mathutils.bvhtree import BVHTree


CARRIER="Lower transom · transverse carrier"
SPINE="Lower transom · tapered keel"
SHOE="Lower transom · stepped keel shoe"
FASCIA="Lower transom · recessed central service panels"


def skin(pal,ob,view,layout,mat):
    l,t,r,b=layout["crop"]
    def project(p):
        u,v=view.project(p)
        return (u-l,v-t)
    def exposed(p,n):
        u,v=view.project(p)
        return l+2<u<r-2 and t+2<v<b-2 and n[0]<-.40
    artwork_uv(ob,{pal["blue"].name},mat,project,(r-l,b-t),exposed)


def carrier(view,pal,coll,integrated):
    part=Part(CARRIER)
    rings=[]
    for y in np.linspace(-129,123,81):
        f=abs(y)/130
        x=(-547 if integrated else -582)+23*f*f
        z=8+17*f**2
        foot=(-28+11*f**2 if integrated else -38+25*f**2)
        rings.append([(x+93,y,z+2),(x+19,y,z+2),(x+4,y,z),(x-1,y,z-4),(x-1,y,foot+10),
                      (x+2,y,foot+7),(x+2,y,foot+4),(x+8,y,foot),(x+63,y,foot+2),(x+98,y,foot+17)])
    strip(part,rings,lambda i,j:("iron","silver","iron","blue","gasket","alloy","iron","iron","blue","iron")[j],"iron")
    return finish(part,pal,coll,111)


def stepped_bank(side,view,contour,pal,coll,depth_shift,integrated):
    sign=1 if side=="Starboard" else -1
    banks=Part(side+" lower transom · stepped cassette bank")
    trim=Part(side+" lower transom · access hatches and recesses")
    edges=[24,51,83,116,149,182,213,240,265]
    records=[]
    for i,(start,end) in enumerate(zip(edges,edges[1:])):
        u=860+sign*(start+end)/2
        half=(end-start-(.65 if integrated else 2.4))/2
        floor=float(np.interp(u,*contour))
        roof=506+3*(i%3)
        clear=floor-roof
        def dims(v):
            t=np.clip((v-roof)/clear,0,1)
            # Each lower tier steps forward along the keel. The last return
            # rolls back toward the belly, rather than ending in a flat wall.
            finished=-555+(floor-550)*1.0+depth_shift
            rear=-574+8*(i%2)+(finished+574-8*(i%2))*t**1.25
            if integrated:
                rear-=((3,14,5,11,2,16,7,13)[i])*np.sin(t*pi)
            widths=[1.01,1.03,1.02,1,.98,.88] if integrated else [.96,1.03,1,.92,.85,.65]
            width=half*np.interp(t,[0,.18,.62,.84,.96,1],widths)
            z=aft_point(view,u,v,rear)[2]
            cy=aft_point(view,u,v,rear)[1]
            hy=width*(view.right-view.left)/view.width
            return rear,cy,z,hy,104-19*t
        rings=[]
        stops=(0,.10,.16,.37,.54,.59,.71,.83,.89,.95,1)
        for t in stops:
            rear,cy,z,hy,length=dims(roof+t*clear)
            rings.append(bevel_loop(rear+length/2,cy,length/2,hy,2.5,z))
        strip(banks,rings,lambda k,j:("alloy" if k in (1,7) else "gasket" if k==4 else "blue") if j==7
              else ("iron" if j in (0,6) or k in (4,8) else "blue"),"iron")
        # Raised steel surrounds and inset hatch faces follow the modeled rear slope.
        hatches=((.22+(i%3)*.04,.48+(i%2)*.05),(.65-(i%3)*.04,.82+(i%2)*.07)) if integrated else ((.19,.41),(.62,.80))
        for j,(t0,t1) in enumerate(hatches):
            rows=[]
            for t in (t0,t0+.025,t1-.025,t1):
                rear,cy,z,hy,_=dims(roof+t*clear)
                h=hy*(.72 if t in (t0,t1) else .87)
                rows.append(bevel_loop(rear-.25,cy,1.25,h,.65,z))
            strip(trim,rows,lambda k,f:"blue" if k==1 and f==7 else "alloy" if k==2 and f==7 else "iron","iron")
            rear,cy,z,hy,_=dims(roof+((t0+t1)/2)*clear)
            for s in (-1,1):
                box(trim,(rear-1.6,cy+s*hy*.56,z),(1.0,1,.85),"alloy" if i%2 else "dim")
        if integrated and i%3!=1:
            rows=[]
            for t,w in ((.39,.87),(.415,1.15),(.48,1.15),(.50,.93)):
                rear,cy,z,hy,_=dims(roof+t*clear)
                rows.append(bevel_loop(rear+1,cy,3,hy*w,1.0,z))
            strip(trim,rows,lambda k,f:"alloy" if k==0 and f==7 else "blue" if f==7 else "iron","iron")
        records.append(dict(u=round(u,1),bottom_row=round(floor,1),width_px=round(2*half,1)))
    return [finish(banks,pal,coll,76),finish(trim,pal,coll,60)],records


def keel(view,pal,coll,variant):
    shell=arch.tree(arch.SHELL)
    spine=Part(SPINE)
    # This backbone ties the lower pair of barrels to the underside along X.
    # A shorter deep section keeps the open approach to the port doorway in the painting.
    profile=[(-582,12,574),(-571,17,595),(-551,23,616),(-521,25,634),
             (-495,28,644),(-455,27,655),(-426,24,665),(-401,21,665),
             (-382,16,647),(-358,12,614),(-330,8,579),(-303,4,554)]
    rings=[]
    for x in np.unique(np.r_[np.linspace(-582,-303,78),[r[0] for r in profile]]):
        w,base=[np.interp(x,*np.array([(r[0],r[k]) for r in profile]).T) for k in (1,2)]
        y=aft_point(view,860,base,x)[1]
        bottom=aft_point(view,860,base,x)[2]
        roof=shell.ray_cast((x,y,-260),(0,0,1))[0].z+5
        bottom=min(bottom,roof-4)
        row=[]
        for u,t in ((-.64,0),(-.89,.08),(-1,.26),(-1,.50),(-.89,.54),(-.89,.65),(-1,.69),
                    (-1,.90),(-.79,1),(.79,1),(1,.9),(1,.69),(.89,.65),(.89,.54),(1,.50),(1,.26),(.89,.08),(.64,0)):
            row.append((x,y+u*w,roof+(bottom-roof)*t))
        rings.append(row)
    mats=("iron","blue","blue","alloy","gasket","alloy","blue","iron","iron","blue","blue","alloy","gasket","alloy","blue","blue","iron","iron")
    strip(spine,rings,lambda i,j:mats[j],"blue")
    core=finish(spine,pal,coll,96)
    part=Part(SHOE)
    end,anchor={"tucked":(681,-452),"long":(704,-418),"raked":(698,-438),"integrated":(704,-435)}[variant]
    for_length=(0,.21,.42,.58,.70,.81,.86,1)
    widths=(19.0,18.3,15.1,12.0,6.2,4.7,1.65,.83)
    lengths=(51,49,42,34,24,15.5,5.6,2.1)
    if variant=="integrated":
        for_length=(0,.26,.47,.55,.66,.71,.80,.82,1)
        widths=(13.5,13.5,12.9,10,9.8,4.5,4.3,1.6,1.55)
        lengths=(42,42,39,33,31,16,16,5.1,5.1)
    shoe=[]
    for t,w,dx in zip(for_length,widths,lengths):
        v=635+(end-635)*t
        x=anchor+(t-.5)*22
        p=aft_point(view,860,v,x)
        shoe.append(bevel_loop(x,p[1],dx,w,min(5,w*.38),p[2]))
    strip(part,shoe,lambda i,j:"alloy" if i in (1,5) else "gasket" if i==4 else "blue" if j==7 else "iron","iron")
    return core,finish(part,pal,coll,59)


def fascia(view,pal,coll,integrated):
    part=Part(FASCIA)
    # The drawing shows overlapping service cabinets on the center axis beneath the hub.
    for i,(top,base,half,rear,front) in enumerate(((476,554,24,-592,-521),(541,593,17,-577,-514),
                               (576,619,20,-560,-502),(607,647,13,-534,-459),(637,664,8,-456,-405))):
        if integrated:
            half*=.8
        rows=[]
        for t,f in ((0,.8),(.06,1),(.14,1),(.18,.92),(.74,.92),(.79,1),(.89,1),(1,.73)):
            v=top+(base-top)*t
            x=rear+7*t
            p=aft_point(view,860,v,x)
            rows.append(bevel_loop((x+front)/2,p[1],(front-x)/2,half*f,min(3.1,half*.25),p[2]))
        strip(part,rows,lambda k,j:"alloy" if k in (1,5) and j in (0,6,7) else "blue" if j==7 else "iron","iron")
        for n,t in enumerate((.26,.36,.46,.56,.66)):
            v=top+(base-top)*t
            x=rear+7*t-1
            _,y,z=aft_point(view,860,v,x)
            box(part,(x,y,z),(2.6,half*1.22,.73 if integrated else 1.05),"iron" if n%2 or integrated else "alloy")
            if n in (1,4):
                box(part,(x-1.0,y+half*.48,z+.15),(1.1,1.5,.75),"dim")
    return finish(part,pal,coll,73)


def scribe(parts,view,contour):
    # Correct only the new relief. The full lower outline of the turned boxes
    # includes their forward edges as well as their nominal aft faces.
    vertices=[]
    faces=[]
    for ob in parts:
        offset=len(vertices)
        vertices.extend(arch.points(ob))
        faces.extend(tuple(offset+j for j in p.vertices) for p in ob.data.polygons)
    tree=BVHTree.FromPolygons(vertices,faces)
    cols=np.arange(590,1134)
    start=540
    scale=[]
    for u in cols:
        drawn=np.interp(u,*contour)+np.interp(u,[837,856,863,880],[0,3,3,0])
        outline=next((v for v in range(716,start,-1) if tree.ray_cast(view.eye(u+.5,v+.5),view.direction)[0] is not None),start)
        scale.append(min(1,(drawn-start)/max(outline-start,1)))
    rate=view.height/(view.top-view.bottom)
    for ob in parts:
        verts=arch.points(ob)
        uv=np.array([view.project(p) for p in verts])
        delta=np.maximum(uv[:,1]-start,0)*(1-np.interp(uv[:,0],cols,scale))
        verts[:,2]+=delta/(rate*view.matrix[2][1])
        arch.replace_points(ob,verts)


def build(variant):
    if variant not in ("tucked","long","raked","integrated","scribed","armored"):
        raise ValueError(variant)
    pal=palette("glacier-tongue")
    coll=arch.obj(arch.SHELL).users_collection[0]
    view=stern_view("glacier-tongue")
    layout=arch.read(OUT/"materials/plate-layout.json")
    contour=np.array(layout["lower_art_edge"]).T
    mat=bpy.data.materials.new("Glacier · transom equipment plates")
    shader=mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Metallic"].default_value=.43
    shader.inputs["Roughness"].default_value=.52
    tex=mat.node_tree.nodes.new("ShaderNodeTexImage")
    tex.image=bpy.data.images.load(str(OUT/"materials/glacier-stern-plate.png"))
    tex.image.pack()
    mat.node_tree.links.new(tex.outputs["Color"],shader.inputs["Base Color"])
    integrated=variant in ("integrated","scribed","armored")
    parts=[carrier(view,pal,coll,integrated)]
    banks={}
    for side in ("Port","Starboard"):
        batch,banks[side]=stepped_bank(side,view,contour,pal,coll,10 if variant=="tucked" else -7,integrated)
        parts.extend(batch)
    parts.extend(keel(view,pal,coll,"integrated" if integrated else variant))
    parts.append(fascia(view,pal,coll,integrated))
    for obj in parts:
        if integrated:
            # Shorten along the rear camera's sightline. The drawing fixes the
            # rear outline; the side painting fixes how far its keel can run forward.
            verts=arch.points(obj)
            dx=(-575+.38*(verts[:,0]+575))-verts[:,0]
            verts+=dx[:,None]*np.array(view.direction)[None,:]/view.direction.x
            arch.replace_points(obj,verts)
    if variant in ("scribed","armored"):
        scribe(parts,view,contour)
    for obj in parts:
        skin(pal,obj,view,layout,mat)
    if integrated:
        from lower_pressure_plates import glacier_plating
        parts.extend(glacier_plating(arch.tree(arch.SHELL),pal,coll,variant in ("scribed","armored")))
    if variant=="armored":
        from lower_pressure_plates import lower_armor_fields
        parts.extend(lower_armor_fields(arch.tree(arch.SHELL),pal,coll))
    return dict(summary="Sixteen stepped casings, transverse carrier, center cabinets and a narrow keel shoe.",
                variant=variant,cassettes=banks,assemblies=[o.name for o in parts])
