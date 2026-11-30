"""Find disconnected exterior pieces after welding coincident mesh corners and testing physical contact."""
from collections import Counter, defaultdict
from pathlib import Path
import sys

import bpy
from mathutils.bvhtree import BVHTree
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
import dorsal_instrument_study as prior
from hull_surface_files import model


arch=prior.arch
OUT=arch.ART/"hull-surface-review-r266"
PARENT=arch.read(arch.ROOT/"Docs/Testing/research-battleship-dorsal-instruments.json")


class Groups:
    def __init__(self,count):
        self.parents=list(range(count))

    def root(self,i):
        while i!=self.parents[i]:
            self.parents[i]=self.parents[self.parents[i]]
            i=self.parents[i]
        return i

    def join(self,i,j):
        a,b=self.root(i),self.root(j)
        if a!=b:
            self.parents[b]=a


class Piece:
    def __init__(self,name,points,tris,face_numbers):
        self.name=name
        self.p=points
        self.lo=points.min(0)
        self.hi=points.max(0)
        self.tris=tris
        self.first_face=int(min(face_numbers))
        self.tree=BVHTree.FromPolygons(points.tolist(),tris.tolist(),all_triangles=True,epsilon=.001)


def split_mesh(ob):
    mesh=ob.data
    mesh.calc_loop_triangles()
    xyz=arch.points(ob)
    # Export splits vertices at material boundaries, flat normals, and UV seams.
    # Recover shared physical corners without modifying the asset.
    _,remap=np.unique(np.round(xyz,4),axis=0,return_inverse=True)
    groups=Groups(int(remap.max())+1)
    tris=np.array([tuple(t.vertices) for t in mesh.loop_triangles],dtype=np.int32)
    faces=np.array([t.polygon_index for t in mesh.loop_triangles])
    if not len(tris):
        return []
    corners=remap[tris]
    for a,b,c in corners:
        groups.join(a,b); groups.join(a,c)
    by_component=defaultdict(list)
    for i,a in enumerate(corners[:,0]):
        by_component[groups.root(a)].append(i)
    result=[]
    for ids in by_component.values():
        verts,local=np.unique(tris[ids].ravel(),return_inverse=True)
        result.append(Piece(ob.name,xyz[verts],local.reshape(-1,3),faces[ids]))
    return result


def sample_vertices(p,limit):
    if len(p.p)<=limit:
        return p.p
    # Include extrema and evenly sampled vertices. Used only to locate nearby surfaces for review.
    ids=np.unique(np.r_[np.linspace(0,len(p.p)-1,limit,dtype=int),p.p.argmin(0),p.p.argmax(0)])
    return p.p[ids]


def distances(pts,tree):
    values=[]
    for p in pts:
        nearest=tree.find_nearest(p)
        if nearest[0] is not None:
            values.append(nearest[3])
    return min(values,default=1e9)


def audit(ship,stage,kind):
    file=model(ship,stage,kind)
    arch.load(file)
    pieces=[]
    for ob in bpy.context.scene.objects:
        if ob.type=="MESH" and not ob.hide_render:
            pieces.extend(split_mesh(ob))
    bounds=np.array([[p.lo,p.hi] for p in pieces])
    lo,hi=bounds[:,0],bounds[:,1]
    groups=Groups(len(pieces))
    # Count direct triangle intersections. Merely sharing an object's name isn't a mounting contact.
    for i,p in enumerate(pieces):
        nearby=np.flatnonzero(np.all((lo<=p.hi+.002)&(hi>=p.lo-.002),axis=1))
        for j in nearby[nearby>i]:
            if groups.root(i)!=groups.root(j) and p.tree.overlap(pieces[j].tree):
                groups.join(i,j)
    islands=defaultdict(list)
    for i in range(len(pieces)):
        islands[groups.root(i)].append(i)
    body=max(islands.values(),key=len)
    grounded=np.zeros(len(pieces),bool); grounded[body]=True
    rows=[]
    for component in islands.values():
        if component is body: continue
        lower=lo[component].min(0); upper=hi[component].max(0)
        near=(None,None,1e9)
        for i in component:
            p=pieces[i]
            delta=np.maximum(np.maximum(lo-p.hi,p.lo-hi),0)
            bound=np.linalg.norm(delta,axis=1)
            # Include large surrounding hulls and narrow pads in the search.
            candidates=np.flatnonzero(grounded & (bound < min(near[2],75)+.01))
            for j in candidates[np.argsort(bound[candidates])]:
                if bound[j]>near[2]: break
                q=pieces[j]
                if len(q.p)>500:
                    reverse=q.p[np.all((q.p>=p.lo-8)&(q.p<=p.hi+8),axis=1)][::2]
                else:
                    reverse=sample_vertices(q,60)
                d=min(distances(sample_vertices(p,100),q.tree),distances(reverse,p.tree))
                if d<near[2]:
                    near=(p.name,q.name,d)
        rows.append(dict(parts=dict(Counter(pieces[i].name for i in component)),components=len(component),
                         bounds=[lower.round(3).tolist(),upper.round(3).tolist()],span_m=round(float(max(upper-lower)),3),
                         nearest=dict(piece=near[0],body=near[1],sampled_gap_m=round(near[2],4))))
    directory=OUT/ship/stage
    directory.mkdir(parents=True,exist_ok=True)
    arch.write(directory/(kind+"-contacts.json"),dict(components=len(pieces),main=len(body),
            method="Coincident corners welded at four decimals per mesh; independent parts joined by triangle intersection. Closed internal layers may remain separate. Nearest gaps are sampled vertex-to-face distances.",
            groups=sorted(rows,key=lambda r:-r["span_m"])))
    print(ship,stage,kind,len(pieces),len(body),"separate groups",len(rows),flush=True)


if __name__=="__main__":
    ship,stage,kind=sys.argv[-3:]
    audit(ship,stage,kind)
