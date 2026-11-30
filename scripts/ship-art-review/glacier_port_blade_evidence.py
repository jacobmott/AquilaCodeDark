"""Build the blade comparisons from the registered artwork and saved Cycles frames."""
from datetime import datetime, timezone
from hashlib import sha256
from io import BytesIO
import os
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, __version__ as pillow_version

from glacier_stern_evidence import BG, PANEL, FG, MUTED, GOLD, ROOT, ART, TESTS, file, gltf, read, text, write


OUT = ART / "glacier-port-profile-r258/glacier-tongue"
PARENT = TESTS / "research-battleship-glacier-middle-crossing.json"
CHECKS = TESTS / "research-battleship-glacier-port-blade.json"
CELL, GAP, MARGIN = 480, 18, 28
SKY, SHIP = "#70e4c5", "#ff8c7b"
PORT = [(1030, 485, 510), (1050, 484, 507), (1070, 483, 501)]
REGIONS = {"port": (850, 370, 1144, 598), "painting": (664, 498, 824, 656), "top": (954, 464, 1151, 619),
           "bow": (165, 476, 345, 656), "stern_ship": (368,-30,1246,812), "stern_band": (685,485,1086,711),
           "port_hull": (5,30,1690,622)}


def paths(parent):
    art = {k:ROOT / p["path"] for k,p in parent["artwork"].items()}
    art["top"] = art["port"].with_name("top.png")
    working = {k:ROOT / r["path"] for k,r in parent["frames"]["trial"].items()}
    working["top"] = OUT / "working-top.png"
    frames = {"art":art, "working":working}
    for stage in ("profile", "inset"):
        frames[stage] = {k:OUT / f"{stage}-{k}.png" for k in ("painting", "port", "stern")}
    frames["inset"]["top"] = OUT / "inset-top.png"
    return frames


def frame_space(parent, stage, view):
    if stage == "art":
        return 0, 0, 1
    if view == "top":
        return 910, 455, 2
    _, box, factor = parent["camera_basis"]["render_frames"][view]
    return box[0], box[1], factor


def panel(parent, frames, stage, view, bounds, shift=(0,0)):
    ox, oy, factor = frame_space(parent, stage, view)
    dx, dy = shift
    l,t,r,b = bounds
    crop = ((l-ox-dx)*factor, (t-oy-dy)*factor, (r-ox-dx)*factor, (b-oy-dy)*factor)
    with Image.open(frames[stage][view]) as source:
        cut = source.convert("RGBA").crop(crop).resize((CELL, round(CELL*(b-t)/(r-l))), Image.Resampling.LANCZOS)
    background = Image.new("RGBA", cut.size, PANEL)
    background.alpha_composite(cut)
    return background


def alpha_for(parent, frames, stage, view):
    ox,oy,factor = frame_space(parent, stage, view)
    with Image.open(frames[stage][view]) as src:
        data = np.array(src.getchannel("A"))
    def alpha(x, y):
        return int(data[round((y-oy+.5)*factor-.5),round((x-ox+.5)*factor-.5)])
    return alpha


def inspect_renders(parent, frames, fit, depth):
    sets = {"port":("port",PORT), "extra_port":("port",depth["additional_port"]),
            "under_blade":("painting",fit["marks"]["painting_sky_below_blade"]),
            "under_door":("painting",[(704,538,556),(732,537,556),(756,538,557)]),
            "stern":("stern",[(511,486,513),(526,486,513),(540,486,513)])}
    result = {}
    for stage, readings in (("working",depth["levels"]["0"]), ("profile",depth["vertical"]), ("inset",depth["saved"]["native"])):
        result[stage] = {}
        for (key,(view,cols)), metric in zip(sets.items(),("port_gap","extra_port","below_painted_blade","painting_gap","stern_gap"),strict=True):
            alpha = alpha_for(parent,frames,stage,view)
            clear = sum(alpha(x,y)<128 for x,lo,hi in cols for y in range(lo,hi+1))
            mesh = readings[metric].get("sky",0)
            if abs(clear-mesh)>1:
                raise ValueError(f"Rendered sample counts differ from the mesh at {stage} {key}: {clear}, {mesh}")
            result[stage][key] = {"clear_rendered":clear,"clear_mesh":mesh}
    dx,dy = fit["registration"]["comparison"]["door"]["model_shift_px"]
    port = alpha_for(parent,frames,"working","port")
    aligned_clear = sum(port(x-dx,y-dy)<128 for x,lo,hi in PORT for y in range(lo,hi+1))
    foot = next(y for y in range(680,489,-1) if port(266-dx,y-dy)>=128)
    if aligned_clear != 0 or abs(foot-fit["registration"]["comparison"]["door"]["bow_y"])>1:
        raise ValueError("The translated render disagrees with the doorway or the bow check")
    result["door_aligned_port"] = dict(clear_rendered=aligned_clear,bow_y=foot)
    point=fit["registration"]["comparison"]["door"]["tracked_bow_point"]
    if not (port(point[0]-dx,point[1]-dy)>=128 and port(point[0]-dx,point[1]+1-dy)<128):
        raise ValueError("The tracked fitting point is off its rendered edge")
    stern=alpha_for(parent,frames,"working","stern")
    band=fit["registration"]["lower_stern"]
    clear=sum(stern(x,y)<128 for x,lo,hi in band["marks"] for y in range(lo,hi+1))
    if clear != band["first"].get("sky",0):
        raise ValueError("Lower stern samples disagree with the working render")
    result["lower_stern"] = dict(rendered_sky=clear)
    return result


