"""Swept observation decks, equipment chine and ribbed outlet castings on Glacier 256."""
from math import cos, pi, sin, tau
import random

import bpy
import numpy as np
from mathutils import Vector

from paired_hull_mesh import Part, arch, artwork_uv, box, finish, material, palette, profile, resurface, strip, upper


# Half widths in metres. The tips, shoulders and waist follow the independent top drawing.
FORE = [(204,2),(232,24),(278,44),(326,57),(375,54),(431,45),(470,32),(499,16),(515,2)]
SURVEY = [(-232,5),(-203,52),(-160,71),(-123,76),(-84,78),(-42,72),(6,63),
          (43,58),(78,50),(111,45),(140,38),(160,20),(169,3)]


def observation_deck(label, stations, trees, pal, coll, is_fore):
    shell = Part(label + " · pressure belt and overhanging roof")
    lights = Part(label + " · divided cabin windows")
    lower, upper_x = stations[0][0], stations[-1][0]
    center_y = 0 if is_fore else -3
    def section(x):
        width = profile(stations,x)
        fade = min(1,width/28)
        width = max(width,.9)
        left = upper(trees,x,center_y-width)
        right = upper(trees,x,center_y+width)
        middle = max(upper(trees,x,center_y), (left+right)*.5+2)
        height = (5.5 if is_fore else 6.6)*fade + 2.4
        def point(w,h):
            base = middle + (left-middle if w<0 else right-middle)*abs(w)
            return (x,center_y+width*w,base+h*(min(1,width/19) if h>0 else 1))
        return width,height,point
    steps = np.linspace(lower,upper_x,round((upper_x-lower)/4)+1)
    rings = []
    # Both cabin rows sit beneath a genuinely projecting edge; top inlay follows the roof sweep.
    for x in steps:
        w,h,p=section(x)
        lip=min(2.5/w,.14)
        rings.append([p(-.92,-4),p(-1,.8),p(-1,2.5),p(-.963,3.4),p(-.963,h),
                      p(-1-lip,h+1.1),p(-1-lip,h+2.7),p(-.92,h+3.3),p(-.68,h+4.7),
                      p(-.44,h+5.7),p(0,h+6.5),p(.44,h+5.7),p(.68,h+4.7),p(.92,h+3.3),
                      p(1+lip,h+2.7),p(1+lip,h+1.1),p(.963,h),p(.963,3.4),p(1,2.5),
                      p(1,.8),p(.92,-4)])
    roof = "blue" if is_fore else "silver"
    bands = ["blue","alloy","gasket","glass","gasket","alloy","silver","silver","silver",
             roof,roof,"silver","silver","silver","alloy","gasket","glass","gasket","alloy","blue","iron"]
    strip(shell,rings,lambda i,j:bands[j],"iron")
    rng=random.Random(17 if is_fore else 91)
    for s in (-1,1):
        for i,x in enumerate(np.arange(lower+8,upper_x-8,5.25)):
            w,h,_=section(x)
            if w<13:
                continue
            # Window modules vary in width and luminance within one common dark pressure belt.
            pane= "glass" if i%13 in (0,1,3,8,11) else rng.choice(("dim","dim","dim","amber"))
            ends=[]
            for u in (x,x+(3.25 if i%4 else 2.65)):
                _,ht,p=section(u)
                ends.append([p(s*.957,4.1),p(s*.971,4.1),p(s*.971,ht-.95),p(s*.957,ht-.95)])
            strip(lights,ends,pane,"gasket")
            if i%5==1:
                ribs=[]
                for u in (x-.9,x-.05):
                    _,ht,p=section(u)
                    ribs.append([p(s*.958,2.3),p(s*.993,2.3),p(s*.993,ht+.5),p(s*.958,ht+.5)])
                strip(lights,ribs,"iron","iron")
    return [finish(shell,pal,coll,155),finish(lights,pal,coll)]


