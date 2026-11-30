"""Select from the local trials and assemble their matched drawings, files and verification."""
from datetime import datetime, timezone
from pathlib import Path
import os
import sys

from PIL import Image, ImageDraw, __version__

from paired_hull_evidence import ART, BACK, GOLD, INK, PANEL, ROOT, SHIPS, SUB, art_frame, label, paste_image, read, rec, reference, write
from stern_detail_evidence import delta_width


OUT=ART/"dorsal-instruments-r265"
PARENT=ROOT/"Docs/Testing/research-battleship-stern-outlets.json"
PROOF=ROOT/"Docs/Testing/research-battleship-dorsal-instruments.json"
PLANS={"delta-tree":(817,176,1145,478),"glacier-tongue":(760,195,1130,407)}
RECIPES=("dorsal_instrument_art.py","dorsal_instrument_study.py","delta_command_terraces.py","glacier_survey_domes.py",
         "glacier_instrument_deck.py","dorsal_cap_fit.py","dorsal_dish_check.py","glacier_ceramic_review.py","verify_dorsal_instruments.py",
         "dorsal_instrument_evidence.py")


def select():
    delta=read(OUT/"delta-tree/shape-trials.json")
    candidates=[k for k,v in delta.items() if all(n==2 for n in v["held_visible_tiers"])]
    dt=min(candidates,key=lambda k:delta[k]["held_mean_error_px"])
    glacier=read(OUT/"glacier-tongue/shape-trials.json")
    views=("port","painting","overhead")
    finished=[k for k,v in glacier.items() if k.endswith("-plated") and
              all(v[a]["mean_error_px"]<=glacier["before"][a]["mean_error_px"] for a in views)]
    gt=min(finished,key=lambda k:sum(glacier[k][a]["mean_error_px"] for a in views))
    write(OUT/"selection.json",{"delta-tree":dt,"glacier-tongue":gt,
          "criteria":{"delta":"Two occupied bands on each check column, then lowest distance to the drawn bands.",
                      "glacier":"Keep the plated gallery and improve all three views over 264. Minimize their summed native-pixel errors."}})
    print("Selected",dt,gt)


def comparison(ship,source):
    folder=OUT/ship
    prior=read(PARENT)["ships"][ship]
    previous=(ROOT/prior["model"]["native"]["path"]).parent
    top=Image.open(reference(ship,"top")).convert("RGB").crop(PLANS[ship])
    rows=[("Port drawing",source,folder/"before-detail.png",folder/"after-detail.png"),
          ("Instrument decks from above",top,folder/"before-plan-detail.png",folder/"after-plan-detail.png"),
          ("Whole ship from the painting",art_frame(ship,"painting"),previous/"after-painting.png",folder/"after-painting.png")]
    w,gap,margin=680,14,26
    heights=[round(w*im.height/im.width) for _,im,_,_ in rows]
    canvas=Image.new("RGB",(2*margin+3*w+2*gap,119+sum(h+51 for h in heights)),BACK)
    d=ImageDraw.Draw(canvas)
    label(d,(margin,15),SHIPS[ship][0],39,INK,True)
    for i,h in enumerate(("Original artwork","Study 264","Study 265")):
        label(d,(margin+i*(w+gap),72),h,24,GOLD if i==2 else SUB,True)
    y=118
    for (heading,im,earlier,later),height in zip(rows,heights):
        label(d,(margin,y),heading,21,INK,True)
        y+=30
        with Image.open(earlier) as old,Image.open(later) as new:
            for i,panel in enumerate((im,old,new)):
                x=margin+i*(w+gap)
                d.rectangle((x,y,x+w-1,y+height-1),fill=PANEL)
                paste_image(canvas,panel,x,y,w,height)
        y+=height+21
    file=folder/"comparison.webp"
    canvas.save(file,quality=94,method=6)
    return file,[p for _,_,before,after in rows for p in (before,after)]


