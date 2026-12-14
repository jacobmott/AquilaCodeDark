"""Local Blender-only cockpit comparison on fresh copies of the two fitted fighters.

Run from the repo root with Blender 5.3 in background, factory startup, autoexec
disabled and --python-exit-code 1. After the script supply -- ship-key fresh-tag
followed by shot names. Never point the output at a game or fitted asset.
"""
from datetime import datetime, timezone
import hashlib
import json
import os
from math import atan, cos, pi, radians, sin, sqrt, tan
from pathlib import Path
import re
import sys

import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[2]
STUDY = ROOT / "Docs/Testing/native-fighter-pilot-study.json"
SPEC = json.loads(STUDY.read_bytes())
KEY, TAG, *SHOTS = sys.argv[sys.argv.index("--") + 1:]
STATION = SPEC["stations"][KEY]
SOURCE = json.loads((ROOT / SPEC["artManifest"]).read_bytes())["ships"][KEY]["studio"]["editable"]
ORIGINAL = ROOT / SOURCE["path"]
DELTA = KEY == "delta-tree"
CENTER = Vector(STATION["helmetCenter"])
assert re.fullmatch(r"[a-z0-9-]{1,36}", TAG)
OUT = ROOT / "Assets/ShipConcepts/cockpit-study-r22" / KEY / TAG
NATIVE = OUT / "cockpit.blend"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def group(name):
    c = bpy.data.collections.new(name)
    scene.collection.children.link(c)
    return c


def solid(name, color, metal=0., rough=.4, glow=0.):
    m = bpy.data.materials.new(name)
    m.diffuse_color = (*color, 1)
    p = m.node_tree.nodes.get("Principled BSDF")
    p.inputs["Base Color"].default_value = (*color, 1)
    p.inputs["Roughness"].default_value = rough
    p.inputs["Metallic"].default_value = metal
    if glow:
        p.inputs["Emission Color"].default_value = (*color, 1)
        p.inputs["Emission Strength"].default_value = glow
    return m


def canopy_shader():
    # A thin, non-refracting shell. Keep reflected highlights near the rim.
    m = solid("Canopy | thin coated acrylic", (.8, .91, .98), .83, .13)
    n, links = m.node_tree.nodes, m.node_tree.links
    mix = n.new("ShaderNodeMixShader")
    mix.location = (340, 130)
    tint = n.new("ShaderNodeBsdfTransparent")
    tint.location = (80, 290)
    tint.inputs[0].default_value = (.985, .948, .894, 1) if DELTA else (.867, .952, 1, 1)
    fr = n.new("ShaderNodeFresnel")
    fr.location = (65, 480)
    fr.inputs["IOR"].default_value = 1.37
    links.new(fr.outputs[0], mix.inputs[0])
    links.new(tint.outputs[0], mix.inputs[1])
    links.new(n.get("Principled BSDF").outputs[0], mix.inputs[2])
    n.get("Material Output").location = (570, 120)
    links.new(mix.outputs[0], n.get("Material Output").inputs[0])
    m.diffuse_color = (.45, .80, .98, .13)
    return m


def obj(name, data, loc, mat=None):
    o = bpy.data.objects.new(name, data)
    current.objects.link(o)
    o.location = CENTER + Vector(loc)
    if mat:
        data.materials.append(mat)
    return o


def mesh(name, points, faces, mat, loc=(0, 0, 0), smooth=True):
    data = bpy.data.meshes.new(name)
    data.from_pydata(points, [], faces)
    data.update()
    if smooth:
        data.polygons.foreach_set("use_smooth", [True]*len(faces))
    return obj(name, data, loc, mat)


def grid(name, fn, mat, cols, rows, wrap=False, reverse=False, loc=(0, 0, 0)):
    stride = cols if wrap else cols + 1
    verts = [fn(i/cols, j/rows) for j in range(rows+1) for i in range(stride)]
    faces = []
    for j in range(rows):
        for i in range(cols):
            a = i + j*stride
            b = (i+1) % stride + j*stride
            quad = (a, b, b+stride, a+stride)
            faces.append(quad[::-1] if reverse else quad)
    return mesh(name, verts, faces, mat, loc)


