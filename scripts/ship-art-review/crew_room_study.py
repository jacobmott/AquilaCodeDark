"""Local Aquila crew room studies. Blender 5.3, factory startup and autoexec off.

-- delta-tree|glacier-tongue fresh-folder hangar ramp shop berth pilot [approach]
Use a draft-* folder for a smaller lighting test. No live project or game writes.
Metres. X along the shop, Y toward the visitor, Z up. Door signs omitted throughout.
"""
import sys
import os
import json
from datetime import datetime, timezone
from math import sin, cos, atan2, hypot, pi, radians
from pathlib import Path

import bpy
from mathutils import Matrix, Vector
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).parent))
import fighter_cockpit_study as kit
from fighter_cockpit_study import solid, obj, tube, mesh, camera, area, digest, group

ROOT, KEY, TAG, VIEWS = kit.ROOT, kit.KEY, kit.TAG, kit.SHOTS
D = kit.DELTA
ST = kit.STATION
MANIFEST = ROOT/"Docs/Testing/native-fighter-cockpit-prototypes.json"
COPY = next(a for a in json.loads(MANIFEST.read_bytes())["copies"] if a["key"] == KEY)
BASE = ROOT/COPY["folder"]/"cockpit.blend"
OUT = ROOT/"Assets/ShipConcepts/crew-room-study-r25"/KEY/TAG
NATIVE = OUT/"crew.blend"
CROSS = (129 if D else 154) - 186
DECK = CROSS + 104
HELMET = Vector(ST["helmetCenter"]) + Vector((64, 0, ST["lift"]))
GROUPS = ["01 | Hull and canopy", "02 | Cockpit", "03 | Pilot"]
PILOT = GROUPS[-1]
CART = "Delivery | frame 1 work, frame 2 parked"
VEC = Vector
pending = {}


def record(kind, path, **settings):
    rel = lambda p: Path(os.path.relpath(p, OUT)).as_posix()
    job = dict(id=f"aquila-unreal-25-{KEY}-{TAG}-{kind}", provider="local",
               model="Blender "+bpy.app.version_string, prompt=None,
               created_at=datetime.now(timezone.utc).isoformat(), status="succeeded",
               inputs=[dict(path=rel(BASE if kind == "scene" else NATIVE), role="Local packed scene"),
                       dict(path=rel(Path(__file__)),role="Blender modeling and review script")],
               settings=dict(sha256=digest(path), scriptSha256=digest(Path(__file__)), **settings),
               outputs=[rel(path)],note="Local Aquila crew route study. No external generation.")
    with (OUT/(kind+".ledger-record.json")).open("x",encoding="utf-8") as f:
        json.dump(dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]),f,indent=2)


def finish(o, bevel):
    if bevel:
        m = o.modifiers.new("Machined edge", "BEVEL")
        m.width, m.segments, m.harden_normals = bevel, 3, True
        o.modifiers.new("Panel normals", "WEIGHTED_NORMAL")
    return o


def flush():
    for (label, paint, radius), (verts, faces) in pending.items():
        finish(mesh(label, verts, faces, paint, smooth=False), radius)
    pending.clear()


def section(name):
    flush()
    kit.current = group(name)
    return kit.current


