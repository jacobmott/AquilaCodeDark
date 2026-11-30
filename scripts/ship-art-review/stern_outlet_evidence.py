"""Build the matched stern boards and record the two local working models."""
from datetime import datetime, timezone
import os
from pathlib import Path
import sys

from PIL import Image, ImageDraw, __version__

from paired_hull_evidence import (
    ART, BACK, GOLD, INK, PANEL, ROOT, SHIPS, SUB, art_frame, label, paste_image, read, rec, reference, write,
)
from stern_detail_evidence import delta_width


OUT = ART / "stern-outlet-fit-r264"
PARENT = ROOT / "Docs/Testing/research-battleship-lower-hulls.json"
PROOF = ROOT / "Docs/Testing/research-battleship-stern-outlets.json"


def comparison(ship, parent, detail):
    folder = OUT / ship
    previous = ROOT / parent["model"]["native"]["path"]
    rows = [
        ("Exhaust bank" if ship == "delta-tree" else "Outlet armor", detail, folder / "before-detail.png", folder / "after-detail.png"),
        ("Whole stern", art_frame(ship, "stern"), previous.parent / "after-stern.png", folder / "after-stern.png"),
        ("Painting view", art_frame(ship, "painting"), previous.parent / "after-painting.png", folder / "after-painting.png"),
    ]
    width, gap, margin = 680, 14, 26
    sizes = [round(width * original.height / original.width) for _, original, _, _ in rows]
    canvas = Image.new("RGB", (2 * margin + 3 * width + 2 * gap, 116 + sum(51 + h for h in sizes)), BACK)
    draw = ImageDraw.Draw(canvas)
    label(draw, (margin, 16), SHIPS[ship][0], 39, INK, True)
    for i, heading in enumerate(("Original artwork", "Study 263", "Study 264")):
        label(draw, (margin + i * (width + gap), 73), heading, 24, GOLD if i == 2 else SUB, True)
    y = 118
    for (heading, original, earlier, working), height in zip(rows, sizes):
        label(draw, (margin, y), heading, 21, INK, True)
        y += 30
        with Image.open(earlier) as before, Image.open(working) as after:
            for i, im in enumerate((original, before, after)):
                x = margin + i * (width + gap)
                draw.rectangle((x, y, x + width - 1, y + height - 1), fill=PANEL)
                paste_image(canvas, im, x, y, width, height)
        y += height + 21
    dest = folder / "comparison.webp"
    canvas.save(dest, quality=94, method=6)
    return dest, [p for _, _, before, after in rows for p in (before, after)]


