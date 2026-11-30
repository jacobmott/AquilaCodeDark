"""Independent checks on the exchange meshes, their embedded PBR maps and the matched lit renders."""
import sys

import numpy as np
from PIL import Image

from hull_surface_files import CURRENT, OUT, model
from hull_surface_maps import GLACIER_BOUNDS
from hull_surface_orbit import Hull, SHIPS, frame, islands, raster
from paired_hull_evidence import reference, write


def project(xyz, focus, eye, width, size):
    eye=np.array(eye,float); eye/=np.linalg.norm(eye)
    right=np.cross([0,0,1],eye);right/=np.linalg.norm(right)
    up=np.cross(eye,right)
    p=(xyz-np.array(focus))@np.asarray([right,-up,eye]).T
    p[:,:2]=p[:,:2]*size[0]/width+np.array(size)*.5
    return np.ascontiguousarray(p.astype(np.float32))


def packed_maps(hull):
    result={}
    for i,m in enumerate(hull.doc["materials"]):
        name=m["name"]
        if "hull · " not in name: continue
        pbr=m["pbrMetallicRoughness"]
        def pixels(info):
            return np.asarray(hull.image(hull.doc["textures"][info["index"]]["source"]).convert("RGB"))
        key=("glacier-starboard" if name.startswith("Glacier") else "delta-graphite" if "graphite" in name else "delta-brushed")
        maps=(("color",pbr["baseColorTexture"]),("orm",pbr["metallicRoughnessTexture"]),("normal",m["normalTexture"]))
        for suffix,info in maps:
            expected=np.asarray(Image.open(OUT/"materials"/(key+"-"+suffix+".png")).convert("RGB"))
            actual=pixels(info)
            channels=slice(1,3) if suffix=="orm" else slice(0,3)
            assert np.array_equal(actual[:,:,channels],expected[:,:,channels]),(name,suffix)
        texels=np.array(expected.shape[:2][::-1])
        tr=hull.tri[hull.materials==i]
        xyz=hull.xyz[tr].astype(float);uv=hull.uv[tr].astype(float)*texels
        edge=xyz[:,1:]-xyz[:,[0]]; du=uv[:,1:]-uv[:,[0]]
        area=np.linalg.norm(np.cross(edge[:,0],edge[:,1]),axis=1)/2
        ok=area>.001
        a=edge[ok]@edge[ok].transpose(0,2,1)
        b=du[ok]@du[ok].transpose(0,2,1)
        eig=np.abs(np.linalg.eigvals(np.linalg.solve(a,b)))
        collapsed=int((eig.min(1)<1e-8).sum())
        assert collapsed==0,(name,collapsed)
        ratio=np.sqrt(eig.max(1)/eig.min(1))
        result[name]=dict(triangles=int(ok.sum()),collapsed=collapsed,
                          median_stretch_ratio=round(float(np.median(ratio)),3),p95_stretch_ratio=round(float(np.percentile(ratio,95)),3),
                          three_maps_match=True)
    return result


def belt_pixels(hull):
    belts=np.isin(hull.ids,[i for i,n in enumerate(hull.names) if n.endswith("swept outer belt")])
    windows=np.isin(hull.ids,[i for i,n in enumerate(hull.names) if n.startswith("Passenger decks · ") and
                               ("cabin panes" in n or "divided sills" in n)])
    mask_ids=np.flatnonzero(~belts)
    studs=np.flatnonzero([n=="Passenger decks · recessed mounting studs" for n in hull.names])
    without_pins=np.flatnonzero(~np.isin(hull.ids,studs))
    result={}
    for sign,side in ((1,"Port"),(-1,"Starboard")):
        for label,eye in (("level",(0,sign,0)),("above",(.16,sign,.22)),("below",(-.21,sign,-.18))):
            size=(1190,490);p=project(hull.xyz,(130,0,20),eye,880,size)
            front=raster(p,hull.tri,*size)
            underlying=raster(p,hull.tri[mask_ids],*size)
            ok=(front>=0)&(underlying>=0)
            blocked=belts[front[ok]] & windows[mask_ids[underlying[ok]]]
            pin_pixels=0
            if len(studs):
                covered=(front>=0)&np.isin(hull.ids[front],studs)
                if covered.any():
                    other=raster(p,hull.tri[without_pins],*size)[covered]
                    pin_pixels=int(np.sum(windows[without_pins[other[other>=0]]]))
            result[side+" "+label]=dict(window_pixels_obstructed_by_belts=int(blocked.sum()),window_pixels_obstructed_by_mounts=pin_pixels)
    return result