def pad(name, pos, size, paint, radius=.03, rotation=None):
    # Batch repeating plates per finish, preserving independently editable parts.
    radius = round(min(.4*min(size),radius),4)
    verts, faces = pending.setdefault((name,paint,radius), ([],[]))
    first = len(verts)
    center = VEC(pos)
    x,y,z = (t*.5 for t in size)
    for h in (-z,z):
        for a,b in ((-x,-y),(x,-y),(x,y),(-x,y)):
            point = VEC((a,b,h))
            verts.append(center + (rotation @ point if rotation else point))
    for f in [(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]:
        faces.append(tuple(i+first for i in f))


def bar(name, a, b, w, h, paint, r=.025):
    v = VEC(b)-VEC(a)
    pad(name, (VEC(b)+VEC(a))*.5, (v.length,w,h), paint, r, v.to_track_quat('X','Z').to_matrix())


def paths(name, points, r, mat, closed=False):
    return tube(name, points, r, mat, closed)


def colors():
    global ink, steel, titanium, plate, deck, walk, bone, paint, light, pearl, led, ice, glass, rgb, white, tint
    rgb = (1,.32,.046) if D else (.022,.604,1)
    white = (1,.885,.737) if D else (.825,.925,1)
    tint = (1,.615,.285) if D else (.196,.69,1)
    ink = solid("Obsidian ceramic",(.012,.019,.031),.36,.42)
    steel = solid("Burnished steel",(.034,.049,.076) if D else (.024,.051,.09),.62,.36)
    titanium = solid("Raw edges",(.36,.38,.4),.81,.24)
    plate = solid("Armoured cassettes",(.158,.153,.141) if D else (.144,.212,.269),.54,.32)
    deck = solid("Inlaid deck",(.064,.091,.119) if D else (.068,.113,.171),.37,.305)
    walk = solid("Walkway grit",(.069,.084,.106),.18,.428)
    bone = solid("Fired ivory",(.74,.69,.584) if D else (.657,.76,.823),.48,.292)
    paint = solid("Oxide enamel" if D else "Marine enamel",(.884,.268,.018) if D else (.017,.29,.566),.49,.275)
    light = solid("Warm inlay" if D else "Cold inlay",rgb,.2,.25,4.2)
    pearl = solid("Wall paint",(.927,.902,.835),.06,.48)
    led = solid("Work lamps",white,0,.26,5.6)
    ice = solid("Clear lamps",(.54,.807,1),.15,.21,3.7)
    glass = solid("Shuttle windows",(.009,.052,.10),.77,.143)
    # Fine variation in rolled deck reflections, using physical coordinates.
    for m in (deck, plate, steel):
        tree = m.node_tree
        tex = tree.nodes.new('ShaderNodeTexNoise')
        tex.inputs["Scale"].default_value = 3.2
        tex.inputs["Detail"].default_value = 4.
        tc = tree.nodes.new("ShaderNodeTexCoord")
        remap = tree.nodes.new('ShaderNodeMapRange')
        remap.inputs["To Min"].default_value = .21
        remap.inputs["To Max"].default_value = .46
        tree.links.new(tc.outputs["Object"],tex.inputs["Vector"])
        tree.links.new(tex.outputs["Fac"],remap.inputs["Value"])
        tree.links.new(remap.outputs[0],tree.nodes.get("Principled BSDF").inputs["Roughness"])


def lettering(word, wall, pos, size, color):
    # No plaque, depth, shadow, frame or projected light. Text shares a solid wall surface.
    font = bpy.data.curves.new("Paint | "+word,"FONT")
    font.body, font.size, font.space_character = word, size, 1.22
    font.align_x, font.align_y = 'CENTER','CENTER'
    o = obj("Wall paint | "+word, font, pos, color)
    o.rotation_euler = (pi/2,0, -pi/2 if wall == "west" else pi)
    o.visible_shadow = False
    o["mount"] = wall
    return o


def paving():
    section("10 | Deck and recessed guidance")
    for start,end,lo,hi in [(-204,-36,CROSS-6,DECK),(-36,100,-38,38)]:
        pad("Deck bed",((start+end)*.5,(lo+hi)*.5,-.34),(end-start,hi-lo,.52),ink,0)
        for i,x in enumerate(range(start,end,8)):
            u = min(8,end-x)
            for j,y in enumerate(range(lo,hi,8)):
                v = min(8,hi-y)
                pad("Deck tiles",(x+u/2,y+v/2,-.061),(u-.038,v-.038,.122),
                    steel if (i*9+j*7)%17==3 else deck,.016)
                for k in (-1,1):
                    pad("Recessed latch",(x+u/2+k*(u/2-.28),y+v/2,-.006),(.12,1.28,.022),steel,.008)
    # Continuous turning strips lie within the floor finish. No freestanding guides.
    for side in (-1,1):
        r = 5+side*1.66
        points = [(-122,CROSS-side*1.66),(-90.5,CROSS-side*1.66)]
        points += [(-90.5+r*sin(i*pi/48),CROSS+5-r*cos(i*pi/48)) for i in range(1,25)]
        r = 5-side*1.66
        points += [(-80.5-r*cos(i*pi/48),26+r*sin(i*pi/48)) for i in range(25)]
        points.append((-79,31-side*1.66))
        for name,z,w,mat in [("Inlaid dark joint",.003,.195,ink),("Guide paint",.006,.143,paint),
                             ("Guide filament",.01,.044,light)]:
            verts = []
            for i,(x,y) in enumerate(points):
                v = (VEC(points[min(i+1,len(points)-1)])-VEC(points[max(i-1,0)])).normalized()
                verts.extend([(x-v.y*w*k,y+v.x*w*k,z) for k in (1,-1)])
            mesh(name,verts,[(j,j+1,j+3,j+2) for j in range(0,len(verts)-2,2)],mat,smooth=False)
    for x in range(-31,97,8):
        for side in (-1,1):
            for y,w,z,mat in [(10,.66,.014,ink),(10,.24,.034,titanium),(10.7,.12,.014,paint),
                              (21,.17,.012,paint),(20.5,.05,.012,led)]:
                pad("Transfer tracks",(x,side*y,z),(7.95 if y!=20.5 else 2.8,w,.026),mat,.007)


def ramp():
    section("11 | Ramp and observation deck")
    for lo,hi,base,top,width,N in [(-79,-37,0,8,5,21),(-37,96,8,8,5.8,63)]:
        delta = (top-base)/(hi-lo)
        rot = Matrix.Rotation(-atan2(top-base,hi-lo),3,'Y')
        step = (hi-lo)/N
        for j in range(N):
            x = lo+(j+.5)*step
            z = base+(x-lo)*delta
            length = hypot(step,step*delta)
            pad("Load plates",(x,31,z-.208),(length-.011,width,.403),steel,.012,rot)
            pad("Non slip core",(x,31,z-.038),(length-.027,width-1.095,.076),walk,.012,rot)
            for k in (-1,1):
                y = 31+k*(width/2-.147)
                pad("Rail shoes",(x-step/2,y,z-step/2*delta+.49),(.09,.092,1.07),titanium,.014)
                pad("Outer return",(x,y,z-.342),(length-.012,.34,.82),plate,.032,rot)
                pad("Low lamp",(x,y,z+.072),(length-.023,.126,.111),light,.018,rot)
                pad("Walk margin",(x,31+k*1.66,z+.005),(length-.02,.114,.012),paint,.003,rot)
                pad("Edge line",(x,31+k*1.66,z+.014),(length-.054,.038,.009),light,.002,rot)
                for d in (-.11,.11):
                    pad("Step grip",(x+step*.35+d,31+k*.994,z+delta*(step*.35+d)+.013),(.048,.69,.014),titanium,.003,rot)
        for k in (-1,1):
            y = 31+k*(width/2-.147)
            for z,w,mat in [(.48,.024,titanium),(1.047,.067,steel),(1.107,.024,led)]:
                paths("Rail",[(lo,y,base+z),(hi,y,top+z)],w,mat)
    for x in range(-73,96,8):
        z = min(8,(x+79)*8/42)-.64
        for s in (-1,1):
            pad("Stringer support",(x,31+s*1.69,z/2),(.5,.65,z),steel,.064)
            if z>2:
                bar("Knee",(x,31+s*1.69,z-1.87),(x+1.33,31+s*1.69,z+.08),.33,.36,plate)
    # A slim inset console off the walking line.
    pad("Order point",(-17,33.22,8.51),(2.8,.66,1),steel,.12)
    pad("Touch surface",(-17,33.14,9.067),(2.69,.68,.115),glass,.04,Matrix.Rotation(.285,3,'X'))
    pad("Counter edge",(-17,32.84,8.9),(2.43,.03,.069),light)


def shuttle(cx, cy, scale):
    # Abstract stand-ins using the native 64 m span, low wing pods and pointed nose.
    def at(x,y,z):
        return cx+x*scale,cy+y*scale,z*scale

    def body(name, x, z, rings, mat, n=32):
        verts, faces = [], []
        for i,(y,w,h,lift) in enumerate(rings):
            for j in range(n):
                a = j*2*pi/n
                verts.append(at(x+w*cos(a),y,z+lift+h*sin(a)))
                if i:
                    k = (i-1)*n+j
                    l = (i-1)*n+(j+1)%n
                    faces.append((k,k+n,l+n,l))
        faces.extend([tuple(range(n)),tuple(range(len(verts)-1,len(verts)-n-1,-1))])
        mesh(name,verts,faces,mat)

    body("Shuttle keel",0,8.6,[(-34,4.7,4.1,-1.5),(-28,7,5,-1),(-15,9.5,6.3,-.7),
        (0,10,6.5,0),(16,8.3,5.1,.28),(26,5.8,3.8,-.20),(32,2.36,1.68,-.88),(34,.15,.22,-1.1)],bone)
    body("Shuttle glazing",0,13,[(-5,.55,.45,1),(7,5.82,2.4,.65),(18,5.5,2.63,-.26),
        (25,4.6,2.2,-1.5),(30,1.8,.88,-3.48)],glass)
    for s in (-1,1):
        # Broad swept skins with separate honeycomb interior and dark trailing edge.
        for lift,thick,mat in ((-.48,.78,steel),(.15,1.07,bone)):
            profile = [(6,14,17,1.77),(12,9,15,1.64),(20,4,11,1.38),(29,-2,6,.86),(32,-3,3,.47)]
            verts, faces = [], []
            for i,(x,y,w,h) in enumerate(profile):
                for j in range(20):
                    a = j*2*pi/20
                    verts.append(at(x*s,y+w*cos(a),6.6+lift+thick*h*sin(a)+max(0,x-23)*.14))
                    if i:
                        k = 20*(i-1)+j
                        l = 20*(i-1)+(j+1)%20
                        face = (k,l,l+20,k+20)
                        faces.append(face if s>0 else face[::-1])
            mesh("Shuttle wing",verts,faces,mat)
            pad("Wing end",at(s*32,-3,8.04),(.19*scale,6.08*scale,1.46*scale),paint,.09)
            pad("Wing end light",at(s*32.106,-3,8.03),(.05*scale,4.9*scale,.21*scale),led)
        body("Engine cowling",13*s,6.32,[(-24,2.88,2.57,0),(-22,3.18,2.94,0),(-14,3.5,3.18,0),
             (2,3.1,3.02,0),(8,2.3,2.54,.3)],plate)
        for y,mat,r in [(-24.1,ink,2.77),(-24.25,titanium,2.26),(-24.38,glass,2.12),(-24.5,ice,1.63)]:
            body("Nozzle recess",13*s,6.32,[(y,r,.94*r,0),(y+.21,r,.94*r,0)],mat)
        for j in range(6):
            x,y = s*13,-22+j*1.35
            paths("Cooling ribs",[at(x+3.56*cos(a*pi/18),y,6.32+3.18*sin(a*pi/18)) for a in range(37)],.09*scale,steel)
        for h in (6.17,6.48):
            paths("Running light",[at(s*16.15,-23,h),at(s*16.61,-14,h),at(s*16.18,1,h)],.062*scale,light)
        for j in range(2):
            z = 5.98-.31*j
            paths("Landing stripe",[at(18*s,-7.38,z),at(23*s,-7.6,z+.1),at(29*s,-7.64,z+.99),
                                    at(32*s,-6,z+1.84)],.1*scale,paint)
        for y in (-18,12):
            for z,w,b,h,mat in [(.27,3.3,3.7,.54,steel),(1.66,1.34,1.56,2.4,plate),(3.34,.97,1,2,titanium)]:
                pad("Shuttle strut",at(s*7,y,z),(w*scale,b*scale,h*scale),mat,.13)
            bar("Shuttle brace",at(s*7,y,.71),at(s*9,y+2.4,5.95),.4*scale,.57*scale,steel)
            pad("Docking light",at(s*7,y-1.89,.31),(2.2*scale,.04,.09*scale),light)
        for y in (-21,21):
            corner = [at(s*x,(1 if y>0 else -1)*z,.009) for x,z in ((21,30),(29,30),(35,24),(35,17))]
            paths("Mooring corners",corner,.093*scale,paint)
    for d in (-1,1):
        bar("Aft fin",at(5*d,-32,8),at(6*d,-20,15),1.06,2.83,steel)
        bar("Aft fin stripe",at(5*d,-32,9.2),at(6*d,-20,16.2),1.15,.23,paint)


def hangar():
    section("12 | Hangar shell")
    # A cropped sector of the flight deck ending at the shop wall. Shutters are closed.
    for y in (CROSS-6,DECK):
        s = 1 if y==CROSS-6 else -1
        pad("Liner",(-120,y,16),(168,.46,32),steel,.04)
        for x in range(-198,-35,12):
            pad("Shutter leaf",(x,y+.33*s,14),(11.83,.19,24.5),plate,.075)
            for z in (3,7,11,15,19,23):
                pad("Shutter seam",(x,y+.46*s,z),(11.85,.14,.21),steel)
            pad("Wall light",(x,y+.61*s,4),(10.91,.12,.19),light)
            pad("Beam seat",(x+5.8,y+.58*s,14),(.73,.73,28),ink,.11)
            bar("Haunch",(x+5.8,y+s*.68,19),(x+5.8,y+s*8.68,30.4),.96,1.24,bone,.16)
            bar("Haunch inlay",(x+5.8,y+s*1.3,18.9),(x+5.8,y+s*9.28,30.3),.21,.175,light)
        for z in (1.,1.56,25.,26.,26.6):
            paths("Service pipe",[(-202,y+s*.99,z),(-36,y+s*.99,z)],.185,titanium)
    # Distinct carrier ribs on the far bulkhead. All relief stays against the liner.
    for x in range(-192,-43,12):
        ribs((x,DECK-.98,0),(1,0,0),(0,-1,0),23)
        for d in (-1,1):
            xx = x+3.42*d
            pad("Inset bank",(xx,DECK-.548,5.17),(3.57,.22,6.54),steel,.078)
            for j in range(9):
                pad("Heat exchange",(xx,DECK-.724,3.1+.517*j),(3.21,.224,.217),ink,.046)
            pad("Grazing strip",(xx,DECK-.895,8.06),(2.89,.21,.128),led)
            pad("Service recess",(xx,DECK-.55,13.63),(3.07,.28,7.5),ink,.1)
            for j in range(3):
                pad("Riser",(xx-.93+j*.93,DECK-.746,13.66),(.64,.24,7.12),steel,.087)
            pad("Beacon",(xx,DECK-.963,11.44),(.112,.129,2.18),light)
    for x in (-146,-118,-91,-67,-48):
        area("Deck wall wash",(x,DECK-5,12),(x,DECK,8),2900,tint,9,5)
    for x,y in ((-122,CROSS+49),(-61.5,CROSS+32)):
        area("Undercarriage",(x,y,2.18),(x,y,0),1050,tint,12,19)
    pad("Closed far end",(-204,CROSS+49,16),(.4,110,32),steel)
    pad("Ribbed liner",(-120,CROSS+49,31.88),(168,110,.24),ink)
    for x in range(-198,-35,12):
        pad("Ceiling rib",(x+5.8,CROSS+49,31.09),(.76,110,1.7),plate,.13)
        for j in range(5):
            y = CROSS+5+22*j
            pad("Ceiling raft",(x,y,31.42),(10,21,.54),steel,.14)
            for k in (-1,1):
                pad("Recess",(x+4.4*k,y,30.98),(1.,20.6,.56),ink)
                pad("Luminous seam",(x+4.4*k,y,30.63),(.31,19.8,.19),led)
    for x in [-165,-122,-88,-55]:
        for y in (CROSS+14,CROSS+52,CROSS+88):
            area("Roof spill",(x,y,29.6),(x,y,0),16200,white,10,20)
    area("Flight deck reflection",(-95,DECK-2,17),(-102,CROSS,5),35500,(.536,.73,1),40,12)
    section("13 | Shuttle scale references")
    shuttle(-122,CROSS+49,1)
    shuttle(-61.5,CROSS+32,.60 if D else .48)


def ribs(origin, along, forward, height=23):
    def p(a,n,z):
        return VEC(origin)+VEC(along)*a+VEC(forward)*n+VEC((0,0,z))
    if D:
        for s in (-1,1):
            for a,b in [((.44*s,.4),(.44*s,11.2)),((.44*s,11.2),(4.65*s,height))]:
                for n,w,h,m in [(.41,.97,1.33,ink),(.91,.79,.87,plate),(1.442,.12,.178,light)]:
                    bar("Fork",p(a[0],n,a[1]),p(b[0],n,b[1]),w,h,m,.048)
    else:
        for a,offset in ((0,0),(2.4,-2.6)):
            verts = []
            inner = []
            for i in range(25):
                t = i/24
                z = .5+t*(height-.5)
                u = a-1.8+4.4*t*t+offset*t
                w = 1.42*(.47+sin(t*pi))
                verts.extend((p(u-w*.47,.43,z),p(u+w*.53,1.03,z)))
                inner.append(p(u+w*.53,1.095,z))
            o = mesh("Swept fins",verts,[(j,j+1,j+3,j+2) for j in range(0,48,2)],bone)
            mod = o.modifiers.new("Return edge","SOLIDIFY")
            mod.thickness = .26
            finish(o,.084)
            paths("Cold seam",inner,.071,light)


def walls():
    section("14 | Shop bulkheads and wall paint")
    # Original 4.6 m gap, 4 m above the walkway. No jamb overlays, header, banner or arch.
    for y,z,w,h in [(-4.65,12.3,66.7,24.6),(35.65,12.3,4.7,24.6),(31,3.75,4.6,7.5),(31,18.3,4.6,12.6)]:
        pad("Shop wall",(-35,y,z),(1,w,h),steel,0)
    pad("Return partition",(99,0,12.3),(1,76,24.6),steel,.04)
    pad("Upper hull",(-35.14,CROSS+49,28.19),(1,110,7.18),ink)
    for y,w in ((-38-(abs(CROSS-6)-38)/2,abs(CROSS-6)-38),((38+DECK)/2,DECK-38)):
        if w>0:
            pad("Hull corner",(-35.14,y,12.3),(1,w,24.6),steel,.054)
    for y in (37.7,-37.7):
        pad("Service wall",(32,y,12.3),(136,.6,24.6),steel,.04)
    # Two layers of shallow wall relief, clear of the ramp.
    for i in range(8):
        y = -33.8+8.22*i
        for z,h in [(3.47,6.82),(19.6,9.27)]:
            pad("End panels",(-35.66,y,z),(.31,8.08,h),plate,.064)
            for s in (-1,1):
                pad("Reveal",(-35.89,y+s*3.58,z),(.14,.33,h-.41),titanium)
        for z in (6.28,16.1):
            pad("Trench",(-35.92,y,z),(.31,8.15,.68),ink)
            pad("Lighting",(-36.09,y,z),(.13,7.93,.105),light)
        for j in range(8):
            pad("Slats",(-35.87,y,1.4+.31*j),(.14,6.7,.16),ink)
    for y in (-29,-17,20.8):
        ribs((-35.58,y,0),(0,1,0),(-1,0,0))
    # Glacier's nearer shuttle hides low paint from the turn. Use the upper clear area beside the rib.
    y, z, size = (1.6,11.74,2.28) if D else (9.8,13.14,1.66)
    lettering("MACHINE SHOP", "west", (-35.512,y,z),size,pearl)
    lettering(ST["label"].upper()+"    /    01", "west",(-35.512,y,z-2.19),1.06 if D else .88,pearl)
    for y in (-21,8,20):
        area("Face wash",(-43,y,18),(-35,y,9),2900,tint,10,4)
    # The long wall faces the gallery. Structural graphics stay on the wall.
    for s in (-1,1):
        for x in range(-31,97,8):
            y = s*37.31
            for z,h in [(3,5.93),(18.8,10.93)]:
                pad("Spandrel",(x,y,z),(7.83,.17,h),plate,.058)
                pad("Mullion",(x-3.72,y-s*.28,z),(.37,.42,h),steel,.058)
            for z in (2.1,13.56,20.98):
                pad("Channel",(x,y-s*.24,z),(7.93,.21,.55),ink)
                pad("Linear diffuser",(x,y-s*.371,z),(7.54,.107,.148),light if z<18 else led)
            for j in range(6):
                pad("Upper vents",(x-2.9+1.13*j,y-s*.189,17.23),(.87,.27,4),steel)
            if s<0:
                pad("Tool cabinet",(x,-35.39,1.7),(6.8,2.63,3.4),steel,.146)
                for j in range(6):
                    pad("Tool drawer",(x,-34, .43+.455*j),(6.41,.14,.39),plate)
                    pad("Handle",(x,-33.85,.43+.455*j),(2.14,.17,.072),titanium)
                for k in (-1,1):
                    pad("Cabinet edge",(x+k*3.22,-33.91,1.82),(.08,.091,2.75),light)
    for i in (-26,-13,13,26,41,54,82,94):
        ribs((i,-37.4,0),(1,0,0),(0,1,0))
    for x,name in [(-3,"ASSEMBLY"),(68,"BERTH   01")]:
        lettering(name,"north",(x,-37.39,10.35),2.4,pearl)
    for x in [-27,5,37,69,90]:
        area("Side wash",(x,-26,18),(x,-37,9),4500,tint,15,7)
    for y in (-28,-14,0,14,28):
        ribs((98.5,y,0),(0,1,0),(-1,0,0))


def roof():
    section("15 | Recessed service tracks")
    pad("Shop ceiling",(32,0,25),(136,76,.8),ink,.05)
    for x in range(-31,97,8):
        pad("Deck beam",(x+3.8,0,24.05),(.69,74.64,1.04),plate)
        for s in (-1,1):
            for y in (4,12,20,28):
                pad("Ceiling panels",(x,y*s,24.36),(7,7.83,.4),steel,.065)
            for y in (8.5,17,31):
                pad("Channel",(x,y*s,23.69),(7.76,1.49,1.04),ink)
                pad("Long lamps",(x,y*s,23.138),(6.73,.504,.093),led)
                pad("Hot rail",(x,(y+.79)*s,23.42),(7.97,.144,.325),paint)
    for x in [-25,0,27,52,72,92]:
        for s in (-1,1):
            area("Bay light",(x,s*13,22.64),(x,s*6,0),16500,white,15,8)
        area("Observation light",(x,31,22.7),(x,31,7),5160,(.65,.8,1),13,4)
    for x in (0,64):
        area("Outline",(x+3,-19,15),(x,0,8),9300,(.39,.65,1),18,3)
        area("Shop fill",(x-7,22,11),(x,0,7),5300,(.79,.87,1),12,6)
        area("Livery",(x+14,12,21),(x,0,7),11150,white,7,13)
        area("Canopy bounce",(x-19,-7,12),(x,0,6),5300,tint,12,4)


def supports():
    # Find low contacts on the actual wing skins. Pairs branch out from a single jack.
    hull = bpy.data.objects["Shell | cockpit opening"]
    hits = []
    for s in (-1,1):
        for x in (-6,4 if D else 1):
            for y in ([12.5,11,9.6,8,7] if D else [9,8,7,6,5]):
                tips = []
                for dx in (-1.21,1.21):
                    ok, v, _, _ = hull.ray_cast((x+dx,y*s,-24),(0,0,1))
                    if ok:
                        tips.append((x+dx,y*s,v.z+ST["lift"]))
                if len(tips)==2 and min(p[2] for p in tips)>3.06:
                    break
            if len(tips)!=2:
                continue
            hits.extend(tips)
            top = max(2.01,min(v[2] for v in tips)-1.77)
            bar("Outrigger",(x,s*6.1,1.28),(x,s*y,1.28),2.06,1.02,plate,.157)
            pad("Hydraulic foot",(x,s*y,1.82),(2.71,1.55,.45),steel,.063)
            bar("Cylinder",(x,s*y,1.73),(x,s*y,top),.81,.92,titanium,.08)
            pad("Collar",(x,s*y,top),(1.54,1.28,.32),paint,.075)
            for a,b,c in tips:
                if D:
                    bar("Fork",(x,b,top),(a,b,c-.26),.75,.68,paint,.089)
                    bar("Branch inlay",(x,b+s*.409,top),(a,b+s*.409,c-.26),.104,.134,light)
                else:
                    arc = [(x+(a-x)*sin(j*pi/32),b,top+(c-.26-top)*(1-cos(j*pi/32))) for j in range(17)]
                    paths("Curved shoe",arc,.343,bone)
                    paths("Cradle return",[(u,v+.332*s,z) for u,v,z in arc],.061,light)
                pad("Pivot",(a,b,c-.33),(.78,1,.34),titanium,.074)
                pad("Isolation pad",(a,b,c-.115),(.877,.935,.25),ink,.056)
    assert len(hits)==8, hits
    return hits


def craft():
    hardware = section("16 | Carrier trolley")
    with bpy.data.libraries.load(str(BASE),link=False) as (_,dst):
        dst.collections = GROUPS[:]
        dst.objects = ["Pilot | key","Pilot | edge","Pilot | bounce"]
    for c in dst.collections:
        kit.scene.collection.children.link(c)
    for o in dst.objects:
        hardware.objects.link(o)
        o.location.z += ST["lift"]
        o.data.energy *= 3.85
    pad("Keel",(0,0,.99),(32,19,1.19),ink,.11)
    pad("Deck",(0,0,1.64),(31.6,17.6,.44),plate,.11)
    pad("Inner bed",(0,0,2.23),(24,7.2,.82),steel,.079)
    for s in (-1,1):
        pad("Side sill",(0,s*9.65,1.22),(34,1.7,1.75),paint,.18)
        pad("Side strip",(0,s*10.52,1.49),(31,.084,.115),light)
        pad("Tie",(s*16.23,0,1.04),(.86,18,1.55),plate,.17)
        for i in range(-3,4):
            for r,off,mat in [(.682,10.44,ink),(.496,10.8,titanium),(.35,10.89,steel),(.164,10.99,light)]:
                paths("Wheel",[(i*4.8,s*off,.711),(i*4.8,s*(off+.235),.711)],r,mat)
            if i<3:
                pad("Flush latch",(i*4.8+2.4,s*10.52,1.08),(2.46,.12,.376),steel)
                for n in range(9):
                    pad("Fins",(i*4.8+1.5+.224*n,s*10.606,1.08),(.115,.071,.293),plate)
    hits = supports()
    flush()
    root = obj(CART,None,(0,0,0))
    for o in list(hardware.objects):
        if o!=root:
            o.parent = root
    for c in dst.collections:
        for o in c.objects:
            assert o.parent is None
            o.parent = root
            o.location.z += ST["lift"]
    # Two still states for inspection. No flight or moving crew.
    scene = kit.scene
    scene.frame_start, scene.frame_end = 1,2
    for frame,x in [(1,0),(2,64)]:
        scene.timeline_markers.new("Work bay" if frame==1 else "Parked",frame=frame)
        root.location.x = x
        root.keyframe_insert(data_path="location",frame=frame)
        for part in [*bpy.data.collections[PILOT].objects,*dst.objects]:
            for prop in ("hide_render","hide_viewport"):
                setattr(part,prop,frame==1)
                part.keyframe_insert(data_path=prop,frame=frame)
    scene.frame_set(2)
    return hits


def views():
    section("17 | Standing views")
    camera("hangar",(-85.5,CROSS+1,1.64),(-85.5,CROSS+41,7.41),82)
    camera("approach",(-85.5,25,1.64),(-53,21,7.32),82)
    camera("ramp",(-69,31,1.64+80/42),(-39,24,9.85),82)
    camera("shop",(-13,31,9.64),(0,0,ST["lift"]-.32),82)
    eye = (64,31,9.64)
    camera("berth",eye,(64,0,ST["lift"]+.12),82)
    camera("pilot",eye,HELMET,20)
    kit.scene.camera = bpy.data.objects["View | berth"]
    for screen in bpy.data.screens:
        for field in screen.areas:
            if field.type=="VIEW_3D":
                field.spaces.active.region_3d.view_perspective='CAMERA'
                field.spaces.active.overlay.show_overlays = False
                field.spaces.active.clip_end = 500


def configure():
    kit.configure()
    sc = kit.scene
    sc.cycles.seed = 25
    sc.view_settings.exposure = -2.15
    if TAG.startswith("draft-"):
        sc.render.resolution_percentage=60
        sc.cycles.samples=9
    else:
        sc.cycles.samples=40
    sc.cycles.max_bounces=6


def check(scene):
    scene.frame_set(1)
    assert all(o.hide_render for o in bpy.data.collections[PILOT].objects) and bpy.data.objects[CART].location.x==0
    scene.frame_set(2)
    assert not any(o.hide_render for o in bpy.data.collections[PILOT].objects) and bpy.data.objects[CART].location.x==64
    assert all(i.packed_file for i in bpy.data.images if i.source=="FILE" and i.users)
    assert not any(o.library for o in bpy.data.objects)
    deps = bpy.context.evaluated_depsgraph_get()
    assert (bpy.data.objects["Helmet | shell"].matrix_world.translation-HELMET).length < .001
    eye = bpy.data.objects["View | pilot"].location
    trace = []
    for offset in ((0,0,0),(0,.196,-.286)):
        origin = eye.copy()
        direction = (HELMET+VEC(offset)-origin).normalized()
        for j in range(2):
            hit,pt,n,_,o,_ = scene.ray_cast(deps,origin,direction,distance=35)
            assert hit
            trace.append(o.name)
            if j==0:
                assert o.name=="Canopy | port to starboard", trace
            else:
                assert o.name in bpy.data.collections[PILOT].objects, trace
            origin = pt+.0001*direction
    # Check a 1.6 m wide sample of the path overhead to 3 m above each step.
    count = 0
    for a,b in [((-122,CROSS,0),(-85.5,CROSS,0)),((-85.5,CROSS,0),(-85.5,31,0)),
                ((-85.5,31,0),(-79,31,0)),((-79,31,0),(-37,31,8)),((-37,31,8),(64,31,8))]:
        step = VEC(b)-VEC(a)
        n = int(step.length*2)+1
        across = VEC((-step.y,step.x,0)).normalized()
        for i in range(n+1):
            for d in (-.8,0,.8):
                origin = VEC(a)+step*(i/n)+across*d+VEC((0,0,.06))
                hit,_,_,_,ob,_ = scene.ray_cast(deps,origin,(0,0,1),distance=2.94)
                assert not hit, (ob.name,list(origin))
                count += 1
    words, sightlines = [], 0
    for o in scene.objects:
        if o.type=="FONT":
            assert o.data.extrude==0 and o["mount"] in ("west","north")
            if o["mount"]=="west":
                for view in ("approach", "ramp"):
                    start = bpy.data.objects["View | "+view].location
                    for u in (-.5,-.25,0,.25,.5):
                        for v in (-.5,0,.5):
                            target = o.matrix_world @ VEC((u*o.dimensions.x,v*o.dimensions.y,.025))
                            ray = target-start
                            hit,_,_,_,ob,_ = scene.ray_cast(deps,start,ray.normalized(),distance=ray.length)
                            assert not hit, (view,o.name,ob.name,list(target))
                            sightlines += 1
            for i in (-.5,0,.5):
                normal = o.matrix_world.to_3x3() @ VEC((0,0,1))
                loc = o.matrix_world @ VEC((i*o.dimensions.x,0,-.001))
                hit,_,_,_,wall,_ = scene.ray_cast(deps,loc,-normal,distance=.02)
                assert hit and wall.name.split('.')[0] in ("Shop wall","Service wall"),o.name
            words.append(o.data.body)
    assert len(words)==4
    return dict(glassAndCrew=trace,wallPaint=words,walkSamples=count,paintSightlines=sightlines)


def build():
    assert digest(BASE)==COPY["blendSha256"]
    assert len(set(VIEWS))==len(VIEWS) and set(VIEWS)<={"hangar","approach","ramp","shop","berth","pilot"}
    OUT.mkdir(parents=True,exist_ok=False)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    kit.scene = scene = bpy.context.scene
    kit.CENTER = VEC((0,0,0))
    scene.name = ST["label"]+" | Crew route"
    scene.world = bpy.data.worlds.new("Shipboard")
    bg = scene.world.node_tree.nodes.get("Background")
    bg.inputs["Color"].default_value=(.056,.084,.139,1)
    bg.inputs["Strength"].default_value=.38
    colors()
    paving()
    ramp()
    hangar()
    walls()
    roof()
    hits = craft()
    views()
    configure()
    bpy.context.view_layer.update()
    checks = check(scene)
    bpy.ops.wm.save_as_mainfile(filepath=str(NATIVE),copy=True,relative_remap=True)
    record("scene",NATIVE,inputSha256=COPY["blendSha256"],supports=hits,checks=checks)
    bpy.ops.wm.open_mainfile(filepath=str(NATIVE),load_ui=False,use_scripts=False)
    kit.scene = scene = bpy.context.scene
    configure()
    assert check(scene)==checks
    for view in VIEWS:
        scene.frame_set(1 if view in {"hangar","ramp","approach","shop"} else 2)
        scene.camera = bpy.data.objects["View | "+view]
        path = OUT/(view+".png")
        assert not path.exists()
        scene.render.filepath = str(path)
        bpy.ops.render.render(write_still=True)
        assert path.is_file()
        record(view,path,frame=scene.frame_current,eye=list(scene.camera.location),
               fieldDegrees=round(scene.camera.data.angle*180/pi),device=scene.cycles.device,
               samples=scene.cycles.samples,percent=scene.render.resolution_percentage)
    assert digest(BASE)==COPY["blendSha256"]
    print("ROOMS",KEY,TAG,VIEWS,checks)


if __name__=="__main__":
    build()
