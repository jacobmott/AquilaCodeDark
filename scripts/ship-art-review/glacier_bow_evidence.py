"""Assemble the three registered comparisons after the round 252 Blender checks."""
import argparse
from datetime import datetime, timezone
import os
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, __version__ as pillow_version

import glacier_stern_evidence as layout
from glacier_stern_evidence import file, read, row, text, write


OUT = layout.ART / "glacier-bow-fitting-r252/glacier-tongue"
CHECKS = layout.TESTS / "research-battleship-glacier-bow-fitting.json"
PARENT = layout.TESTS / "research-battleship-glacier-stern-size.json"
REGISTRATION = layout.TESTS / "research-battleship-whole-hull-rereview.json"
LABELS = {"painting": "Painting", "port": "Port", "starboard": "Starboard"}
CENTERS = {"painting": 218, "port": 266, "starboard": 1453}


def marked(path, crop, scale, x, target, result=None):
    with Image.open(path) as src:
        if result is None:
            pic = src.crop(crop).resize(((crop[2]-crop[0])*scale, (crop[3]-crop[1])*scale),
                                        Image.Resampling.LANCZOS).convert("RGBA")
        else:
            pic = src.convert("RGBA")
    px = (x+.5-crop[0])*scale
    def tick(y, side, color):
        py = (y+.5-crop[1])*scale
        points = [(px+side*7, py), (px+side*24, py), (px+side*24, py-4)]
        draw = ImageDraw.Draw(pic)
        draw.line(points, fill="#0a1b25", width=6)
        draw.line(points, fill=color, width=3)
    measured = None
    if result is not None:
        mask = np.asarray(pic.getchannel("A"))[:, int(px)] > 127
        measured = round(crop[1] + (np.flatnonzero(mask)[-1]+.5)/scale - .5)
        if abs(measured-result) > 1:
            raise ValueError(f"Rendered edge disagrees with reopened mesh at {path.name}: {measured} vs {result}")
        tick(result, 1, "#77d6ca")
    tick(target, -1, layout.GOLD)
    return pic, measured


def offset_label(pixels):
    return f"{abs(pixels)} px {'high' if pixels < 0 else 'low'}" if pixels else "at the mark"


def boards(marks, paths):
    crops = read(OUT / "approved-renders.ledger-record.json")["jobs"][0]["settings"]["crops"]
    close, whole, gallery = (OUT / name for name in ("bow-three-views.webp", "whole-and-shoulder.webp", "bow-gallery.webp"))
    board = Image.new("RGB", (layout.W, 1190), layout.BG)
    text(board, 30, 22, "Glacier’s hanging bow fitting", 40, bold=True)
    text(board, 30, 79, "Gold marks the drawn foot. Teal marks the lowest model surface at the same column.", 23)
    raster_edges = {}
    for i, (name, title) in enumerate(LABELS.items()):
        _, crop, scale = crops[name]
        x, draw_y = CENTERS[name], marks[name]["drawing_y"]
        art, _ = marked(paths[name], crop, scale, x, draw_y)
        cells = [(title, art, None)]
        raster_edges[name] = {}
        for stage, prefix, label in (("approved", "approved", "Approved"), ("trial", "saddle", "Trial")):
            record = marks[name][stage]
            pic, edge = marked(OUT / f"{prefix}-{name}.png", crop, scale, x, draw_y, record["mesh_y"])
            cells.append((label + " · " + offset_label(record["offset_px"]), pic, None))
            raster_edges[name][stage] = edge
        row(board, 135 + i*345, 286, cells)
    board.save(close, quality=94, method=6)
    board = Image.new("RGB", (layout.W, 892), layout.BG)
    text(board, 30, 22, "The bow at ship scale", 40, bold=True)
    text(board, 30, 80, "The stepped fitting sits under the forward blue hull.", 23)
    base_image = (layout.ROOT / read(PARENT)["native"]["path"]).with_name("study-whole.png")
    row(board, 134, 244, [("Original painting", paths["painting"], (0, 179, 1024, 731)),
                          ("Approved Glacier", base_image, (64, 243, 1088, 795)),
                          ("Bow trial", OUT / "saddle-whole.png", (64, 243, 1088, 795))])
    text(board, 30, 454, "Shoulder from starboard", 30, bold=True)
    row(board, 513, 288, [("Starboard drawing", paths["starboard"], crops["starboard"][1]),
                          ("First fitting", OUT / "trial-starboard.png", None),
                          ("Collar across the hull", OUT / "saddle-starboard.png", None)])
    text(board, 30, 853, "The hull hid the first shoulder. The wider collar exposes the starboard plate.", 21, layout.GOLD)
    board.save(whole, quality=94, method=6)
    with Image.open(OUT / "saddle-whole.png") as image:
        image.save(gallery, quality=94, method=6)
    inputs = [*paths.values(), base_image, OUT / "measurements.json", OUT / "trial-starboard.png", OUT / "saddle-whole.png",
              *[OUT / f"{prefix}-{name}.png" for name in LABELS for prefix in ("approved", "saddle")]]
    job = dict(id="aquila-252-bow-comparisons-"+file(close)["sha256"][:12], provider="local", model="Pillow "+pillow_version,
               status="succeeded", prompt=None, created_at=datetime.now(timezone.utc).isoformat(),
               settings=dict(local=True, credits=0, method="Registered drawing and rendered edge ticks; whole ship and starboard shoulder"),
               inputs=[dict(path=Path(os.path.relpath(p, OUT)).as_posix()) for p in inputs],
               outputs=[p.name for p in (close, whole, gallery)])
    write(OUT / "boards.ledger-record.json", dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[job]))
    return dict(views=file(close), whole=file(whole), gallery=file(gallery)), raster_edges


