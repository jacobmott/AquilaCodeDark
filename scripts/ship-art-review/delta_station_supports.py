"""Delta's tapered station bearings, continuous outer support courses and aft side frames."""
from math import cos, pi, sin, tau

import numpy as np

from lower_hull_study import Part, arch, box, finish, palette, rod, strip
from delta_foredeck_and_exhausts import DECK,HULL


RIM="Foredeck perimeter · continuous plating and stepped sills"
SIDE_STATIONS=np.array([-137,-63,52,148,257,352,418])
RIM_HEIGHT=np.array([141,132,109,92,78,65,54])


def upper(tree,x,y):
    point=tree.ray_cast((x,y,350),(0,0,-1))[0]
    return point.z if point is not None else None


def wall(tree,x,z,sign):
    for height in np.arange(z,z-60,-1.5):
        point=tree.ray_cast((x,450*sign,height),(0,-sign,0))[0]
        if point is not None:
            return point.y*sign,float(height)
    raise ValueError(f"No pressure wall at {(x,z,sign)}")


def bearing(side,number,structure,pal,coll,depth):
    sign=1 if side=="Port" else -1
    roof_name=f"{side} station {number}"
    roof=arch.obj(roof_name)
    xyz=arch.points(roof)
    cx,cy,_=(xyz.max(0)+xyz.min(0))/2
    radius=np.ptp(xyz[:,0])/2
    bottom=xyz[:,2].min()
    cup=Part(roof_name+" · flared bearing and brackets")
    # Each cup rises into the lower rim. Its foot follows the actual deck across
    # the disk and shifts toward the pressure hull on the overhanging stations.
    angles=np.arange(48)*tau/48
    top=bottom+3.2
    rings=[]
    for f,rad,shift,step in ((0,.58,.36,-2.4),(.10,.66,.33,-1),(.18,.67,.30,0),(.29,.54,.26,0),
                 (.57,.52,.18,0),(.72,.66,.11,0),(.80,.68,.08,0),(.84,.75,.05,0),(.91,.81,.02,0),(1,.80,0,0)):
        ring=[]
        for a in angles:
            bx=cx+radius*.58*cos(a)
            by=cy+radius*(.58*sin(a)-sign*.36)
            hits=[h for tree in structure[1:] if (h:=upper(tree,bx,by)) is not None]
            floor=min(top-7,max(hits) if hits else bottom-16*depth)
            ring.append((cx+radius*rad*cos(a),cy+radius*(rad*sin(a)-sign*shift),floor+(top-floor)*f+step))
        rings.append(ring)
    kinds=("iron","alloy","bronze","iron","slate","gasket","iron","alloy","ivory")
    strip(cup,rings,lambda i,j:kinds[i],"iron")
    if 2<=number<=5:
        # Two tapered bearing webs, separated by a through-space. Both run from
        # underneath the roof to a recessed foot inside the pressure body's side.
        for direction in (-1,1):
            cap_x=cx+direction*radius*.39
            cap_y=sign*cy+radius*.67
            low=bottom-(27+number*2)*depth
            foot_y,low=wall(structure[0],cap_x+direction*3,low,sign)
            foot_y-=3
            web=[]
            for t,w,lip in ((0,4.5,0),(.11,5.3,1),(.22,3.8,1),(.58,3.3,0),(.87,5.4,1),(1,6.3,0)):
                x=cap_x+direction*(1-t)*3
                y=foot_y+(cap_y-foot_y)*t
                z=low+(top-low)*t
                web.append([(x-w,sign*(y-4),z),(x-w,sign*(y+2),z),(x-w+1.4,sign*(y+4+lip),z),
                            (x+w-1.4,sign*(y+4+lip),z),(x+w,sign*(y+2),z),(x+w,sign*(y-4),z)])
            strip(cup,web,lambda i,j:"alloy" if i==1 and j in (1,2,3) else "slate" if j==2 else "iron","iron")
    ob=finish(cup,pal,coll,83)
    return dict(name=ob.name,roof=roof_name,center=[round(float(v),3) for v in (cx,cy,bottom)])


