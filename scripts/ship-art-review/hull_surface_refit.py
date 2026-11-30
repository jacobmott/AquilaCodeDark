"""Seat the loose pieces, recut the belly plating, and wrap the exposed metal in the source finish."""
from functools import lru_cache
import bpy
import numpy as np

from hull_surface_contacts import OUT, arch, split_mesh
from paired_hull_mesh import Part, finish, strip
from modeling import rod


DELTA_HULL="Shallow fan pressure hull"
RIB="Port courtyard rib 7"
ARCH="Segmented survey arch"


def packed_metal(title,key,repeat):
    m=bpy.data.materials.new(title)
    bsdf=m.node_tree.nodes.get("Principled BSDF")
    links=m.node_tree.links
    def sample(suffix,y,data=False):
        n=m.node_tree.nodes.new("ShaderNodeTexImage")
        n.location=(-720,y)
        n.image=bpy.data.images.load(str(OUT/"materials"/(key+"-"+suffix+".png")),check_existing=True)
        if data:
            n.image.colorspace_settings.name="Non-Color"
        if not n.image.packed_file:
            n.image.pack()
        n.extension="REPEAT" if repeat else "EXTEND"
        return n.outputs["Color"]
    links.new(sample("color",280),bsdf.inputs["Base Color"])
    channels=m.node_tree.nodes.new("ShaderNodeSeparateColor")
    channels.location=(-410,-20)
    links.new(sample("orm",-20,True),channels.inputs["Color"])
    links.new(channels.outputs["Green"],bsdf.inputs["Roughness"])
    links.new(channels.outputs["Blue"],bsdf.inputs["Metallic"])
    normal=m.node_tree.nodes.new("ShaderNodeNormalMap")
    normal.location=(-400,-250)
    links.new(sample("normal",-270,True),normal.inputs["Color"])
    links.new(normal.outputs["Normal"],bsdf.inputs["Normal"])
    return m


def delta_materials():
    dark=packed_metal("Delta hull · graphite pressure plating","delta-graphite",True)
    steel=packed_metal("Delta hull · brushed steel returns","delta-brushed",True)
    counts={}
    for name in (DELTA_HULL,"Passenger decks · pressure plates and window reveals"):
        ob=arch.obj(name); mesh=ob.data; xyz=arch.points(ob)
        slots={i:(dark if m.name=="delta-tree · case" else steel)
               for i,m in enumerate(mesh.materials) if m and m.name in ("delta-tree · case","delta-tree · machined")}
        for m in (dark,steel):
            mesh.materials.append(m)
        layer=mesh.uv_layers.active
        counts[name]=0
        for face in mesh.polygons:
            m=slots.get(face.material_index)
            if m is None: continue
            pts=xyz[list(face.vertices)]
            n=np.sum(np.cross(pts,np.roll(pts,-1,axis=0)),axis=0)
            a,b=((1,2),(0,2),(0,1))[np.argmax(abs(n))]
            face.material_index=mesh.materials.find(m.name)
            for loop,p in zip(face.loop_indices,pts):
                layer.data[loop].uv=(p[a]/128,p[b]/(128*2/3))
            counts[name]+=1
    return counts


def belt_fit():
    body=arch.tree(DELTA_HULL)
    result={}
    @lru_cache(maxsize=None)
    def sections(x,sign):
        last_safe=None
        overall=0
        continuous=True
        for width in range(0,265):
            p,n,*_=body.ray_cast((x,sign*width,-300),(0,0,1))
            if p is None:
                continuous=False
                continue
            overall=width
            if continuous and n.z<-.65:
                last_safe=width
            else:
                continuous=False
        if last_safe is None: raise ValueError(("No underside at",x,sign))
        return last_safe,overall
    for sign,side in ((1,"Port"),(-1,"Starboard")):
        name=side+" ventral armor · swept outer belt"
        ob=arch.obj(name); pts=arch.points(ob); fixed=pts.copy()
        normals=[[],[]]; drops=[]
        for i,(x,y,z) in enumerate(pts):
            safe,overall=sections(round(float(x),4),sign)
            # The previous mask included the upper rim. Keep the entire footprint on the lower skin.
            new_y=y*min(1.,(safe-3)/(.938*overall))
            old_hit,old_normal,*_=body.ray_cast((x,y,-300),(0,0,1))
            new_hit,new_normal,*_=body.ray_cast((x,new_y,-300),(0,0,1))
            if old_hit is None or new_hit is None: raise ValueError((name,x,y,new_y))
            normals[0].append(old_normal.z);normals[1].append(new_normal.z)
            fixed[i,1]=new_y
            fixed[i,2]=z+new_hit.z-old_hit.z
            drops.append(float(z-fixed[i,2]))
        arch.replace_points(ob,fixed)
        if max(normals[1])>-.64: raise ValueError((name,max(normals[1])))
        result[name]=dict(side_wall_samples_before=sum(n>-.65 for n in normals[0]),
                          side_wall_samples_after=sum(n>-.65 for n in normals[1]),
                          sampled_vertices=len(pts),largest_drop_m=round(max(drops),3),
                          high_z_before=round(float(pts[:,2].max()),3),high_z_after=round(float(fixed[:,2].max()),3))
    return result


