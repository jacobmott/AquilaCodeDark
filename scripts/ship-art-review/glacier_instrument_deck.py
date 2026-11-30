"""Conformal service plating and divided glazing beneath the forward survey domes."""
from math import ceil, sqrt

import numpy as np

from dorsal_instrument_study import Part, arch, finish, material, strip
from glacier_swept_galleries import SURVEY
from modeling import profile


def gallery_finish(tree, domes, pal, coll):
    pal["graphite"]=material("Glacier survey deck · graphite armor",(.118,.136,.166),.49,.52)
    pal["pewter"]=material("Glacier survey deck · gunmetal panels",(.19,.207,.227),.43,.48)
    pal["edge"]=material("Glacier survey deck · brushed edges",(.32,.33,.35),.52,.43)
    plates=Part("Survey gallery · service plates around three instruments")
    covers=Part("Survey gallery · access covers and guide lamps")
    cy=-3
    def span(x,side):
        outer=profile(SURVEY,x)*.815
        inner=2.1
        for dome in domes:
            cx,dy=dome["center_m"]
            r=dome["radius_m"]*1.09+1.15
            if abs(x-cx)<r:
                inner=max(inner,side*(dy-cy)+sqrt(r*r-(x-cx)**2))
        return inner,min(outer,max(0,(x+216)*.8),max(0,(142-x)*.85))
    def at(x,side,t,up):
        inside,outside=span(x,side)
        y=cy+side*(inside+(outside-inside)*t)
        hit=tree.ray_cast((x,y,360),(0,0,-1))[0]
        if hit is None:
            raise ValueError("Survey deck missed its original roof")
        return (x,y,hit.z+up)
    x0=-201
    count=0
    while x0<124:
        length=(21,17,24,19,20,16)[count%6]
        x1=min(x0+length,124)
        for side in (-1,1):
            for row,(low,high) in enumerate(((.015,.54),(.565,.989))):
                def band(x):
                    return [at(x,side,low,-.72),at(x,side,low,.38),at(x,side,low+.018,.71),
                            at(x,side,high-.018,.71),at(x,side,high,.34),at(x,side,high,-.72)]
                stations=np.linspace(x0+.31,x1-.31,max(3,ceil(length/2.1)))
                color="graphite" if (count+row)%4 in (0,1,3) else "pewter"
                live=np.asarray([span(x,side)[1]-span(x,side)[0]>=2.1 for x in stations])
                cuts=np.flatnonzero(live[1:]!=live[:-1])+1
                for course in np.split(stations,cuts):
                    if len(course)>1 and span(course[0],side)[1]-span(course[0],side)[0]>=2.1:
                        strip(plates,[band(x) for x in course],lambda n,j:("iron","edge",color,"edge","iron","iron")[j],"iron")
                mid=(x0+x1)*.5
                if span(mid,side)[1]-span(mid,side)[0]<12 or (row+count)%3==2:
                    continue
                a,b=low+.12,low+.30
                for xx in (mid,mid+3.2) if count%3==0 else (mid,):
                    rows=[[at(x,side,a,.47),at(x,side,a,.87),at(x,side,b,.87),at(x,side,b,.47)]
                          for x in (xx,xx+1.8)]
                    strip(covers,rows,lambda n,j:("iron","faint" if count%4==0 and row==1 else "pewter","edge","iron")[j],"iron")
        x0=x1
        count+=1
    for part in (plates,covers):
        finish(part,pal,coll,30)

    frames=Part("Survey gallery · window frames and cabin lights")
    old=arch.obj("Survey observation gallery · divided cabin windows")
    xyz=arch.points(old)
    panes=0
    for face in old.data.polygons:
        pts=xyz[list(face.vertices)]
        if len(pts)!=4 or not any(s in old.data.materials[face.material_index].name for s in ("amber","dim","glass")):
            continue
        mid=pts.mean(0)
        normal=np.cross(pts[1]-pts[0],pts[2]-pts[0])
        normal/=max(np.linalg.norm(normal),1.e-9)
        if normal[1]*np.sign(mid[1]-cy)<.65 or abs(normal[2])>.31:
            continue
        left,right=np.array_split(pts[np.argsort(pts[:,0])],2)
        l0,l1=left[np.argsort(left[:,2])]
        r0,r1=right[np.argsort(right[:,2])]
        def point(u,v,d):
            return ((1-u)*(l0*(1-v)+l1*v)+u*(r0*(1-v)+r1*v)+d*normal).tolist()
        def rectangle(x1,y1,x2,y2,shade):
            rings=[[point(x1,y1,z),point(x2,y1,z),point(x2,y2,z),point(x1,y2,z)] for z in (-.10,.13)]
            strip(frames,rings,"seam",shade)
        rectangle(.0,.53,1,.59,"seam")
        split=.44 if panes%3 else .62
        rectangle(split-.028,0,split+.028,1,"seam")
        if panes%7 in (0,3,5):
            rectangle(.06,.10,split-.045,.47,"warm" if panes%7==0 else "faint")
        panes+=1
    if panes<60:
        raise ValueError(f"Only {panes} original gallery windows found")
    finish(frames,pal,coll,18)
    return dict(plate_bays_per_side=count,original_window_faces_framed=panes)
