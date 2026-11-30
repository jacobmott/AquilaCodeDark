"""Measure the playable carrier decks against the reviewed ships in port-sill coordinates."""
import json
from pathlib import Path
import re

import numpy as np
from numba import njit

from hangar_footprint import read_hull
from hangar_mesh import PORT, ROOT

OUT = ROOT / ".runtime/carrier-hangars-r277"
TABLE = ROOT / "native/Aquila/Source/Aquila/AquilaCarrierStations.inl"
CORES = {"Delta": "Shallow fan pressure hull", "Glacier": "Layered shell and recessed port wall"}


def stations(ship):
    return np.array([list(map(float, m.split(","))) for m in
                     re.findall(r"CARRIER_STATION\("+ship+r",([^)]*)\)", TABLE.read_text())])


def prisms(rows):
    for a,b in zip(rows,rows[1:]):
        corners = np.array([(a[0],a[1],a[3]), (b[0],b[1],b[3]),
                            (b[0],b[2],b[4]), (a[0],a[2],a[4])])
        for ids in ([0,1,2],[0,2,3]):
            top = corners[ids]
            sides = []
            for u,v in zip(top,np.roll(top,-1,axis=0)):
                edge = v-u
                n = np.array([edge[1],-edge[0],0.])
                sides.append([*n,-n@u])
            n = np.cross(top[1]-top[0],top[2]-top[0])
            sides.extend(([0.,0.,-1.,0.],[*n,-n@top[0]]))
            planes = np.array(sides)
            yield top,planes/np.linalg.norm(planes[:,:3],axis=1)[:,None]


@njit(cache=True)
def hits_planes(faces, planes):
    """Clip each triangle to a convex room. AABB and vertex-only tests miss long crossings."""
    touched=np.zeros(len(faces),np.bool_)
    for i in range(len(faces)):
        ring=np.empty((12,3)); nxt=np.empty((12,3))
        ring[:3]=faces[i]; count=3
        for p in planes:
            size=0
            for j in range(count):
                u=ring[(j-1)%count];v=ring[j]
                a=u[0]*p[0]+u[1]*p[1]+u[2]*p[2]+p[3]
                b=v[0]*p[0]+v[1]*p[1]+v[2]*p[2]+p[3]
                if (a<0 and b>0) or (a>0 and b<0):
                    nxt[size]=u+(v-u)*(a/(a-b));size+=1
                if b<=0:
                    nxt[size]=v;size+=1
            count=size
            if count<3: break
            ring[:count]=nxt[:count]
        touched[i]=count>=3
    return touched


def intersections(hull, ship, margin):
    v=(hull.xyz.astype(np.float64)-PORT[ship])*[-1,-1,1]
    faces=v[hull.tri]
    low,high=faces.min(1),faces.max(1)
    mask=np.zeros(len(faces),bool)
    for top,planes in prisms(stations(ship)):
        left=top.min(0);left[2]=0.
        # Expand the physical floor, roof and perimeter. Shared triangulation edges can overlap.
        padding=abs(margin)*5+2
        candidates=np.flatnonzero(np.all((high>=left-padding)&(low<=top.max(0)+padding),axis=1))
        planes[:,3]-=margin
        mask[candidates]|=hits_planes(faces[candidates],planes)
    return mask


def source_pair(ship):
    record=json.loads((ROOT/"Docs/Testing/native-lower-hangar.json").read_bytes())["source_checks"][ship]
    original=read_hull(record["clean_source"]["path"],record["clean_source"]["sha256"])
    derived=ROOT/record["derived_path"]
    if not derived.exists():
        derived=OUT/derived.name
    cut=read_hull(derived,record["derived_sha256"])
    return original,cut


def entry_sections():
    code=TABLE.with_name("AquilaHangarDeck.cpp").read_text(encoding="utf-8")
    return [tuple(map(float,row)) for row in re.findall(r"Section\(([\d.]+),([\d.]+),([\d.]+),([\d.]+)\);",code)]


def floor_area(rows):
    entry=sum(2*radius*(end-start) for radius,start,end,_ in entry_sections())
    return entry+np.trapezoid(rows[:,2]-rows[:,1],rows[:,0])


@njit(cache=True)
def outer_skin(vertices,triangles,x0,d0,w,h):
    """Bottom and top intersections with the main shell along one-metre vertical rays."""
    bottom=np.full((h,w),np.inf);top=np.full((h,w),-np.inf)
    for indices in triangles:
        a,b,c=vertices[indices[0]],vertices[indices[1]],vertices[indices[2]]
        ux,uy,uz=b-a; vx,vy,vz=c-a; det=ux*vy-uy*vx
        if abs(det)<1.e-10: continue
        left=max(0,int(np.ceil(min(a[0],b[0],c[0])-x0)))
        right=min(w-1,int(np.floor(max(a[0],b[0],c[0])-x0)))
        for j in range(max(0,int(np.ceil(min(a[1],b[1],c[1])-d0))),min(h-1,int(np.floor(max(a[1],b[1],c[1])-d0)))+1):
            dy=d0+j-a[1]
            for i in range(left,right+1):
                dx=x0+i-a[0]
                s=(dx*vy-dy*vx)/det;t=(ux*dy-uy*dx)/det
                if s>=0 and t>=0 and s+t<=1:
                    z=a[2]+s*uz+t*vz
                    bottom[j,i]=min(bottom[j,i],z);top[j,i]=max(top[j,i],z)
    return bottom,top


def shell_clearance(original,ship):
    rows=stations(ship)
    x0,d0=np.floor([rows[0,0],rows[:,1].min()])
    x,d=np.meshgrid(np.arange(x0,rows[-1,0]+1),np.arange(d0,rows[:,2].max()+1))
    v=(original.xyz.astype(float)-PORT[ship])*[-1,-1,1]
    bottom,top=outer_skin(v,original.tri[original.ids==original.names.index(CORES[ship])],x0,d0,x.shape[1],x.shape[0])
    lower=upper=np.inf
    for _,planes in prisms(rows):
        mask=np.ones(x.shape,bool)
        for u,v,_,c in planes[:3]:
            mask&=(u*x+v*d+c)<=1.e-7
        u,v,w,c=planes[-1]
        ceiling=(-u*x[mask]-v*d[mask]-c)/w
        lower=min(lower,-bottom[mask].max());upper=min(upper,(top[mask]-ceiling).min())
    if min(lower,upper)<=0.:
        raise ValueError(f"{ship} deck extends beyond the pressure-hull envelope")
    return dict(grid_pitch_m=1.,minimum_floor_to_lowest_outer_skin_m=lower,
                minimum_roof_to_highest_outer_skin_m=upper)


if __name__=="__main__":
    OUT.mkdir(exist_ok=True,parents=True)
    for ship in CORES:
        original,cut=source_pair(ship)
        print(ship, "deck m2",floor_area(stations(ship)),flush=True)
        for label,hull in (("clean",original),("game",cut)):
            for margin in (0.,2.):
                mask=intersections(hull,ship,margin)
                counts={hull.names[i]:int(n) for i,n in zip(*np.unique(hull.ids[mask],return_counts=True))}
                print(label,margin,counts,flush=True)
