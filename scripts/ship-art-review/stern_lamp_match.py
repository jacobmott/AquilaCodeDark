"""Compare amber vane brightness against the central light in linear, spatially matched crops."""
from hashlib import sha256
import json
import math
from pathlib import Path
import struct
import sys

import numpy as np
from PIL import Image
from paired_hull_evidence import ART,ROOT,read,reference,write

OUT=ART/"stern-outlet-fit-r264"
SHIP="glacier-tongue"
RADIUS={"1.1":46,"1.2":46,"2.1":84,"2.2":97,"2.3":84,"3.1":51,"3.2":51}
FIT=("1.2","2.3","3.2")
HELD=("1.1","2.1","3.1")


def exchange_lights(path):
    """Read the two luminous materials as the rotating viewer receives them."""
    with path.open("rb") as stream:
        header=stream.read(20)
        magic,version,total,size,kind=struct.unpack("<4sIIII",header)
        if (magic,version,kind)!=(b"glTF",2,0x4E4F534A):
            raise ValueError("Expected an embedded glTF 2.0 model")
        doc=json.loads(stream.read(size))
        stream.read(8)
        binary_start=stream.tell()
        names=("drawn radial vanes","burnished retaining rings")
        result={}
        for suffix in names:
            material=next(m for m in doc["materials"] if m["name"]=="Glacier stern · "+suffix)
            strength=material.get("extensions",{}).get("KHR_materials_emissive_strength",{}).get("emissiveStrength",1)
            factors=[strength*c for c in material["emissiveFactor"]]
            texture=doc["textures"][material["emissiveTexture"]["index"]]
            view=doc["bufferViews"][doc["images"][texture["source"]]["bufferView"]]
            stream.seek(binary_start+view.get("byteOffset",0))
            result[suffix]=dict(linear_rgb=factors,texture_sha256=sha256(stream.read(view["byteLength"])).hexdigest())
    return result


def verify_exchange(gain):
    prior=read(ROOT/"Docs/Testing/research-battleship-lower-hulls.json")["ships"][SHIP]["model"]["exchange"]
    before=exchange_lights(ROOT/prior["path"])
    after=exchange_lights(OUT/SHIP/(SHIP+".glb"))
    for name,original in before.items():
        working=after[name]
        if (original["texture_sha256"]!=working["texture_sha256"] or
                any(not math.isclose(old*gain,new,rel_tol=1e-5) for old,new in zip(original["linear_rgb"],working["linear_rgb"]))):
            raise ValueError("Exported light differs from the selected gain on "+name)
    return dict(before=before,after=after)


def measurements(file,centers,crop):
    im=Image.open(file).convert("RGB")
    rgb=np.asarray(im).astype(float)/255
    # Decode sRGB before computing relative luminance. Median samples suppress isolated highlights.
    linear=np.where(rgb<=.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
    luminance=linear@np.array((.2126,.7152,.0722))
    l,t,r,b=crop
    sx,sy=im.width/(r-l),im.height/(b-t)
    results={}
    for k,(u,v) in centers.items():
        rad=RADIUS[k]
        cx,cy=(u-l)*sx,(v-t)*sy
        pad=int(np.ceil(rad*max(sx,sy)))+2
        x0,y0=max(0,int(cx)-pad),max(0,int(cy)-pad)
        x1,y1=min(im.width,int(cx)+pad+1),min(im.height,int(cy)+pad+1)
        y,x=np.mgrid[y0:y1,x0:x1]
        q=np.hypot((x+.5-cx)/sx,(y+.5-cy)/sy)/rad
        light=luminance[y0:y1,x0:x1]
        mid=float(np.median(light[(q>=.28)&(q<=.53)]))
        core=float(np.median(light[q<.085]))
        results[k]=dict(core=round(core,5),vanes=round(mid,5),relative=round(mid/max(.0001,core),5))
    return results


def measure(choose=False):
    folder=OUT/SHIP
    drawing=reference(SHIP,"stern")
    marks=read(OUT/"art-marks.json")["centers"][SHIP]
    target=measurements(drawing,marks,(0,0,*Image.open(drawing).size))
    crop=read(folder/"detail-view.json")["source_crop"]
    current=read(folder/"reopened.json")["formats"]["native"]["after"]["hubs"]
    centers={k:row["screen"] for k,row in current.items()}
    results={}
    for label,path in [("working",folder/"after-detail.png"),*[(p.parent.name,p) for p in sorted((OUT/"lamp-trials").glob("*/detail.png"))]]:
        values=measurements(path,centers,crop)
        errors={k:abs(target[k]["relative"]-v["relative"]) for k,v in values.items()}
        results[label]=dict(hubs=values,fit=round(float(np.mean([errors[k] for k in FIT])),5),
                           held=round(float(np.mean([errors[k] for k in HELD])),5))
    report=dict(drawing=target,fit_keys=FIT,held_keys=HELD,results=results)
    if choose:
        candidates={k:v for k,v in results.items() if k.startswith("gain-")}
        best=min(candidates,key=lambda k:candidates[k]["fit"])
        if candidates[best]["held"]>=candidates["gain-1"]["held"]:
            raise ValueError("Vane calibration failed on the unused lamps")
        write(OUT/"glacier-vane-choice.json",dict(gain=float(best.split("-")[1]),selected=best,
              fitted_on=FIT,held=HELD,metric="Mean absolute error in vane-to-core linear luminance ratio."))
    else:
        report["exchange_lights"]=verify_exchange(read(OUT/"glacier-vane-choice.json")["gain"])
    write(folder/"lamp-check.json",report)
    print([(k,v["fit"],v["held"]) for k,v in results.items()])


if __name__=="__main__":
    measure("--choose" in sys.argv)