def instrument_bases(tree,pal,coll):
    """Two low concentric steps and eight hold-down lugs on each survey dome."""
    part=Part("Survey gallery · instrument seats and hold-downs")
    for n,r in ((1,44),(2,13),(3,19)):
        name="Tiled survey dome "+str(n)
        xyz=arch.points(arch.obj(name))
        dome=arch.tree(name)
        cx,cy=(xyz[:,:2].min(0)+xyz[:,:2].max(0))/2
        def at(a,frac,h):
            x,y=cx+r*frac*cos(a),cy+r*frac*sin(a)
            return (x,y,upper([tree],x,y,140)+h)
        rings=[[at(a,frac,h) for a in np.arange(80)*tau/80] for frac,h in
               ((1.17,-2),(1.17,1),(1.14,2.1),(1.09,2.1),(1.09,3.3),(.98,3.3),(.91,.4))]
        inner=[]
        for a in np.arange(80)*tau/80:
            z=upper([tree],cx+.7*r*cos(a),cy+.7*r*sin(a),140)+1.2
            normal=Vector((cos(a),sin(a),0))
            bearing=None
            for dz in sorted(np.arange(-21,21.1,.75),key=abs):
                bearing=dome.ray_cast(Vector((cx,cy,z+dz))+normal*(r+24),-normal)[0]
                if bearing is not None:
                    break
            if bearing is None:
                raise ValueError(f"Missing dome wall at the gallery collar: {name}")
            inner.append(bearing-normal*1.3)
        rings.append(inner)
        strip(part,rings,lambda i,j:("iron","alloy","iron","blue","alloy","iron","iron")[i])
        for k in range(8):
            angle=k*tau/8
            strip(part,[[at(angle+da,frac,h) for frac,h in ((1.07,.9),(1.07,3.9),(1.23,2.6),(1.23,-.7))]
                        for da in (-.025,.025)],"iron","alloy")
    finish(part,pal,coll,95)


def equipment_chine(tree,pal,coll):
    part=Part("Lower forebody · twin equipment galleries")
    for side in (-1,1):
        def face(x):
            hit=tree.ray_cast((x,0,-350),(0,0,1))[0]
            if hit is None:
                raise ValueError("Missing keel under equipment row")
            z=hit.z+18
            p=tree.ray_cast((x,side*390,z),(0,-side,0))[0]
            return p,z
        def row(x):
            p,z=face(x)
            strength=max(.12,min(1,(x-267)/28,(591-x)/31))
            def vertex(d,h):
                return (x,p.y+side*d*strength,z+h*strength)
            return [vertex(-13,-11),vertex(2,-12),vertex(5,-9),vertex(6,-6),vertex(1,-5),
                    vertex(1,2),vertex(6,3),vertex(6,6),vertex(2,8),vertex(-13,8)]
        kinds=["gasket","blue","alloy","iron","glass","gasket","alloy","iron","blue","iron"]
        strip(part,[row(x) for x in np.linspace(267,591,90)],lambda i,j:kinds[j],"iron")
        for i,x in enumerate(np.arange(284,572,8)):
            ends=[]
            for u in (x,x+(3 if i%4 else 5)):
                p,z=face(u)
                ends.append([(u,p.y+side*.6,z-3.9),(u,p.y+side*1.7,z-3.9),
                             (u,p.y+side*1.7,z-.15),(u,p.y+side*.6,z-.15)])
            strip(part,ends,"dim" if i%5 else "amber","iron")
    finish(part,pal,coll,92)


