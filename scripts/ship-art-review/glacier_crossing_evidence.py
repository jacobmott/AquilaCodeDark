"""Compare the fixed-end crossing with its source hull and the three originals."""
import argparse
from collections import Counter
from datetime import datetime, timezone
import os
from pathlib import Path

import numpy as np
from PIL import Image, __version__ as pillow_version

import glacier_whole_evidence as whole
from glacier_stern_evidence import attach_browser_check, file, gltf, read, text, write


ROOT, TESTS = whole.layout.ROOT, whole.layout.TESTS
OUT = whole.layout.ART / "glacier-middle-crossing-r256/glacier-tongue"
PRIOR = TESTS / "research-battleship-glacier-whole-review.json"
CHECKS = TESTS / "research-battleship-glacier-middle-crossing.json"
DETAIL = {"painting": (599, 467, 830, 588), "port": (853, 353, 1184, 563), "stern": (393, 405, 688, 650)}
NATIVE = OUT / "glacier-middle-crossing.blend"


def board(close, pair, frames, origin, samples):
    regions = DETAIL if close else whole.WHOLE
    heights = [round(whole.CELL*(b-t)/(r-l)) for l,t,r,b in regions.values()]
    canvas = Image.new("RGB", (whole.WIDTH, 160 + sum(h+96 for h in heights)), whole.layout.BG)
    title = "Glacier’s middle crossing" if close else "The crossing at ship scale"
    legend = ("Gold marks drawn sky. Teal marks sky on the models. Coral marks a ship surface. White ticks locate the doorway."
              if close else "The painting, port and stern each use the same camera for the two ships.")
    text(canvas, 32, 24, title, 40, bold=True)
    text(canvas, 32, 81, legend, 23)
    for j,label in enumerate(("Original artwork","Working Glacier · straight crossing","Local trial · raised crossing")):
        text(canvas, 32+j*(whole.CELL+whole.GAP), 133, label, 23, whole.layout.MUTED, True)
    y = 173
    for (name,bounds),height in zip(regions.items(),heights,strict=True):
        label = whole.NAMES[name]
        if close:
            pre,post = (samples[name][stage].get("sky",0) for stage in ("working","trial"))
            total = len(samples[name]["pixels"])
            label += "   ·   " + {
                "painting": f"Open sky at {pre} of {total} marks on the working ship and {post} on the trial.",
                "port": f"The outer blade covers all {total} marks on both ships.",
                "stern": f"Both ships show sky at {post} of {total} marks. The trial bends sharply near the blade.",
            }[name]
        text(canvas, 32, y, label, 23, bold=True)
        for j,stage in enumerate(("art","working","trial")):
            art = stage == "art"
            data = pair["working" if art else stage]["views"][name]
            path = whole.ORIGINALS[name] if art else frames[stage][name]
            panel = whole.make_panel(path,bounds,(0,0) if art else origin[name],data,art,close)
            canvas.paste(panel,(32+j*(whole.CELL+whole.GAP),y+40))
        y += height+96
    path = OUT / ("crossing-three-views.webp" if close else "crossing-whole-ship.webp")
    canvas.save(path,quality=94,method=6)
    return path


def held_out_painting(samples, pair):
    used_pixels = {tuple(pixel) for key in ("painting", "fit_field", "glass", "room")
                   for pixel in samples[key]["pixels"]}
    offset_grid = samples["reserve_field"]["pixels"]
    indices = [i for i, pixel in enumerate(offset_grid) if tuple(pixel) not in used_pixels]
    before, after = (
        [pair[stage]["witnesses"]["reserve_field"][i] for i in indices]
        for stage in ("working", "trial")
    )
    return dict(view="painting", pixels=[offset_grid[i] for i in indices],
                working=dict(Counter(before)), trial=dict(Counter(after)),
                excluded_fitting_pixels=len(offset_grid) - len(indices),
                newly_clear=sum(a != "sky" and b == "sky" for a, b in zip(before, after, strict=True)),
                newly_covered=sum(a == "sky" and b != "sky" for a, b in zip(before, after, strict=True)))


