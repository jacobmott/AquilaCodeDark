"""Assemble the local Glacier 246 review after Blender build, verify and render."""
from datetime import datetime, timezone
from functools import lru_cache
from hashlib import sha256
from pathlib import Path
import argparse
import json
import os
import struct

from PIL import Image, ImageDraw, ImageFont, __version__ as pillow_version


ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / "Assets/ShipConcepts"
OUT = ART / "glacier-stern-r246/glacier-tongue"
PAINTING = ART / "sunburst-r144/41-glacier-tongue.png"
DRAWING = ART / "turnaround-sheets-r190/glacier-tongue/stern.png"
TRIPO_BOARD = ART / "manual-tripo-r242/glacier-tongue/stern.webp"
TESTS = ROOT / "Docs/Testing"
CHECKS = TESTS / "research-battleship-glacier-stern-collars.json"
BG, PANEL, FG, MUTED, GOLD = "#11212a", "#273943", "#f0f1ec", "#b5c6cb", "#f2c87e"
W, GUTTER, PANEL_W = 1536, 30, 472


def read(path):
    return json.loads(path.read_bytes())


def write(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def file(path):
    return dict(path=path.relative_to(ROOT).as_posix(), bytes=path.stat().st_size, sha256=sha256(path.read_bytes()).hexdigest())


@lru_cache
def font(size, bold=False):
    return ImageFont.truetype(str(Path(os.environ["WINDIR"]) / "Fonts" / ("segoeuib.ttf" if bold else "segoeui.ttf")), size)


def text(im, x, y, words, size=21, fill=FG, bold=False):
    ImageDraw.Draw(im).text((x, y), words, fill=fill, font=font(size, bold), anchor="lt")


def row(im, y, height, cells):
    for index, (label, path, region) in enumerate(cells):
        x = GUTTER + index * (PANEL_W + GUTTER)
        text(im, x, y, label, 22, MUTED, True)
        if isinstance(path, Image.Image):
            pic = path.convert("RGBA")
        else:
            with Image.open(path) as image:
                pic = image.convert("RGBA")
        if region:
            pic = pic.crop(region)
        scale = min(PANEL_W / pic.width, height / pic.height)
        pic = pic.resize((round(pic.width * scale), round(pic.height * scale)), Image.Resampling.LANCZOS)
        top = y + 36
        ImageDraw.Draw(im).rectangle((x, top, x + PANEL_W - 1, top + height - 1), fill=PANEL)
        im.paste(pic, (x + (PANEL_W - pic.width) // 2, top + (height - pic.height) // 2), pic)


def boards():
    close = OUT / "outlet-comparison.webp"
    whole = OUT / "whole-comparison.webp"
    gallery = OUT / "glacier-stern-gallery.webp"
    im = Image.new("RGB", (W, 908), BG)
    text(im, GUTTER, 24, "Glacier Tongue’s stern outlets", 41, bold=True)
    text(im, GUTTER, 82, "Seven mounts. Smaller upper and lower outlets surround the large center dish.", 23)
    row(im, 134, 278, [
        ("Stern drawing", DRAWING, (560, 236, 1145, 600)),
        ("Approved Glacier", OUT / "parent-bank.png", None),
        ("New collars", OUT / "study-bank.png", None),
    ])
    text(im, GUTTER, 480, "Center outlet in plain gray", 30, bold=True)
    row(im, 535, 275, [
        ("Jake’s Tripo model", TRIPO_BOARD, (623, 497, 913, 784)),
        ("Approved Glacier", OUT / "parent-close-gray.png", (33, 30, 411, 402)),
        ("New collars", OUT / "study-close-gray.png", (33, 30, 411, 402)),
    ])
    text(im, GUTTER, 867, "Two raised rings and the central hub cast shadows after the color is removed.", 21, GOLD)
    im.save(close, quality=94, method=6)
    im = Image.new("RGB", (W, 926), BG)
    text(im, GUTTER, 24, "Glacier at ship scale", 41, bold=True)
    text(im, GUTTER, 82, "The approved arch and port blade seen from the original painting angle.", 23)
    row(im, 135, 248, [
        ("Original painting", PAINTING, (0, 170, 1024, 710)),
        ("Approved Glacier", OUT / "parent-whole.png", (64, 234, 1100, 774)),
        ("Collar study", OUT / "study-whole.png", (64, 234, 1100, 774)),
    ])
    text(im, GUTTER, 454, "From the stern", 30, bold=True)
    row(im, 510, 315, [
        ("Stern drawing", DRAWING, (413, 0, 1307, 718)),
        ("Whole collar study", OUT / "study-stern.png", None),
        ("Collars at an angle", OUT / "study-quarter.png", (0, 0, 854, 540)),
    ])
    text(im, GUTTER, 875, "The middle outlets sit farther apart relative to their diameter than the drawing shows.", 21, GOLD)
    im.save(whole, quality=94, method=6)
    with Image.open(OUT / "study-whole.png") as img:
        img.save(gallery, quality=94, method=6)
    inputs = [DRAWING, PAINTING, TRIPO_BOARD, *sorted(OUT.glob("parent-*.png")), *sorted(OUT.glob("study-*.png"))]
    job = dict(id="aquila-246-comparisons-" + file(close)["sha256"][:12], provider="local", model="Pillow " + pillow_version,
               status="succeeded", prompt=None, created_at=datetime.now(timezone.utc).isoformat(),
               settings=dict(method="Layout of local drawings and fixed-camera renders", local=True, credits=0),
               inputs=[dict(path=Path(os.path.relpath(p, OUT)).as_posix()) for p in inputs],
               outputs=[p.name for p in (close, whole, gallery)])
    write(OUT / "comparisons.ledger-record.json", dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[job]))
    return {"outlets": file(close), "whole": file(whole), "gallery": file(gallery)}


def gltf(path):
    with path.open("rb") as stream:
        magic, version, size = struct.unpack("<4sII", stream.read(12))
        length, tag = struct.unpack("<I4s", stream.read(8))
        assert (magic, version, size, tag) == (b"glTF", 2, path.stat().st_size, b"JSON")
        data = json.loads(stream.read(length))
    assert all("bufferView" in tex and "uri" not in tex for tex in data["images"])
    assert all("uri" not in buf for buf in data["buffers"])
    return dict(meshes=len(data["meshes"]), embedded_images=len(data["images"]),
                triangles=sum(data["accessors"][p["indices"]]["count"] // 3 for m in data["meshes"] for p in m["primitives"]),
                outlet_materials=[m["name"] for m in data["materials"] if m["name"].startswith("Glacier stern ·")])


def main():
    visuals = boards()
    source = TESTS / "research-battleship-manual-tripo-glacier.json"
    manual = read(source)
    parent = read(TESTS / "research-battleship-glacier-diagonal-arch.json")["studies"]["arch"]
    for key in ("native", "exchange"):
        assert file(ROOT / parent[key]["path"]) == parent[key]
    readings = read(OUT / "measurements.json")
    native, exchange = OUT / "glacier-stern.blend", OUT / "glacier-stern.glb"
    rows = readings["candidate"]["blend"]
    width = rows["2.3"]["center_yz_m"][0] - rows["2.1"]["center_yz_m"][0]
    drawn_centers = manual["measurements"]["stern"]["layout"]["drawing_centers_px"]
    centers = drawn_centers[4][0] - drawn_centers[2][0]
    guides = {"top": 46, "middle_side": 84, "center": 97, "bottom": 51}
    write(CHECKS, dict(round=246, local_date="2026-11-28", ship="glacier-tongue", blender="5.3.0",
        authority="Jake authorized the next Glacier pass in chat. The stern outlets were the artist's choice. Local candidate.",
        parent=dict(native=parent["native"], exchange=parent["exchange"], selected="27° arch with original Glacier 216 blade"),
        sources=dict(stern_drawing=file(DRAWING), original_painting=file(PAINTING), prior_study=file(source),
                     manual_tripo_sha256=manual["source"]["package"]["sha256"], manual_comparison=file(TRIPO_BOARD)),
        native=file(native), exchange=file(exchange), exchange_package=gltf(exchange), boards=visuals,
        proof=readings, detailed_measurements=file(OUT / "measurements.json"),
        proportions=dict(drawn_radius_guides_px=guides, drawn_outer_middle_span_px=centers,
                         model_outer_middle_span_m=round(width, 3), model_center_guide_diameter_m=2 * rows["2.2"]["guide_radius_m"],
                         drawing_span_in_center_diameters=round(centers / (2 * guides["center"]), 2),
                         model_span_in_center_diameters=round(width / (2 * rows["2.2"]["guide_radius_m"]), 2)),
        method=["Retained the first seven original rings and mounting cap on each housing. Closed manifold checks passed before export.",
                "Fitted the central Tripo depth profile to each drawn outlet diameter. Added four radial ties, swept ribs and a segmented lip.",
                "Each collar uses its own portion of the rear drawing for color. Amber emission strength and six scaled profiles are art choices.",
                "Cast 144 whole-scene rays per radius from the stern at six radii per outlet. Results count first-hit surfaces.",
                "Also replayed the round 242 rounded pixel fan, plus six intermediate radii relative to the outer reference ring.",
                "Reopened both files and repeated the earlier arch, blade, crossings, doorway and overall dimensions checks."],
        limits=["Side outlet depths are inferred from the central Tripo profile. Their original mounting centers and spacing were retained.",
                "The middle row spans more center-outlet diameters than the drawing. Only the outer faces were resized.",
                "The local report uses the exported model. No game integration, paid generation or Git publication."],
        decisions=dict(approved_baseline="Glacier 244 arch only", study="For Jake's visual review"),
        viewer="hull-review.html?ship=glacier-tongue&round=216&reference=stern-collars&view=stern",
        render_receipts=[file(p) for p in sorted(OUT.glob("*.ledger-record.json"))]))


def attach_browser_check(path, checks_path=CHECKS, parent_key="parent"):
    receipt, study = read(path), read(checks_path)
    if receipt["errors"] or len(receipt["models"]) != 2 or len(receipt["boards"]) != 2:
        raise ValueError("Incomplete browser checks")
    for record, expected in zip(receipt["models"], (study["exchange"], study[parent_key]["exchange"]), strict=True):
        frames = {record[view] for view in ("stern", "clay", "port", "orbit", "gallery")}
        if record["sha256"] != expected["sha256"] or len(frames) != 5:
            raise ValueError("Browser copy or view checks failed")
    study["browser_check"] = dict(method="Local HTTP GET and headless Chrome with WebGL",
                                  decoded_boards=receipt["boards"], models=receipt["models"], page_errors=receipt["errors"])
    write(checks_path, study)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--browser-proof", type=Path, help="Attach the viewer checks to the built evidence")
    args = parser.parse_args()
    if args.browser_proof:
        attach_browser_check(args.browser_proof)
    else:
        main()