def cowlings(pal,coll):
    parts=Part("Aft castings · rolled sleeves and access bands")
    for ob in list(coll.objects):
        if not ob.name.startswith("Aft housing "):
            continue
        resurface(ob,{"Clay · Shoulder":pal["iron"],"Clay · Recess":pal["gasket"]},110)
        tree=arch.tree(ob.name)
        xyz=arch.points(ob)
        cy,cz=(xyz[:,1:].min(0)+xyz[:,1:].max(0))/2
        for x,length in ((-602,5),(-584,10),(-559,5)):
            rings=[]
            for dx,raise_ in ((0,-1),(0,.5),(.9,1.35),(length-1,1.35),(length,.55),(length,-1)):
                ring=[]
                for a in np.arange(48)*tau/48:
                    normal=Vector((0,cos(a),sin(a)))
                    center=Vector((x+dx,cy,cz))
                    p=tree.ray_cast(center+normal*83,-normal)[0]
                    ring.append(None if p is None else p+normal*raise_)
                rings.append(ring)
            # Original castings have service slots. Split the band at every opening.
            for j in range(48):
                k=(j+1)%48
                if all(row[j] is not None and row[k] is not None for row in rings):
                    strip(parts,[[row[j] for row in rings],[row[k] for row in rings]],
                          lambda i,edge:("iron","alloy","blue","alloy","iron","iron")[edge],"iron")
    finish(parts,pal,coll,115)


def service_bays(pal,coll):
    part=Part("Port service bays · tiered alcoves and compartment lights")
    # The two walls flank the real arrival opening. Sample each occupied wall
    # vertically before seating the individual casings and inner lamp faces.
    for name,interval,zlimits in (("Forward bay · recessed service wall",(-29,265),(-101,36)),
                                  (arch.SHELL,(-513,-332),(7,75))):
        tree=arch.tree(name)
        def position(x,ratio):
            surfaces=[]
            for z in np.arange(*zlimits,2.):
                p=tree.ray_cast((x,300,z),(0,-1,0))[0]
                if p is not None and p.y>10:
                    surfaces.append((float(z),p.y))
            if len(surfaces)<7:
                return None
            return surfaces[round((len(surfaces)-1)*ratio)]
        for row,level in enumerate((.34,.69)):
            for i,start in enumerate(np.arange(interval[0]+3*row,interval[1]-15,18)):
                length=15.4 if i%4 else 11.7
                stations=[(x,position(x,level)) for x in (start,start+length*.45,start+length)]
                if any(p is None for _,p in stations):
                    continue
                def row_at(x,p):
                    z,y=p
                    return [(x,y-3,z-4.8),(x,y+2.8,z-4.7),(x,y+3.8,z-3.6),(x,y+3.8,z-2.7),
                            (x,y+1.9,z-2),(x,y+1.9,z+2.1),(x,y+3.9,z+2.6),(x,y+3.5,z+4.7),(x,y-3,z+4.7)]
                strip(part,[row_at(x,p) for x,p in stations],
                      lambda j,k:("iron","iron","alloy","gasket","glass","iron","alloy","iron","iron")[k],"gasket")
                for f in (.18,.38,.72):
                    x=start+f*length
                    pos=position(x,level)
                    if pos:
                        z,y=pos
                        box(part,(x,y+2.25,z+.2),(1.45,.85,2.5),"amber" if (i+row)%5==0 else "dim")
    finish(part,pal,coll,80)


