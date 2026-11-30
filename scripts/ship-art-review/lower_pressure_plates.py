"""Closed armor courses following the measurements of the existing pressure skins."""
import numpy as np
import bpy
from lower_hull_study import OUT, Part, arch, finish, strip
from paired_hull_mesh import artwork_uv


def course(part,body,stations,kind):
    rows=[]
    for x,cy,half,drop in stations:
        row=[]
        for u,d in ((-1,-2.5),(-1,.32),(-.92,.78),(-.84,1),(.80,1),(.91,.87),(1,.42),(1,-2.5)):
            y=cy+half*u
            hit=body.ray_cast((x,y,-300),(0,0,1))[0]
            if hit is None:
                raise ValueError(f"Armor lost pressure skin at {(x,y)}")
            row.append((x,y,hit.z-(drop*d if d>=0 else d)))
        rows.append(row)
    mats=("iron","gasket","alloy",kind,"iron","alloy","iron","iron")
    strip(part,rows,lambda i,j:mats[j],"iron")


def delta_belts(body,pal,coll):
    parts=[]
    for sign,side in ((1,"Port"),(-1,"Starboard")):
        part=Part(side+" ventral armor · swept outer belt")
        for i,(lo,hi) in enumerate(zip(np.linspace(-132,448,15)[:-1],np.linspace(-132,448,15)[1:])):
            rows=[]
            for x,f in ((lo+.7,.70),(lo+5,1),((lo+hi)/2,1),(hi-4,.95),(hi-.9,.78)):
                hits=[y for y in range(60,265,2) if body.ray_cast((x,sign*y,-300),(0,0,1))[0] is not None]
                width=hits[-1]
                cy=width*(.81+.028*np.cos((x-40)/220))
                rows.append((x,sign*cy,f*width*.078,4.7+3.0*f))
            course(part,body,rows,"ivory" if i%5!=2 else "slate")
        ob=finish(part,pal,coll,110)
        mat=bpy.data.materials["Delta · drawn ventral plate fields"]
        artwork_uv(ob,{pal["slate"].name},mat,lambda p:(844-p[0]*1.287,344+p[1]*1.28),
                   (1711,688),lambda p,n:n[2]<-.45)
        parts.append(ob)
    return parts


def glacier_plating(body,pal,coll,taper_at_bow):
    parts=[]
    mat=bpy.data.materials.new("Glacier · ventral access plate finish")
    bsdf=mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Metallic"].default_value=.43
    bsdf.inputs["Roughness"].default_value=.56
    tex=mat.node_tree.nodes.new("ShaderNodeTexImage")
    tex.image=bpy.data.images.load(str(OUT/"materials/glacier-keel-plates.png"))
    tex.image.pack()
    mat.node_tree.links.new(tex.outputs["Color"],bsdf.inputs["Base Color"])
    for sign,side in ((1,"Port"),(-1,"Starboard")):
        part=Part(side+" ventral pressure plates · keel service row")
        stations=(-528,-467,-387,-300,-210,-105,5,118,219,249) if taper_at_bow else (-528,-467,-387,-300,-210,-105,5,118,219,298,354)
        for i,(lo,hi) in enumerate(zip(stations,stations[1:])):
            # Port's original shell sweeps up into the passage at y=60 near
            # the stern. Keep plating on the solid belly before that turn.
            cy=np.interp((lo+hi)/2,(-525,-420,-200,180,350),(28,26,33,34,19))
            w=np.interp((lo+hi)/2,(-525,-420,-200,180,350),(16,17,24,27,16))
            rows=[]
            for x,f in ((lo+1,.65),(lo+7,1),((lo+hi)/2,1),(hi-8,.99),(hi-1,.78)):
                rows.append((x,sign*cy,w*f,(3.0 if i in (2,6) else 4.5)*f))
            course(part,body,rows,"blue")
            if i in (1,3,5,7):
                x=lo+(hi-lo)*.30
                course(part,body,[(x-6,sign*cy,w*.85,4),(x-3,sign*cy,w*1.03,6.1),
                                  (x+4,sign*cy,w*1.03,6.1),(x+7,sign*cy,w*.91,4)],"iron")
        ob=finish(part,pal,coll,98)
        # Atlas crop lies wholly inside the owned drawing's lower hull.
        artwork_uv(ob,{pal["blue"].name},mat,lambda p:(849.5-1.27*p[0]-360,301+1.27*p[1]-215),
                   (1180,173),lambda p,n:n[2]<-.52)
        parts.append(ob)
    return parts


def lower_armor_fields(body,pal,coll):
    """Staggered access bays and three transverse doubler plates on the solid belly."""
    from functools import lru_cache
    mat=bpy.data.materials.new("Glacier · lower pressure armor")
    shader=mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Metallic"].default_value=.37
    shader.inputs["Roughness"].default_value=.57
    node=mat.node_tree.nodes.new("ShaderNodeTexImage")
    node.image=bpy.data.images.load(str(OUT/"materials/glacier-belly-armor.png"))
    node.image.pack()
    mat.node_tree.links.new(node.outputs["Color"],shader.inputs["Base Color"])
    @lru_cache(maxsize=None)
    def width(x,sign):
        cap=np.interp(x,[-534,-410,-210,5,180,310,454,558],[119,150,158,159,147,113,75,33])
        last=0
        for y in np.arange(1,cap+1,2):
            hit=body.ray_cast((x,sign*y,-300),(0,0,1))[0]
            if hit is None or hit.z>-11:
                break
            if y>5 and hit.z-previous>4:
                break
            previous=hit.z
            last=y
        return max(0,last-4)
    def register(ob):
        artwork_uv(ob,{pal["blue"].name,pal["iron"].name},mat,
                   lambda p:(849.5-1.27*p[0],301+1.27*p[1]),(1706,633),lambda p,n:n[2]<-.59)
        return ob
    groups=[]
    for side,sign in (("Port",1),("Starboard",-1)):
        part=Part(side+" ventral armor · staggered access bays")
        # One thin plate field under the older service rails. Leave narrow
        # joints to reveal the underlying shell and stop at each pressure seam.
        for j,(inner,outer) in enumerate(((.005,.31),(.33,.59),(.61,.85),(.866,.995))):
            knots=np.linspace(-526+j%2*11,540-j*4,15+j%2)
            for i,(lo,hi) in enumerate(zip(knots,knots[1:])):
                rows=[]
                for x,f in ((lo+1,.80),(lo+7,1),((lo+hi)/2,1),(hi-7,1),(hi-1,.83)):
                    w=width(x,sign)
                    cy=(inner+outer)*w/2
                    half=(outer-inner)*w/2
                    if half<1.4:
                        break
                    rows.append((x,sign*cy,f*half,(1.9 if (i+j)%3 else 2.7)*f))
                if len(rows)==5:
                    course(part,body,rows,"blue")
        groups.append(register(finish(part,pal,coll,122)))
        ribs=Part(side+" ventral armor · three transverse stays")
        for cx in (-332,85,282):
            rows=[]
            for x,f in ((cx-8,.92),(cx-5,1),(cx+3,1),(cx+7,.96)):
                w=width(x,sign)
                rows.append((x,sign*w*.55,w*.405*f,4.6 if f==1 else 2.4))
            course(ribs,body,rows,"iron")
        groups.append(register(finish(ribs,pal,coll,95)))
    return groups
