"""Working terminal hardware. Boxed drive sleeves on Delta, a perforated transom and swept cowl on Glacier."""
from collections import Counter
from math import cos, pi, sin, tau

import bpy
import numpy as np
from mathutils import Vector
from mathutils.geometry import delaunay_2d_cdt

from stern_outlet_study import OUT, Part, arch, box, finish, glacier, low, rod, strip
from paired_hull_mesh import artwork_uv


def materials(ship):
    pal=low.palette(ship)
    title="Delta" if ship=="delta-tree" else "Glacier"
    plate=bpy.data.materials.new(title+" · service panel metal")
    shader=plate.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value=.51
    shader.inputs["Metallic"].default_value=.46
    node=plate.node_tree.nodes.new("ShaderNodeTexImage")
    node.image=bpy.data.images.load(str(OUT/(ship+"-service-metal.png")))
    node.image.pack()
    plate.node_tree.links.new(node.outputs["Color"],shader.inputs["Base Color"])
    pal["plate"]=plate
    for k,color,power in (("hot",(.99,.71,.37),2.25),("gold",(.98,.49,.14),1.35)):
        mat=bpy.data.materials.new(title+" · "+k+" terminal light")
        shader=mat.node_tree.nodes.get("Principled BSDF")
        shader.inputs["Base Color"].default_value=(*color,1)
        shader.inputs["Emission Color"].default_value=(*color,1)
        shader.inputs["Emission Strength"].default_value=power
        shader.inputs["Metallic"].default_value=.3
        shader.inputs["Roughness"].default_value=.41
        pal[k]=mat
    if ship=="delta-tree":
        face=bpy.data.materials.new("Delta · painted hot terminal light")
        bsdf=face.node_tree.nodes.get("Principled BSDF")
        bsdf.inputs["Metallic"].default_value=.44
        bsdf.inputs["Roughness"].default_value=.46
        bsdf.inputs["Emission Strength"].default_value=1.15
        for slot,file in (("Base Color","delta-core-metal.png"),("Emission Color","delta-core-light.png")):
            tex=face.node_tree.nodes.new("ShaderNodeTexImage")
            tex.image=bpy.data.images.load(str(OUT/file))
            tex.image.pack()
            tex.extension="EXTEND"
            face.node_tree.links.new(tex.outputs["Color"],bsdf.inputs[slot])
        pal["face"]=face
    return pal


def delta_sleeve(side,tier,center,pal,coll):
    prefix=f"{side} exhaust {tier}"
    _,cy,cz=center
    sign=1 if side=="Port" else -1
    part=Part(prefix+" · octagonal jacket")
    def section(a):
        c,s=cos(a),sin(a)
        width=(52+5.5*tier) if c*sign>0 else 41
        h=36.4
        limit=min(width/max(abs(c),1e-9),h/max(abs(s),1e-9),(width+h-12)/(abs(c)+abs(s)))
        return c,s,limit
    def pt(a,x,f):
        c,s,lim=section(a)
        radius=31.2+(lim-31.2)*f
        return (x,cy+radius*c,cz+radius*s)
    # Each piece has a complete radial return to the barrel. Rear of each
    # jacket enters the broad, existing twin-feed casting.
    for i in range(16):
        lo,hi=tau*i/16+.005,tau*(i+1)/16-.005
        rings=[]
        for a in np.linspace(lo,hi,9):
            rings.append([pt(a,-593,-.08),pt(a,-628,-.08),pt(a,-630,.075),pt(a,-630,.14),
                          pt(a,-628,.21),pt(a,-625,.30),pt(a,-625,.39),pt(a,-622,.41),
                          pt(a,-623,.74),pt(a,-621,.90),pt(a,-617,1),pt(a,-592,1),
                          pt(a,-581,.81),pt(a,-580,.10)])
        m=("iron","alloy","slate","alloy","iron","ivory","gasket","plate","ivory","alloy","slate","plate","iron","iron")
        strip(part,rings,lambda n,j:m[j],"iron")
        if section((lo+hi)/2)[2]>40:
            for a in (lo+.035,hi-.035):
                p=np.array(pt(a,-623.6,.60))
                rod(part,p+(.2,0,0),p+(-.95,0,0),.52,"alloy",8)
    jacket=finish(part,pal,coll,46)
    lamp=Part(prefix+" · radial emitter slots")
    core=arch.obj(prefix+" · recessed amber core")
    view=low.stern_view("delta-tree")
    rate=view.width/(view.right-view.left)
    artwork_uv(core,{m.name for m in core.data.materials if m},pal["face"],
               lambda p:(49-rate*(p[1]-cy),49-rate*(p[2]-cz)),(98,98),lambda p,n:n[0]<-.26)
    surfaces=[arch.tree(core.name),arch.tree(prefix+" · circular rim and recessed vanes")]
    def surface(r,a):
        y,z=cy+r*cos(a),cz+r*sin(a)
        xs=[p.x for tree in surfaces if (p:=tree.ray_cast((-900,y,z),(1,0,0))[0]) is not None]
        return min(xs),y,z
    for i in range(36):
        a=tau*i/36
        for r0,r1,half in ((9.3,13.7,.016),(16.1,19.4,.014)):
            rows=[]
            for r,w in ((r0,half*.55),(r0+.65,half),(r1-.6,half*1.18),(r1,half*.78)):
                l=surface(r,a-w)
                h=surface(r,a+w)
                rows.append([(l[0]+1.15,*l[1:]),(l[0]-.85,*l[1:]),(h[0]-.85,*h[1:]),(h[0]+1.15,*h[1:])])
            strip(lamp,rows,lambda n,j:"gold" if j==1 and i%3!=1 and r0<10 else "dim" if j==1 else "bronze","bronze")
    return [jacket.name,finish(lamp,pal,coll,50).name]


