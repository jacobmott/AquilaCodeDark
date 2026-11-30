"""Lay out the fixed-camera Glacier frames and cross-check the rendered openings."""
from collections import Counter
from datetime import datetime, timezone
import os
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, __version__ as pillow_version

import glacier_stern_evidence as layout
from glacier_stern_evidence import file, read, text, write


OUT = layout.ART / "glacier-whole-review-r255/glacier-tongue"
CHECKS = layout.TESTS / "research-battleship-glacier-whole-review.json"
ORIGINALS = {"painting": layout.PAINTING, "port": layout.DRAWING.with_name("port.png"), "stern": layout.DRAWING}
WHOLE = {"painting": (-16, 167, 1065, 749), "port": (-8, 10, 1708, 625), "stern": (366, -40, 1250, 837)}
DETAIL = {"painting": (596, 458, 838, 592), "port": (853, 353, 1184, 563), "stern": (388, 373, 680, 588)}
NAMES = {"painting": "Painting angle", "port": "Port", "stern": "Stern"}
STAGES = ("art", "earlier", "working")
CELL, GAP, MARGIN = 620, 24, 32
WIDTH = 3*CELL + 2*GAP + 2*MARGIN
SKY, BLOCKED = "#78e6d1", "#ff8b79"


def totals(rows):
    counts = Counter()
    for row in rows:
        counts.update(row["counts"])
    return dict(counts)


def check_render(path, origin, full_crop, rows, bow=None):
    with Image.open(path) as im:
        alpha = np.asarray(im.getchannel("A"))
    yy, xx = np.nonzero(alpha > 127)
    xmin, ymin = origin
    box = [int(xx.min())+xmin, int(yy.min())+ymin, int(xx.max())+1+xmin, int(yy.max())+1+ymin]
    if box[0] < full_crop[0] or box[1] < full_crop[1] or box[2] > full_crop[2] or box[3] > full_crop[3]:
        raise ValueError(f"Whole-ship panel cuts a silhouette: {path.name}")
    differences, sky = [], 0
    for row in rows:
        for segment in row["runs"]:
            for y in range(segment["y"][0], segment["y"][1]+1):
                clear = bool(alpha[y-ymin, row["x"]-xmin] < 128)
                sky += clear
                if clear != (segment["first_surface"] == "sky"):
                    differences.append([row["x"], y, int(alpha[y-ymin, row["x"]-xmin])])
    result = dict(alpha_bounds_art_pixels=box, marked_sky_pixels=sky, pixel_disagreements=differences)
    if bow:
        x = bow["x"]
        bottom = int(np.flatnonzero(alpha[:, x-xmin] > 127)[-1]) + ymin
        if abs(bottom-bow["mesh_y"]) > 1:
            raise ValueError(f"Bow edge disagrees with the reviewed fitting: {path.name}")
        result["bow"] = dict(x=x, drawing_y=bow["drawing_y"], bottom_y=bottom, offset_px=bottom-bow["drawing_y"])
    return result


def make_panel(path, bounds, origin, data, art, marked):
    left, top, right, bottom = bounds
    ox, oy = origin
    with Image.open(path) as im:
        cut = im.convert("RGBA").crop((left-ox, top-oy, right-ox, bottom-oy))
    scale = CELL/(right-left)
    cut = cut.resize((CELL, round((bottom-top)*scale)), Image.Resampling.LANCZOS)
    panel = Image.new("RGBA", cut.size, layout.PANEL)
    panel.alpha_composite(cut)
    if marked:
        draw = ImageDraw.Draw(panel)
        for row in data["clear_space"]:
            x = (row["x"]+.5-left)*scale
            for run in row["runs"]:
                color = layout.GOLD if art else SKY if run["first_surface"] == "sky" else BLOCKED
                draw.line((x, (run["y"][0]-top)*scale, x, (run["y"][1]+1-top)*scale-1), fill=color, width=3)
        if "door" in data:
            x, y = data["door"]["artwork" if art else "center"]
            x, y = (x-left)*scale, (y-top)*scale
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                line = (x+7*dx, y+7*dy, x+16*dx, y+16*dy)
                draw.line(line, fill="#172129", width=5)
                draw.line(line, fill="#ffffff", width=2)
    return panel