def glacier_paint_check(hull,stage):
    source=np.asarray(Image.open(reference("glacier-tongue","starboard")).convert("RGB"),float)
    axis,top,bottom=np.array(GLACIER_BOUNDS).T
    target=next(i for i,m in enumerate(hull.doc["materials"]) if m["name"]=="Glacier hull · wrapped starboard armor")
    folder=OUT/"glacier-tongue"
    views={"surface":((10,-110,65),(.10,-1,-.09),820,(1060,484)),
           "turned-light":((10,-110,65),(.10,-1,-.09),820,(1060,484)),
           "rake":((0,0,55),(-.48,-1,-.24),1300,(1390,630))}
    results={}
    rgb=np.array([.2126,.7152,.0722])
    for key,(focus,eye,width,size) in views.items():
        p=project(hull.xyz,focus,eye,width,size)
        faces=raster(p,hull.tri,*size)
        yy,xx=np.nonzero((faces>=0)&(hull.materials[faces]==target))
        subs=(xx%7==3)&(yy%7==3); x=xx[subs]; y=yy[subs]
        tri=hull.tri[faces[y,x]]
        a,b,c=p[tri].transpose(1,0,2)
        det=(b[:,0]-a[:,0])*(c[:,1]-a[:,1])-(b[:,1]-a[:,1])*(c[:,0]-a[:,0])
        s=((x-a[:,0])*(c[:,1]-a[:,1])-(y-a[:,1])*(c[:,0]-a[:,0]))/det
        t=((b[:,0]-a[:,0])*(y-a[:,1])-(b[:,1]-a[:,1])*(x-a[:,0]))/det
        uv=np.einsum("ij,ijk->ik",np.column_stack((1-s-t,s,t)),hull.uv[tri])
        u,v=uv.T
        valid=(u>.14)&(u<.85)&(v>.13)&(v<.89)
        sx=axis[0]+(axis[-1]-axis[0])*u
        sy=(1-v)*np.interp(sx,axis,top)+v*np.interp(sx,axis,bottom)
        rate=source.shape[1]/900
        ref=source[np.rint(sy[valid]*rate).astype(int),np.rint(sx[valid]*rate).astype(int)]@rgb
        result={}
        for label,version in (("before","before"),("after",stage)):
            image=np.asarray(Image.open(folder/version/(key+".png")).convert("RGB"),float)
            sample=image[y[valid],x[valid]]@rgb
            result[label]=round(float(np.corrcoef(ref,sample)[0,1]),4)
        result["samples"]=len(ref)
        assert result["after"]>result["before"]+.08,(key,result)
        results[key]=result
    return results


def verify(ship):
    stage=CURRENT[ship]
    hull=Hull(model(ship,stage,"exchange"))
    results=dict(materials=packed_maps(hull))
    if ship=="delta-tree":
        before=belt_pixels(Hull(model(ship,"before","exchange")))
        after=belt_pixels(hull)
        for k in after:
            assert before[k]["window_pixels_obstructed_by_belts"]>100,k
            assert after[k]["window_pixels_obstructed_by_belts"]==0,(k,after[k])
        results["windows"]={"before":before,"after":after}
        # Retest the tiny, rooted mast sections at four times the image dimensions.
        detailed={}
        for az in (90,120,270,300):
            size=(3864,2488)
            p,_=frame(hull.xyz,az,0,size)
            groups=islands(hull,raster(p,hull.tri,*size))
            detailed[str(az)]=[g for g in groups if g["part"]=="Command mast"]
        results["mast_high_resolution"]=detailed
    else:
        results["painted_band_brightness_correlation"]=glacier_paint_check(hull,stage)
    write(OUT/ship/stage/"visible-surfaces.json",results)
    print(ship,results.get("windows",results.get("painted_band_brightness_correlation")),flush=True)


if __name__=="__main__":
    verify(sys.argv[-1])