def box(name, pos, size, mat, bevel=.02, rot=(0, 0, 0)):
    x, y, z = (v*.5 for v in size)
    vertices = [(a*x, b*y, c*z) for c in (-1, 1) for a, b in ((-1,-1),(1,-1),(1,1),(-1,1))]
    faces = [(3,2,1,0), (4,5,6,7), (0,1,5,4), (1,2,6,5), (2,3,7,6), (3,0,4,7)]
    o = mesh(name, vertices, faces, mat, pos, False)
    o.rotation_euler = rot
    if bevel:
        mod = o.modifiers.new("Soft edges", "BEVEL")
        mod.width, mod.segments = min(bevel, .48*min(size)), 4
        mod.harden_normals = True
        o.modifiers.new("Panel normals", "WEIGHTED_NORMAL")
    return o


def egg(name, pos, size, mat, rot=(0,0,0)):
    def surface(u, v):
        a, b = u*2*pi, (v-.5)*(pi-.001)
        return size[0]*cos(a)*cos(b), size[1]*sin(a)*cos(b), size[2]*sin(b)
    o = grid(name, surface, mat, 40, 24, True, loc=pos)
    o.rotation_euler = rot
    return o


def tube(name, path, radius, mat, closed=False):
    data = bpy.data.curves.new(name, "CURVE")
    data.dimensions, data.bevel_depth, data.bevel_resolution = '3D', radius, 3
    data.use_fill_caps = True
    spline = data.splines.new("POLY")
    spline.points.add(len(path)-1)
    for p, pos in zip(spline.points, path):
        p.co = (*pos, 1.)
    spline.use_cyclic_u = closed
    return obj(name, data, (0, 0, 0), mat)


def sleeve(name, start, end, radii, mat):
    a, b = Vector(start), Vector(end)
    delta = b-a
    def fn(u, v):
        r = radii[round(v*(len(radii)-1))]
        return r*cos(2*pi*u), r*sin(2*pi*u), v*delta.length
    o = grid(name, fn, mat, 28, len(radii)-1, True, loc=a)
    o.rotation_mode = "QUATERNION"
    o.rotation_quaternion = delta.to_track_quat('Z','Y')
    return o


# Stations use the proposed helmet center as the local origin. Blender +Y is port.
X0, A, B = (-.40, 7.20, 2.46) if DELTA else (.40, 6.15, 2.38)


def base(x):
    if DELTA:
        return -1.37-.21*x-.009*x*x+.254*(1+sin(atan((x-2.25)/.94)))
    return -1.04-.202*x+.21*(x/6)**2


def recess(hull):
    """Clip only the canopy patch. Interpolate UV seams and original corner normals at the cut."""
    old = hull.data
    coords = [v.co.copy() for v in old.vertices]
    def field(v):
        x, y, z = v-CENTER
        r = sqrt(((x-X0)/A)**2+(y/B)**2)
        return min(1.006-r, (z-base(x)+1.72)/4)
    levels = [field(v) for v in coords]
    uv = old.uv_layers.active.data
    norms = old.corner_normals
    faces, uvs, ns, edges = [], [], [], {}
    unchanged = 0
    for face in old.polygons:
        ids = list(face.vertices)
        if all(levels[i] > 0 for i in ids):
            continue
        if all(levels[i] <= 0 for i in ids):
            unchanged += 1
        new, newuv, newnorm = [], [], []
        loops = list(face.loop_indices)
        for j, i in enumerate(ids):
            k = ids[j-1]
            p, q = loops[j-1], loops[j]
            if (levels[k] > 0) != (levels[i] > 0):
                t = levels[k]/(levels[k]-levels[i])
                edge = tuple(sorted((k, i)))
                if edge not in edges:
                    edges[edge] = len(coords)
                    coords.append(coords[k].lerp(coords[i],t))
                new.append(edges[edge])
                newuv.append(uv[p].uv.lerp(uv[q].uv,t))
                newnorm.append(norms[p].vector.lerp(norms[q].vector,t).normalized())
            if levels[i] <= 0:
                new.append(i)
                newuv.append(uv[q].uv.copy())
                newnorm.append(norms[q].vector.copy())
        if len(new) >= 3:
            faces.append(new)
            uvs.extend(newuv)
            ns.extend(newnorm)
    used = sorted(set(i for f in faces for i in f))
    lookup = {k:i for i,k in enumerate(used)}
    o = mesh("Shell | cockpit opening", [coords[i] for i in used],
             [tuple(lookup[k] for k in f) for f in faces], old.materials[0], -CENTER)
    layer = o.data.uv_layers.new(name=old.uv_layers.active.name)
    for dest, val in zip(layer.data, uvs):
        dest.uv = val
    o.data.normals_split_custom_set(ns)
    o.data.update()
    o["unaltered_faces"] = unchanged
    o["source_faces"] = len(old.polygons)
    assert unchanged > .83*len(old.polygons)
    return o


