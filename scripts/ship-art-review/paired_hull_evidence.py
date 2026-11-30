"""Make matched whole-ship boards and a local provenance record from the checked model pairs."""
from datetime import datetime, timezone
from hashlib import sha256
from pathlib import Path
import json
import os
import sys

from PIL import Image, ImageDraw, ImageFont, __version__ as pillow_version


ROOT=Path(__file__).resolve().parents[2]
ART=ROOT/"Assets/ShipConcepts"
OUT=ART/"paired-hull-finish-r261"
PROOF=ROOT/"Docs/Testing/research-battleship-paired-hulls.json"
SHIPS={"delta-tree":("Delta Tree","58-delta-tree",260,223,"port-roof"),
       "glacier-tongue":("Glacier Tongue","41-glacier-tongue",256,216,"middle-crossing")}
BACK=(21,27,34)
PANEL=(27,34,42)
INK=(237,241,241)
SUB=(184,198,206)
GOLD=(222,186,133)


def rec(path):
    return dict(path=path.relative_to(ROOT).as_posix(),bytes=path.stat().st_size,sha256=sha256(path.read_bytes()).hexdigest())


def read(path):
    return json.loads(path.read_bytes())


def write(path,data):
    path.write_text(json.dumps(data,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")


def font(size,bold=False):
    return ImageFont.truetype("C:/Windows/Fonts/"+("segoeuib.ttf" if bold else "segoeui.ttf"),size)


def label(draw,xy,words,size,color=INK,bold=False):
    draw.text(xy,words,font=font(size,bold),fill=color,anchor="lt")


def paste_image(board,im,x,y,w,h):
    resized=im.convert("RGBA").resize((w,h),Image.Resampling.LANCZOS)
    board.paste(resized,(x,y),resized)


def reference(ship,key):
    _,paint,_,_,_=SHIPS[ship]
    return ART/"sunburst-r144"/(paint+".png") if key=="painting" else ART/"turnaround-sheets-r190"/ship/(key+".png")


def art_frame(ship,key):
    im=Image.open(reference(ship,key)).convert("RGB")
    w,h=im.size
    boxes={"painting":(-60,100,1084,870),"top":(-24,-34,w+24,h+34),
           "port":(-38,-52,w+38,704),"stern":(160,-180,1520,925)}
    l,t,r,b=boxes[key]
    canvas=Image.new("RGB",(r-l,b-t),PANEL)
    canvas.paste(im,(-l,-t))
    return canvas


def proof_board(ship,overview):
    title,_,old,_,_=SHIPS[ship]
    folder=OUT/ship
    items=["painting"] if overview else ["top","port","stern"]
    w=810
    gap,pad=16,30
    rows=[]
    for item in items:
        images=[art_frame(ship,item)]+[Image.open(folder/f"{stage}-{item}.png") for stage in ("before","after")]
        # Stern drawing and matched renders share an unaltered camera scale; record every padding pixel.
        rows.append((item,images,round(w*images[0].height/images[0].width)))
    width=2*pad+3*w+2*gap
    top=143
    board=Image.new("RGB",(width,top+sum(h+57 for _,_,h in rows)+22),BACK)
    draw=ImageDraw.Draw(board)
    label(draw,(pad,20),title+(" in the painting view" if overview else " from the drawings"),40,bold=True)
    sub=("One camera, one crop and the same lights for both models." if overview else
         "Both models use the same camera. The stern rows match the drawing’s engine spacing in height." if ship=="delta-tree" else
         "Both models use the same camera. The stern view sits 3.5 degrees above level.")
    label(draw,(pad,76),sub,23,SUB)
    for i,heading in enumerate(("Original painting" if overview else "Original drawing",f"Study {old}","Study 261")):
        label(draw,(pad+i*(w+gap),top-22),heading,22,GOLD if i==2 else SUB,True)
    y=top+15
    for key,images,h in rows:
        if not overview:
            label(draw,(pad,y),{"top":"Overhead","port":"Port","stern":"Stern"}[key],23,INK,True)
            y+=31
        for i,im in enumerate(images):
            x=pad+i*(w+gap)
            draw.rectangle((x,y,x+w-1,y+h-1),fill=PANEL)
            paste_image(board,im,x,y,w,h)
        y+=h+(45 if overview else 25)
    dest=folder/("painting-comparison.webp" if overview else "drawing-comparison.webp")
    board.crop((0,0,width,min(y+4,board.height))).save(dest,quality=94,method=6)
    return dest


def quarter_board():
    w,h=880,round(880*640/1050)
    pad,gap=30,18
    board=Image.new("RGB",(pad*2+2*w+gap,127+(h+66)*2),BACK)
    d=ImageDraw.Draw(board)
    label(d,(pad,24),"Rear-quarter check",40,bold=True)
    label(d,(pad,81),"The same oblique view shows how each deck meets its engine bank.",23,SUB)
    for i,(ship,(name,_,old,_,_)) in enumerate(SHIPS.items()):
        y=128+i*(h+66)
        for j,(stage,number) in enumerate((("before",old),("after",261))):
            x=pad+j*(w+gap)
            label(d,(x,y),f"{name}  {number}",23,GOLD if j else SUB,True)
            d.rectangle((x,y+32,x+w,y+32+h),fill=PANEL)
            paste_image(board,Image.open(OUT/ship/(stage+"-quarter.png")),x,y+32,w,h)
    file=OUT/"rear-quarter.webp"
    board.save(file,quality=94,method=6)
    return file


def build():
    records={}
    outputs=[]
    inputs=[]
    for ship,(name,paint,old,revision,ref) in SHIPS.items():
        folder=OUT/ship
        checks=read(folder/"reopened.json")
        painting,drawings=(proof_board(ship,whole) for whole in (True,False))
        gallery=folder/"gallery.webp"
        im=Image.open(folder/"after-painting.png").convert("RGBA")
        base=Image.new("RGB",im.size,PANEL)
        base.paste(im,mask=im.getchannel("A"))
        base.save(gallery,quality=94,method=6)
        outputs.extend([painting,drawings,gallery])
        inputs.extend([reference(ship,k) for k in ("painting","top","port","stern")])
        inputs.extend(folder/f"{s}-{k}.png" for s in ("before","after") for k in ("painting","top","port","stern","quarter"))
        parent_file="research-battleship-delta-port-roof" if ship=="delta-tree" else "research-battleship-glacier-middle-crossing"
        parent=read(ROOT/"Docs/Testing"/(parent_file+".json"))
        parent=parent["model"] if ship=="delta-tree" else parent
        viewer=f"hull-review.html?ship={ship}&round={revision}&reference="
        records[ship]=dict(parent={k:parent[k] for k in ("native","exchange")},
            model={"native":rec(folder/(ship+".blend")),"exchange":rec(folder/(ship+".glb"))},
            source_art={k:rec(reference(ship,k)) for k in ("painting","top","port","stern")},
            gallery=rec(gallery),boards={"painting":rec(painting),"drawings":rec(drawings)},
            viewer=viewer+"hull-finish",parent_viewer=viewer+ref,package=checks["package"],
            compared_on_reopen=checks["format_agreement"],geometric_checks=rec(folder/"reopened.json"),
            independent_painting_marks=rec(folder/"painting-witnesses.json"),
            receipts=[rec(p) for p in sorted(folder.glob("*.ledger-record.json"))])
    quarter=quarter_board()
    outputs.append(quarter)
    rel=lambda p:Path(os.path.relpath(p,OUT)).as_posix()
    job=dict(id="aquila-261-evidence-"+rec(quarter)["sha256"][:12],provider="pillow",model=pillow_version,
       prompt=None,status="succeeded",created_at=datetime.now(timezone.utc).isoformat(),
       inputs=[dict(path=rel(p)) for p in inputs+[Path(__file__)]],outputs=[rel(p) for p in outputs],
       settings=dict(credits=0,local=True,drawings="Original artwork at its fixed framing.",retouch=False))
    write(OUT/"boards.ledger-record.json",dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]))
    delta_profile=read(OUT/"delta-tree/terminal-profile.json")
    write(PROOF,dict(round=261,local_date="2026-11-29",authority="Jake delegated routine local art decisions on both ships until they read convincingly against the paintings and independent views.",
          provider_generation=False,credits=0,blender="5.3.0",ships=records,rear_quarter=rec(quarter),
          delta_terminal_profile=rec(OUT/"delta-tree/terminal-profile.json"),
          delta_checks={k:delta_profile[k] for k in ("overhead","independently_measured_stern_beam","mean_edge_error_px")},
          methods=["Each candidate reopens the hashed parent. The protected features and physical attachments are checked in both saved formats.",
                   "Matched camera, lighting, exposure and crop between earlier and current Cycles frames. No render is projected over an original painting.",
                   "Plan and port plating use trimmed surface regions from the owned drawings. Background, major fixtures and domes are excluded from those atlases.",
                   "The open-ended local goal included multiple thickness, color and instrument-support passes. The rear quarter was used to check revised forms."],
          deliberate_compromises={"delta-tree":"Four plan casings feed two outlets per tier. Matching the stern drawing’s tier spacing leaves the foredeck narrower than drawn. The near roof row also follows the plan.",
          "glacier-tongue":"The 27-degree arch, original blade and raised crossing keep the painted doorway open. The rear bridge gap remains tighter than drawn."},
          authored_materials=rec(OUT/"finishes/finishes.ledger-record.json"),board_receipt=rec(OUT/"boards.ledger-record.json"),
          recipes=[rec(ROOT/"scripts/ship-art-review"/p) for p in
                   ("build_paired_hulls.py","delta_foredeck_and_exhausts.py","glacier_swept_galleries.py","paired_hull_mesh.py","paired_plate_textures.py",
                    "paired_hull_review.py","verify_paired_hulls.py","paired_painting_marks.py","delta_terminal_evidence.py","paired_hull_evidence.py")]))


def attach_browser_check():
    proof=read(PROOF)
    path=OUT/"viewer-check.json"
    check=read(path)
    expected={"r261-rear-quarter.webp":proof["rear_quarter"]["sha256"]}
    for ship,data in proof["ships"].items():
        expected.update({f"r261-{ship}-{key}.webp":r["sha256"] for key,r in data["boards"].items()})
        actual=check["models"][ship]
        if (actual["study"],actual["parent"])!=(data["model"]["exchange"]["sha256"],data["parent"]["exchange"]["sha256"]):
            raise ValueError("The browser opened a different revision")
    if check["page_errors"] or {k:v["sha256"] for k,v in check["boards"].items()}!=expected:
        raise ValueError("Browser evidence differs from the current boards")
    proof["browser_check"]=dict(method="Local HTTP, headless Chrome with WebGL, and live Paseo report snapshot.",
                               files=rec(path),decoded_boards=len(expected),rotated_models=list(check["models"]),
                               images_and_model_downloads_verified=True,page_errors=[])
    write(PROOF,proof)


if __name__=="__main__":
    attach_browser_check() if "--attach-browser" in sys.argv else build()
