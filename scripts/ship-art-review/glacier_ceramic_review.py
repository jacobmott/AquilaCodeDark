"""Compare dome lightness at matching positions on each curved cap under the fixed review lights."""
from datetime import datetime, timezone
from io import BytesIO
import json
from pathlib import Path
import os
import struct
import sys

import numpy as np
from PIL import Image, __version__

from paired_hull_evidence import ART, read, rec, reference, write


OUT=ART/"dorsal-instruments-r265"
SHIP="glacier-tongue"
GAINS=(1.,.75,.55,.38,.31,.28,.22)
CROPS={"port":(878,128,1041,219),"painting":(505,279,624,345),"top":(881,218,1043,377)}
# Native source coordinates. The patch lies in the same portion of each cap across different views.
SOURCE_PATCH={"port":(972,178,27,6),"painting":(566,315,19,6),"top":(958.5,298.5,32,30)}


def linear(rgb):
    return np.where(rgb<=.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)


def swatches():
    file=OUT/"glacier-ceramic.png"
    source=linear(np.asarray(Image.open(file).convert("RGB"),float)/255)
    outputs=[]
    for gain in GAINS:
        directory=OUT/"ceramic-trials"/f"{gain:.2f}"
        directory.mkdir(parents=True,exist_ok=True)
        rgb=source*gain
        srgb=np.where(rgb<=.0031308,rgb*12.92,1.055*rgb**(1/2.4)-.055)
        path=directory/"ceramic.png"
        Image.fromarray(np.uint8(np.clip(srgb*255+.5,0,255))).save(path)
        outputs.append(path)
    rel=lambda p:Path(os.path.relpath(p,OUT)).as_posix()
    job=dict(id="aquila-265-ceramic-swatches-"+rec(outputs[-1])["sha256"][:12],provider="pillow",model=__version__,
             status="succeeded",prompt=None,created_at=datetime.now(timezone.utc).isoformat(),settings=dict(local=True,credits=0),
             inputs=[dict(path=rel(p)) for p in (file,Path(__file__))],outputs=[rel(p) for p in outputs])
    write(OUT/"swatches.ledger-record.json",dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]))


def lightness(file,crop,patch):
    im=Image.open(file).convert("RGB")
    x,y,rx,ry=patch
    l,t,r,b=crop
    w,h=im.size
    left=max(0,int((x-rx-l)*w/(r-l))-1);top=max(0,int((y-ry-t)*h/(b-t))-1)
    right=min(w,int((x+rx-l)*w/(r-l))+2);bottom=min(h,int((y+ry-t)*h/(b-t))+2)
    yy,xx=np.mgrid[top:bottom,left:right]
    u=l+(xx+.5)*(r-l)/w;v=t+(yy+.5)*(b-t)/h
    rgb=np.asarray(im.crop((left,top,right,bottom)),float)[((u-x)/rx)**2+((v-y)/ry)**2<1]/255
    luminance=float(np.median(linear(rgb)@np.array((.2126,.7152,.0722))))
    return round(116*np.cbrt(luminance)-16,3)


def exchange_finish(gain):
    file=OUT/SHIP/(SHIP+".glb")
    with file.open("rb") as stream:
        header=stream.read(20)
        magic,version,total,size,kind=struct.unpack("<4sIIII",header)
        if magic!=b"glTF" or version!=2 or kind!=0x4E4F534A:
            raise ValueError("Expected a GLB with a JSON chunk")
        doc=json.loads(stream.read(size))
        stream.read(8)
        binary=stream.tell()
        mats={m["name"]:m["pbrMetallicRoughness"] for m in doc["materials"]}
        values=[]
        for i,lum in enumerate((.54,.61,.67,.72)):
            color=mats["Glacier radome · ceramic "+str(i+1)]["baseColorFactor"][:3]
            if not np.allclose(color,np.array((lum*.99,lum,lum*1.03))*gain,rtol=1.e-5):
                raise ValueError("Rotating model lost the selected ceramic shade")
            values.append(color)
        material=mats["Glacier radome · brushed ceramic"]
        index=doc["textures"][material["baseColorTexture"]["index"]]["source"]
        view=doc["bufferViews"][doc["images"][index]["bufferView"]]
        stream.seek(binary+view.get("byteOffset",0))
        packed=Image.open(BytesIO(stream.read(view["byteLength"]))).convert("RGB")
    source=OUT/"ceramic-trials"/f"{gain:.2f}"/"ceramic.png"
    if not np.array_equal(np.asarray(packed),np.asarray(Image.open(source).convert("RGB"))):
        raise ValueError("Packed ceramic image does not match the selected swatch")
    return dict(linear_rgb=values,texture=rec(source))


def measure(final=False):
    target={}
    for k,patch in SOURCE_PATCH.items():
        f=reference(SHIP,k)
        target[k]=lightness(f,(0,0,*Image.open(f).size),patch)
    patches=read(OUT/"ceramic-trials/patches.json")
    trials={}
    for gain in GAINS:
        d=OUT/"ceramic-trials"/f"{gain:.2f}"
        values={k:lightness(d/(k+".png"),crop,patches[k]) for k,crop in CROPS.items()}
        trials[f"{gain:.2f}"]={k:round(abs(v-target[k]),3) for k,v in values.items()}
    # Choose against the overhead drawing. The original painting and port drawing check this choice.
    pick=min(trials,key=lambda k:trials[k]["top"])
    if any(trials[pick][k]>=trials["1.00"][k] for k in ("painting","port")):
        raise ValueError("The overhead swatch did not improve both other views")
    choice=OUT/"ceramic-choice.json"
    if not final:
        write(choice,dict(gain=float(pick),fit_view="top",check_views=["painting","port"]))
    elif float(pick)!=read(choice)["gain"]:
        raise ValueError("The final choice differs from the tested ceramic")
    result=dict(metric="Absolute difference in median CIE L* at corresponding patches of dome, in the fixed rendered views.",
                reference=target,source_patches=SOURCE_PATCH,model_patches=patches,errors=trials,selected=pick)
    if final:
        directory=OUT/SHIP
        rects={"top":(760,195,1130,407),"port":(766,126,1110,244),"painting":(-60,100,1084,870)}
        names={"top":"plan-detail","port":"detail","painting":"painting"}
        values={k:lightness(directory/("after-"+names[k]+".png"),rects[k],patches[k]) for k in rects}
        errors={k:round(abs(v-target[k]),3) for k,v in values.items()}
        if any(abs(errors[k]-trials[pick][k])>1.5 or errors[k]>=trials["1.00"][k] for k in rects):
            raise ValueError(f"Final cap lightness differs from the selected trial: {errors} {trials[pick]}")
        result.update(working_lightness=values,working_errors=errors,exchange=exchange_finish(float(pick)))
    write(OUT/"ceramic-check.json",result)
    print("Ceramic",pick,trials,flush=True)


if __name__=="__main__":
    swatches() if "--swatches" in sys.argv else measure("--final" in sys.argv)
