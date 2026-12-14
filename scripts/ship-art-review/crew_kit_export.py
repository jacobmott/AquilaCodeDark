"""Blender 5.3. Bake the approved rooms and fighters to new, isolated Unreal kits.

blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P ... -- <fresh-output-folder>
No writes to the source scenes. Everything uses a common origin, X forward and Y port.
"""
from datetime import datetime, timezone
from pathlib import Path
import hashlib
import json
import math
import os
import re
import struct
import sys

import bpy
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
from mathutils.geometry import barycentric_transform

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).parent))
from fighter_studio_fit import split_part

ROOT = Path(__file__).resolve().parents[2]
STUDY = ROOT / "Docs/Testing/native-crew-room-study.json"
SEATS = ROOT / "Docs/Testing/native-fighter-pilot-study.json"
OUT = Path(sys.argv[sys.argv.index("--")+1]).resolve()
ORIGIN = Vector((0,0,0))
UP = Vector((0,0,1))


def sha(f):
    return hashlib.sha256(f.read_bytes()).hexdigest()


def flat(name, rgb, metal, rough, emission=0., opacity=1.):
    m = bpy.data.materials.new(name)
    node = m.node_tree.nodes.get("Principled BSDF")
    p = node.inputs
    p['Base Color'].default_value = (*rgb,1)
    p['Roughness'].default_value = rough
    p['Metallic'].default_value = metal
    if emission:
        p['Emission Color'].default_value = (*rgb,1)
        p['Emission Strength'].default_value = emission
    if opacity<1:
        p['Alpha'].default_value = opacity
        m.surface_render_method = 'BLENDED'
    return m


def simplify(m):
    if m.name.startswith("tripo_material_"):
        return m
    if m.name.startswith("Canopy |"):
        return flat("FlightGlass",(.24,.51,.68),.08,.16,0.,.14)
    p=m.node_tree.nodes.get("Principled BSDF").inputs
    name="Finish_"+re.sub("[^a-zA-Z0-9]+","_",m.name)
    glow=p["Emission Strength"].default_value
    if m.name.startswith("Flight |"):
        glow=max(glow,.34)
    return flat(name, tuple(p["Base Color"].default_value[:3]),p["Metallic"].default_value,
                p["Roughness"].default_value,min(glow,2.2))


def ring(label, material, sections, point, steps=48):
    verts=[point(i*math.tau/steps,*s) for s in sections for i in range(steps)]
    faces=[]
    for row in range(len(sections)-1):
        for i in range(steps):
            a=row*steps+i
            b=row*steps+(i+1)%steps
            faces.append((a,b,b+steps,a+steps))
    data=bpy.data.meshes.new(label)
    data.from_pydata(verts,[],faces)
    data.materials.append(material)
    data.update()
    for f in data.polygons:
        f.use_smooth=True
    return data


def detail(delta, shell):
    # A dark continuous gasket covers irregular paint below the approved coaming.
    center=Vector(seat["helmetCenter"])
    dark=flat("InsetGraphite",(.017,.026,.041),.48,.36)
    alloy=flat("InsetLip",(.48,.33,.153) if delta else (.39,.58,.77),.65,.22)
    color=(1.,.295,.026) if delta else (.026,.49,1.)
    light=flat("InsetLight",color,.08,.28,1.8)
    def lip(t, r, dz):
        x,a,b=(-.40,7.20,2.46) if delta else (.40,6.15,2.38)
        x+=a*r*math.cos(t)
        y=b*r*math.sin(t)
        base=(-1.37-.21*x-.009*x*x+.254*(1+math.sin(math.atan((x-2.25)/.94)))
              if delta else -1.04-.202*x+.21*(x/6)**2)
        # Span the scanned paint with a continuous fairing. Following individual
        # scan triangles here broke the pinstripe into a ragged line in the game.
        depth=.106+.74*math.sin(t)**4
        if delta:
            depth+=.39*max(0.,math.cos(t))**3
        return center+Vector((x,y,base-depth+dz))
    rim=[ring("Skirt",dark,[(1.215,-2.52),(1.218,-1.55),(1.211,-.95),(1.188,-.49),
                            (1.142,-.18),(1.11,-.06),(1.092,-.021),(1.073,-.009),
                            (1.032,.003),(1.016,-.15)],lip,192),
         ring("Pinstripe",alloy,[(1.137,-.142),(1.131,-.11),(1.122,-.082)],lip,192)]
    # Decorative wing inlays. Local effect anchors and game transforms derive from the same face.
    x,y,z,slope,r=(7.54,7.,-2.23,1.94,.44) if delta else (4.31,7.75,-1.73,1.68,.295)
    wings=[]
    for side in (1,-1):
        hit,p,_,_=shell.ray_cast((24,side*y,z),(-1,0,0))
        assert hit and .01<x-p.x<.25, (side,x,p)
        def face(t, radius, depth):
            dy=math.cos(t)*radius*r
            return (x+depth-slope*side*dy,side*y+dy,z+r*math.sin(t))
        wings.append([ring("Recess",dark,[(1.24,-.78),(1.18,-.018),(1.09,.07),
                          (.85,.07),(.71,-.015),(.002,-.015)],face),
                      ring("Bezel",alloy,[(1.12,.073),(.99,.127),(.88,.094),(.84,.065)],face),
                      ring("Source",light,[(.62,.002),(.48,.013),(.41,.013)],face),
                      ring("Emitter",dark,[(.42,.006),(.32,.03),(.001,.03)],face)])
    return rim,wings,[x,y,z]