def ring_pos(t, scale, h):
    x = X0+A*scale*cos(t)
    return x, B*scale*sin(t), base(x)+h


def ring(name, profile, mat):
    return grid(name, lambda u,v:ring_pos(u*2*pi, *profile[round(v*(len(profile)-1))]),
                mat, 160, len(profile)-1, True, True)


def canopy():
    def cap(u,v):
        t, a = u*2*pi, (1-v)*pi*.5
        r = .887*sin(a)
        x = X0 + A*r*cos(t)
        height = (2.01+.087*x) if DELTA else (1.62+.087*x)
        return ring_pos(t, r, .095+cos(a)*height)
    grid("Canopy | port to starboard", cap, glass, 160, 56, True)
    ring("Perimeter | flexible seal", [(.854,-.08),(.873,.089),(.89,.141),(.91,.142),(.922,.09)], rubber)
    ring("Perimeter | polished inlay", [(.90,.133),(.91,.155),(.927,.15),(.93,.12)], trim)
    ring("Fairing | shoulder", [(.924,.117),(.94,.135),(.968,.128),(1.004,.076),(1.024,-.04),
                                  (1.052,-.37),(1.073,-.71),(1.080,-1.16),(1.084,-1.95)], pearl)
    ring("Coaming | inner liner", [(.865,.088),(.83,.007),(.795,-.27),(.72,-.6),(.30,-.88),(.001,-.94)], dark)
    for s in (-1,1):
        for i in range(7):
            t0, t1 = .24+i*.39, .24+i*.39+.33
            tube("Sill | recessed strip", [ring_pos(s*(t0+(t1-t0)*j/20),.955,.135) for j in range(21)],
                 .013, lit if i in (1,5) else graphite)
        for t in (.71,1.18,1.75,2.21,2.64):
            tube("Sill | division", [ring_pos(t*s,r,z) for r,z in ((.931,.13),(.97,.132),(1.007,.075),
                 (1.025,-.04),(1.054,-.38),(1.075,-.735),(1.082,-1.16))], .009, rubber)