def build():
    prior=read(PARENT)
    selected=read(OUT/"selection.json")
    inputs=[Path(__file__)]
    outputs=[]
    ships={}
    for ship,parent in prior["ships"].items():
        directory=OUT/ship
        camera=directory/"detail-view.json"
        source=reference(ship,"port")
        crop=Image.open(source).convert("RGB").crop(read(camera)["source_crop"])
        detail=directory/"detail-source.webp"
        crop.resize((crop.width*3,crop.height*3),Image.Resampling.LANCZOS).save(detail,quality=96,method=6)
        board,sources=comparison(ship,crop)
        gallery=directory/"gallery.webp"
        with Image.open(directory/"after-painting.png") as im:
            bg=Image.new("RGB",im.size,PANEL)
            bg.paste(im,mask=im.getchannel("A"))
            bg.save(gallery,quality=94,method=6)
        inputs.extend([camera,source,reference(ship,"top"),reference(ship,"painting"),*sources])
        outputs.extend([board,detail,gallery])
        reopened=read(directory/"reopened.json")
        trials=read(directory/"shape-trials.json")
        if reopened["formats"]["native"]["after"]!=trials[selected[ship]]:
            raise ValueError("The final model did not reproduce its selected drawing measurements: "+ship)
        viewer=parent["viewer"].replace("stern-outlets","survey-decks")
        ships[ship]=dict(viewer=viewer,close_up=viewer+"&view=working",parent_viewer=parent["viewer"],
            parent_focus=parent["viewer"]+"&view=working&focusRound=265",parent=parent["model"],
            model={kind:rec(directory/(ship+ext)) for kind,ext in (("native",".blend"),("exchange",".glb"))},
            board=rec(board),gallery=rec(gallery),source_detail=rec(detail),detail_camera=rec(camera),package=reopened["package"],
            checks=rec(directory/"reopened.json"),layout=rec(directory/"layout.json"),trials=rec(directory/"shape-trials.json"),
            original_art={v:rec(reference(ship,v)) for v in ("port","top","painting","stern")},
            views={f.stem:rec(f) for f in sorted(directory.glob("*.png"))},
            ledger=[rec(f) for f in sorted(directory.glob("*.ledger-record.json"))])
    rel=lambda p:Path(os.path.relpath(p,OUT)).as_posix()
    job=dict(id="aquila-265-dorsal-boards-"+rec(outputs[0])["sha256"][:12],provider="pillow",model=__version__,prompt=None,
             status="succeeded",created_at=datetime.now(timezone.utc).isoformat(),settings=dict(local=True,credits=0),
             inputs=[dict(path=rel(p)) for p in dict.fromkeys(inputs)],outputs=[rel(p) for p in outputs])
    receipt=OUT/"boards.ledger-record.json"
    write(receipt,dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]))
    delta=read(OUT/"delta-tree/shape-trials.json")
    ice=read(OUT/"glacier-tongue/shape-trials.json")
    ceramic=read(OUT/"ceramic-check.json")
    if "exchange" not in ceramic:
        raise ValueError("Verify the final coated dome in both the render and exchange model first")
    write(PROOF,dict(round=265,local_date="2026-11-29",authority="Jake delegated local ship iteration through a satisfactory stopping point.",
          ships=ships,delta_bands={k:dict(mean_px=delta[v]["held_mean_error_px"],visible=delta[v]["held_visible_tiers"])
                                  for k,v in (("before","before"),("after",selected["delta-tree"]))},
          glacier_dome={k:{view:data["mean_error_px"] for view,data in ice[v].items()}
                        for k,v in (("before","before"),("after",selected["glacier-tongue"]))},
          glacier_gallery=read(OUT/"glacier-tongue/layout.json")["gallery"],
          glacier_missed_port_columns=ice[selected["glacier-tongue"]]["port"]["missed"],
          delta_width=delta_width(OUT/"delta-tree"),previous_outlet_check={s:prior["outlet_fit"][s]["mean_error"]["after"]["held_mean_px"] for s in ships},
          drawing_marks=rec(OUT/"art-marks.json"),selection=rec(OUT/"selection.json"),cap_projections=rec(OUT/"cap-projections.json"),
          ceramic=dict(check=rec(OUT/"ceramic-check.json"),choice=rec(OUT/"ceramic-choice.json"),patches=rec(OUT/"ceramic-trials/patches.json"),
                       initial=ceramic["errors"]["1.00"],final=ceramic["working_errors"],
                       trials=[rec(f) for f in sorted((OUT/"ceramic-trials").glob("*/*")) if f.is_file()],
                       swatches_receipt=rec(OUT/"swatches.ledger-record.json")),
          dish_poses=rec(OUT/"dish-poses.json"),local_credits=0,blender="5.3.0",
          recipes=[rec(Path(__file__).with_name(r)) for r in RECIPES],surface_samples=[rec(f) for f in sorted(OUT.glob("*.png"))],
          drawing_receipt=rec(OUT/"drawing.ledger-record.json"),boards_receipt=rec(receipt),
          trial_files=[rec(f) for f in sorted((OUT/"trials").glob("*/*/*")) if f.is_file()]))


def attach_browser():
    data=read(PROOF)
    checks=read(OUT/"viewer-check.json")
    for ship,r in data["ships"].items():
        for k in ("model","parent","board","detail_camera","source_detail","gallery"):
            target=r[k]["exchange"] if k in ("model","parent") else r[k]
            if target["sha256"]!=checks["models"][ship][k]:
                raise ValueError("Wrong served "+k+" for "+ship)
    if checks["page_errors"]:
        raise ValueError("Browser errors while orbiting the new models")
    data["browser_check"]=rec(OUT/"viewer-check.json")
    workspace=OUT/"workspace-browser.json"
    if workspace.is_file():
        tabs=read(workspace)["tabs"]
        live={tab["key"]:tab for tab in tabs}
        for ship,record in data["ships"].items():
            if not live[ship]["url"].endswith(record["viewer"]) or "Drag to rotate" not in live[ship]["status"]:
                raise ValueError("Workspace tab differs from the working model")
        data["workspace_browser"]=rec(workspace)
    write(PROOF,data)


if __name__=="__main__":
    if "--choose" in sys.argv:
        select()
    elif "--attach-browser" in sys.argv:
        attach_browser()
    else:
        build()
