"""Publish matched local evidence for the deck supports and the stepped stern."""
from datetime import datetime, timezone
from pathlib import Path
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageOps, __version__
from paired_hull_evidence import ART, BACK, GOLD, INK, PANEL, ROOT, SHIPS, SUB, art_frame, label, paste_image, read, rec, reference, write
from stern_detail_evidence import delta_width

OUT=ART/"lower-hull-structures-r263"
PROOF=ROOT/"Docs/Testing/research-battleship-lower-hulls.json"
PARENT=read(ROOT/"Docs/Testing/research-battleship-stern-detail.json")


def comparison(ship,source):
    folder=OUT/ship
    whole=ImageOps.flip(Image.open(reference(ship,"underside")).convert("RGB"))
    rows=[("Outer station supports from port" if ship=="delta-tree" else "Stepped plating beneath the outlets",
           "detail",source),("Hull from below","under",whole),("Whole stern","stern",art_frame(ship,"stern"))]
    w,gap,pad=650,14,24
    width=2*pad+3*w+2*gap
    height=134+sum(48+round(w*src.height/src.width) for _,_,src in rows)
    canvas=Image.new("RGB",(width,height),BACK)
    draw=ImageDraw.Draw(canvas)
    label(draw,(pad,15),SHIPS[ship][0],39,INK,True)
    for j,title in enumerate(("Original drawing","Study 262","Study 263")):
        label(draw,(pad+j*(w+gap),76),title,24,GOLD if j==2 else SUB,True)
    y=119
    for title,key,src in rows:
        label(draw,(pad,y),title,21,INK,True)
        y+=31
        h=round(w*src.height/src.width)
        for j,im in enumerate((src,Image.open(folder/f"before-{key}.png"),Image.open(folder/f"after-{key}.png"))):
            x=pad+j*(w+gap)
            draw.rectangle((x,y,x+w-1,y+h-1),fill=PANEL)
            paste_image(canvas,im,x,y,w,h)
        y+=h+17
    path=folder/"comparison.webp"
    canvas.save(path,quality=94,method=6)
    return path


def rear_widths():
    # Compare solid spans in the rear drawing below the outboard round stations.
    origin=Image.open(reference("delta-tree","stern")).convert("RGB")
    rgb=np.asarray(origin).astype(float)
    folder=OUT/"delta-tree"
    masks={s:np.asarray(Image.open(folder/(s+"-stern.png")))[:,:,3]>=128 for s in ("before","after")}
    widths=[]
    for y990 in (219,232,245,258,271):
        y=round(y990*1711/990)
        row=rgb[y]
        bg=np.median(np.vstack((row[:80],row[-80:])),axis=0)
        mask=np.linalg.norm(row-bg,axis=1)>40
        cols=np.flatnonzero(np.convolve(mask.astype(int),np.ones(5,dtype=int),mode="same")==5)
        width=int(np.ptp(cols)+5)
        item={"drawing_row":y,"drawing_width":width}
        for key,m in masks.items():
            py=round((y+180)*m.shape[0]/1105)
            cols=np.flatnonzero(np.convolve(m[py].astype(int),np.ones(5,dtype=int),mode="same")==5)
            item[key]=round((np.ptp(cols)+5)*1360/m.shape[1],1)
        widths.append(item)
    return widths