def build_station():
    # Raised flight station, with the long well visible in front of the seat.
    box("Cockpit well | base", (0,0,-1.40), (5.95,2.37,.60), dark,.29,(0,.15,0))
    box("Station | plinth", (0,0,-1.12), (2.93,1.65,.55), graphite,.19)
    box("Station | support", (-.18,0,-1.42), (1.72,1.28,.98), dark,.13)
    box("Seat | suspension", (-.06,0,-.88), (.68,.61,.23), rubber,.09)
    box("Seat | cushion", (.12,0,-.805), (.51,.5,.114), pad,.054)
    box("Seat | hard shell", (-.255,0,-.416), (.153,.52,1.145), graphite,.073,(0,-.142,0))
    box("Seat | lumbar pad", (-.145,0,-.468), (.15,.442,.61), pad,.07,(0,-.14,0))
    box("Seat | headrest", (-.229,0,-.025), (.13,.334,.338), rubber,.06,(0,-.14,0))
    # Tapered rear shroud joins the seat bolster to the well. The lights sit in its flanges.
    for i in range(6):
        x = -.80-.535*i
        z = -.64+.086*i
        half = .604-.038*i
        box("Back | cover", (x,0,z-.23), (.604,2*half,.79), dark,.107,(0,.159,0))
        box("Back | spine", (x,0,z+.162), (.549,.465,.071), graphite,.034,(0,.159,0))
        for s in (-1,1):
            box("Back | insert", (x,s*(half-.148),z+.168), (.441,.116,.068), rubber,.026,(0,.159,0))
            box("Back | lamp", (x,s*(half-.148),z+.202), (.336,.026,.015), lit,.006,(0,.159,0))
    for s in (-1,1):
        box("Seat | bolster", (-.205,s*.233,-.304), (.183,.086,.79), dark,.041,(0,-.16,0))
        box("Seat | badge", (-.219,s*.28,-.14), (.09,.015,.12), trim,.007,(0,-.14,0))
        box("Seat | shoulder post", (-.238,s*.197,-.029), (.142,.054,.32), graphite,.025,(0,-.164,0))
        box("Seat | edge light", (-.249,s*.229,.015), (.036,.009,.185), lit,.004,(0,-.164,0))
        box("Console | support", (.32,s*.428,-.796), (1.54,.32,.42), dark,.087)
        box("Console | light rail", (.20,s*.586,-.667), (1.10,.012,.015), lit,.005)
        box("Console | keys", (.418,s*.445,-.58), (.86,.204,.034), rubber,.015)
        for j in range(11):
            for k in range(3):
                box("Switch", (.061+.069*j,s*(.385+k*.056),-.554), (.042,.033,.022),
                    (glowwhite if j%3 else lit) if (j+k)%5==0 else graphite,.006)
        # The hands rest on short side controls.
        box("Control pedestal",(.447,.273*s,-.69),(.155,.204,.203),graphite,.039)
        egg("Control swivel",(.44,.242*s,-.596),(.063,.066,.05),rubber)
        sleeve("Control grip", (.44,.242*s,-.62), (.402,.225*s,-.375), [.02,.028,.021,.031,.025], rubber)
        egg("Control cap",(.402,.225*s,-.375),(.026,.026,.013),graphite)
        egg("Control stud",(.395,.225*s,-.365),(.011,.011,.005),accent)
    box("Instrument hood", (.849,0,-.617), (.445,.875,.342), dark,.095,(0,-.21,0))
    for s in (-1,1):
        box("Instrument glass", (.619,s*.174,-.565), (.015,.31,.142), panel,.005,(0,-.31,0))
    for j in range(4):
        box("Nose well | layered cover", (1.33+.53*j,0,-.89-.108*j),
            (.69,1.11-.122*j,.503), graphite if j%2 else dark,.12,(0,.21,0))