def main():
    prior, registration, proof = read(PARENT), read(REGISTRATION), read(OUT / "measurements.json")
    for kind in ("native", "exchange"):
        if file(layout.ROOT / prior[kind]["path"]) != prior[kind]:
            raise ValueError("Approved Glacier source changed")
    native, exchange = OUT / "glacier-bow-saddle.blend", OUT / "glacier-bow-saddle.glb"
    views = registration["ships"]["glacier-tongue"]["views"]
    paths = {name: layout.ROOT / views[name]["source"]["path"] for name in LABELS}
    formats = proof["formats"]["native"]
    trial = formats["trial"]
    marks, means = {}, {}
    for name, column in CENTERS.items():
        stages, errors = {}, {}
        for stage, data in formats.items():
            outline = data["outlines"][name]
            stages[stage] = next(r for r in outline if r["x"] == column)
            errors[stage] = round(sum(abs(r["offset_px"]) for r in outline)/len(outline), 2)
        marks[name] = dict(drawing_y=stages["approved"]["drawing_y"], **stages)
        means[name] = errors
    images, rendered_edges = boards(marks, paths)
    write(CHECKS, dict(round=252, local_date="2026-11-28", ship="glacier-tongue", blender="5.3.0",
        authority="Jake authorized round 251’s local bow trial in chat: Sounds good. Proceed. Adoption remains a separate choice.",
        native=file(native), exchange=file(exchange), exchange_package=layout.gltf(exchange), boards=images,
        parent={kind: prior[kind] for kind in ("native", "exchange")},
        sources=dict(drawings={name: file(p) for name, p in paths.items()}, registered_cameras=file(REGISTRATION), approved_stern=file(PARENT)),
        fit=read(OUT / "saddle-depth-fit.json")["selected"], marked_edges=marks, mean_absolute_outline_errors_px=means,
        rendered_edge_y_px=rendered_edges, sampled_outlines={stage: data["outlines"] for stage, data in formats.items()},
        attachment=trial["attachment"], stern=trial["stern"], shoulder_rays=trial["shoulder_rays"],
        max_contact_difference_m=proof["max_contact_difference_m"], inherited_meshes=trial["mesh_count"]-1,
        dimensions_m={stage: data["dimensions_m"] for stage, data in formats.items()},
        earlier_trial=dict(native=file(OUT / "glacier-bow-fitting.blend"), starboard=file(OUT / "trial-starboard.png")),
        method=["Fit the foot depth to the original painting and port marks by minimizing the larger error across 17 depths.",
                "Check starboard. The hull hid the first shoulder. Extend its collar to the opposite skin using measured hull width and port stand-off.",
                "Transverse depth is an artist’s choice. Port artwork supplies the cheek texture on both sides.",
                "Reopen both native scenes and import both exchange files. Compare three marked columns, neighboring contours, and rendered alpha edges.",
                "Check a closed connected fitting, hull intersections, and four stations through the join. Verify the seven stern contacts and rear-quarter hubs.",
                "Compare every inherited mesh’s world-space triangles at millimetre precision within its own format. Replay the arch, blade, crossings and doorway."],
        detail=file(OUT / "measurements.json"), depth_options=file(OUT / "saddle-depth-fit.json"),
        viewer="hull-review.html?ship=glacier-tongue&round=216&reference=bow-fitting",
        receipts=[file(p) for p in sorted(OUT.glob("*.ledger-record.json"))], local_credits=0))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--browser-proof", type=Path)
    args = parser.parse_args()
    if args.browser_proof:
        layout.attach_browser_check(args.browser_proof, CHECKS)
    else:
        main()
