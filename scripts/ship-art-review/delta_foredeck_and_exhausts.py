"""Join Delta's forked foredeck to the drive shoulder and pair its rear exhausts."""
from math import cos, pi, sin, tau
import bmesh
import bpy
import numpy as np
from mathutils import Vector

from paired_hull_mesh import Part, arch, artwork_uv, box, finish, material, palette, profile, resurface, ring_x, strip, upper
from paired_hull_review import delta


DECK = delta.fit.DECK
HULL = "Shallow fan pressure hull"
CRADLE = "Drive cradle and port arrival shoulder"
CENTERS = {"Port": 60., "Starboard": -55.}
FEED_HEIGHTS = {1:151., 2:67., 3:-17.}
HEIGHTS = {1:177., 2:101., 3:25.}


def smooth(x):
    x=np.clip(x,0,1)
    return x*x*(3-2*x)


def base_z(y):
    t=abs((y+8)/205)
    return 168-23*t*t-96*t**4


def shoulder_center(y):
    return -216+11*((y+8)/205)**2


def shoulder(pal,coll):
    # Bend the two existing high deck corners into the portals. The center of the
    # command foundation and all twelve fore stations lie outside this falloff.
    for name in (DECK,HULL,CRADLE):
        ob=arch.obj(name)
        xyz=arch.points(ob)
        x,y,z=xyz.T
        envelope = base_z(y)-4
        proximity=smooth((98-np.abs(x-shoulder_center(y)))/43)
        xyz[:,2]-=proximity*np.maximum(z-envelope,0)
        delta.fit.set_world(ob,xyz)
    band=Part("Transverse drive shoulder · swept armor and portal returns")
    machinery=Part("Transverse drive shoulder · access panels and saddles")
    def row(y,under=False):
        cx,z = shoulder_center(y),base_z(y)
        w=20+7*min(1,abs((y+8)/205))
        offsets=[(-w-2,-17),(-w-2,-1),(-w,.9),(-w+1,4),(-w+4,6),
                 (-w+6,5),(-w+8,6.2),(w-8,6.2),(w-5,4.8),(w-3,5.5),(w,3),(w+2,-1),(w+2,-17)]
        return [(cx+u,y,z+h) for u,h in offsets]
    ys=np.linspace(-215,199,105)
    trims=["slate","gasket","alloy","slate","gasket","slate","slate","slate","gasket","slate","alloy","iron","iron"]
    strip(band,[row(y) for y in ys],lambda i,j:trims[j],"iron")
    def panel(xoff,yc,sx,sy,height,kind):
        ends=[]
        for y in (yc-sy/2,yc+sy/2):
            cx=shoulder_center(y)+xoff
            z=base_z(y)+5.7
            ends.append([(cx-sx/2,y,z-.4),(cx-sx/2,y,z+height-1),(cx-sx/2+1,y,z+height),
                         (cx+sx/2-1,y,z+height),(cx+sx/2,y,z+height-1),(cx+sx/2,y,z-.4)])
        strip(machinery,ends,kind,"iron")
    for y in (-188,-160,-136,-112,-86,-58,54,82,110,138,164,185):
        panel(0,y,24,12,1.7,"iron")
        if abs(y)>130:
            panel(-3,y,15,7,2.9,"slate")
            for x in (-5.5,1.5):
                panel(x,y,1.8,4.8,3.3,"alloy")
    finish(band,pal,coll,148)
    finish(machinery,pal,coll,88)


def perimeter(pal,coll):
    tree=arch.tree(DECK)
    ext=Part("Foredeck perimeter · continuous plating and stepped sills")
    stations=np.linspace(-171,596,162)
    gain=[(-171,.6),(-127,12),(-60,17),(62,24),(206,29),(306,25),
          (390,20),(445,11),(485,4),(535,1),(596,.5)]
    for sign in (-1,1):
        samples=[]
        for x in stations:
            ys=[y for y in np.arange(0,242,2) if tree.ray_cast((x,sign*y,360),(0,0,-1))[0] is not None]
            if not ys:
                raise ValueError(f"No foredeck at {x}")
            edge=max(ys)
            z=upper([tree],x,sign*(edge-5))
            samples.append((edge,z))
        padded=np.pad(np.array(samples),((3,3),(0,0)),mode="edge")
        rows=[np.convolve(padded[:,i],[.04,.12,.2,.28,.2,.12,.04],mode="valid") for i in (0,1)]
        rings=[]
        for x,edge,z in zip(stations,*rows):
            gain_y=profile(gain,x)
            if x>475:
                z-=3 # Keep the deck immediately beneath both bow fittings exposed.
            def pt(across,h):
                return (x,sign*(edge+across),z+h)
            w=gain_y
            rings.append([pt(-15,-8),pt(-15,-.6),pt(-10,.45),pt(w*.52,2.7),pt(w-.8,2.1),
                          pt(w+1,-.35),pt(w+1,-2.6),pt(w-.7,-4.3),pt(w-1,-8),
                          pt(w+1,-9.2),pt(w,-11),pt(w-4,-14),pt(-9,-17)])
        names=["iron","ivory","ivory","ivory","ivory","alloy","gasket","glass","alloy","iron","iron","slate","iron"]
        strip(ext,rings,lambda i,j:names[j],"iron")
    finish(ext,pal,coll,130)