def draw_marks(pic, region, columns, alpha=None):
    l,t,r,_ = region
    scale = CELL/(r-l)
    draw = ImageDraw.Draw(pic)
    for x,lo,hi in columns:
        for y in range(lo,hi+1):
            color = GOLD if alpha is None else SKY if alpha(x,y)<128 else SHIP
            sx = (x+.5-l)*scale
            draw.line((sx,(y-t)*scale,sx,(y+1-t)*scale),fill=color,width=3)


def tick(pic, region, xy, color):
    l,t,r,_ = region
    scale=CELL/(r-l)
    x,y=(xy[0]-l)*scale,(xy[1]-t)*scale
    draw=ImageDraw.Draw(pic)
    for a,b in (((x-9,y),(x-3,y)),((x+3,y),(x+9,y)),((x,y-9),(x,y-3)),((x,y+3),(x,y+9))):
        draw.line((a,b),fill=color,width=2)


def board(parent, frames, fit, depth, which):
    reg=fit["registration"]
    if which=="profile":
        title, legend = "Lowering Glacier’s blade", "Gold marks sky in the artwork. Teal shows open sky on each model. Coral shows where the ship covers it."
        cols = [("Original artwork","art"),("Working Glacier","working"),("Lowered blade","profile")]
        rows = [("Port · gap beneath the doorway","port"),("Painting · sky below the blade","painting")]
    elif which=="inset":
        title, legend = "Moving the blade inward", "The port marks show the doorway gap. Crosses in the overhead row mark the blade’s outer edge."
        cols = [("Original artwork","art"),("Working Glacier","working"),("Inset blade","inset")]
        rows = [("Port · gap beneath the doorway","port"),("Overhead · outer edge of the same blade","top")]
    elif which=="registration":
        title, legend = "Aligning Glacier’s port doorway", "The upper crosses locate the doorway and blade tip. The lower cross locates the underside of the bow fitting."
        cols = [("Port drawing","art"),("Whole ship aligned","working"),("Doorway aligned","aligned")]
        rows = [("Port doorway and blade tip","port"),("Independent check · hanging bow fitting","bow")]
    else:
        title, legend = "The hull below Glacier’s stern outlets", "Gold marks drawn sky. Coral marks the ship surface at the same points."
        cols = [("Reference drawings","art"),("Working Glacier","working")]
        rows = [("Rear view · seven outlets","stern_ship"),("Below the lower pair","stern_band"),
                ("Side view · teal dots locate the same hull surfaces","port_hull")]
    heights=[round(CELL*(REGIONS[k][3]-REGIONS[k][1])/(REGIONS[k][2]-REGIONS[k][0])) for _,k in rows]
    canvas=Image.new("RGB",(2*MARGIN+len(cols)*CELL+(len(cols)-1)*GAP,180+sum(h+75 for h in heights)),BG)
    text(canvas,MARGIN,20,title,38,bold=True)
    text(canvas,MARGIN,76,legend,21)
    for i,(label,_) in enumerate(cols):
        text(canvas,MARGIN+i*(CELL+GAP),130,label,22,MUTED,True)
    y=177
    for (label,key),height in zip(rows,heights,strict=True):
        bounds=REGIONS[key]
        text(canvas,MARGIN,y,label,23,bold=True)
        view="port" if key in ("bow","port_hull") else "stern" if key.startswith("stern_") else key
        for i,(_,name) in enumerate(cols):
            stage="working" if name=="aligned" else name
            shift=reg["comparison"]["door"]["model_shift_px"] if name=="aligned" else (0,0)
            pic=panel(parent,frames,stage,view,bounds,shift)
            if which=="registration":
                row=reg["comparison"]["door" if name=="aligned" else "whole"]
                if key=="bow":
                    marks=[[266,585] if stage=="art" else row["tracked_bow_point"]]
                elif stage=="art":
                    marks=[reg["door"]["artwork"],reg["drawn_tip"]["port"]]
                else:
                    marks=[np.array(xy)+shift for xy in (reg["door"]["center"],reg["modeled_tip"]["port"])]
                for xy in marks:
                    tick(pic,bounds,xy,GOLD if stage=="art" else SKY)
            elif which=="stern":
                if key=="stern_band":
                    draw_marks(pic,bounds,reg["lower_stern"]["marks"],None if stage=="art" else alpha_for(parent,frames,stage,view))
                if key=="port_hull" and stage=="working":
                    l,t,r,_=bounds
                    scale=CELL/(r-l)
                    draw=ImageDraw.Draw(pic)
                    for x,y_hit in reg["lower_stern"]["first_hits_from_port"]:
                        px,py=(x-l)*scale,(y_hit-t)*scale
                        draw.ellipse((px-1.5,py-1.5,px+1.5,py+1.5),fill=SKY)
            elif key=="top":
                outer=[depth["top"]["drawn_outer_y"]]*len(depth["top"]["x"]) if stage=="art" else [
                    r[1] for r in depth["levels"]["0" if stage=="working" else "5"]["plan_rows"]]
                for xy in zip(depth["top"]["x"],outer,strict=True):
                    tick(pic,bounds,xy,GOLD if stage=="art" else SKY)
            else:
                marks=PORT if key=="port" else fit["marks"]["painting_sky_below_blade"]
                draw_marks(pic,bounds,marks,None if stage=="art" else alpha_for(parent,frames,stage,view))
            canvas.paste(pic,(MARGIN+i*(CELL+GAP),y+36))
        y+=height+75
    encoded=BytesIO()
    canvas.save(encoded,format="WEBP",quality=94,method=6)
    data=encoded.getvalue()
    output=OUT/f"port-blade-{which}-{sha256(data).hexdigest()[:12]}.webp"
    if not output.exists():
        output.write_bytes(data)
    return output