def main():
    prior = read(PRIOR)
    detail_path = OUT/"reopened.json"
    proof = read(detail_path)
    samples, pair = proof["samples"], proof["formats"]["native"]
    samples["held_out_painting"] = held_out_painting(samples, pair)
    design = read(OUT/"shape-trials.json")
    frames = {"working": {name:ROOT/r["path"] for name,r in prior["frames"]["working"].items()},
              "trial": {name:OUT/f"trial-{name}.png" for name in whole.ORIGINALS}}
    origins = {k:v[1][:2] for k,v in prior["camera_basis"]["render_frames"].items()}
    for record in [*prior["models"]["working"].values(), *prior["frames"]["working"].values(), *prior["artwork"].values()]:
        if file(ROOT/record["path"])["sha256"] != record["sha256"]:
            raise ValueError("Reviewed source changed: "+record["path"])
    bows = read(TESTS/"research-battleship-glacier-bow-fitting.json")["marked_edges"]
    raster = {}
    for stage,paths in frames.items():
        raster[stage] = {}
        for name,path in paths.items():
            view = pair[stage]["views"][name]
            res = whole.check_render(path,origins[name],whole.WHOLE[name],view["clear_space"],bows.get(name,{}).get("trial"))
            if len(res["pixel_disagreements"]) > 1:
                raise ValueError(f"Whole-ship render differs at multiple marked rays: {stage} {name}")
            with Image.open(path) as im:
                alpha = np.asarray(im.getchannel("A"))
            for key in ("reserve_field", "held_out_painting", "port_below_door", "stern_below_lower_bridge"):
                group = samples[key]
                if group["view"] != name:
                    continue
                ox,oy = origins[name]
                count = sum(int(alpha[int(y)-oy,int(x)-ox] < 128) for x,y in group["pixels"])
                res[key] = dict(rendered_clear=count, mesh_clear=group[stage].get("sky",0))
                if count != res[key]["mesh_clear"]:
                    raise ValueError(f"Rendered and mesh sky counts differ at {stage} {key}")
            raster[stage][name] = res
    boards = dict(close=board(True,pair,frames,origins,samples), whole=board(False,pair,frames,origins,samples))
    gallery = OUT/"crossing-gallery.webp"
    with Image.open(frames["trial"]["painting"]) as im:
        im.save(gallery,quality=93,method=6)
    boards["gallery"] = gallery
    inputs = [*whole.ORIGINALS.values(), *(p for group in frames.values() for p in group.values()), detail_path]
    job = dict(id="aquila-256-crossing-boards-"+file(boards["close"])["sha256"][:12],provider="local",model="Pillow "+pillow_version,
               status="succeeded",prompt=None,created_at=datetime.now(timezone.utc).isoformat(),
               settings=dict(local=True,credits=0,whole=whole.WHOLE,detail=DETAIL),
               inputs=[dict(path=Path(os.path.relpath(p,OUT)).as_posix()) for p in inputs],outputs=[p.name for p in boards.values()])
    receipt = OUT/"boards.ledger-record.json"
    if not receipt.exists() or read(receipt)["jobs"][0]["id"] != job["id"]:
        write(receipt,dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]))
    metrics = {key:{k:v for k,v in row.items() if k!="pixels"} | {"marks":len(row["pixels"])} for key,row in samples.items()}
    ring = pair["trial"]["attachments"]
    controls = pair["trial"]["controls"]
    plan_delta = [b["centers_px"][0]-a["centers_px"][0] for a,b in zip(pair["working"]["controls"]["plan"]["crossings"],
                   controls["plan"]["crossings"],strict=True)]
    exchange = NATIVE.with_suffix(".glb")
    write(CHECKS,dict(round=256,local_date="2026-11-29",ship="glacier-tongue",blender="5.3.0",local_credits=0,
        authority="Jake approved round 255’s local middle-crossing trial in chat: Yes, proceed. Adoption is a separate choice.",
        working=prior["models"]["working"],native=file(NATIVE),exchange=file(exchange),exchange_package=gltf(exchange),
        artwork=prior["artwork"],previous_review=file(PRIOR),camera_basis=prior["camera_basis"],frames={k:{n:file(p) for n,p in s.items()} for k,s in frames.items()},
        boards={k:file(p) for k,p in boards.items()},recipe=file(Path(__file__).resolve().with_name("glacier_middle_crossing.py")),
        selection=design["selected"],tested_shapes=len(design["options"]),accepted_shapes=sum(r["valid"] for r in design["options"]),
        fit=file(OUT/"shape-trials.json"),sockets=ring,exchange_sockets=proof["formats"]["exchange"]["trial"]["attachments"],
        samples=metrics,rendered_alpha=raster,dimensions_m=controls["dimensions_m"],changed_meshes=["Midship crossing"],
        max_top_crossing_center_change_px=round(max(abs(x) for x in plan_delta),2),painted_door_center=pair["trial"]["views"]["painting"]["door"]["center"],
        now_visible_stern_centers=pair["trial"]["views"]["stern"]["outlet_centers"],
        older_glass_absolute= Counter(r["at_drawing"] for r in pair["trial"]["views"]["painting"]["door"]["passage"]),
        older_room_first_surfaces=dict(Counter(controls["doorway"])),arch_openings=controls["openings"],
        method=["Keep the parent’s hull and blade socket lengths straight. Vary intermediate octagonal sections, lift, sweep and crest position.",
                "Favor the most clear sky on a wider traced patch, then at the old columns. Reject a fold, a new collision or lost glazing.",
                "After selecting the shape, exclude fitting pixels from the offset painting grid. Count newly exposed and newly covered sky.",
                "Reopen both Blender scenes and both exchange models. Compare every retained mesh and check both socket surfaces.",
                "Check nearest triangle surfaces in both directions and interior edge pairs for the doorway frame, glazing and hall.",
                "Repeat the port and stern marks and inspect clear sky below the lower stern bridge. Compare with rendered transparency.",
                "The 50-degree centerline measures a section of the exterior crossing. Interior stairs or a walkable route were not modeled."],
        details=file(detail_path),receipts=[file(p) for p in sorted(OUT.glob("*.ledger-record.json"))],
        viewer="hull-review.html?ship=glacier-tongue&round=216&reference=middle-crossing"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--browser-proof", type=Path, help="Attach a completed comparison of the two rotating models")
    args = parser.parse_args()
    if args.browser_proof:
        attach_browser_check(args.browser_proof, CHECKS, parent_key="working")
    else:
        main()
