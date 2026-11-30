"""Two occupied bridge terraces with plated roofs, divided windows and seated instruments."""
from math import cos, pi, sin, sqrt, tau

import bpy
import numpy as np

from dorsal_instrument_study import OUT, Part, arch, finish, low, material, port_view, strip


CENTER = np.array((-104.005, -5.105))
ORIGINAL = "Circular command terraces"
LEVELS = ("Lower command terrace", "Upper command terrace")


def at(r, a, z):
    return (CENTER[0] + r * cos(a), CENTER[1] + r * sin(a), z)


def lathe(part, rows, count=144):
    rings = [[at(r, tau*k/count, z) for k in range(count)] for r, z, _ in rows]
    strip(part, rings, lambda i, j: rows[i][2], "iron")


def arc_piece(part, lo, hi, profile, ends="gasket", steps=5):
    strip(part, [[at(r, a, z) for r, z, _ in profile] for a in np.linspace(lo, hi, steps)],
          lambda i, j: profile[j][2], ends)


def height_at_glass(radius, v, u):
    view = port_view("delta-tree")
    at_center = view.project((*CENTER, 0))[0]
    x = CENTER[0] + (u-at_center)/(view.project((CENTER[0]+1, CENTER[1], 0))[0]-at_center)
    y = CENTER[1] + sqrt(radius**2 - (x-CENTER[0])**2)
    zero = view.project((x, y, 0))[1]
    return float((v-zero)/(view.project((x, y, 1))[1]-zero))


def palette():
    pal = low.palette("delta-tree")
    for name, tex, metal, rough in (("pewter", "delta-pewter", .50, .43), ("slateplate", "delta-slate", .49, .51)):
        pal[name] = material("Delta bridge · " + name, (.35, .34, .33), metal, rough, tex)
    for key, color, strength in (("warm", (.99, .59, .22), 1.05), ("shade", (.39, .225, .097), .56),
                                  ("lit", (1, .73, .35), 1.55)):
        pal[key] = material("Delta bridge · " + key + " glass", color, .19, .32, emission=strength)
    return pal