def make_mesh(label, parts, offset=ORIGIN):
    """Resolve bevels, mirrored normals and scene transforms before a single-mesh glTF export."""
    group=[]
    for part in parts:
        if isinstance(part,bpy.types.Mesh):
            data=part.copy()
        else:
            if part.type not in ('MESH','CURVE','FONT'):
                continue
            ev=part.evaluated_get(deps)
            data=bpy.data.meshes.new_from_object(ev,depsgraph=deps)
            data.transform(Matrix.Translation(offset) @ ev.matrix_world)
            for i,m in enumerate(data.materials):
                if m not in materials:
                    materials[m]=simplify(m)
                data.materials[i]=materials[m]
        if not data.polygons:
            continue
        ob=bpy.data.objects.new("Bake",data)
        baked.objects.link(ob)
        group.append(ob)
    bpy.ops.object.select_all(action='DESELECT')
    for ob in group:
        ob.select_set(True)
    target=group[0]
    bpy.context.view_layer.objects.active=target
    if len(group)>1:
        assert 'FINISHED' in bpy.ops.object.join()
    target.name=target.data.name=label
    assert target.name==label
    return target


def bake(case):
    global seat,deps,baked,materials
    key=case["key"]
    delta=key=="delta-tree"
    name="Delta" if delta else "Glacier"
    kit=name+"Crew"
    seat=json.loads(SEATS.read_bytes())["stations"][key]
    source=ROOT/case["folder"]/"crew.blend"
    assert sha(source)==case["blendSha256"]
    bpy.ops.wm.open_mainfile(filepath=str(source),load_ui=False,use_scripts=False)
    scene=bpy.context.scene
    scene.frame_set(2)
    baked=bpy.data.collections.new(kit)
    scene.collection.children.link(baked)
    materials={}
    groups={c.name[:2]:list(c.objects) for c in bpy.data.collections}
    shell=bpy.data.objects["Shell | cockpit opening"]
    canopy=bpy.data.objects["Canopy | port to starboard"]
    # Keep small details legible without exporting studio tessellation.
    for n in ("01","02","03","11","12","14","15","16"):
        for o in groups[n]:
            if o.type=="CURVE":
                o.data.bevel_resolution=1
            if o.type!="MESH" or o==shell:
                continue
            for m in o.modifiers:
                if m.type=='BEVEL':
                    m.segments=1 if n[0]=='1' else 2
            if n in ("01","02","03") and len(o.data.polygons)>500:
                m=o.modifiers.new("Runtime density","DECIMATE")
                m.ratio=.26 if o==canopy else .18 if n=='03' else .44
    bpy.context.view_layer.update()
    deps=bpy.context.evaluated_depsgraph_get()
    rim,wings,anchors=detail(delta,shell)
    base=-shell.matrix_world.translation
    cabin=[o for o in groups["01"] if o!=shell]+groups["02"]
    craft=make_mesh("FighterHull",[shell,*cabin,*rim,*wings[0],*wings[1]],base)
    crew=make_mesh("Pilot",groups["03"],base)
    # Preserve the original three assembly joints, with an empty seat during assembly.
    skin=shell.data
    skin.calc_loop_triangles()
    coords=[v.co.copy() for v in skin.vertices]
    tris=[(tuple(t.vertices),tuple(t.loops)) for t in skin.loop_triangles]
    ns=[n.vector.copy() for n in skin.corner_normals]
    tree=BVHTree.FromPolygons(coords,[t[0] for t in tris],all_triangles=True)
    def normal(v):
        hit,n,i,_=tree.find_nearest(v)
        vi,li=tris[i]
        mapped=barycentric_transform(hit,*(coords[k] for k in vi),*(ns[k] for k in li))
        return mapped.normalized() if mapped.length_squared>.000001 else n
    inside=flat("CutSurface",(.052,.041,.039),.54,.77)
    planes=[(Vector((0,s*shell.dimensions.y*.16,0)),Vector((.065,s,.17)).normalized()) for s in (1,-1)]
    def cut(p):
        return split_part(shell,baked,"Cut",p,inside,normal).data
    parts=[craft,crew,make_mesh("FighterBody",[cut(planes),*cabin,*rim],base)]
    for label,(point,axis),insert in zip(("FighterPort","FighterStarboard"),planes,wings):
        parts.append(make_mesh(label,[cut([(point,-axis)]),*insert]))
    def select(n, names, exclude=False):
        return [o for o in groups[n] if (o.name.split('.')[0] in names)!=exclude]
    parts.append(make_mesh("Cradle",groups["16"],Vector((-64,0,0))))
    parts.append(make_mesh("Landing",groups["11"]))
    parts.append(make_mesh("ShopLiner",select("14",{"Shop wall","Return partition","Upper hull","Hull corner",
        "Service wall","Wall paint | BERTH   01"},True)+select("15",{"Shop ceiling"},True)))
    parts.append(make_mesh("Guide",select("10",{"Inlaid dark joint","Guide paint","Guide filament"}),UP*.051))
    # The carrier entrance stays open. Only the backing directly beside the ramp gets ribs.
    backing=make_mesh("Ribs",select("12",{"Fork","Swept fins","Cold seam","Inset bank","Heat exchange",
                                         "Grazing strip","Service recess","Riser","Beacon"}))
    import bmesh
    bm=bmesh.new()
    bm.from_mesh(backing.data)
    bmesh.ops.delete(bm,geom=[v for v in bm.verts if v.co.x < -90. or v.co.x > -50.],context='VERTS')
    bm.to_mesh(backing.data)
    bm.free()
    parts.append(backing)
    bpy.context.view_layer.update()
    bpy.ops.object.select_all(action='DESELECT')
    meshes={}
    for o in parts:
        o.select_set(True)
        o.data.calc_loop_triangles()
        meshes[o.name]=dict(triangles=len(o.data.loop_triangles),
                             low=list(o.bound_box[0]),high=list(o.bound_box[6]))
    bpy.context.view_layer.objects.active=craft
    out=OUT/(kit+".glb")
    assert not out.exists()
    assert 'FINISHED' in bpy.ops.export_scene.gltf(filepath=str(out),export_format="GLB",use_selection=True,
        export_apply=True,export_extras=False,export_cameras=False,export_lights=False,export_animations=False)
    raw=out.read_bytes()
    gltf=json.loads(raw[20:20+struct.unpack_from('<I',raw,12)[0]])
    assert len(gltf['meshes'])==len(parts)
    assert any(m.get('alphaMode')=='BLEND' and m['name']=='FlightGlass' for m in gltf['materials'])
    assert sha(source)==case["blendSha256"]
    record=dict(source=case["folder"],sourceSha256=sha(source),sha256=sha(out),meshes=meshes,flash=anchors,
                helmet=seat["helmetCenter"],exporter=sha(Path(__file__)))
    (OUT/(kit+".json")).write_text(json.dumps(record,indent=2)+"\n",encoding='utf8')
    rel=lambda p:Path(os.path.relpath(p,OUT)).as_posix()
    job=dict(id="aquila-crew-"+OUT.name+"-"+key,model="Blender "+bpy.app.version_string,provider="local",
             inputs=[dict(path=rel(source),role="Approved crew scene"),dict(path=rel(Path(__file__)),role="Exporter")],
             created_at=datetime.now(timezone.utc).isoformat(),status="succeeded",outputs=[out.name],prompt=None,
             settings=record,note="Local mesh conversion for the Aquila Windows build. No external generation.")
    (OUT/(kit+".ledger-record.json")).write_text(json.dumps(
        dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]),indent=2),encoding='utf8')
    print(kit,[(k,v["triangles"]) for k,v in meshes.items()],flush=True)


if __name__=="__main__":
    OUT.mkdir(exist_ok=False,parents=True)
    for record in json.loads(STUDY.read_bytes())["copies"]:
        bake(record)