def pilot():
    # A seated human, helmet center 0.82 m above the cushion. Face towards +X.
    loops = [(-.79,.065,.13,.078),(-.72,.12,.177,.065),(-.59,.113,.15,.043),
             (-.52,.109,.153,.03),(-.41,.126,.175,.011),(-.305,.13,.203,.002),
             (-.249,.102,.198,-.009),(-.207,.096,.132,-.007),(-.18,.068,.07,0)]
    def body(u,v):
        z, d, w, x = loops[round(v*(len(loops)-1))]
        return x+d*cos(2*pi*u), w*sin(2*pi*u), z
    torso = grid("Pilot | pressure suit", body, suit, 48,len(loops)-1,True)
    torso.modifiers.new("Tailored seams","SUBSURF").levels = 2
    sleeve("Collar | seal", (0,0,-.245),(0,0,-.102),[.073,.105,.106,.092,.089,.067],rubber)
    for z in (-.211,-.187,-.159):
        tube("Collar | rib", [(.098*cos(i*pi/24),.098*sin(i*pi/24),z) for i in range(48)], .008,
             trim if z==-.187 else rubber, True)
    box("Harness | chest unit", (.141,0,-.373),(.059,.128,.149),rubber,.021,(0,.149,0))
    box("Harness | plate", (.173,0,-.355),(.009,.10,.067),porcelain,.004,(0,.149,0))
    for s in (-1,1):
        tube("Harness | wings",[(.18,.036*s,-.34),(.177,.011*s,-.355),(.175,0,-.372)],.004,accent)
        tube("Harness | wings",[(.18,.036*s,-.353),(.176,.016*s,-.362)],.002,dark)
    for i in range(4):
        box("Harness | readout", (.172,.032-i*.021,-.407),(.009,.011,.02),lit if i<3 else dark,.003)
    for s in (-1,1):
        # Curved, padded harness over the shoulders and down to the lap.
        path = [(-.167,.122,-.301),(-.085,.123,-.22),(-.015,.126,-.201),(.057,.116,-.227),
                (.101,.103,-.274),(.12,.09,-.348),(.128,.083,-.43),(.129,.09,-.518),(.15,.102,-.632)]
        for off in (-.015,.0,.015):
            tube("Harness | webbing", [(x,s*(y+off),z) for x,y,z in path],.014,rubber)
        tube("Harness | piping", [(x+.009,s*(y+.008),z+.007) for x,y,z in path],.0049,trim)
        box("Harness | adjuster", (.114,s*.101,-.282), (.035,.067,.053),chrome,.009,(0,.3,s*.14))
        box("Harness | buckle", (.131,s*.102,-.282), (.018,.052,.024),graphite,.006,(0,.3,s*.14))
        # Upper arms, elbows, sleeves, gloves and curled fingers.
        sh, el, wrist = Vector((0,s*.196,-.286)), Vector((.061,s*.235,-.555)), Vector((.345,s*.221,-.458))
        egg("Pilot | shoulder", sh,(.088,.074,.092),porcelain,(0,-.23,0))
        # Carrier crest on the outside of each shoulder.
        egg("Sleeve | insignia",(.007,.265*s,-.28),(.039,.007,.039),graphite)
        for sign in (-1,1):
            path = [(0,.024),(sign*.008,.004),(sign*.024,-.016),(sign*.008,-.009)] if DELTA else [
                (0,.026),(sign*.017,.002),(sign*.019,-.016),(sign*.011,-.006)]
            tube("Sleeve | crest",[(.007+x,.272*s,-.28+z) for x,z in path],.003,accent)
        sleeve("Pilot | upper arm",sh,el,[.067,.071,.061,.062,.051,.057,.053],suit)
        sleeve("Sleeve | patch",sh.lerp(el,.22),sh.lerp(el,.39),[.073,.072,.066],accent)
        sleeve("Sleeve | edge",sh.lerp(el,.392),sh.lerp(el,.432),[.067,.066,.064],porcelain)
        egg("Sleeve | elbow",el,(.066,.055,.058),rubber)
        sleeve("Sleeve | forearm",el,wrist,[.049,.055,.061,.054,.054,.047,.041],suit)
        sleeve("Glove | gauntlet",el.lerp(wrist,.56),wrist,[.057,.058,.052,.048,.045],porcelain)
        sleeve("Glove | wrist lock",el.lerp(wrist,.88),wrist,[.05,.052,.046],graphite)
        egg("Glove | palm",(.388,s*.22,-.435),(.057,.045,.043),rubber,(0,-.34,0))
        for j in range(4):
            egg("Glove | curled finger",(.427-j*.003,s*.222,-.414-.016*j),
                (.022,.033,.010),pad,(0,-.19,0))
        egg("Glove | thumb",(.39,s*.193,-.399),(.041,.016,.016),rubber,(0,.24,s*.5))
        # Thighs, kneepads, shins and boots extend into the footwell.
        hip, knee, ankle = (.075,s*.099,-.699),(.51,s*.133,-.646),(.694,s*.132,-1.039)
        sleeve("Pilot | thigh",hip,knee,[.082,.095,.09,.086,.076,.073],suit)
        egg("Pilot | knee",knee,(.08,.079,.084),suit)
        egg("Pilot | kneepad",(.55,s*.136,-.621),(.058,.065,.063),graphite)
        sleeve("Pilot | shin",knee,ankle,[.069,.072,.076,.06,.052],suit)
        egg("Pilot | flight boot",(.74,s*.125,-1.063),(.134,.067,.071),rubber)
    # White ceramic shell and a continuous mirrored visor with a narrow gasket.
    egg("Helmet | shell",(0,0,0),(.147,.131,.15),porcelain)
    def visor(u,v,edge):
        a=(u-.5)*(2.55 if edge else 2.45)
        lat=(-.347 if edge else -.294)+v*(.729 if edge else .628)-.082*cos(a)
        return (.158+.003*(not edge))*cos(a)*cos(lat), .139*sin(a)*cos(lat), .155*sin(lat)+.003
    grid("Visor | gasket",lambda u,v:visor(u,v,True),rubber,72,24)
    grid("Visor | mirrored faceplate",lambda u,v:visor(u,v,False),mirror,72,24)
    for s in (-1,1):
        for y,r,m in ((.120,.058,rubber),(.131,.048,chrome),(.138,.041,accent),(.144,.03,graphite),(.148,.024,porcelain)):
            egg("Helmet | comms",(-.003,y*s,-.012),(r,.009,r),m)
        egg("Helmet | indicator",(-.002,.157*s,-.012),(.012,.0023,.004),lit)
        tube("Helmet | cheek rail",[(.131,-0+s*.061,-.074),(.09,s*.091,-.076),(.018,s*.12,-.049)],
             .012,graphite)
        tube("Helmet | stripe",[(.149*cos(t)*.966,.035*s,.152*sin(t)*.966)
             for t in [.34+i*.049 for i in range(63)]],.009,accent)
        for j in range(3):
            tube("Helmet | vent",[(.10-.017*j,s*(.094+.009*j),.041),(.092-.017*j,s*(.093+.007*j),.066)],
                 .0034,rubber)
    box("Helmet | chin seal",(.122,0,-.091),(.067,.096,.062),rubber,.028,(0,-.31,0))
    for k in range(3):
        box("Helmet | intake",(.155,0,-.081-.008*k),(.006,.05,.0031),chrome,.001)
    tube("Helmet | air line",[(.129,.032,-.103),(.168,.061,-.164),(.172,.105,-.203),(.155,.132,-.299),
           (.158,.125,-.39),(.147,.13,-.47),(.106,.123,-.50)],.014,rubber)
    egg("Harness | coupling",(.108,.12,-.50),(.032,.036,.035),graphite)
    for i in range(4):
        egg("Harness | ferrule",(.155-.0018*i,.128,-.417-.012*i),(.016,.016,.005),chrome)


