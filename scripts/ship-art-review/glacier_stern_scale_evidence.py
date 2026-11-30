"""Compare the fixed-camera Glacier size trial after Blender verification."""
import argparse
from datetime import datetime, timezone
import math
import os
from pathlib import Path

from PIL import Image, ImageDraw, __version__ as pillow_version

import glacier_stern_evidence as layout
from glacier_stern_evidence import file, read, row, text, write


OUT = layout.ART / "glacier-stern-size-r249/glacier-tongue"
APPROVED = layout.OUT
CHECKS = layout.TESTS / "research-battleship-glacier-stern-size.json"
PORT = layout.DRAWING.with_name("port.png")


def marked_gap(points):
    with Image.open(OUT / "study-bank.png") as src:
        im = src.convert("RGBA")
    # The stern camera uses 1.62 pixels per metre. The bank crop starts at
    # (349, 315) in that camera and renders at twice its native size.
    a, b = [((603 - 1.62 * y - 349) * 2, (548 - 1.62 * z - 315) * 2) for y, z in points]
    dx, dy = b[0] - a[0], b[1] - a[1]
    length = math.hypot(dx, dy)
    nx, ny = -dy / length * 4, dx / length * 4
    lines = [(a, b)]
    for x, y in (a, b):
        lines.append(((x - nx, y - ny), (x + nx, y + ny)))
    draw = ImageDraw.Draw(im)
    for color, width in (("#12232b", 5), (layout.GOLD, 2)):
        for ends in lines:
            draw.line(ends, fill=color, width=width)
    return im


def bow_mark(path, x, y):
    with Image.open(path) as source:
        im = source.convert("RGBA")
    pen = ImageDraw.Draw(im)
    size = 13 if path == PORT else 26
    for sign in (-1, 1):
        pen.line((x + sign * size, y, x + sign * size / 4, y), fill="#13242c", width=4)
        pen.line((x + sign * size, y, x + sign * size / 4, y), fill=layout.GOLD, width=2)
    return im


def comparisons(summary, bow):
    bank = OUT / "stern-size-comparison.webp"
    whole = OUT / "whole-and-bow.webp"
    gallery = OUT / "glacier-stern-size-gallery.webp"
    im = Image.new("RGB", (layout.W, 910), layout.BG)
    text(im, 30, 24, "Glacier’s stern with 15% larger faces", 40, bold=True)
    text(im, 30, 81, "All seven outlets use the same mounts. Both models share each camera.", 23)
    row(im, 135, 270, [("Stern drawing", layout.DRAWING, (560, 236, 1145, 600)),
                        ("Approved Glacier", APPROVED / "study-bank.png", None),
                        ("15% larger faces", OUT / "study-bank.png", None)])
    text(im, 30, 471, "Rear quarter and the closest rim gap", 30, bold=True)
    witness = summary["stern_rim"]["trial"]
    row(im, 533, 270, [("Approved rear quarter", APPROVED / "study-quarter.png", (0, 0, 854, 540)),
                        ("15% larger, same angle", OUT / "study-quarter.png", (0, 0, 854, 540)),
                        ("Closest rims from behind", marked_gap(witness["nearest_points_m"]), (314, 305, 537, 504))])
    text(im, 30, 860, f"The gold line spans {witness['gap_m']:.2f} m from behind. "
         f"The same pair clears by {summary['rim']['trial']['gap_m']:.2f} m in 3D.", 22, layout.GOLD)
    im.save(bank, quality=94, method=6)
    im = Image.new("RGB", (layout.W, 886), layout.BG)
    text(im, 30, 24, "Glacier from the painting angle", 40, bold=True)
    text(im, 30, 81, "The stern trial also rechecks the lower bow at its original marks.", 23)
    row(im, 136, 249, [("Original painting", layout.PAINTING, (0, 170, 1024, 710)),
                        ("Approved Glacier", APPROVED / "study-whole.png", (64, 234, 1100, 774)),
                        ("15% larger faces", OUT / "study-whole.png", (64, 234, 1100, 774))])
    text(im, 30, 469, "Lower bow from port", 30, bold=True)
    px, py = bow["port"]["model_edges_px"][1]
    panel_x, panel_y = 2 * (px - 95), 2 * (py - 490)
    row(im, 532, 236, [("Port drawing", bow_mark(PORT, px, bow["port"]["drawing_y_px"]), (95, 490, 360, 610)),
                        ("Approved lower edge", bow_mark(OUT / "approved-bow-port.png", panel_x, panel_y), None),
                        ("Trial lower edge", bow_mark(OUT / "study-bow-port.png", panel_x, panel_y), None)])
    text(im, 30, 836, "The marked bow edge still sits 14 pixels high from port and 38 pixels high in the painting.", 21, layout.GOLD)
    im.save(whole, quality=94, method=6)
    with Image.open(OUT / "study-whole.png") as src:
        src.save(gallery, quality=94, method=6)
    inputs = [layout.DRAWING, layout.PAINTING, PORT, OUT / "measurements.json",
              *[d / name for d in (APPROVED, OUT) for name in ("study-bank.png", "study-quarter.png", "study-whole.png")],
              OUT / "approved-bow-port.png", OUT / "study-bow-port.png"]
    job = dict(id="aquila-249-comparisons-" + file(bank)["sha256"][:12], provider="local", model="Pillow " + pillow_version,
               status="succeeded", prompt=None, created_at=datetime.now(timezone.utc).isoformat(),
               settings=dict(method="Arrange approved and trial renders with measured rim and lower-bow marks", local=True, credits=0),
               inputs=[dict(path=Path(os.path.relpath(p, OUT)).as_posix()) for p in inputs],
               outputs=[p.name for p in (bank, whole, gallery)])
    write(OUT / "comparisons.ledger-record.json", dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[job]))
    return {"rims": file(bank), "whole": file(whole), "gallery": file(gallery)}