def terrace(name, radius, inner, height, rows, sections, refined, hardware, pal, coll):
    z = height
    structure = Part(name + " · pressure shell and sill")
    band = Part(name + " · divided glazing")
    panels = Part(name + " · radial roof plates and access covers")
    # Roof falls outward from the next enclosed tier. A solid underlay shows through the panel joints.
    def roof(r):
        return z + 8.1 + 6.4*(radius-r)/(radius-inner)
    lathe(structure, [
        (inner*.80, z-15, "iron"), (.89*radius, z-12, "slateplate"), (.955*radius, z-7.8, "iron"),
        (.981*radius, z-6, "alloy"), (.978*radius, z-5.2, "gasket"), (.966*radius, z-4.6, "glass"),
        (.966*radius, z+4.7, "iron"), (.996*radius, z+5.2, "alloy"), (radius, z+6, "pewter"),
        (radius, z+7.8, "gasket"), (inner, roof(inner)-.1, "iron"), (inner*.78, roof(inner)-.1, "iron"),
    ])
    if hardware:
        lathe(structure,[(.67*radius,z-21,"iron"),(.80*radius,z-18,"slateplate"),(.91*radius,z-10.5,"gasket"),
                         (.91*radius,z-9.6,"bronze"),(.94*radius,z-8.2,"iron")])
        for k in range(32):
            a=tau*k/32
            p=[(.815*radius,z-17.5,"iron"),(.85*radius,z-17,"slateplate"),(.936*radius,z-8.7,"alloy"),
               (.914*radius,z-8.4,"iron")]
            arc_piece(structure,a-.014,a+.014,p,steps=3)
    # Two readably separate rows below, one narrower row above, like the port drawing.
    count = round(tau*radius/(4.8 if refined else 6.3))
    pitch = tau/count
    for k in range(count):
        a = k*pitch
        for row in range(rows):
            bottom = z + ((-3.25 + 3.85*row) if rows == 2 else -1.65)
            top = bottom + (2.35 if rows == 2 else 3.35)
            for half in range(2 if refined else 1):
                portion = 2 if refined else 1
                lo = a + (half/portion + .09)*pitch
                hi = a + ((half+1)/portion - .06)*pitch
                key = ("glass", "shade", "warm", "shade", "lit", "warm", "shade")[(k*13 + row*5 + half*3 + k//7) % 7]
                r = .9675*radius
                arc_piece(band, lo, hi, [(r-.8,bottom-.25,"alloy"),(r+.15,bottom,key),
                          (r+.15,top,"alloy"),(r-.60,top+.18,"gasket")], steps=2)
        if k % 6 == 0:
            arc_piece(band, a-.009, a+.009, [(.958*radius,z-5,"iron"),(.974*radius,z-4.7,"slateplate"),
                      (.975*radius,z+4.4,"alloy"),(.960*radius,z+4.9,"iron")], steps=2)
    # Break joints between concentric plate rows. Access hatches use the same sloping datum.
    radial_breaks = [inner, inner+(radius-inner)*.47, radius-.9]
    for row, (r0,r1) in enumerate(zip(radial_breaks, radial_breaks[1:])):
        for k in range(sections):
            start = tau*(k + row*.47)/sections
            end = start + tau/sections
            tint = "slateplate" if ((row==1 and name==LEVELS[1]) or (k+3*row) % 11==2) else "pewter"
            if hardware and (k+3*row)%11!=2:
                tint="lowercourse" if name==LEVELS[0] else "uppercourse"
            ro, ri = r1-.22, r0+.22
            p = [(ri,roof(ri)-.6,"iron"), (ri,roof(ri)+.18,"alloy"), (ri+.22,roof(ri+.22)+.38,tint),
                 (ro-.3,roof(ro-.3)+.38,"alloy"), (ro,roof(ro)+.10,"iron"), (ro,roof(ro)-.6,"iron")]
            arc_piece(panels, start+.25/ro, end-.25/ro, p)
            if not refined or (k+row*2)%4==1:
                continue
            mid=(ro+ri)*.5
            ra,rb= mid-1.25, mid+1.55
            alpha=start+(end-start)*(.32 if k%3==0 else .60)
            w=min(2.0/mid,(end-start)*.13)
            arc_piece(panels, alpha-w, alpha+w, [(ra,roof(ra)-.12,"gasket"),(ra,roof(ra)+.72,"alloy"),
                      (rb,roof(rb)+.72,"slateplate" if k%3 else "bronze"),(rb,roof(rb)-.12,"iron")], steps=3)
            if row==1 and k%5 in (0,2):
                for da in (-.72,.72):
                    a=alpha+da/mid
                    arc_piece(panels,a-.30/mid,a+.30/mid,[(ra+.4,roof(ra+.4)+.48,"iron"),
                              (ra+.4,roof(ra+.4)+.79,"shade"),(ra+1.1,roof(ra+1.1)+.79,"bronze"),
                              (ra+1.1,roof(ra+1.1)+.48,"iron")],steps=2)
    finish(structure,pal,coll,32)
    roof_object=finish(panels,pal,coll,32)
    finish(band,pal,coll,32)
    if hardware:
        mesh=roof_object.data
        xyz=arch.points(roof_object)
        layer=mesh.uv_layers.active
        for poly in mesh.polygons:
            if "drawing course" not in mesh.materials[poly.material_index].name:
                continue
            p=xyz[list(poly.vertices),:2]-CENTER
            u=np.unwrap(np.arctan2(p[:,1],p[:,0]))*2/tau
            v=np.clip((np.linalg.norm(p,axis=1)-inner)/(radius-inner),0,1)
            for loop,uv in zip(poly.loop_indices,np.column_stack((u,v))):
                layer.data[loop].uv=uv
    return {"name":name, "radius_m":radius, "glass_radius_m":.9685*radius, "window_center_z_m":z,
            "roof_inner_m":inner, "sectors_per_row":sections, "glazing_bays":count, "window_rows":rows}


def instrument_seats(upper_z, pal, coll, hardware):
    part=Part("Bridge instruments · central drum and two survey pedestals")
    lathe(part, [(17,upper_z+8,"iron"),(27,upper_z+11,"iron"),(27,upper_z+14,"alloy"),
                 (24.5,upper_z+16,"slateplate"),(21.5,217,"iron"),(21.5,220,"bronze"),
                 (19.0,222.2,"pewter"),(17.7,225.2,"iron"),(17.7,226.3,"alloy"),(9,226.4,"iron")], 88)
    if hardware:
        for k in range(12):
            a=tau*k/12
            arc_piece(part,a-.051,a+.051,[(20.5,upper_z+12.9,"iron"),(27.4,upper_z+13.1,"slateplate"),
                      (25.3,upper_z+16.5,"pewter"),(20.7,221.8,"alloy"),(18.7,221.8,"iron")],steps=4)
    for i in (1,2):
        xyz=arch.points(arch.obj("Tiled survey dome "+str(i)))
        base=xyz[:,2].min()
        foot=xyz[xyz[:,2]<base+.1]
        center=(foot[:,:2].min(0)+foot[:,:2].max(0))/2
        r=np.ptp(foot[:,0])*.5
        rr=np.linalg.norm(center-CENTER)
        z=upper_z+8.1+6.4*(73-rr)/(73-22)
        profile=[(1.68,z-3),(1.68,z+.3),(1.43,z+1.1),(1.17,base-1.2),(1.08,base+.7),(.75,base+.8)]
        rings=[[(center[0]+r*f*cos(a),center[1]+r*f*sin(a),v) for a in np.arange(48)*tau/48] for f,v in profile]
        strip(part,rings,lambda n,j:("iron","alloy","slateplate","pewter","gasket")[n],"iron")
    finish(part,pal,coll,22)


def construct(variant):
    hardware=variant=="machined"
    refined=variant in ("divided","machined")
    original=arch.obj(ORIGINAL)
    coll=original.users_collection[0]
    xyz=arch.points(original)
    radial=xyz[:,:2]-CENTER
    distance=np.linalg.norm(radial,axis=1)
    # Preserve the original foundation. The old upper structure becomes the internal support.
    limit=np.interp(xyz[:,2],[154,159,181,194,204,213,226.3],[220,84,69,66,42,15,12])
    if hardware:
        limit=np.interp(xyz[:,2],[154,159,180,187,197,204,213,226.3],[220,83,58,49,47,30,12,12])
    xyz[:,:2]=CENTER+radial*np.minimum(1,limit/np.maximum(distance,.001))[:,None]
    arch.replace_points(original,xyz)
    marks=arch.read(OUT/"art-marks.json")["delta_port"]
    u=int(marks["fit_column"])
    pal=palette()
    if hardware:
        for key in ("upper","lower"):
            pal[key+"course"]=material("Delta bridge · "+key+" drawing course",(.34,.32,.30),.44,.49,"delta-"+key+"-plates")
    results=[]
    for i,(radius,inner,sections) in enumerate(((94.0,68,30 if refined else 16),(73.0,21.5,27 if refined else 15))):
        key="lower" if i==0 else "upper"
        z=height_at_glass(.9685*radius,marks[key][str(u)],u)
        results.append(terrace(LEVELS[i],radius,inner,z,2-i,sections,refined,hardware,pal,coll))
    instrument_seats(results[-1]["window_center_z_m"],pal,coll,hardware)
    return dict(terraces=results, changed=[ORIGINAL], center_m=CENTER.tolist())