def area(name, pos, aim, power, color, width, height=None):
    data = bpy.data.lights.new(name, 'AREA')
    data.energy, data.color = power, color
    data.shape = 'RECTANGLE'
    data.size = width
    data.size_y = width if height is None else height
    o = obj(name, data, pos)
    o.rotation_euler = (Vector(aim)-Vector(pos)).to_track_quat('-Z', 'Y').to_euler()
    return o


def camera(name, pos, target, horizontal, ortho=None):
    data = bpy.data.cameras.new("Lens | "+name)
    data.sensor_fit = "HORIZONTAL"
    data.clip_start, data.clip_end = .015, 400
    if ortho:
        data.type, data.ortho_scale = "ORTHO", ortho
    else:
        data.lens = data.sensor_width/(2*tan(radians(horizontal)/2))
    o = obj("View | "+name, data, pos)
    o.rotation_euler = (Vector(target)-Vector(pos)).to_track_quat('-Z', 'Y').to_euler()
    return o


def studio():
    world = bpy.data.worlds.new("Midnight studio")
    scene.world = world
    bg = world.node_tree.nodes.get("Background")
    bg.inputs["Color"].default_value = (.059,.092,.154,1)
    bg.inputs["Strength"].default_value = .42
    area("Studio | key", (14,9,22), (0,0,-2), 7300, (1,.877,.74), 12, 9)
    area("Studio | soft strip", (4,-17,17), (0,0,-2), 9400, (.57,.78,1), 22, 3)
    area("Studio | rim", (-21,-7,9), (0,0,-3), 10200, (.48,.70,1), 18, 3)
    area("Studio | wash", (-7,22,6), (0,0,-2), 3950, (.7,.85,1), 15, 7)
    area("Pilot | key", (1.67,.57,.68), (0,0,-.25), 54, (1,.885,.755), 1.33, .33)
    edge = area("Pilot | edge", (-1.06,-.82,.09), (0,0,-.15), 44, accent_rgb, .63,.24)
    edge.visible_glossy = False
    area("Pilot | bounce", (.6,-.47,-.325), (0,0,-.08), 3.3, (.40,.78,1), .48,.18)
    # Gallery positions use the real standing eye height and a perpendicular look at the helmet.
    g = SPEC["gallery"]
    eye = (0, -g["lateral"], g["floor"] + g["eyeAboveFloor"] - STATION["lift"] - CENTER.z)
    assert abs(Vector(eye).length-STATION["range"]) < .0002
    camera("gallery", eye, (0,0,0), g["horizontalDegrees"])
    camera("detail", eye, (0,0,0), SPEC["designAssumptions"]["detailDegrees"])
    camera("front", (12.,0,.10), (0,0,-.23), 8.8)
    camera("side", (0,8.,.09), (0,0,-.245), 14.4)
    camera("portrait", (4.6,4.85,2.22), (0,0,-.257), 14.6)
    camera("window", (7.9,9.2,4.2), (0,0,-.405), 22.3)
    camera("whole", Vector((46,38,36))-CENTER, -CENTER, 37, 56 if DELTA else 46)
    camera("plan", Vector((0,0,48))-CENTER, -CENTER, 45, 68 if DELTA else 48)
    scene.camera = bpy.data.objects["View | portrait"]
    for screen in bpy.data.screens:
        for a in screen.areas:
            if a.type == 'VIEW_3D':
                space = a.spaces.active
                space.region_3d.view_perspective = 'CAMERA'
                space.region_3d.view_camera_zoom = 6
                space.overlay.show_overlays = False
                space.shading.color_type = 'MATERIAL'
                space.shading.type = 'MATERIAL'