def delta_spine(centers,pal,coll):
    part=Part("Exhaust bank · transverse service cabinets")
    cy=(centers["Port2"][1]+centers["Starboard2"][1])/2
    for tier in (1,2,3):
        z=centers["Port"+str(tier)][2]
        for dz,h,hw in ((0,19,25),(-31,6.3,17.5),(28,5.5,18.5)):
            rows=[]
            for x,w,height in ((-633,.88,.79),(-631,1,1),(-627,1.03,1),(-622,.97,.94),(-600,1.07,1),(-574,1.17,.76)):
                cut=3.1
                y,hz=hw*w,h*height
                rows.append([(x,cy+a,z+dz+b) for a,b in ((-y+cut,-hz),(-y,-hz+cut),(-y,hz-cut),(-y+cut,hz),
                                                            (y-cut,hz),(y,hz-cut),(y,-hz+cut),(y-cut,-hz))])
            strip(part,rows,lambda n,j:"gasket" if n==2 else "iron" if j%2 else "plate","plate")
            if dz==0:
                for zz in (-11,0,11):
                    box(part,(-633.1,cy,z+zz),(2.3,38,4.2),"iron")
                    for n in range(9):
                        box(part,(-634.4,cy+(n-4)*3.45,z+zz),(.78,1.72,1.28),"gold" if (n+tier)%4==0 else "dim")
    return finish(part,pal,coll,41).name


def delta_trunks(side,centers,pal,coll):
    sign=1 if side=="Port" else -1
    part=Part(side+" terminal bank · outer crossfeed trunks")
    for tier,limit in ((2,166),(3,185)):
        _,cy,z=centers[side+str(tier)]
        start=abs(cy)+44
        stop=limit*(1.0 if side=="Port" else .92)
        for i,(f0,f1) in enumerate(((0,.32),(.34,.65),(.67,1))):
            rows=[]
            def station(t):
                u=start+(stop-start)*t
                x=-610+14*t
                h=12+3*sin(pi*t)
                return u,x,h
            for t,w in ((f0,.94),(f0+.028,1),(f1-.028,1),(f1,.94)):
                u,x,h=station(t)
                h*=w
                rows.append([(x+39,sign*u,z+h),(x+4,sign*u,z+h),(x,sign*u,z+h-2.8),
                             (x-1,sign*u,z+h-4.2),(x+2,sign*u,z+h-5.1),(x+2,sign*u,z-h+6),
                             (x-1,sign*u,z-h+4.2),(x,sign*u,z-h+2),(x+6,sign*u,z-h),(x+38,sign*u,z-h)])
            mats=("iron","slate","alloy","gasket","plate","gasket","alloy","slate","iron","iron")
            strip(part,rows,lambda n,j:mats[j],"iron")
            for t in np.linspace(f0+.055,f1-.06,4):
                u,x,h=station(t)
                box(part,(x+1.6,sign*u,z+1.4),(1.4,1.3,1.0),"dim" if i%2 else "gold")
    return finish(part,pal,coll,48).name


def glacier_circles(centers):
    holes={}
    for k,p in centers.items():
        ob=arch.obj("Aft housing "+k)
        _,_,face=glacier.part_masks(ob)
        shape=arch.points(ob)[face]
        ry,rz=np.ptp(shape[:,1:],axis=0)/2
        holes[k]=(p[1],p[2],ry,rz)
    return holes


def wall_x(y,z):
    return -618+max(abs(y)-74,0)*.29+max(z-92,0)*.105+max(-z,0)*.16+.00021*y*y


