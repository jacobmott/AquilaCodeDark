"""Pair each rotated model with its drawing, two matched renders and its verified parent."""
from datetime import datetime, timezone
from pathlib import Path
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, __version__
from paired_hull_evidence import ART, BACK, GOLD, INK, PANEL, ROOT, SUB, art_frame, label, paste_image, read, rec, reference, write

OUT=ART/"paired-stern-detail-r262"
PROOF=ROOT/"Docs/Testing/research-battleship-stern-detail.json"
PRIOR=read(ROOT/"Docs/Testing/research-battleship-paired-hulls.json")


def make_board(ship,name,source):
    folder=OUT/ship
    old=ART/"paired-hull-finish-r261"/ship
    w,gap,pad=670,14,24
    close=[source,Image.open(folder/"before-detail.png"),Image.open(folder/"after-detail.png")]
    whole=[art_frame(ship,"stern"),Image.open(old/"after-stern.png"),Image.open(folder/"after-stern.png")]
    rows=[("Station rims from above" if ship=="delta-tree" else "Port-side bridges from astern",close),
          ("Whole stern",whole)]
    height=sum(49+round(w*a[0].height/a[0].width) for _,a in rows)
    board=Image.new("RGB",(2*pad+3*w+2*gap,145+height),BACK)
    draw=ImageDraw.Draw(board)
    label(draw,(pad,20),name,38,INK,True)
    for i,text in enumerate(("Drawing","Study 261","Study 262")):
        label(draw,(pad+i*(w+gap),80),text,24,GOLD if i==2 else SUB,True)
    y=122
    for title,images in rows:
        label(draw,(pad,y),title,22,INK,True)
        y+=32
        h=round(w*images[0].height/images[0].width)
        for i,im in enumerate(images):
            x=pad+i*(w+gap)
            draw.rectangle((x,y,x+w,y+h),fill=PANEL)
            paste_image(board,im,x,y,w,h)
        y+=h+17
    dest=folder/"comparison.webp"
    board.save(dest,quality=94,method=6)
    return dest


def delta_width(folder):
    drawn=PRIOR["delta_checks"]
    rear=np.array(Image.open(folder/"after-stern.png"))[:,:,3]>=128
    col=np.where(rear)[1]
    stern_width=(col.max()-col.min()+1)/.82
    top=np.array(Image.open(folder/"after-top.png"))[:,:,3]>128
    rows=np.flatnonzero(top.sum(axis=1)>3)
    plan_width=(rows[-1]-rows[0]+1)/.82
    return dict(stern_percent=round(100*stern_width/drawn["independently_measured_stern_beam"]["drawn_native_px"],1),
                plan_percent=round(100*plan_width/drawn["overhead"]["drawn_beam_px"],1))


def build():
    ships={}
    inputs=[Path(__file__)]
    outputs=[]
    for ship,name in (("delta-tree","Delta Tree"),("glacier-tongue","Glacier Tongue")):
        folder=OUT/ship
        old=PRIOR["ships"][ship]
        checks=read(folder/"reopened.json")
        camera=read(folder/"detail-view.json")
        drawing=reference(ship,"top" if ship=="delta-tree" else "stern")
        source=Image.open(drawing).convert("RGB").crop(camera["source_crop"])
        src_file=folder/"detail-source.webp"
        source.resize((source.width*2,source.height*2),Image.Resampling.LANCZOS).save(src_file,quality=96,method=6)
        board=make_board(ship,name,source)
        gallery=folder/"gallery.webp"
        im=Image.open(folder/"after-painting.png").convert("RGBA")
        bg=Image.new("RGB",im.size,PANEL)
        bg.paste(im,mask=im.getchannel("A"))
        bg.save(gallery,quality=94,method=6)
        parent_view=old["viewer"]
        ships[ship]=dict(viewer=parent_view.replace("hull-finish","stern-detail"),parent_viewer=parent_view,
             parent=old["model"],model={k:rec(folder/(ship+ext)) for k,ext in (("native",".blend"),("exchange",".glb"))},
             board=rec(board),gallery=rec(gallery),source_detail=rec(src_file),detail_camera=rec(folder/"detail-view.json"),
             original_art=rec(drawing),checks=rec(folder/"reopened.json"),package=checks["package"],
             receipts=[rec(p) for p in sorted(folder.glob("*.ledger-record.json"))])
        outputs.extend((src_file,board,gallery))
        inputs.extend((drawing,reference(ship,"stern"),ART/"paired-hull-finish-r261"/ship/"after-stern.png",
                       folder/"detail-view.json",folder/"after-stern.png",folder/"before-detail.png",folder/"after-detail.png",
                       folder/"after-painting.png"))
    rel=lambda p:Path(os.path.relpath(p,OUT)).as_posix()
    job=dict(id="aquila-262-boards-"+rec(outputs[-2])["sha256"][:12],provider="pillow",model=__version__,
             prompt=None,status="succeeded",created_at=datetime.now(timezone.utc).isoformat(),
             inputs=[dict(path=rel(p)) for p in inputs],outputs=[rel(p) for p in outputs],settings=dict(local=True,credits=0))
    write(OUT/"boards.ledger-record.json",dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]))
    before,after=[delta_width(base/"delta-tree") for base in (ART/"paired-hull-finish-r261",OUT)]
    write(PROOF,dict(round=262,local_date="2026-11-29",authority="Jake requested further local iteration on both exteriors.",
          ships=ships,delta_width=dict(before=before,after=after,method="Straight stern with tier pitch fixed. Plan rows require four opaque pixels."),
          delta_pins=rec(OUT/"delta-tree/station-spars.json"),glacier_fit=read(OUT/"glacier-tongue/bridge-fit.json"),
          local_credits=0,blender="5.3.0",boards_receipt=rec(OUT/"boards.ledger-record.json"),
          recipes=[rec(Path(__file__).with_name(p)) for p in ("refine_bridge_and_stations.py","verify_bridge_and_stations.py",
                                                            "bridge_window_finish.py","stern_detail_evidence.py")]))


def attach():
    data=read(PROOF)
    web=read(OUT/"viewer-check.json")
    for ship,record in data["ships"].items():
        checks=web["models"][ship]
        for key in ("model","parent","board","source_detail","gallery","detail_camera"):
            expected=record[key]["exchange"] if key in ("model","parent") else record[key]
            if checks[key]!=expected["sha256"]:
                raise ValueError(f"Browser opened a different {key} for {ship}")
    if web["page_errors"]:
        raise ValueError("The viewer raised a page error")
    data["browser_check"]=rec(OUT/"viewer-check.json")
    write(PROOF,data)


if __name__=="__main__":
    attach() if "--attach-browser" in sys.argv else build()