def make_board(detail, proof, summaries):
    regions = DETAIL if detail else WHOLE
    heights = [round(CELL*(b-t)/(r-l)) for l,t,r,b in regions.values()]
    canvas = Image.new("RGB", (WIDTH, 160 + sum(h+96 for h in heights)), layout.BG)
    title = "Open space around Glacier’s port doorway" if detail else "Glacier at ship scale"
    subtitle = ("Gold marks drawn sky. Teal marks open sky on the models. Coral marks a ship surface. White ticks locate the doorway."
                if detail else "Both saved ships share each camera and the same three lights. Each row uses one scale.")
    text(canvas, MARGIN, 24, title, 40, bold=True)
    text(canvas, MARGIN, 81, subtitle, 23)
    for j, label in enumerate(("Original artwork", "Earlier Glacier · 216", "Working Glacier · 252")):
        text(canvas, MARGIN+j*(CELL+GAP), 133, label, 23, layout.MUTED, True)
    y = 173
    findings = {
        "painting": "The middle crossing covers {blocked} of {total} marked sky pixels below the lit passage.",
        "port": "The outer blade covers all {blocked} marked sky pixels below the passage.",
        "stern": "The outer blade and aft crossing cover {blocked} of {total} marked sky pixels between the bridges.",
    }
    for (name, bounds), height in zip(regions.items(), heights, strict=True):
        counts = summaries[name]["surfaces"]
        total, clear = sum(counts.values()), counts.get("sky", 0)
        label = NAMES[name]
        if detail:
            label += "   ·   " + findings[name].format(blocked=total-clear, total=total)
        text(canvas, MARGIN, y, label, 23, layout.FG, True)
        for j, stage in enumerate(STAGES):
            art = stage == "art"
            view = proof["formats"]["native"]["working" if art else stage]["views"][name]
            origin = (0, 0) if art else proof["frames"][name][1][:2]
            path = ORIGINALS[name] if art else OUT / f"{stage}-{name}.png"
            panel = make_panel(path, bounds, origin, view, art, detail)
            canvas.paste(panel, (MARGIN+j*(CELL+GAP), y+40))
        y += height + 96
    path = OUT / ("doorway-and-crossings.webp" if detail else "three-whole-ship-views.webp")
    canvas.save(path, quality=94, method=6)
    return path