def configure():
    scene.render.engine = 'CYCLES'
    prefs = bpy.context.preferences.addons["cycles"].preferences
    prefs.compute_device_type = 'OPTIX'
    devices = prefs.get_devices_for_type('OPTIX')
    for gpu in devices:
        gpu.use = gpu.type == 'OPTIX'
    scene.cycles.device = 'GPU' if any(g.use for g in devices) else 'CPU'
    scene.cycles.samples = 28
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 5
    scene.cycles.transparent_max_bounces = 10
    scene.cycles.sample_clamp_indirect = 4.
    scene.cycles.seed = 22
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.render.resolution_percentage = 100
    scene.render.resolution_x = 1600
    scene.render.resolution_y = 900
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.render.filepath = "//review-"
    scene.render.use_overwrite = False
    scene.render.use_persistent_data = True


def record(kind, files, props):
    rel = lambda p: Path(os.path.relpath(p, OUT)).as_posix()
    job = dict(id=f"aquila-unreal-22-{KEY}-{TAG}-{kind}", provider="local", model="Blender "+bpy.app.version_string,
               created_at=datetime.now(timezone.utc).isoformat(), prompt=None, status="succeeded",
               inputs=[dict(path=rel(ORIGINAL if kind=="scene" else NATIVE),role="Local fighter source"),
                       dict(path=rel(STUDY),role="Proposed pilot and observer positions"),
                       dict(path=rel(Path(__file__)),role="Blender modeling and view script")],
               outputs=[rel(f) for f in files], settings=props,
               note="Local editable cockpit study for Aquila. No provider submission.")
    with (OUT/(kind+".ledger-record.json")).open("x",encoding="utf-8") as f:
        json.dump(dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]),f,indent=2)