def gallery(side,trees,pal,coll,depth):
    sign=1 if side=="Port" else -1
    hull,deck,rim=trees
    part=Part(side+" outer deck · stepped gallery and sills")
    lights=Part(side+" outer deck · recessed lamps and mullions")
    def section(x):
        approx=np.interp(x,SIDE_STATIONS,RIM_HEIGHT)
        rim_hits=[(r,h) for r in np.arange(100,249,1.5)
                  if (h:=upper(rim,x,sign*r)) is not None]
        if not rim_hits:
            raise ValueError(f"Missing {side} perimeter at {x}")
        r,h=rim_hits[-2]
        cap=min(approx+2,h)-1.6
        fade=np.clip(min((x+136)/50,(385-x)/53),.12,1)
        dz=(23+12*fade)*depth
        foot=cap-dz
        inner,foot=wall(hull,x,foot,sign)
        outer=max(r-.2,inner+4)
        return cap,foot,inner,outer
    def border(x):
        cap,foot,inner,outer=section(x)
        y=lambda v: sign*v
        # Deep backing, rolled weather lip, recessed window face, and an inward bevel.
        return [(x,y(inner-10),foot-3),(x,y(inner-7),cap+3),(x,y(outer-6),cap+3),
                (x,y(outer+.4),cap-.2),(x,y(outer+.4),cap-2.9),(x,y(outer-1.3),cap-4.1),
                (x,y(outer-2.5),cap-5.3),(x,y(outer-3.6),cap-9.3),(x,y(outer-2.2),cap-10.3),
                (x,y(outer-2.2),cap-12),(x,y(outer-4),cap-14),(x,y(inner+3.2),foot+4),
                (x,y(inner+.3),foot+.2),(x,y(inner-5),foot-2)]
    bays=np.linspace(-132,380,23)
    materials=("iron","iron","ivory","alloy","gasket","slate","glass","gasket","bronze","slate","ivory","iron","gasket","iron")
    for i,(lo,hi) in enumerate(zip(bays,bays[1:])):
        xs=np.linspace(lo+.22,hi-.22,5)
        strip(part,[border(x) for x in xs],lambda n,j:materials[j],"iron")
        for n in range(2,12):
            x=lo+(hi-lo)*n/13
            cap,foot,inner,outer=section(x)
            if n in (5,10):
                box(lights,(x,sign*(outer-2.7),cap-7.35),(.62,1.3,4.6),"alloy")
            else:
                box(lights,(x,sign*(outer-2.55),cap-7.0),(.82,.82,1.32),
                    "amber" if (n+i)%4==0 else "dim")
        # Broad armor panels finish on the sloped underside. Small gaps expose the darker frame.
        if 1<i<len(bays)-3 and i%3!=1:
            rows=[]
            for x in np.linspace(lo+1.5,hi-1.4,4):
                cap,foot,inner,outer=section(x)
                ya,za=outer-3.5,cap-14.7
                yb,zb=inner+3.2,foot+4
                rows.append([(x,sign*(ya-.6),za+.3),(x,sign*(ya+.6),za-.6),
                             (x,sign*(yb+1.2),zb+.8),(x,sign*(yb-.6),zb+.6)])
            strip(part,rows,lambda n,j:("iron","slate" if i%4==0 else "ivory","alloy","iron")[j],"iron")
    skin=finish(part,pal,coll,97)
    trim=finish(lights,pal,coll,60)
    return [skin.name,trim.name]


