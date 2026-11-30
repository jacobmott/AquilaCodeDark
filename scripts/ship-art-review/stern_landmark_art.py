"""Read bright hub positions and crop reusable *metal* from the two owned stern drawings."""
from datetime import datetime,timezone
from pathlib import Path
import os

import numpy as np
from PIL import Image, __version__
from paired_hull_evidence import ART, rec, reference, write

OUT=ART/"stern-outlet-fit-r264"
# Search windows only. The fitted centers come from illuminated source pixels.
SCALE=1711/990
BOXES={"delta-tree":{side+str(i):[x*SCALE,y*SCALE,13] for side,x in (("Port",420),("Starboard",540))
                    for i,y in enumerate((154,223,292),1)},
       "glacier-tongue":dict(zip(("1.1","1.2","2.1","2.2","2.3","3.1","3.2"),
           ((987,296,17),(731,296,17),(1043,413,19),(860,413,22),(675,413,19),(970,531,17),(749,531,17))))}


def centers(im,windows):
    rgb=np.asarray(im,dtype=float)
    out={}
    for key,(cx,cy,r) in windows.items():
        x0,y0=int(cx-r),int(cy-r)
        patch=rgb[y0:int(cy+r)+1,x0:int(cx+r)+1]
        y,x=np.indices(patch.shape[:2])
        x,y=x+x0+.5,y+y0+.5
        interior=(x-cx)**2+(y-cy)**2<r*r
        light=patch@np.array((.30,.59,.11))
        # Brightest warm central area. Local threshold tolerates different core exposures.
        t=np.percentile(light[interior],74)
        weight=np.clip(light-t,0,None)*interior
        out[key]=[round(float((a*weight).sum()/weight.sum()),3) for a in (x,y)]
    return out


def build():
    OUT.mkdir(parents=True,exist_ok=True)
    inputs=[]
    outputs=[]
    measures={}
    for ship in BOXES:
        src=reference(ship,"stern")
        inputs.append(src)
        im=Image.open(src).convert("RGB")
        measures[ship]=centers(im,BOXES[ship])
        # Rectangular patches contain only the metal between and beside outlets.
        # Panel seams, collar geometry and the complete silhouette are modeled in 3D.
        rect=(786,300,864,342) if ship=="delta-tree" else (817,245,881,285)
        image=OUT/(ship+"-service-metal.png")
        im.crop(rect).save(image)
        outputs.append(image)
        if ship=="delta-tree":
            cx,cy=measures[ship]["Port2"]
            r=49
            sample=im.crop((round(cx)-r,round(cy)-r,round(cx)+r,round(cy)+r))
            color=OUT/"delta-core-metal.png"
            light=OUT/"delta-core-light.png"
            raw=np.array(sample).astype(float)
            strength=np.clip((raw.mean(2)-68)/104,0,1)
            sample.save(color)
            Image.fromarray(np.uint8(raw*strength[:,:,None])).save(light)
            outputs.extend((color,light))
    data=OUT/"art-marks.json"
    write(data,dict(centers=measures,search_windows=BOXES,fit={
        "delta-tree":["Port2","Starboard2"],"glacier-tongue":["2.2","1.2","2.3","3.2"]}))
    outputs.append(data)
    rel=lambda p:Path(os.path.relpath(p,OUT)).as_posix()
    job=dict(id="aquila-264-drawing-"+rec(data)["sha256"][:16],provider="pillow",model=__version__,prompt=None,
             created_at=datetime.now(timezone.utc).isoformat(),status="succeeded",inputs=[dict(path=rel(p)) for p in [*inputs,Path(__file__)]],
             outputs=[rel(p) for p in outputs],settings=dict(local=True,credits=0))
    write(OUT/"drawing.ledger-record.json",dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]))


if __name__=="__main__":
    build()