def main():
    proof = read(OUT / "measurements.json")
    earlier = read(layout.TESTS / "research-battleship-glacier-arrival-profile.json")
    working = read(layout.TESTS / "research-battleship-glacier-bow-fitting.json")
    stern_source = read(layout.TESTS / "research-battleship-glacier-stern-collars.json")["sources"]["stern_drawing"]
    models = {"earlier": {"native": earlier["blend"], "exchange": earlier["glb"]},
              "working": {kind: working[kind] for kind in ("native", "exchange")}}
    art = dict(painting=earlier["original"], port=working["sources"]["drawings"]["port"], stern=stern_source)
    for record in [*art.values(), *(r for pair in models.values() for r in pair.values())]:
        if file(layout.ROOT / record["path"])["sha256"] != record["sha256"]:
            raise ValueError(f"Source hash changed: {record['path']}")
    summaries, raster = {}, {}
    for name in ORIGINALS:
        verified = proof["formats"]["native"]["working"]["views"][name]
        summaries[name] = dict(surfaces=totals(verified["clear_space"]), neighbors=totals(verified["neighbor_space"]),
                               behind=verified["behind"])
        raster[name] = {}
        for stage in models:
            data = proof["formats"]["native"][stage]["views"][name]
            if data != verified:
                raise ValueError(f"Earlier and working bay readings differ from {name}")
            bow_mark = working["marked_edges"].get(name, {}).get("approved" if stage == "earlier" else "trial")
            raster[name][stage] = check_render(OUT / f"{stage}-{name}.png", proof["frames"][name][1][:2],
                                               WHOLE[name], data["clear_space"], bow_mark)
            if len(raster[name][stage]["pixel_disagreements"]) > 1:
                raise ValueError(f"Rendered sky disagrees with mesh rays: {name} {stage}")
        if "door" in verified:
            door = verified["door"]
            summaries[name].update(door_center_px=door["center"], drawn_center_px=door["artwork"], offset_px=door["offset_px"],
                                   blade_tip_px=verified["blade_tip"], visible_glass_at_drawing=dict(Counter(
                                       point["at_drawing"] for point in door["passage"])))
    boards = dict(whole=make_board(False, proof, summaries), bay=make_board(True, proof, summaries))
    frames = {stage: {name: file(OUT / f"{stage}-{name}.png") for name in ORIGINALS} for stage in models}
    inputs = [*ORIGINALS.values(), *(layout.ROOT / r["path"] for group in frames.values() for r in group.values()),
              OUT / "measurements.json"]
    job = dict(id="aquila-255-comparisons-"+file(boards["bay"])["sha256"][:12], provider="local",
               model="Pillow " + pillow_version, status="succeeded", prompt=None,
               created_at=datetime.now(timezone.utc).isoformat(), settings=dict(local=True, credits=0, whole=WHOLE, detail=DETAIL),
               inputs=[dict(path=Path(os.path.relpath(path, OUT)).as_posix()) for path in inputs],
               outputs=[path.name for path in boards.values()])
    receipt = OUT / "boards.ledger-record.json"
    if not receipt.exists() or read(receipt)["jobs"][0]["id"] != job["id"]:
        write(receipt, dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[job]))
    controls = {stage: proof["formats"]["native"][stage]["controls"] for stage in models}
    write(CHECKS, dict(round=255, local_date="2026-11-28", ship="glacier-tongue",
        authority="Jake approved round 254’s local whole-ship comparison in chat: Okay, proceed.",
        models=models, artwork={k: file(path) for k,path in ORIGINALS.items()}, frames=frames,
        camera_basis=dict(painting_and_port=file(layout.TESTS / "research-battleship-whole-hull-rereview.json"),
                          stern="Straight stern, 808 drawn beam pixels per 420.268 m. Center outlet at (860,413). "
                               "This fixes the overall beam and central hub in the drawing; neither is an independent test.",
                          cameras=proof["cameras"], render_frames=proof["frames"]),
        boards={k: file(path) for k,path in boards.items()}, bay=summaries, rendered_alpha=raster, retained=controls,
        geometry_changes=proof["changes"]["native"], source_hashes_rechecked=True,
        all_seven_centers_visible=all(v=="Aft housing "+k for k,v in
            proof["formats"]["native"]["working"]["views"]["stern"]["outlet_centers"].items()),
        detail=file(OUT/"measurements.json"), receipts=[file(p) for p in sorted(OUT.glob("*.ledger-record.json"))],
        method=["Reopen both Blender scenes and both glTF files. Identify the nearest full-scene surface on each marked ray.",
                "Trace three columns inside clear artwork sky in each view. Repeat two pixels either side. Counts apply only to the marked spans.",
                "Query all other meshes without the named blocker to test what lies behind it. No model geometry or visibility is saved or altered.",
                "Cross-check ray visibility against rendered alpha at the original pixel centers. Antialiasing can change the last pixel.",
                "Compare world-space mesh triangles rounded to one millimetre within each format. Compare all bay readings across both formats."],
        recommendation="Test the middle crossing on a separate copy to open the painted gap. Keep both contacts, the doorway and blade fixed. "
                       "The port drawing’s sampled gap is blocked by the blade and needs a separate decision.",
        local_credits=0))


if __name__ == "__main__":
    main()