def bank_outline(y,z):
    top=np.interp(y,(-152,-145,-125,-94,-60,0,60,94,125,145,152),(68,88,114,132,143,151,143,132,114,88,68))
    bottom=np.interp(abs(y),(0,70,96,120,145,152),(-42,-41,-32,-17,13,40))
    return abs(y)<=152 and bottom<=z<=top


def in_opening(y,z,holes,grow=0):
    return any(((y-cy)/(ry+grow))**2+((z-cz)/(rz+grow))**2<=1 for cy,cz,ry,rz in holes.values())


def glacier_wall(holes,pal,coll):
    part=Part("Rear pressure wall · seven barrel apertures")
    vertices=[]
    edges=[]
    def outline(points):
        base=len(vertices)
        vertices.extend(points)
        edges.extend((base+i,base+(i+1)%len(points)) for i in range(len(points)))
    upper=[(-152,68),(-145,88),(-125,114),(-94,132),(-60,143),(0,151),(60,143),(94,132),(125,114),(145,88),(152,68)]
    lower=[(152,40),(145,13),(120,-17),(96,-32),(70,-41),(0,-42),(-70,-41),(-96,-32),(-120,-17),(-145,13),(-152,40)]
    outline(upper+lower)
    for cy,cz,ry,rz in holes.values():
        outline([(cy+(ry+.4)*cos(a),cz+(rz+.4)*sin(a)) for a in np.arange(96)*tau/96])
    for y in range(-143,148,9):
        for z in range(-36,149,9):
            if bank_outline(y,z) and not in_opening(y,z,holes,1.8):
                vertices.append((y,z))
    pts,_,faces,*_=delaunay_2d_cdt([Vector(p) for p in vertices],edges,[],0,.00001)
    coords=np.array([tuple(p) for p in pts])
    front=part.points([(wall_x(y,z),y,z) for y,z in coords])
    back=part.points([(wall_x(y,z)+64,y,z) for y,z in coords])
    boundary=Counter()
    for face in faces:
        y,z=coords[face].mean(0)
        if not bank_outline(y,z) or in_opening(y,z,holes,.4):
            continue
        part.face([front[i] for i in face],"plate")
        part.face([back[i] for i in reversed(face)],"iron")
        for j,i in enumerate(face):
            boundary[tuple(sorted((i,face[(j+1)%len(face)])))]+=1
    for (i,j),count in boundary.items():
        if count==1:
            part.face((front[i],front[j],back[j],back[i]),"iron")
    frame=finish(part,pal,coll,39)
    covers=Part("Rear pressure wall · service hatches and lights")
    for row,z in enumerate((-27,-15,-3,14,29,45,60,75,89,103,120,134)):
        y=-139+row%3*3
        for col in range(28):
            w=(9.5,14.5,7.1,10.9,17.0)[(col+2*row)%5]
            y+=w
            if y>145:
                break
            h=(9,12,10.3,6.8)[(row+col)%4]
            if not all(bank_outline(y+a,z+b) and not in_opening(y+a,z+b,holes,1.4) for a in (-w/2,w/2) for b in (-h/2,h/2)):
                continue
            x=wall_x(y,z)
            reach=(2.3,4.6,3.2)[(row+col)%3]
            box(covers,(x+1-reach/2,y,z),(reach+2,w-1,h),"iron" if (row+col)%4==0 else "plate")
            if (col+row)%3:
                box(covers,(x-reach,y,z-h*.24),(1.4,w*.75,1.45),"iron")
                for k in (-1,1):
                    box(covers,(x-reach-.72,y+w*.21*k,z-h*.24),(.5,.9,.63),"dim" if row%3 else "gold")
    for z,h in ((-18,24),(100,14),(119,20)):
        box(covers,(-621.3,0,z),(10,10.8,h),"plate")
        for side in (-1,1):
            box(covers,(-624.4,side*6,z),(4,2.3,h+2.3),"alloy")
    return [frame.name,finish(covers,pal,coll,43).name]