def delta_joints():
    ob=arch.obj(RIB); points=arch.points(ob); edges=[e.vertices[:] for e in ob.data.edges]
    rib=arch.tree(RIB); floor=arch.tree("Recessed deck between branches")
    pal={"iron":bpy.data.materials["Delta · iron exterior finish"],"steel":bpy.data.materials["Delta · alloy exterior finish"]}
    piece=Part("Port courtyard rib · three deck saddles")
    stations=[]
    for x in (51,93,134):
        cut=arch.section_edges(points,edges,x,0)
        y=(cut[:,1].max()+cut[:,1].min())*.5
        p=rib.ray_cast((x,y,-200),(0,0,1))[0]
        q=floor.ray_cast((x,y,300),(0,0,-1))[0]
        if p is None or q is None or p.z<=q.z: raise ValueError(("Rib seat",x,y,p,q))
        # Compact chamfered shoes support the visible raised strip while keeping the well open.
        rows=[]
        for z,wide,long in ((q.z-1.6,3.3,4.9),(q.z+.1,3.4,5.1),(q.z+.95,2.55,4.1),
                            (p.z-.45,2.0,3.2),(p.z+1.0,2.0,3.2)):
            rows.append([(x+u*long,y+v*wide,z) for u,v in ((-.75,-1),(.75,-1),(1,-.72),(1,.72),
                                                           (.75,1),(-.75,1),(-1,.72),(-1,-.72))])
        strip(piece,rows,lambda i,j:"steel" if i==1 else "iron","iron")
        stations.append(dict(x=x,y=round(float(y),3),gap_m=round(p.z-q.z,3)))
    finish(piece,pal,ob.users_collection[0])
    aerial=arch.obj("Observatory roof · aerials and vents")
    fittings=Part("Observatory aerials · three root collars")
    locs=[]
    check=arch.read(OUT/"delta-tree/before/native-contacts.json")
    for group in check["groups"]:
        if set(group["parts"])!={aerial.name}: continue
        lo,hi=np.array(group["bounds"])
        x,y=(hi[:2]+lo[:2])*.5
        z=lo[2]
        hit=bpy.context.scene.ray_cast(bpy.context.evaluated_depsgraph_get(),(x,y,z-.02),(0,0,-1))
        if not hit[0] or z-hit[1].z>4: raise ValueError(("Missing aerial mount",x,y,z))
        rod(fittings,(x,y,hit[1].z-.45),(x,y,z+.98),1.45,"steel",12,1.13)
        locs.append([float(x),float(y),float(z)])
    if len(locs)!=3: raise ValueError(("Aerials",locs))
    finish(fittings,pal,aerial.users_collection[0])
    return dict(rib_saddles=stations,aerial_collars=locs)


def cabin_mounts(plate_seat):
    hull=arch.tree(DELTA_HULL)
    part=Part("Passenger decks · recessed mounting studs")
    rows={}
    names=("Passenger decks · pressure plates and window reveals","Passenger decks · headers and divided sills",
           "Passenger decks · recessed amber cabin panes")
    for name in names:
        ob=arch.obj(name)
        count=0
        for piece in split_mesh(ob):
            if piece.tree.overlap(hull): continue
            sign=1 if piece.p[:,1].mean()>0 else -1
            triangles=piece.p[piece.tris]
            center=triangles.mean(1)
            normals=np.cross(triangles[:,1]-triangles[:,0],triangles[:,2]-triangles[:,0])
            projected_area=np.abs(normals[:,1])
            # Prefer the back of each actual plate or pane. No invented anchor in a window opening.
            inward=-sign*normals[:,1]
            faces=np.flatnonzero(inward>1.e-6)
            if not len(faces): faces=np.flatnonzero(projected_area>1.e-6)
            if not len(faces): continue
            span=piece.hi[0]-piece.lo[0]
            for station in np.linspace(piece.lo[0],piece.hi[0],max(1,int(span/45)+1)) if span>45 else [piece.p[:,0].mean()]:
                rank=projected_area[faces]/(1+(abs(center[faces,0]-station)/12)**2)
                for face in faces[np.argsort(-rank)[:18]]:
                    c=center[face]
                    exterior=hull.ray_cast((c[0],sign*430,c[2]),(0,-sign,0))[0]
                    if exterior is None: continue
                    gap=(c[1]-exterior.y)*sign
                    if not -.06<=gap<=10: continue
                    end=triangles[face]-c
                    size=np.linalg.norm(end[:,[0,2]],axis=1).max()
                    end=c+end*min(.40,.82/max(size,.05))
                    start=end.copy()
                    for i,(x,y,z) in enumerate(end):
                        skin=hull.ray_cast((x,sign*430,z),(0,-sign,0))[0]
                        if skin is None: break
                        start[i,1]=skin.y-sign*.35
                    else:
                        # N-gons can triangulate differently in the exchange mesh. The metal has room for a deeper seat.
                        end[:,1]+=sign*(plate_seat if name.endswith("window reveals") else .045)
                        # Leave the end inside the fitting open. Coincident face caps would flicker as the camera turns.
                        rings=strip(part,[start,end],"iron")
                        part.face(rings[0][::-1],"iron")
                        count+=1
                        break
        rows[name]=count
    finish(part,{"iron":bpy.data.materials["Delta · gasket exterior finish"]},ob.users_collection[0])
    return rows