def skirt(pal,coll):
    tree=arch.tree(DECK)
    part=Part("Command terraces · flared lower apron")
    rings=[]
    for frac,h in ((1.05,-3),(1.05,1),(1.035,3),(.989,6),(.96,6.6),(.92,11),(.86,17),(.82,20)):
        row=[]
        for a in np.arange(112)*tau/112:
            x=-103.8+107*frac*cos(a)
            y=-5.3+101*frac*sin(a)
            row.append((x,y,upper([tree],x,y,140)+h))
        rings.append(row)
    strip(part,rings,lambda i,j:("iron","alloy","slate","bronze","ivory","ivory","iron")[i])
    finish(part,pal,coll,123)


def belly_plating(pal,coll):
    """Stepped service keel, fork and outer equipment rows anchored through the real lower pressure skin."""
    body=arch.tree(HULL)
    part=Part("Ventral service keel · twin carriers and equipment bays")
    def base(x,y):
        p=body.ray_cast((x,y,-270),(0,0,1))[0]
        if p is None:
            raise ValueError(f"Lower deck misses pressure hull at {(x,y)}")
        return p.z
    def module(stations,side,kind):
        rows=[]
        for x,y,w,h in stations:
            points=[]
            for u,dz in ((-1,4),(-1,-h*.56),(-.83,-h),(-.68,-h),(-.62,-h*.88),
                         (.61,-h*.88),(.70,-h),(.86,-h),(1,-h*.57),(1,4)):
                v=side*y+w*u
                points.append((x,v,base(x,v)+dz))
            rows.append(points)
        sections=["iron",kind,"alloy","gasket",kind,"gasket","alloy",kind,"iron","iron"]
        strip(part,rows,lambda i,j:sections[j],"iron")
    for side in (-1,1):
        module([(-174,61,13,9),(-140,61,16,12),(-35,58,15,12),(70,56,13,13),
                (172,50,12,12),(246,36,10,11),(328,25,10,10),(428,24,10,10),(539,20,9,9),(574,17,5,5)],side,"ivory")
        for i,(start,end,cy,width,drop) in enumerate(((-140,-88,117,15,10),(-82,-18,119,16,12),
                      (-10,73,113,20,15),(81,136,111,19,13),(145,213,101,18,14),(226,277,94,14,11),
                      (298,363,80,17,13),(376,451,64,15,14),(464,526,49,15,12),(532,557,43,9,8))):
            module([(start,cy,width*.7,drop*.6),(start+4,cy,width,drop),(end-5,cy-2,width,drop),
                    (end,cy-2,width*.8,drop*.8)],side,"slate" if i%3 else "iron")
            for x in np.arange(start+10,end-6,9):
                y=cy*side
                z=base(x,y)-drop*.91
                box(part,(x,y,z),(3.6,2.4,1.8),"dim")
    ob=finish(part,pal,coll,95)
    mat=material("Delta · drawn ventral plate fields",(.15,.14,.12),.44,.55,"delta-tree-underside-delta-return")
    artwork_uv(ob,{pal["iron"].name,pal["slate"].name},mat,lambda p:(844-p[0]*1.287,344+p[1]*1.28),
               (1711,688),lambda p,n:n[2]<-.6)