def main():
    parent = read(layout.CHECKS)
    proof = read(OUT / "measurements.json")
    formats = proof["formats"]
    before, trial = formats["approved"], formats["native"]
    summary = {}
    for metric in ("housing", "rim", "stern_rim"):
        pair = min(trial["pairs"], key=lambda k: trial["pairs"][k][metric]["gap_m"])
        old_pair = min(before["pairs"], key=lambda k: before["pairs"][k][metric]["gap_m"])
        summary[metric] = dict(trial_pair=pair, trial=trial["pairs"][pair][metric],
                               approved_pair=old_pair, approved=before["pairs"][old_pair][metric])
    visuals = comparisons(summary, trial["lower_bow"])
    native, exchange = OUT / "glacier-stern-115.blend", OUT / "glacier-stern-115.glb"
    for k in ("native", "exchange"):
        if parent[k] != file(layout.ROOT / parent[k]["path"]):
            raise ValueError(f"Approved {k} changed")
    spreads = {}
    for design, exchange_key in (("approved", "approved_exchange"), ("native", "exchange")):
        spreads[design] = max(abs(row[k]["gap_m"] - formats[exchange_key]["pairs"][pair][k]["gap_m"])
                              for pair, row in formats[design]["pairs"].items() for k in row)
    beam = proof["inherited_controls"]["dimensions_m"][1]
    write(CHECKS, dict(round=249, local_date="2026-11-28", ship="glacier-tongue", blender="5.3.0",
        authority="Jake approved the round 248 local comparison in chat. Adopting the enlarged faces awaits his choice.",
        parent={k: parent[k] for k in ("native", "exchange")}, native=file(native), exchange=file(exchange),
        exchange_package=layout.gltf(exchange), boards=visuals,
        sources=dict(approved_study=file(layout.CHECKS), stern_drawing=file(layout.DRAWING), original_painting=file(layout.PAINTING),
                     port_drawing=file(PORT), stern_bounds=file(PORT.with_name("panels.json"))),
        fit="Scale the drawn faces in local transverse and vertical directions by 1.15. Keep axial depth and UVs. Ease the sleeve into the fixed original roots.",
        span_factors_xyz=proof["actual_span_factors_xyz"], mounts=trial["mounts"], profiles=trial["profiles"],
        measured_face_width_pct_of_beam={name: round(100 * d["mounts"]["2.2"]["face_span_xyz_m"][1] / beam, 3)
                                         for name, d in (("approved", before), ("trial", trial))},
        round248_guide_gap_m=3.79, closest=summary, largest_reopened_gap_difference_m=spreads,
        pair_gaps_m={pair: {k: dict(approved=before["pairs"][pair][k]["gap_m"], trial=result["gap_m"])
                            for k, result in row.items()} for pair, row in trial["pairs"].items()},
        method=["Use the actual triangles reopened in Blender and reimported from both glTF files. Check all 21 pairs.",
                "A positive separating interval rules out intersection. Triangle distances check vertices against opposite faces in both directions and interior edge pairs.",
                "The straight stern test flattens just the outlet faces into their camera plane. Verify the closest points lie on the measured surfaces.",
                "The guide circles omit the oval outer lips and axial offsets. Full housings also include sleeves and inboard mounting geometry.",
                "All seven complete housings intersect the main hull. Compare 168 original root vertex positions per housing against round 246.",
                "Probe six radii with 144 rays each. Test 192 rim positions per outlet from stern and rear quarter, plus each actual hub in the rear quarter."],
        lower_bow=trial["lower_bow"], retained_arch_and_hull=proof["inherited_controls"],
        detailed_measurements=file(OUT / "measurements.json"),
        viewer="hull-review.html?ship=glacier-tongue&round=216&reference=stern-115&view=stern",
        renders=dict(source="Local Cycles matched to the round 246 cameras", credits=0,
                     receipts=[file(p) for p in sorted(OUT.glob("*.ledger-record.json"))])))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--browser-proof", type=Path)
    args = parser.parse_args()
    if args.browser_proof:
        layout.attach_browser_check(args.browser_proof, CHECKS)
    else:
        main()
