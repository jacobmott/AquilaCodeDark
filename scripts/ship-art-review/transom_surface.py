"""Keep only the owned drawing's internal plate texture for Glacier's physical rear housings."""
from datetime import datetime,timezone
from pathlib import Path
import os

import numpy as np
from PIL import Image, __version__
from paired_hull_evidence import ART,rec,write

BOUNDS=(585,478,1135,711)
CONTOUR=[(588,535),(630,559),(654,578),(674,593),(696,612),(729,623),(765,636),(813,647),(829,666),
         (840,668),(853,684),(859,701),(869,672),(884,668),(902,655),(916,647),(946,638),
         (962,636),(1006,611),(1026,613),(1051,594),(1072,580),(1095,558),(1118,551),(1134,540)]


def build():
    folder=ART/"lower-hull-structures-r263/materials"
    folder.mkdir(parents=True,exist_ok=True)
    source=ART/"turnaround-sheets-r190/glacier-tongue/stern.png"
    im=Image.open(source).convert("RGB")
    field=np.asarray(im.crop(BOUNDS)).copy()
    y,x=np.mgrid[BOUNDS[1]:BOUNDS[3],BOUNDS[0]:BOUNDS[2]]
    u,v=np.array(CONTOUR).T
    allowed=y<np.interp(x,u,v)-4
    for cx,cy,r in ((749,531,56),(970,531,56),(675,413,88),(860,413,103),(1043,413,88)):
        allowed&=(x-cx)**2+(y-cy)**2>r*r
    # Every excluded sample gets an actual small equipment-panel swatch. The
    # material contains no sky, hub image, cutout or projected outer silhouette.
    swatch=np.asarray(im.crop((841,565,872,592)))
    field[~allowed]=swatch[(y%swatch.shape[0])[~allowed],(x%swatch.shape[1])[~allowed]]
    out=folder/"glacier-stern-plate.png"
    Image.fromarray(np.clip(field.astype(float)*1.10+4,0,255).astype(np.uint8)).save(out)
    belly=source.with_name("underside.png")
    plate=folder/"glacier-keel-plates.png"
    with Image.open(belly) as drawing:
        metal=drawing.convert("RGB")
        metal.crop((360,215,1540,388)).save(plate)
        # Segments stay inside the main hull. Replace sky, blade, and exhaust
        # faces with an interior sample before projecting onto the new armor.
        field=np.array(metal)
        y,x=np.indices(field.shape[:2])
        nx=x*990/metal.width
        ny=y*990/metal.width
        stations=[25,65,115,174,260,390,505,660,790,870,926,953]
        edge0=[173,149,127,105,86,71,63,61,66,73,85,117]
        edge1=[175,190,211,230,248,251,257,256,260,253,238,213]
        kept=(nx>=26)&(nx<=919)&(ny>np.interp(nx,stations,edge0)+4)&(ny<np.interp(nx,stations,edge1)-4)
        swatch=field[249:290,740:809].copy()
        field[~kept]=swatch[(y%swatch.shape[0])[~kept],(x%swatch.shape[1])[~kept]]
        exterior=folder/"glacier-belly-armor.png"
        Image.fromarray(field).save(exterior)
    write(folder/"plate-layout.json",dict(crop=BOUNDS,lower_art_edge=CONTOUR))
    rel=lambda p:Path(os.path.relpath(p,folder)).as_posix()
    job=dict(id="aquila-263-metal-"+rec(out)["sha256"][:12],provider="pillow",model=__version__,
             created_at=datetime.now(timezone.utc).isoformat(),status="succeeded",prompt=None,
             inputs=[dict(path=rel(p)) for p in (source,belly,Path(__file__))],outputs=[out.name,plate.name,exterior.name,"plate-layout.json"],settings=dict(local=True,credits=0))
    write(folder/"material.ledger-record.json",dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]))


def delta_windows():
    folder=ART/"lower-hull-structures-r263/materials"
    source=ART/"turnaround-sheets-r190/delta-tree/port.png"
    im=np.array(Image.open(source).convert("RGB"))
    v,u=np.mgrid[:50,:348]
    raw=im[np.rint(438-.045*u+v).astype(int),520+u]
    color=folder/"delta-deck-windows.png"
    glow=folder/"delta-deck-window-light.png"
    Image.fromarray(raw).save(color)
    rgb=raw.astype(float)
    warm=np.clip((rgb[:,:,0]-rgb[:,:,2]-12)/31,0,1)
    bright=np.clip((rgb.mean(2)-66)/63,0,1)
    Image.fromarray(np.uint8(rgb*(warm*bright)[:,:,None])).save(glow)
    rel=lambda p:Path(os.path.relpath(p,folder)).as_posix()
    job=dict(id="aquila-263-deck-metal-"+rec(color)["sha256"][:12],provider="pillow",model=__version__,
             created_at=datetime.now(timezone.utc).isoformat(),status="succeeded",prompt=None,
             inputs=[dict(path=rel(p)) for p in (source,Path(__file__))],outputs=[color.name,glow.name],
             settings=dict(local=True,credits=0,source_rectangle=[520,422,868,488]))
    write(folder/"delta-window-material.ledger-record.json",dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]))


if __name__=="__main__":
    build()
    delta_windows()
