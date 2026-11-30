"""Glacier's three forward survey radomes with geodesic tiles, glazing and original foundations."""
from math import cos, sin, sqrt, tau

import numpy as np

from dorsal_instrument_study import OUT, Part, arch, finish, low, material, strip


ROOF = "Survey observation gallery · pressure belt and overhanging roof"


def unit(v):
    return np.array(v)/np.linalg.norm(v)


def cap_panels(frequency):
    """Subdivide an icosahedron, then trim the lower triangles at the equator."""
    ring = sqrt(4/5)
    points=[np.array((0.,0.,1.))]
    for h,offset in ((1/sqrt(5),0),(-1/sqrt(5),.5)):
        for k in range(5):
            a=tau*(k+offset)/5+.24
            points.append(np.array((ring*cos(a),ring*sin(a),h)))
    faces=[]
    for k in range(5):
        a,b=1+k,1+(k+1)%5
        c,d=6+k,6+(k-1)%5
        faces.extend(((0,a,b),(a,c,b),(a,d,c)))
    trimmed=[]
    for ids in faces:
        a,b,c=[points[k] for k in ids]
        def point(i,j):
            return unit(a+(b-a)*i/frequency+(c-a)*j/frequency)
        for i in range(frequency):
            for j in range(frequency-i):
                triangles=[[point(i,j),point(i+1,j),point(i,j+1)]]
                if i+j+1<frequency:
                    triangles.append([point(i+1,j),point(i+1,j+1),point(i,j+1)])
                for tri in triangles:
                    cap=[]
                    for p,q in zip(tri,tri[1:]+tri[:1]):
                        if p[2]>=-.000001:
                            cap.append(p)
                        if p[2]*q[2]<-1.e-10:
                            cap.append(unit(p+(q-p)*(-p[2]/(q[2]-p[2]))))
                    if len(cap)>=3 and max(v[2] for v in cap)>.001:
                        trimmed.append(np.array(cap))
    return trimmed


def palette():
    pal=low.palette("glacier-tongue")
    pal["glass"]=material("Glacier radome · smoked glass",(.027,.031,.040),.29,.29)
    for n,lum in enumerate((.54,.61,.67,.72)):
        pal["tile"+str(n)]=material("Glacier radome · ceramic "+str(n+1),(lum*.99,lum,lum*1.03),.15,.56)
    pal["mineral"]=material("Glacier radome · brushed ceramic",(.60,.60,.62),.17,.58,"glacier-ceramic")
    pal["seam"]=material("Glacier radome · titanium joint",(.13,.142,.155),.49,.49)
    for k,col,power in (("faint",(.35,.247,.147),.54),("warm",(.84,.58,.34),1.05),("lamp",(1,.76,.45),1.6)):
        pal[k]=material("Glacier radome · "+k+" glass",col,.22,.31,emission=power)
    return pal


def ceramic_gain(gain):
    import bpy
    for i,lum in enumerate((.54,.61,.67,.72)):
        mat=bpy.data.materials["Glacier radome · ceramic "+str(i+1)]
        mat.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value=(lum*.99*gain,lum*gain,lum*1.03*gain,1)
    mat=bpy.data.materials["Glacier radome · brushed ceramic"]
    node=next(n for n in mat.node_tree.nodes if n.type=="TEX_IMAGE")
    im=bpy.data.images.load(str(OUT/"ceramic-trials"/f"{gain:.2f}"/"ceramic.png"),check_existing=True)
    if not im.packed_file:
        im.pack()
    node.image=im