def exhaust_grilles(pal,coll):
    for side,cy in CENTERS.items():
        for tier,z in HEIGHTS.items():
            part=Part(f"{side} exhaust {tier} · recessed amber core")
            # Distinct rings and radial vanes, all inside the detailed exit lip.
            rings=[ring_x(x,cy,z,r,r,64) for x,r in ((-616,30.5),(-620,27),(-622,23),
                    (-622,20),(-625,19),(-625,15),(-627.5,14.2),(-629,9.6),(-628,7.5),(-630,6),(-630,2))]
            strip(part,rings,lambda i,j:("iron","gasket","bronze","gasket","iron","bronze","bronze","amber","bronze","amber")[i],"amber")
            for k in range(36):
                a=tau*k/36
                def vane(radius,da,ax):
                    return (ax,cy+radius*cos(a+da),z+radius*sin(a+da))
                strip(part,[[vane(rad,da,ax) for rad,da in ((10,0),(10,.045),(23,.17),(25,.12))]
                            for ax in (-625.5,-624.5)],"bronze" if k%3 else "dim","iron")
            finish(part,pal,coll,60)


def bridge_fairings(pal,coll):
    part=Part("Drive shoulder · flared side fairings")
    for sign,extent in ((1,199),(-1,216)):
        rows=[]
        for y in np.linspace(65,extent,52):
            real_y=y*sign
            t=(y-65)/(extent-65)
            w=6+31*t**1.3
            x,z=shoulder_center(real_y),base_z(real_y)
            rows.append([(x-20-w,real_y,z-22),(x-20-w,real_y,z-13),(x-22,real_y,z+2.5),
                         (x-16,real_y,z+4.6),(x+17,real_y,z+4.6),(x+22,real_y,z+2.5),
                         (x+22+w*.70,real_y,z-12),(x+22+w*.7,real_y,z-21)])
        strip(part,rows,lambda i,j:["iron","slate","iron","slate","iron","slate","iron","iron"][j],"slate")
    finish(part,pal,coll,155)


INSTRUMENTS=("Command spine · instrument foundations","Raised instrument ledge","Forward signal mast","Tiled survey dome 3")


def sensor_terrace(pal,coll):
    # Compress the raised foundations and their instruments together. Both shared
    # mounting surfaces undergo the same affine map; the command dish stays on its own terrace.
    for name in INSTRUMENTS:
        ob=arch.obj(name)
        xyz=arch.points(ob)
        xyz[:,2]=118+.62*(xyz[:,2]-118)
        delta.fit.set_world(ob,xyz)
    deck=arch.tree(DECK)
    supports=[arch.tree(n) for n in INSTRUMENTS[:2]]
    part=Part("Far instrument terrace · sloping gallery and divided sill")
    rings=[]
    for x in np.linspace(-67,51,49):
        samples=[(y,upper(supports,x,y,-300)) for y in np.arange(-154,16,1.5)]
        good=[(y,z) for y,z in samples if z>upper([deck],x,y,115)+4]
        if not good:
            continue
        y,z=good[-1]
        w=max(6,min(26,(x+76)*.63,(63-x)*.85))
        bottom=upper([deck],x,y+w,115)
        h=z-bottom
        rings.append([(x,y-3,z-6),(x,y-3,z+.3),(x,y+1,z+.7),(x,y+2,z-1.4),(x,y+2,z-3.9),
                      (x,y+4,z-5.3),(x,y+w*.65,bottom+h*.50),(x,y+w,bottom+.4),(x,y+w,bottom-3)])
    strip(part,rings,lambda i,j:("iron","ivory","alloy","dim" if i%4 in (0,1) else "glass","gasket","slate","ivory","iron","iron")[j],"iron")
    finish(part,pal,coll,100)


def cut_at(obj,x,keep_front):
    """Trim only newly opened study geometry; preserve UVs and all upstream material assignments."""
    world=obj.matrix_world
    bm=bmesh.new()
    bm.from_mesh(obj.data)
    result=bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),
                   plane_co=world.inverted()@Vector((x,0,0)),plane_no=world.to_3x3().transposed()@Vector((1,0,0)),
                   dist=.00002,clear_inner=keep_front,clear_outer=not keep_front)
    border=[e for e in result["geom_cut"] if isinstance(e,bmesh.types.BMEdge) and e.is_valid and e.is_boundary]
    if border:
        bmesh.ops.holes_fill(bm,edges=border)
    bm.to_mesh(obj.data)
    bm.free()
    obj.data.update()