def bay_overhang(pal,coll):
    """Trace the lower silver scallop in port elevation and seat each segment on actual outboard armor."""
    top=[(553,200),(575,190),(600,182),(641,177),(685,174),(721,162),(747,158),
         (767,162),(791,173),(816,174),(849,170),(875,164)]
    bottom=[(553,201),(575,199),(602,200),(634,204),(675,213),(716,214),
            (740,205),(762,184),(789,178),(819,178),(850,177),(875,165)]
    view=arch.VIEWS["port"]
    trees=[arch.tree(arch.SHELL)]+[arch.tree(f"Dock armor · silver plate {i}") for i in range(1,9)]
    u_scale=1706/990
    def line(x):
        lo,hi=profile(top,x),profile(bottom,x)
        def bearing(y):
            eye=view.eye(x*u_scale,y*u_scale)
            hits=[(p,n,d) for tree in trees for p,n,_,d in [tree.ray_cast(eye,view.direction)] if p is not None and p.y>=72]
            return min(hits,key=lambda h:h[2])[0] if hits else None
        # The drawing puts the lower lip in empty space on parts of the study.
        # Slide each whole section to the closest contiguous outer hull wall.
        rows=np.arange(101,243,.5)
        seats=[bearing(y) for y in rows]
        valid=np.array([p is not None for p in seats])
        starts=np.flatnonzero(valid & ~np.r_[False,valid[:-1]])
        stops=np.flatnonzero(valid & ~np.r_[valid[1:],False])
        choices=[]
        for a,b in zip(starts,stops):
            height=min(hi-lo,rows[b]-rows[a]-1)
            if height<.5:
                continue
            center=np.clip((lo+hi)/2,rows[a]+.5+height/2,rows[b]-.5-height/2)
            cost=abs(center-(lo+hi)/2)+3*(hi-lo-height)
            choices.append((cost,center,height))
        if not choices:
            return None
        _,center,height=min(choices)
        points=[]
        for y in np.linspace(center-height/2,center+height/2,9):
            p=bearing(y)
            points.append(p if p is not None else seats[int(np.argmin(abs(rows-y)))])
        return points
    part=Part("Port bay · swept silver armor above the hangar")
    for a,b in zip(np.linspace(553,875,17)[:-1],np.linspace(553,875,17)[1:]):
        rings=[]
        for x in np.linspace(a+.16,b-.16,9):
            pts=line(x)
            if pts is None:
                if len(rings)>1:
                    strip(part,rings,lambda i,j:"silver" if j<8 else "iron","iron")
                rings=[]
                continue
            surface=[p+Vector((0,1.2+1.0*sin(pi*j/8),0)) for j,p in enumerate(pts)]
            rings.append(surface+[p-Vector((0,.9,0)) for p in reversed(pts)])
        if len(rings)>1:
            strip(part,rings,lambda i,j:"silver" if j<8 else "iron","iron")
    ob=finish(part,pal,coll,95)
    span=np.ptp(arch.points(ob)[:,0])
    if span<380:
        raise ValueError(f"The scalloped armor covers only {span:.1f} m of its traced run")
    skin=material("Glacier · scalloped silver bay plating",(.40,.41,.44),.46,.48,"glacier-tongue-port-glacier-silver")
    artwork_uv(ob,{pal["silver"].name},skin,view.project,(1706,626),lambda p,n:True)


def build():
    pal=palette("glacier-tongue")
    coll=arch.obj(arch.SHELL).users_collection[0]
    trees=[arch.tree(arch.SHELL)]+[arch.tree(f"Overlapping foredeck plate {n}") for n in (1,2,3)]
    fore,_=observation_deck("Forward observation gallery",FORE,trees,pal,coll,True)
    survey,_=observation_deck("Survey observation gallery",SURVEY,trees,pal,coll,False)
    instrument_bases(arch.tree(survey.name),pal,coll)
    equipment_chine(trees[0],pal,coll)
    cowlings(pal,coll)
    service_bays(pal,coll)
    bay_overhang(pal,coll)
    armor=material("Glacier · traced dorsal plating",(.34,.37,.40),.42,.54,"glacier-tongue-top-glacier-silver")
    side=material("Glacier · traced flank plating",(.12,.15,.21),.46,.55,"glacier-tongue-port-glacier-blue")
    for ob in [fore,survey,arch.obj(arch.SHELL)]+[arch.obj(f"Overlapping foredeck plate {i}") for i in (1,2,3)]:
        artwork_uv(ob,{pal["silver"].name,pal["blue"].name,"Glacier · dorsal armor panels"},armor,
                   arch.VIEWS["top"].project,(1706,633),lambda p,n:p[2]>10 and n[2]>.57)
    for i in range(1,9):
        artwork_uv(arch.obj(f"Dock armor · silver plate {i}"),{"Glacier · indigo bay armor and silver inlay"},side,
                   arch.VIEWS["port"].project,(1706,626),lambda p,n:abs(n[1])>.37)