def main():
    parent=read(PARENT)
    frames=paths(parent)
    for rec in [parent["native"],parent["exchange"],*parent["artwork"].values(),*parent["frames"]["trial"].values()]:
        if file(ROOT/rec["path"]) != rec:
            raise ValueError("Reviewed input changed: "+rec["path"])
    fit_path,depth_path=OUT/"measurements.json",OUT/"depth-options.json"
    fit,depth=read(fit_path),read(depth_path)
    raster=inspect_renders(parent,frames,fit,depth)
    boards={name:board(parent,frames,fit,depth,name) for name in ("profile","inset","registration","stern")}
    models={}
    galleries=[]
    for name,stem,reference in (("profile","glacier-port-profile","port-profile"),("inset","glacier-inset-blade","inset-blade")):
        gallery=OUT/f"{name}-gallery.webp"
        with Image.open(frames[name]["painting"]) as im:
            im.save(gallery,quality=93,method=6)
        galleries.append(gallery)
        exchange=OUT/(stem+".glb")
        models[name]=dict(native=file(OUT/(stem+".blend")),exchange=file(exchange),package=gltf(exchange),gallery=file(gallery),
                          viewer="hull-review.html?ship=glacier-tongue&round=216&reference="+reference)
    outputs=[*boards.values(),*galleries]
    token=sha256("".join(file(p)["sha256"] for p in outputs).encode()).hexdigest()[:12]
    receipt=OUT/f"blade-boards-{token}.ledger-record.json"
    if not receipt.exists():
        inputs=list(dict.fromkeys(p for group in frames.values() for p in group.values()))+[fit_path,depth_path]
        job=dict(id="aquila-258-blade-comparisons-"+token,provider="local",model="Pillow "+pillow_version,
                 prompt=None,status="succeeded",created_at=datetime.now(timezone.utc).isoformat(),
                 settings=dict(credits=0,crops=REGIONS),inputs=[dict(path=Path(os.path.relpath(p,OUT)).as_posix()) for p in inputs],
                 outputs=[p.name for p in outputs])
        write(receipt,dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]))
    write(CHECKS,dict(round=258,local_date="2026-11-29",ship="glacier-tongue",local_credits=0,
         authority="Jake asked to keep going after adopting Glacier 256. The two blade tests are local alternatives.",
         parent={k:parent[k] for k in ("native","exchange","viewer")},previous_review=file(PARENT),models=models,
         artwork={k:file(p) for k,p in frames["art"].items()},boards={k:file(p) for k,p in boards.items()},
         frames={k:{n:file(p) for n,p in grp.items()} for k,grp in frames.items() if k!="art"},rendered=raster,
         registration=fit["registration"],vertical_strengths=fit["strengths"],depth_strengths=depth["levels"],
         sockets=fit["sockets"],extra_port={"marks":depth["additional_port"],"lowered":depth["vertical"]["extra_port"]},top=depth["top"],
         detail=[file(fit_path),file(depth_path)],checks=fit["checks"],
         recipes=[file(Path(__file__).resolve().with_name(f)) for f in ("glacier_port_blade.py","glacier_port_depth.py","glacier_port_blade_evidence.py")],
         receipts=[file(OUT/name) for name in ("port-profile-model.ledger-record.json","inset-model.ledger-record.json",
            "profile-renders.ledger-record.json","inset-renders.ledger-record.json","working-top-renders.ledger-record.json",receipt.name)],
         interpretation="Fixed orthographic views. Image translation tests local alignment. Marked edge precision is about two pixels."))


if __name__ == "__main__":
    main()