def after_frame(side,pal,coll,variant):
    sign=1 if side=="Port" else -1
    across=1.0 if sign==1 else .91
    # Outside trace from the upper pair to the lower foot. Width follows the
    # actual four-case plan, while tier heights come from the fixed port drawing.
    nodes=np.array([(82,172),(103,161),(126,146),(147,127),(167,103),(181,79),(188,57),(191,34),
                    (190,13),(184,-6),(169,-20),(151,-28),(132,-31)],dtype=float)
    nodes[:,0]=nodes[:,0]*across
    path=np.r_[0,np.cumsum(np.linalg.norm(np.diff(nodes,axis=0),axis=1))]
    samples=np.arange(0,path[-1],2.2).tolist()+[path[-1]]
    spine=Part(side+" drive frame · swept stern arch and feet")
    web=Part(side+" drive frame · horizontal galleries")
    def frame(j):
        a,z=[np.interp(j,path,nodes[:,k]) for k in (0,1)]
        j0,j1=np.clip([j-.9,j+.9],0,path[-1])
        dz=np.interp(j1,path,nodes[:,1])-np.interp(j0,path,nodes[:,1])
        da=np.interp(j1,path,nodes[:,0])-np.interp(j0,path,nodes[:,0])
        norm=np.hypot(dz,da)
        n=np.array([-dz/norm,da/norm])
        # Aft face stands in front of the twin-feed convergence. Machined feet lap back onto both courses.
        x=-560-(18 if variant!="shallow" else 0)-14*(1-a/(192*across))
        w=np.interp(j/path[-1],[0,.18,.53,.76,1],[4,6.0,9.5,12,7])
        def pt(u,ax):
            y,h=np.array([a,z])+u*n
            return (x+ax,sign*y,h)
        return pt,w
    rings=[]
    for j in samples:
        pt,w=frame(j)
        rings.append([pt(-w,-3),pt(-w,-8),pt(-w+2,-11),pt(-w+4,-11.8),pt(w-3,-11.8),
                      pt(w-1,-10),pt(w,-7),pt(w,8),pt(w-2,17),pt(-w,21)])
    trim=("iron","slate","alloy","slate","gasket","alloy","ivory","slate","iron","iron")
    strip(spine,rings,lambda i,j:trim[j],"iron")
    for lo in np.arange(8,path[-1]-11,16):
        hi=min(path[-1]-2,lo+15.2)
        armor=[]
        for j in np.linspace(lo,hi,6):
            pt,w=frame(j)
            armor.append([pt(-w+3,-10.9),pt(-w+3,-12.5),pt(-w+4,-13.1),
                          pt(w-3.1,-13.1),pt(w-2,-12.3),pt(w-2,-10.9)])
        strip(spine,armor,lambda i,j:("iron","alloy","ivory" if .40<lo/path[-1]<.79 else "slate","alloy","iron","iron")[j],"iron")
    for tier,z,stop in ((1,154,128),(2,92,170),(3,25,189),(4,-10,177)):
        rings=[]
        start=83 if tier<4 else 67
        for u in np.linspace(start,stop,20):
            # Sit forward of the circular barrel, aft of the sloping casting.
            x=-605+(u-start)*.30
            y=sign*u*across
            rings.append([(x+18,y,z+7),(x-1,y,z+7),(x-4,y,z+5),(x-4,y,z+2.9),(x-1.7,y,z+1.4),
                          (x-1.7,y,z-3.0),(x-4,y,z-4.6),(x-4,y,z-6.3),(x+1,y,z-9),(x+19,y,z-9)])
        strip(web,rings,lambda i,j:("iron","slate","alloy","gasket","glass","gasket","alloy","iron","iron","iron")[j],"iron")
        for n,u in enumerate(np.arange(start+4,stop-2,4.5)):
            x=-605+(u-start)*.30
            for dz in (-1.6,.5):
                box(web,(x-2,sign*u*across,z+dz),(.95,1.2,1.0),"amber" if n%3==0 else "dim")
    return [finish(spine,pal,coll,106).name,finish(web,pal,coll,82).name]


def deck_windows():
    import bpy
    from lower_hull_study import OUT
    mat=bpy.data.materials.new("Delta · outboard cabin windows")
    shader=mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Metallic"].default_value=.39
    shader.inputs["Roughness"].default_value=.50
    shader.inputs["Emission Strength"].default_value=1.05
    for name,slot in (("delta-deck-windows.png","Base Color"),("delta-deck-window-light.png","Emission Color")):
        node=mat.node_tree.nodes.new("ShaderNodeTexImage")
        node.image=bpy.data.images.load(str(OUT/"materials"/name))
        node.image.pack()
        node.extension="EXTEND"
        mat.node_tree.links.new(node.outputs["Color"],shader.inputs[slot])
    return mat