def build():
    records={}
    outputs=[]
    inputs=[Path(__file__)]
    for ship in SHIPS:
        folder=OUT/ship
        camera=read(folder/"detail-view.json")
        original=reference(ship,camera["source_view"])
        source=Image.open(original).convert("RGB").crop(camera["source_crop"])
        detail=folder/"detail-source.webp"
        source.resize((source.width*2,source.height*2),Image.Resampling.LANCZOS).save(detail,quality=96,method=6)
        board=comparison(ship,source)
        gallery=folder/"gallery.webp"
        image=Image.open(folder/"after-painting.png").convert("RGBA")
        backing=Image.new("RGB",image.size,PANEL)
        backing.paste(image,mask=image.getchannel("A"))
        backing.save(gallery,quality=94,method=6)
        outputs.extend((board,detail,gallery))
        inputs.extend((original,reference(ship,"underside"),reference(ship,"stern"),folder/"detail-view.json",
                       folder/"after-painting.png"))
        inputs.extend(folder/(stage+"-"+key+".png") for stage in ("before","after") for key in ("detail","under","stern"))
        parent=PARENT["ships"][ship]
        base_view=parent["viewer"].replace("stern-detail","lower-hull")
        tests=read(folder/"reopened.json")
        records[ship]=dict(viewer=base_view,close_up=base_view+"&view=working",parent_viewer=parent["viewer"],
             parent_focus=parent["viewer"]+"&view=working&focusRound=263",parent=parent["model"],
             model={k:rec(folder/(ship+ext)) for k,ext in (("native",".blend"),("exchange",".glb"))},
             board=rec(board),gallery=rec(gallery),source_detail=rec(detail),detail_camera=rec(folder/"detail-view.json"),
             original_art={k:rec(reference(ship,k)) for k in ("painting","port","stern","underside","top")},
             checks=rec(folder/"reopened.json"),layout=rec(folder/"layout.json"),package=tests["package"],
             views={p.stem:rec(p) for p in sorted(folder.glob("*.png"))},
             receipts=[rec(p) for p in sorted(folder.glob("*.ledger-record.json"))])
    rel=lambda p:Path(os.path.relpath(p,OUT)).as_posix()
    job=dict(id="aquila-263-boards-"+rec(outputs[-3])["sha256"][:12],provider="pillow",model=__version__,
             prompt=None,status="succeeded",created_at=datetime.now(timezone.utc).isoformat(),
             inputs=[dict(path=rel(p)) for p in inputs],outputs=[rel(p) for p in outputs],settings=dict(local=True,credits=0))
    write(OUT/"boards.ledger-record.json",dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]))
    ice=read(OUT/"glacier-tongue/reopened.json")["formats"]["native"]
    dt=read(OUT/"delta-tree/reopened.json")["formats"]["native"]
    trials={k:read(OUT/"trials"/(k+"-checks.json")) for k in SHIPS}
    angle=np.arcsin(read(OUT/"delta-tree/detail-view.json")["camera"]["camera_to_world"][2][2])
    underside=ice["after"]["underside_samples"]
    write(PROOF,dict(round=263,local_date="2026-11-29",authority="Continue both editable studies locally until satisfied with the drawing match.",
          ships=records,glacier_outline={s:ice[s]["outline"] for s in ("before","after")},
          glacier_sky=ice["after"]["sky"],glacier_holdout=ice["after"]["independent_bridge_sky"],
          glacier_underside=dict(total=sum(underside.values()),new_plating=sum(n for name,n in underside.items() if "ventral" in name),
                                 surfaces=underside),
          delta_width=dict(before=PARENT["delta_width"]["after"],after=delta_width(OUT/"delta-tree"),sampled_rows=rear_widths()),
          delta_supports=dict(roof_to_deck=12,visible_samples=dt["after"]["visible_support_samples"],controls=dt["retained"]),
          delta_port_camera=dict(angle_degrees=round(float(np.degrees(angle)),2),fit_disk_axes_px=[[84,13],[80,12],[85,13]],
             separate_disk_axes_px=[[66,9],[68,9],[66,9]],independent_mean_minor_axis_error_px=round(float(
                 np.mean([abs(w*np.sin(angle)-9) for w in [66,68,66]])),2),
             method="Estimated near rim ellipses set tilt. Deck datum and port scale stay fixed. Flat roofs and orthography are approximations."),
          glacier_trials={k:dict(door=v["sky"]["painted_door"].get("sky",0),keel=v["outline"]["center"]["mean_error_px"])
                          for k,v in trials["glacier-tongue"].items()},
          delta_support_trials={k:sum(v["visible_support_samples"].values()) for k,v in trials["delta-tree"].items()},
          materials=[rec(p) for p in sorted((OUT/"materials").glob("*"))],
          local_credits=0,blender="5.3.0",boards_receipt=rec(OUT/"boards.ledger-record.json"),
          recipes=[rec(Path(__file__).with_name(n)) for n in ("lower_hull_study.py","lower_pressure_plates.py","delta_station_supports.py",
              "glacier_stern_keel.py","transom_surface.py","verify_lower_hulls.py","lower_hull_evidence.py")]))


def attach_browser():
    data=read(PROOF)
    checks=read(OUT/"viewer-check.json")
    for ship,records in data["ships"].items():
        for key in ("model","parent","board","detail_camera","source_detail","gallery"):
            entry=records[key]["exchange"] if key in ("model","parent") else records[key]
            if checks["models"][ship][key]!=entry["sha256"]:
                raise ValueError("Wrong served "+key+" for "+ship)
    if checks["page_errors"]:
        raise ValueError("Browser errors in the saved local views")
    data["browser_check"]=rec(OUT/"viewer-check.json")
    write(PROOF,data)


if __name__=="__main__":
    attach_browser() if "--attach-browser" in sys.argv else build()
