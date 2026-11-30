"""Fit the main radome on its existing seat, reserving alternate marks in all three views."""
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
from dorsal_instrument_study import OUT, arch
from glacier_survey_domes import cap_panels


def axes(view):
    origin=np.array(view.project((0,0,0)))
    return origin,np.array([np.array(view.project(p))-origin for p in np.eye(3)])


def outline(points,segments,columns):
    left,right=points[segments[:,0]],points[segments[:,1]]
    dx=right[:,0]-left[:,0]
    t=(columns[None,:]-left[:,0,None])/np.where(np.abs(dx)>.0001,dx,np.nan)[:,None]
    y=left[:,1,None]+t*(right[:,1]-left[:,1])[:,None]
    return np.min(np.where((t>=0)&(t<=1),y,np.inf),axis=0)


def run():
    base=arch.read(OUT/"trials/glacier-tongue/balanced/layout.json")["domes"][0]
    reference=arch.read(OUT/"art-marks.json")
    polys=cap_panels(3)
    pts=np.concatenate(polys)
    segments=[]
    start=0
    for poly in polys:
        segments.extend((start+i,start+(i+1)%len(poly)) for i in range(len(poly)))
        start+=len(poly)
    segments=np.array(segments)
    views={}
    for k,marks,bottom in (("painting",reference["glacier_painted_cap"],340),("port",reference["glacier_port_cap"],214)):
        pairs=sorted((int(u),v) for u,v in marks.items())
        views[k]=(*axes(arch.VIEWS[k]),np.array([p[0]+.5 for p in pairs]),np.array([p[1] for p in pairs]),bottom)
    top_o,top_axis=axes(arch.VIEWS["top"])
    target=np.array(reference["glacier_top"]["center"])
    rate=np.linalg.norm(top_axis[0])
    ang=np.arange(32)*np.pi/16
    directions=np.column_stack((np.cos(ang),np.sin(ang)))
    def score(dx,dy,r,apex):
        center=np.array([-84.97770119+dx,-.39444160+dy])
        eq=base["equator_z_m"]
        world=np.column_stack((center+r*pts[:,:2],eq+(apex-eq)*pts[:,2]))
        fit={}
        held={}
        for k,(o,axis,columns,drawn,bottom) in views.items():
            yp=outline(o+world@axis,segments,columns)
            err=np.abs(np.where(np.isfinite(yp),yp,bottom)-drawn)
            fit[k]=float(err[::2].mean());held[k]=float(err[1::2].mean())
        offset=(top_o+np.r_[center,eq]@top_axis)-target
        depth=directions@offset
        span=depth+np.sqrt(np.maximum((rate*r)**2-np.dot(offset,offset)+depth**2,0))
        residual=np.abs(span-reference["glacier_top"]["visible_ceramic_radius_px"])
        fit["overhead"]=float(residual[::2].mean());held["overhead"]=float(residual[1::2].mean())
        return dict(offset_m=[dx,dy],radius_m=r,apex_m=apex,
                    fit={k:round(v,3) for k,v in fit.items()},held={k:round(v,3) for k,v in held.items()})
    options=[score(dx,dy,r,z) for dx in (-7.,-5.,-3.,-1.,1.) for dy in (-5.,-3.,-1.,1.)
             for r in (42.,43.,44.,45.,46.) for z in (189.,191.,193.,195.,197.)]
    baseline=score(-2.8,-1.4,43.2,base["apex_z_m"])
    # Keep the earlier painting and overhead fits. Use only alternating marks to choose the shape.
    acceptable=[v for v in options if v["fit"]["painting"]<=baseline["fit"]["painting"]+.25 and
                v["fit"]["overhead"]<=baseline["fit"]["overhead"]+.30]
    chosen=min([baseline,*acceptable],key=lambda v:v["fit"]["port"]+v["fit"]["painting"]+v["fit"]["overhead"])
    result=dict(combinations=len(options),inside_drawing_limits=len(acceptable),approximation="Analytic projections of the panel edges, before testing occlusion in the complete ship.",
                baseline=baseline,chosen=chosen)
    arch.write(OUT/"cap-projections.json",result)
    print(result,flush=True)


if __name__=="__main__":
    run()