def build():
    prior = read(PARENT)
    ships, trials, metrics = {}, {}, {}
    inputs, outputs = [Path(__file__)], []
    for ship, parent in prior["ships"].items():
        folder = OUT / ship
        source = reference(ship, "stern")
        camera = folder / "detail-view.json"
        with Image.open(source) as original:
            crop = original.convert("RGB").crop(read(camera)["source_crop"])
        detail = folder / "detail-source.webp"
        crop.resize((2 * crop.width, 2 * crop.height), Image.Resampling.LANCZOS).save(detail, quality=96, method=6)
        board, board_sources = comparison(ship, parent, crop)
        gallery = folder / "gallery.webp"
        with Image.open(folder / "after-painting.png") as im:
            background = Image.new("RGB", im.size, PANEL)
            background.paste(im, mask=im.getchannel("A"))
            background.save(gallery, quality=94, method=6)
        inputs.extend([camera, source, reference(ship, "painting"), *board_sources])
        outputs.extend([board, detail, gallery])

        tests = read(folder / "reopened.json")
        native = tests["formats"]["native"]
        cameras = read(folder / "camera-test.json")
        viewer = parent["viewer"].replace("lower-hull", "stern-outlets")
        ships[ship] = dict(
            viewer=viewer, close_up=viewer + "&view=working", parent_viewer=parent["viewer"],
            parent_focus=parent["viewer"] + "&view=working&focusRound=264", parent=parent["model"],
            model={key: rec(folder / (ship + ext)) for key, ext in (("native", ".blend"), ("exchange", ".glb"))},
            board=rec(board), gallery=rec(gallery), source_detail=rec(detail), detail_camera=rec(camera),
            original_art={key: rec(reference(ship, key)) for key in ("stern", "painting", "top", "port")},
            checks=rec(folder / "reopened.json"), camera_tests=rec(folder / "camera-test.json"),
            layout=rec(folder / "layout.json"), package=tests["package"],
            views={p.stem: rec(p) for p in sorted(folder.glob("*.png"))},
            receipts=[rec(p) for p in sorted(folder.glob("*.ledger-record.json"))],
        )
        metrics[ship] = dict(
            units="Native pixels in the original stern drawing",
            independent_outlets=cameras["unused_hubs"], cameras=len(cameras["rows"]),
            best_camera_only=min(row["unused_hub_error_px"] for row in cameras["rows"]),
            mean_error={stage: {k: v for k, v in native[stage].items() if k.endswith("_px")} for stage in ("before", "after")},
            fixed_root_vertices={k: v["fixed_unique_root_vertices"] for k, v in native["motion"].items()},
            added_parts=len(native["added"]), tested_existing_meshes=native["unchanged_meshes"] + len(native["changed"]),
        )
        trials[ship] = [rec(p) for p in sorted((OUT / "trials" / ship / "spread").iterdir()) if p.is_file()]

    rel = lambda p: Path(os.path.relpath(p, OUT)).as_posix()
    job = dict(id="aquila-264-boards-" + rec(outputs[0])["sha256"][:12], provider="pillow", model=__version__,
               prompt=None, status="succeeded", created_at=datetime.now(timezone.utc).isoformat(),
               inputs=[dict(path=rel(p)) for p in dict.fromkeys(inputs)], outputs=[rel(p) for p in outputs],
               settings=dict(local=True, credits=0))
    receipt = OUT / "boards.ledger-record.json"
    write(receipt, dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[job]))
    lamps = read(OUT / "glacier-tongue/lamp-check.json")
    selection = read(OUT / "glacier-vane-choice.json")
    chosen = lamps["results"][selection["selected"]]
    measured = lamps["results"]["working"]
    if abs(chosen["held"] - measured["held"]) > .003 or measured["held"] >= lamps["results"]["gain-1"]["held"]:
        raise ValueError("Final lamp render did not reproduce the independent improvement")
    recipes = ("stern_landmark_art.py", "stern_outlet_study.py", "stern_service_armor.py", "verify_stern_outlets.py",
               "stern_camera_test.py", "stern_lamp_match.py", Path(__file__).name)
    write(PROOF, dict(
        round=264, local_date="2026-11-29", authority="Jake requested independent local iteration on both editable ships.",
        blender="5.3.0", local_credits=0, ships=ships, outlet_fit=metrics,
        delta_width=dict(before=prior["delta_width"]["after"], after=delta_width(OUT / "delta-tree")),
        drawing_marks=rec(OUT / "art-marks.json"), textures=[rec(p) for p in sorted(OUT.glob("*.png"))],
        glacier_lamps=dict(check=rec(OUT / "glacier-tongue/lamp-check.json"), selection=rec(OUT / "glacier-vane-choice.json"),
                           gain=selection["gain"], before=lamps["results"]["gain-1"]["held"], after=measured["held"],
                           trials=[rec(p) for p in sorted((OUT / "lamp-trials").glob("*/*")) if p.is_file()]),
        spacing_trials=trials, drawing_receipt=rec(OUT / "drawing.ledger-record.json"), boards_receipt=rec(receipt),
        recipes=[rec(Path(__file__).with_name(name)) for name in recipes],
    ))


def attach_browser():
    data = read(PROOF)
    results = read(OUT / "viewer-check.json")
    for ship, entry in data["ships"].items():
        for key in ("model", "parent", "board", "detail_camera", "source_detail", "gallery"):
            expected = entry[key]["exchange"] if key in ("model", "parent") else entry[key]
            if results["models"][ship][key] != expected["sha256"]:
                raise ValueError(f"Wrong served {key} for {ship}")
    if results["page_errors"]:
        raise ValueError("The viewer raised an error")
    data["browser_check"] = rec(OUT / "viewer-check.json")
    write(PROOF, data)


if __name__ == "__main__":
    attach_browser() if "--attach-browser" in sys.argv else build()