def stepped_subdecks(side,trees,pal,coll,window_material):
    """Carry the outboard middle stations down onto broad, tiered side plating."""
    sign=1 if side=="Port" else -1
    body,_,rim=trees
    plates=Part(side+" station subdeck · three stepped armor courses")
    louvres=Part(side+" station subdeck · recessed light strips")
    bays=np.linspace(-115,202,12)
    for tier,(z0,z1,span) in enumerate(((89,58,1.),(58,28,.86),(28,-7,.52))):
        for i,(lo,hi) in enumerate(zip(bays,bays[1:])):
            rings=[]
            def section(x):
                t=(x+115)/317
                fade=max(0,sin(pi*t))**.69
                taper=np.interp(x,[-115,-65,55,145,202],[.91,1,1,.98,.91])
                top=z0+np.interp(x,[-115,202],[9,-14])
                bot=z1+np.interp(x,[-115,202],[9,-14])
                shell,_=wall(body,x,(top+bot)/2,sign)
                # Upper bounds come from the existing overhead rim, independently
                # of the rear drawing. Only its shelf overhang sets the spread.
                outer=max(y for y in np.arange(140,251,1.5) if upper(rim,x,sign*y) is not None)
                edge=shell+max(outer-shell,1)*fade*span*taper
                return top,bot,shell,edge
            for x in np.linspace(lo+.35,hi-.35,5):
                top,bot,shell,edge=section(x)
                points=[(shell-8,top+3),(edge-3,top+3),(edge+.25,top+.6),(edge,top-1.6),
                        (edge-2.2,top-3.4),(edge-2.4,top-7.1),(edge,top-8.4),(edge-.4,top-11.4),
                        (edge-2.6,top-13.4),(edge-3.5,(top+bot)*.5-2),(edge-6.1,bot+2),
                        (edge-9.5,bot-.4),(shell-10,bot-3)]
                rings.append([(x,sign*y,z) for y,z in points])
            mats=("slate","ivory","alloy","gasket","glass","bronze","ivory","alloy","slate",
                  "ivory" if (i+tier)%4 else "slate","alloy","iron","iron")
            strip(plates,rings,lambda n,j:mats[j],"iron")
            for k in range(2,10):
                x=lo+(hi-lo)*k/11
                top,_,_,edge=section(x)
                if k%4:
                    box(louvres,(x,sign*(edge-2.18),top-5.4),(.94,.68,.95),"amber" if (k+i)%4==0 else "dim")
                else:
                    box(louvres,(x,sign*(edge-2.15),top-5.15),(.79,1.3,3.75),"iron")
    skin=finish(plates,pal,coll,110)
    if window_material:
        from paired_hull_mesh import artwork_uv
        def register(p):
            top=89+np.interp(p[0],[-115,202],[9,-14])
            return (347*(202-p[0])/317,(top-p[2])*49/96)
        artwork_uv(skin,{pal[k].name for k in ("ivory","slate","glass","gasket")},window_material,register,
                   (348,50),lambda p,n:sign*n[1]>.68)
    return [skin.name,finish(louvres,pal,coll,75).name]


def build(variant):
    if variant not in ("shallow","deep","plated","terraced","windowed"):
        raise ValueError(variant)
    pal=palette("delta-tree")
    coll=arch.obj(HULL).users_collection[0]
    trees=[arch.tree(n) for n in (HULL,DECK,RIM)]
    depth=.63 if variant=="shallow" else 1.
    stations=[]
    parts=[]
    windows=deck_windows() if variant=="windowed" else None
    for side in ("Port","Starboard"):
        stations.extend(bearing(side,n,trees,pal,coll,depth) for n in range(1,7))
        parts.extend(gallery(side,trees,pal,coll,depth))
        parts.extend(after_frame(side,pal,coll,variant))
        if variant in ("terraced","windowed"):
            parts.extend(stepped_subdecks(side,trees,pal,coll,windows))
    if variant in ("plated","terraced","windowed"):
        from lower_pressure_plates import delta_belts
        parts.extend(o.name for o in delta_belts(trees[0],pal,coll))
    return dict(summary="Twelve roof bearings, two stepped outer galleries and paired stern frames.",
                variant=variant,bearings=stations,assemblies=parts)