def tiles(name, center, radius, z, height, frequency, pal, coll, hardware):
    part=Part(name+" · triangular ceramic panels")
    facets=cap_panels(frequency)
    for i,points in enumerate(facets):
        mid=points.mean(axis=0)
        def shape(p):
            return np.r_[center+radius*p[:2],z+height*p[2]]
        base=np.array([shape(p) for p in points])
        center_face=base.mean(0)
        normal=unit((mid[0]/radius,mid[1]/radius,mid[2]/height))
        size=radius/44
        # The full triangular backing and the raised tile share all boundary directions.
        # Curved neighbors meet along each backing edge, leaving a narrow recessed seam.
        layers=[base-normal*.64*size, base-normal*.37*size,center_face+(base-center_face)*.978-normal*.36*size,
                center_face+(base-center_face)*.969+normal*.17*size,center_face+(base-center_face)*.948+normal*.25*size]
        tint=("mineral","tile1","tile2","tile1","tile3","mineral","tile0","tile2")[(i*17+i//3)%8]
        ids=[part.points(row.tolist()) for row in layers]
        part.face(ids[0][::-1],"iron")
        for j in range(len(ids)-1):
            for k in range(len(base)):
                n=(k+1)%len(base)
                part.face([ids[j][k],ids[j][n],ids[j+1][n],ids[j+1][k]],("iron","seam","seam",tint)[j])
        part.face(ids[-1],tint)
    if hardware:
        vertices={tuple(np.round(v,6)) for poly in facets for v in poly if v[2]>.05}
        for i,coord in enumerate(sorted(vertices)):
            if i%3==1:
                continue
            v=np.array(coord)
            origin=np.r_[center+radius*v[:2],z+height*v[2]]
            normal=unit((v[0]/radius,v[1]/radius,v[2]/height))
            across=unit(np.cross(normal,[0,1,0]))
            along=np.cross(normal,across)
            size=radius*.010
            ring=[[origin+normal*lift+width*size*(across*cos(a)+along*sin(a)) for a in np.arange(6)*tau/6]
                  for lift,width in ((-.42,1.1),(.13,1),(.18,.51))]
            strip(part,ring,lambda j,k:("seam","alloy")[j],"seam")
    obj=finish(part,pal,coll,21)
    # Independent flat panel normals keep triangular facets legible under moving viewer light.
    for f in obj.data.polygons:
        f.use_smooth=False
    return len(facets)


def seat(name, center, radius, z, old_base, pal, coll):
    body=Part(name+" · stepped footing and glazed drum")
    panes=Part(name+" · divided amber windows")
    h=max(2.8,radius*.105)
    def point(a,r,v):
        return (center[0]+r*cos(a),center[1]+r*sin(a),v)
    profile=[(.76,old_base-1.3),(.94,old_base-1.3),(1.045,z-h-2),(1.044,z-h-1),
             (1.009,z-h-.55),(.988,z-h),(.988,z-.35),(1.015,z-.10),(1.014,z+.46),
             (.99,z+.7),(.952,z+.4)]
    rings=[[point(a,radius*r,v) for a in np.arange(96)*tau/96] for r,v in profile]
    strip(body,rings,lambda j,k:("iron","blue","alloy","blue","iron","glass","gasket","alloy","seam","seam")[j],"iron")
    bays=max(21,round(tau*radius/4.0))
    for k in range(bays):
        a=tau*k/bays
        for i in range(2):
            lo=a+tau*(.075+i*.48)/bays
            hi=a+tau*(.440+i*.48)/bays
            tint=("warm","faint","lamp","glass","warm","faint","warm","glass")[(k*7+i+int(k/6))%8]
            layers=[]
            for az in (lo,(lo+hi)/2,hi):
                layers.append([point(az,radius*.982,z-h+.29),point(az,radius*.992,z-h+.62),
                               point(az,radius*.992,z-.65),point(az,radius*.982,z-.38)])
            strip(panes,layers,lambda n,j:("alloy",tint,"seam","iron")[j],"gasket")
    for part in (body,panes):
        finish(part,pal,coll,26)
    return bays


def construct(variant):
    hardware=variant.endswith("-plated")
    designs={
        "seated": ((40.5,13.6,17.4),0.,0.,0.),
        "drawn": ((45.0,17.0,19.5),-5.,-2.4,-2.0),
        "balanced": ((43.2,15.4,18.5),-2.8,-1.4,-.9),
    }
    projected=arch.read(OUT/"cap-projections.json")["chosen"] if variant=="registered-plated" else None
    radii,dx,dy,dz=designs["balanced" if projected else variant.removesuffix("-plated")]
    pal=palette()
    roof=arch.tree(ROOF)
    domes=[]
    changed=[]
    for i,r in enumerate(radii,1):
        old="Tiled survey dome "+str(i)
        instrument=arch.obj(old)
        coll=instrument.users_collection[0]
        xyz=arch.points(instrument)
        prior_center=(xyz[:,:2].min(0)+xyz[:,:2].max(0))*.5
        center=prior_center+np.array((dx,dy))*(1 if i==1 else .42)
        if i==1 and projected:
            r=projected["radius_m"]
            center=prior_center+np.array(projected["offset_m"])
        top=xyz[:,2].max()
        foot_radius=np.ptp(xyz[:,0])*.5
        old_equator=top-.86*foot_radius
        roof_heights=[]
        for a in np.arange(64)*tau/64:
            x,y=center+r*.96*np.array((cos(a),sin(a)))
            hit=roof.ray_cast((x,y,370),(0,0,-1))[0]
            if hit is not None:
                roof_heights.append(hit.z)
        max_roof=float(max(roof_heights))
        belt_h=max(2.8,r*.105)
        equator=max_roof+belt_h+.70
        apex=max(top+dz,equator+r*.67)
        if i==1 and projected:
            apex=projected["apex_m"]
        # The old upper cap becomes a recessed liner. Retain its original lower foot.
        weight=np.clip((xyz[:,2]-(old_equator-1.2))/3.8,0,1)
        origin=xyz.copy()
        xyz[:,:2]=prior_center+(xyz[:,:2]-prior_center)*(1-.25*weight[:,None])
        xyz[:,2]-=weight*max(4.1,foot_radius*.23)
        arch.replace_points(instrument,xyz)
        name=("Main","Forward","Aft")[i-1]+" survey dome"
        bays=seat(name,center,r,equator,min(old_equator,max_roof-2),pal,coll)
        faces=tiles(name,center,r,equator,apex-equator,3 if i==1 else 2,pal,coll,hardware)
        fixed=int(np.sum(np.linalg.norm(xyz-origin,axis=1)<1.e-8))
        domes.append(dict(name=name,original=old,center_m=center.tolist(),radius_m=r,equator_z_m=equator,
                          apex_z_m=apex,old_foot_z_m=float(origin[:,2].min()),retained_native_vertices=fixed,
                          tiles=faces,glazing_bays=bays))
        changed.append(old)
    gallery={}
    if hardware:
        from glacier_instrument_deck import gallery_finish
        gallery=gallery_finish(roof,domes,pal,coll)
    return dict(domes=domes,changed=changed,gallery=gallery)