def shot(name):
    empty, prior = name.startswith("empty-"), name.startswith("prior-")
    view = name.split("-")[-1]
    scene.camera = bpy.data.objects["View | "+view]
    for c in [shell, interior, people]:
        c.hide_render = prior or (c == people and empty)
    bpy.data.collections["Flight hull"].hide_render = not prior
    path = OUT/(name+".png")
    assert not path.exists()
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)
    assert path.is_file()
    record(name, [path], dict(view=view,pilot=not (empty or prior),fittedOriginal=prior,engine="Cycles",
          device=scene.cycles.device,samples=scene.cycles.samples, size=[scene.render.resolution_x,scene.render.resolution_y],
          sha256=digest(path)))


if __name__ == "__main__":
    assert digest(ORIGINAL) == SOURCE["sha256"]
    assert len(SHOTS)==len(set(SHOTS)) and all(re.fullmatch(r"(?:(?:empty|prior)-)?(?:portrait|front|side|window|whole|gallery|detail|plan)", s) for s in SHOTS)
    OUT.mkdir(parents=True,exist_ok=False)
    bpy.ops.wm.open_mainfile(filepath=str(ORIGINAL), load_ui=False, use_scripts=False)
    scene = bpy.context.scene
    scene.name = STATION["label"]+" | cockpit study"
    old = bpy.data.collections["Flight hull"]
    old.hide_render = old.hide_viewport = True
    old["origin"] = SOURCE["sha256"]
    shell, interior, people, lights = map(group,("01 | Hull and canopy","02 | Cockpit","03 | Pilot","04 | Views and lights"))
    accent_rgb = (1,.317,.045) if DELTA else (.043,.55,1)
    pearl = solid("Fairing | pearl", (.68,.615,.489) if DELTA else (.49,.566,.671),.64,.27)
    trim = solid("Trim", (.774,.457,.18) if DELTA else (.28,.547,.81),.79,.21)
    graphite = solid("Graphite", (.052,.077,.10), .65,.31)
    dark = solid("Anodized", (.022,.032,.048),.55,.36)
    rubber = solid("Soft gasket",(.008,.011,.017),.17,.45)
    pad = solid("Seat | fabric",(.067,.083,.096),.08,.66)
    chrome = solid("Shaped metal",(.385,.47,.54),.91,.191)
    glass = canopy_shader()
    lit = solid("Cabin | accents",accent_rgb,.15,.3,2.3)
    glowwhite = solid("Ivory lamps",(.69,.823,1),0,.32,2.5)
    panel = solid("Instruments", (.035,.34,.53),.32,.23,1.2)
    porcelain = solid("Flight | ivory",(.802,.86,.89),.28,.25)
    accent = solid("Flight | enamel", (1,.215,.014) if DELTA else (.012,.26,.733),.28,.24)
    suit = solid("Flight | woven panels",(.56,.079,.009) if DELTA else (.022,.138,.352),.11,.49)
    mirror = solid("Flight | mirrored visor", (.57,.175,.014) if DELTA else (.017,.159,.355),.87,.134)
    current = shell
    modified = recess(bpy.data.objects["FighterHull"])
    canopy()
    current = interior
    build_station()
    current = people
    pilot()
    current = lights
    studio()
    configure()
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=str(NATIVE),copy=True,relative_remap=True)
    assert digest(ORIGINAL) == SOURCE["sha256"]
    record("scene",[NATIVE],dict(inputSha256=SOURCE["sha256"],sha256=digest(NATIVE),script=digest(Path(__file__)),
                                 center=STATION["helmetCenter"],preservedFaces=modified["unaltered_faces"]))
    # Reopen the saved copy so every image verifies what was written.
    bpy.ops.wm.open_mainfile(filepath=str(NATIVE),load_ui=False,use_scripts=False)
    scene = bpy.context.scene
    shell,interior,people = [bpy.data.collections[name] for name in ("01 | Hull and canopy","02 | Cockpit","03 | Pilot")]
    configure()
    for name in SHOTS:
        shot(name)
    assert digest(ORIGINAL)==SOURCE["sha256"]
    print("COCKPIT STUDY",KEY, TAG, SHOTS)