def pipe_change(pal,coll):
    for tier in (1,2,3):
        for side,col in (("Starboard",1),("Port",4)):
            source=arch.obj(f"Drive housing {tier}.{col}")
            head=source.copy()
            head.data=source.data.copy()
            head.name=f"{side} exhaust {tier} · circular rim and recessed vanes"
            coll.objects.link(head)
            points=arch.points(head)
            x0=points[:,0].min()
            end=points[points[:,0]<x0+1.8]
            old=(end[:,1:].min(0)+end[:,1:].max(0))/2
            cut_at(head,x0+50,False)
            points=arch.points(head)
            points[:,0]+=(-639.7-x0)
            points[:,1:]=(points[:,1:]-old)*.88+[CENTERS[side],HEIGHTS[tier]]
            delta.fit.set_world(head,points)
        for col in (1,2,3,4):
            for prefix in ("Drive housing","Armored drive sleeve","Drive lights"):
                cut_at(arch.obj(f"{prefix} {tier}.{col}"),-530,True)
    for name in ("Upper drive service covers","Recessed drive service channels"):
        cut_at(arch.obj(name),-530,True)
    for tier in (1,2,3):
        for side,outlet_y in CENTERS.items():
            shape=Part(f"{side} exhaust {tier} · twin-feed casting")
            outer_sign=1 if side=="Port" else -1
            orig_y=109 if side=="Port" else -80
            new_z=HEIGHTS[tier]
            old_z=FEED_HEIGHTS[tier]+(6 if side=="Port" else -7)
            def blend_z(x):
                return old_z+(new_z-old_z)*float(smooth((-519-x)/81))
            # Broad, lightly flattened intake encloses both cut upstream ducts.
            # The taper ends around the retained detailed circular exit barrel.
            sections=[(-517,orig_y,old_z,85,40,.63),(-528,orig_y,blend_z(-528),85,40,.63),
                      (-537,orig_y,blend_z(-537),85,39.6,.63),(-546,orig_y-outer_sign*1.8,blend_z(-546),83,38,.65),
                      (-559,orig_y-outer_sign*7,blend_z(-559),76,36.8,.68),
                      (-577,(orig_y+outlet_y)/2,blend_z(-577),59,35.5,.74),(-590,outlet_y+outer_sign*6,blend_z(-590),43,34.6,.86),
                      (-597,outlet_y+outer_sign*2,new_z,36.7,34,.97),(-603,outlet_y,new_z,32.9,32.7,1)]
            rows=[ring_x(*s[:5],count=48,exponent=s[5]) for s in sections]
            def plating(i,j):
                if i in (0,2,7): return "iron"
                if i in (3,4): return "ivory" if j%24 in range(3,18) else "iron"
                return "slate"
            strip(shape,rows,plating,"iron")
            for xa,xb in ((-548,-552),(-575,-578),(-594,-596)):
                bands=[]
                for x,d in ((xa,-.35),(xa,.75),(xb,.75),(xb,-.35)):
                    loc=next(i for i in range(len(sections)-1) if sections[i][0]>=x>=sections[i+1][0])
                    a,b=sections[loc],sections[loc+1]
                    t=(x-a[0])/(b[0]-a[0])
                    _,y,z,ry,rz,k=np.array(a)*(1-t)+np.array(b)*t
                    bands.append(ring_x(x,y,z,ry+d,rz+d,48,k))
                strip(shape,bands,"alloy")
            finish(shape,pal,coll,126)
    central=Part("Aft distributor · central web and service grilles")
    for tier,z in HEIGHTS.items():
        profile_rows=[ring_x(x,1,FEED_HEIGHTS[tier]+(z-FEED_HEIGHTS[tier])*smooth((-519-x)/81),wy,h,32,.50) for x,wy,h in
                      ((-521,38,33),(-544,38,34),(-576,26,32),(-604,23,28),(-611,19,23))]
        strip(central,profile_rows,"iron","slate")
        for dz in (-15,-7,1,9,17):
            box(central,(-611.4,1,z+dz),(1.9,32,2.5),"alloy")
            for y in (-9,-4,1,6,11):
                box(central,(-612.2,y,z+dz-2),(1.7,2.8,1.2),"dim")
    finish(central,pal,coll,85)


def build():
    pal=palette("delta-tree")
    coll=arch.obj(HULL).users_collection[0]
    shoulder(pal,coll)
    perimeter(pal,coll)
    skirt(pal,coll)
    pipe_change(pal,coll)
    exhaust_grilles(pal,coll)
    bridge_fairings(pal,coll)
    belly_plating(pal,coll)
    sensor_terrace(pal,coll)
    for ob in list(coll.objects):
        if ob.type!="MESH":
            continue
        changes={"Clay · Hull":pal["iron"],"Clay · Shoulder":pal["slate"],"Clay · Edge":pal["alloy"]}
        if ob.name=="Circular command terraces":
            changes["delta-tree · drive_ceramic.001"]=pal["ivory"]
        resurface(ob,changes,130)