def glacier_spine():
    ob=arch.obj(ARCH)
    pieces=split_mesh(ob)
    # Each original armor block has 48 vertices. The two socket disks and the surface straps are separate.
    blocks=sorted((p for p in pieces if len(p.p)==48),key=lambda p:p.lo[0])
    if len(blocks)!=23: raise ValueError(("Arch blocks",len(blocks)))
    centers=np.array([(p.lo+p.hi)*.5 for p in blocks])
    foot=(centers[-1]-centers[0]); foot[2]=0; foot/=np.linalg.norm(foot)
    sideways=np.cross(foot,[0,0,1]); sideways/=np.linalg.norm(sideways)
    path=np.vstack((centers[0]-[0,0,6],centers,centers[-1]-[0,0,8]))
    rows=[]
    for i,p in enumerate(path):
        tangent=path[min(i+1,len(path)-1)]-path[max(0,i-1)]
        tangent/=np.linalg.norm(tangent)
        across=np.cross(tangent,sideways)
        rows.append([p+sideways*(a*3.1)+across*(b*3.1) for a,b in
                    ((-.7,-1),(.7,-1),(1,-.7),(1,.7),(.7,1),(-.7,1),(-1,.7),(-1,-.7))])
    core=Part("Survey arch · continuous inner frame")
    strip(core,rows,lambda i,j:"metal","metal")
    finish(core,{"metal":bpy.data.materials["Glacier · iron exterior finish"]},ob.users_collection[0])
    return dict(blocks=len(blocks),centers_m=centers.round(3).tolist())


def glacier_material():
    ob=arch.obj(arch.SHELL); mesh=ob.data; pts=arch.points(ob)
    src={"Glacier · swept bow plates and cabin strips","Glacier · blue pressure wall"}
    eligible=[]
    for f in mesh.polygons:
        if mesh.materials[f.material_index].name not in src: continue
        p=pts[list(f.vertices)].mean(0)
        if p[1]<-1 and f.normal.y<-.10:
            eligible.append(f)
    used=np.unique([v for f in eligible for v in f.vertices])
    local=pts[used]
    # Unwrap across the girth. A side projection alone collapses the paint on the rolled upper shoulders.
    x=local[:,0]
    stations=np.linspace(x.min(),x.max(),100)
    centers=[]
    for station in stations:
        mask=abs(x-station)<25
        if not mask.any(): raise ValueError(station)
        z=local[mask,2]
        centers.append((z.max()+z.min())*.5)
    zc=np.interp(pts[:,0],stations,centers)
    theta=np.arctan2(pts[:,2]-zc,np.maximum(-pts[:,1],.01))
    lower=[];upper=[]
    for station in stations:
        a=theta[used[abs(x-station)<25]]
        lower.append(float(a.min()));upper.append(float(a.max()))
    lo=np.interp(pts[:,0],stations,lower); hi=np.interp(pts[:,0],stations,upper)
    uv=np.column_stack(((pts[:,0]-x.min())/np.ptp(x),
                        .025+.95*(theta-lo)/np.maximum(hi-lo,.1)))
    m=packed_metal("Glacier hull · wrapped starboard armor","glacier-starboard",False)
    mesh.materials.append(m)
    slot=len(mesh.materials)-1; layer=mesh.uv_layers.active
    for f in eligible:
        f.material_index=slot
        for loop,i in zip(f.loop_indices,f.vertices):
            layer.data[loop].uv=uv[i]
    return dict(faces=len(eligible),vertices=len(used),bounds_x_m=[float(x.min()),float(x.max())],
                angular_floor=lower,angular_roof=upper,axis_height=centers)


def build(ship):
    if ship=="delta-tree":
        return dict(belts=belt_fit(),joints=delta_joints(),new_surface_faces=delta_materials())
    return dict(arch=glacier_spine(),new_surface_faces=glacier_material())