def glacier_cowl(side,pal,coll):
    sign=1 if side=="Port" else -1
    part=Part(side+" stern cowl · overlapping silver plates")
    # Shield follows the horizon of the equipment wall. The forward lip folds
    # back over the actual rounded deck and stays seated through its full length.
    profile=np.array([(0,146,-604),(30,145,-610),(62,140,-615),(92,130,-611),
                      (111,117,-604),(130,107,-596),(143,92,-578),(150,73,-564),
                      (151,55,-555),(149,32,-549),(137,11,-550)],dtype=float)
    axis=np.r_[0,np.cumsum(np.linalg.norm(np.diff(profile[:,:2],axis=0),axis=1))]
    def at(t):
        a,z,x=[np.interp(t,axis,profile[:,j]) for j in (0,1,2)]
        lo,hi=np.clip([t-.4,t+.4],0,axis[-1])
        tangent=np.array([(np.interp(hi,axis,profile[:,j])-np.interp(lo,axis,profile[:,j])) for j in (0,1)])
        tangent/=np.linalg.norm(tangent)
        n=np.array([-tangent[1],tangent[0]])
        def p(depth,normal):
            v,h=np.array([a,z])+n*normal
            return (x+depth,sign*v,h)
        return p
    for i,(lo,hi) in enumerate(zip(np.linspace(0,axis[-1],15)[:-1],np.linspace(0,axis[-1],15)[1:])):
        rows=[]
        for t in np.linspace(lo+.28,hi-.28,6):
            p=at(t)
            rows.append([p(-4,-6),p(-5,-2),p(-4,0),p(1,1.4),p(8,1.4),p(9,.1),p(12,.6),
                         p(30,6.5),p(59,9.5),p(82,9.0),p(87,7),p(86,1),p(54,-5),p(22,-10),p(0,-10)])
        mats=("iron","alloy","silver","silver","gasket","blue","silver","silver","blue","alloy","iron","iron","blue","iron","iron")
        strip(part,rows,lambda j,k:mats[k] if not (i%4==2 and k==7) else "plate","blue")
        if 4<=i<=12:
            apron=[]
            for t,tip in ((lo+.45,0),(lo+2.0,1),((lo+hi)/2,1),(hi-1.8,1),(hi-.45,0)):
                p=at(t)
                depth=11+6*sin(pi*i/14)+tip*3
                apron.append([p(29,-2),p(13,1),p(5,.7),p(1,-1.0),p(-5,-depth*.66),
                              p(-5.8,-depth+2),p(-4.5,-depth),p(0,-depth),p(16,-depth+5)])
            strip(part,apron,lambda n,k:("iron","alloy","silver","silver","silver" if i%3 else "plate","alloy","gasket","blue","iron")[k],"blue")
        p=at((lo+hi)/2)
        rod(part,p(-3,-4.4),p(-5.6,-4.4),.83,"alloy",8)
    return finish(part,pal,coll,96).name


def glacier_collars(holes,centers,pal,coll):
    parts=[]
    scale=low.stern_view("glacier-tongue")
    rate=scale.width/(scale.right-scale.left)
    for k,(cy,cz,ry,rz) in holes.items():
        # Existing terminals keep their full face and relief. The independent
        # steel mounting collars extend out to the circular perimeter in the drawing.
        reach=glacier.stern.GUIDES[k][2]/rate
        rim=Part("Aft housing "+k+" · segmented seat collar")
        front=centers[k][0]+4.6
        def at(a,f,x):
            hy=ry*.974+(reach-ry*.974)*f
            hz=rz*.974+(reach-rz*.974)*f
            return (front+x,cy+hy*cos(a),cz+hz*sin(a))
        for i in range(16):
            lo,hi=tau*i/16+.003,tau*(i+1)/16-.003
            rows=[]
            for a in np.linspace(lo,hi,9):
                rows.append([at(a,0,41),at(a,0,1),at(a,.085,-.7),at(a,.18,-1.1),at(a,.25,.5),
                             at(a,.32,.45),at(a,.40,-1),at(a,.76,-1.7),at(a,.84,-.9),
                             at(a,.89,-1.3),at(a,1,.6),at(a,1.015,15),at(a,.95,44)])
            mats=("iron","alloy","silver","gasket","iron","alloy","plate","iron","silver","alloy","blue","iron","iron")
            strip(rim,rows,lambda n,j:mats[j],"iron")
            a=(lo+hi)/2
            rod(rim,at(a,.64,-1.4),at(a,.64,-2.5),.64,"alloy",8)
            if i%4==1:
                clasp=[]
                for aa in (a-.032,a-.023,a+.023,a+.032):
                    clasp.append([at(aa,.18,.3),at(aa,.20,-1.8),at(aa,.83,-2.5),at(aa,.95,-.9),at(aa,.89,1.6)])
                strip(rim,clasp,"alloy","iron")
        parts.append(finish(rim,pal,coll,46).name)
    return parts


def build(ship,centers):
    pal=materials(ship)
    if ship=="delta-tree":
        coll=arch.obj("Shallow fan pressure hull").users_collection[0]
        parts=[delta_spine(centers,pal,coll)]
        for side in ("Port","Starboard"):
            for t in (1,2,3):
                parts.extend(delta_sleeve(side,t,centers[side+str(t)],pal,coll))
            parts.append(delta_trunks(side,centers,pal,coll))
        return parts
    coll=arch.obj(arch.SHELL).users_collection[0]
    holes=glacier_circles(centers)
    parts=glacier_wall(holes,pal,coll)
    parts.extend(glacier_cowl(side,pal,coll) for side in ("Port","Starboard"))
    parts.extend(glacier_collars(holes,centers,pal,coll))
    return parts
