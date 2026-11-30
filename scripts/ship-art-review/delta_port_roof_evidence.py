"""Build Delta's matched roof and fitting comparisons from local artwork and saved Cycles frames."""
from datetime import datetime, timezone
from hashlib import sha256
from io import BytesIO
from pathlib import Path
import json
import os
import struct

import numpy as np
from PIL import Image, ImageDraw, __version__ as pillow_version

from glacier_stern_evidence import ART, BG, GOLD, MUTED, PANEL, ROOT, TESTS, file, gltf, read, text, write


OUT = ART / "port-roof-r260/delta-tree"
PREVIOUS = TESTS / "research-battleship-delta-tripo-foredeck.json"
CHECKS = TESTS / "research-battleship-delta-port-roof.json"
TRACE = ROOT / "Docs/Plans/ShipHulls/delta-port-roof-inserts.json"
PANELS = ART / "turnaround-sheets-r190/delta-tree"
ARTWORK = {"painting": ART / "sunburst-r144/58-delta-tree.png", "overhead": PANELS / "top.png",
           "port": PANELS / "port.png", "bow": PANELS / "bow.png"}
COLORS = {"hatch": "#95ccff", "housing": GOLD, "roof": "#76e1bc"}
VIEWER = "hull-review.html?ship=delta-tree&round=223&reference="


def plate(path, box=None):
    with Image.open(path) as im:
        cut = im.convert("RGBA")
        if box:
            cut = cut.crop(box)
        out = Image.new("RGBA", cut.size, PANEL)
        out.alpha_composite(cut)
        return out.convert("RGB")


def place(canvas, img, left, top, width, height):
    ratio = min(width / img.width, height / img.height)
    size = round(img.width * ratio), round(img.height * ratio)
    x, y = left + (width - size[0]) // 2, top + (height - size[1]) // 2
    img = img.resize(size, Image.Resampling.LANCZOS)
    ImageDraw.Draw(canvas).rectangle((left, top, left + width - 1, top + height - 1), fill=PANEL)
    canvas.paste(img, (x, y))
    return x, y, size


def save_board(canvas, label):
    stream = BytesIO()
    canvas.save(stream, "WEBP", quality=94, method=6)
    data = stream.getvalue()
    path = OUT / f"{label}-{sha256(data).hexdigest()[:12]}.webp"
    if not path.exists():
        path.write_bytes(data)
    return path


def roof_board(frames):
    canvas = Image.new("RGB", (1528, 966), BG)
    text(canvas, 27, 22, "Delta’s first port roof", 40, bold=True)
    text(canvas, 27, 80, "Twelve brass inserts follow the overhead drawing. The painting shows the finish on the nearest visible roof.", 21)
    for i, title in enumerate(("Original artwork", "Delta 240", "Delta 260")):
        text(canvas, 27 + i * 497, 137, title, 24, MUTED, True)
    for y, height, key, title, art, crop in (
        (183, 335, "cap", "Overhead · same coordinates in all three views", "overhead", (263, 403, 346, 486)),
        (585, 298, "near", "Painting · each crop centered on its roof", "painting", (389, 538, 461, 592)),
    ):
        text(canvas, 27, y, title, 24, bold=True)
        items = [plate(ARTWORK[art], crop), plate(frames["before"][key]), plate(frames["after"][key])]
        for i, im in enumerate(items):
            place(canvas, im, 27 + i * 497, y + 38, 478, height)
    return save_board(canvas, "roof-comparison")


def cross(im, x, y, color):
    draw = ImageDraw.Draw(im)
    for arm in [(-10,0,-4,0),(4,0,10,0),(0,-10,0,-4),(0,4,0,10)]:
        coords = (x+arm[0], y+arm[1], x+arm[2], y+arm[3])
        draw.line(coords, fill="#18313a", width=5)
        draw.line(coords, fill=color, width=2)


def position_board(frames, framing, readings):
    canvas = Image.new("RGB", (1510, 1216), BG)
    text(canvas, 27, 20, "Where Delta’s port fitting sits", 40, bold=True)
    text(canvas, 27, 81, "Blue marks the cabin hatch. Gold marks the fitting. Green marks the nearby round roof.", 22)
    for i, t in enumerate(("Original artwork", "Delta 260 · saved camera")):
        text(canvas, 27 + 742*i, 135, t, 24, MUTED, True)
    for y, h, key, label in ((183, 291, "foredeck", "Painting"), (538, 177, "side", "Port drawing"),
                             (782, 350, "plan", "Overhead drawing")):
        view, bounds, _ = framing[key]
        left, top, right, bottom = bounds
        text(canvas, 27, y, label, 24, bold=True)
        for i, (im, stage) in enumerate(((plate(ARTWORK[view], bounds), "drawing"), (plate(frames["after"][key]), "model"))):
            ox, oy, size = place(canvas, im, 27 + i*742, y + 39, 713, h)
            for mark in readings[view]["drawing"]:
                x, point_y = readings[view][stage][mark]
                cross(canvas, ox + (x-left)*size[0]/(right-left), oy + (point_y-top)*size[1]/(bottom-top), COLORS[mark])
    return save_board(canvas, "fitting-anchors")


def whole_board(frames, framing, adjacent):
    canvas = Image.new("RGB", (1520, 961), BG)
    text(canvas, 27, 23, "Delta at ship scale and from the bow", 40, bold=True)
    text(canvas, 27, 81, "The bow row shows both roofs around the glazed cabin. Each cross marks a roof center.", 22)
    for i, t in enumerate(("Original artwork", "Delta 240", "Delta 260")):
        text(canvas, 27 + 495*i, 135, t, 24, MUTED, True)
    text(canvas, 27, 186, "Whole ship · painting angle", 23, bold=True)
    bounds = framing["whole"][1]
    for i, im in enumerate((plate(ARTWORK["painting"], bounds), plate(frames["before"]["whole"]), plate(frames["after"]["whole"]))):
        place(canvas, im, 27 + 495*i, 225, 478, 405)
    text(canvas, 27, 665, "Bow · horizontal crop at each pair of roofs", 23, bold=True)
    # For this detail the drawing and each model are cropped around their own roof candidates.
    # Model center coordinates come from the saved point and camera, independently of its first visible surface.
    for i, stage in enumerate(("art", "before", "after")):
        if stage == "art":
            crop = (305, 353, 1465, 485)
            im = plate(ARTWORK["bow"], crop)
            points = [(393, 398), (1377, 398)]
        else:
            crop = (647, 377, 1111, 456)
            full = framing["bow"][1]
            im = plate(frames[stage]["bow"])
            fx, fy = im.width / (full[2]-full[0]), im.height / (full[3]-full[1])
            im = im.crop(tuple(round((v - full[k%2]) * (fx if k%2 == 0 else fy)) for k,v in enumerate(crop)))
            points = [adjacent[side]["projected_center"] for side in ("Starboard", "Port")]
        ox, oy, size = place(canvas, im, 27 + 495*i, 705, 478, 157)
        for x, y in points:
            cross(canvas, ox+(x-crop[0])*size[0]/(crop[2]-crop[0]), oy+(y-crop[1])*size[1]/(crop[3]-crop[1]), GOLD)
    text(canvas, 27, 895, "The drawing’s branch roots overlap. Its exposed disks are marked as candidates.", 21, MUTED)
    return save_board(canvas, "whole-and-bow")


def rendered_colors(frames, framing, marks):
    checks = {}
    art = np.asarray(plate(ARTWORK["overhead"])).astype(float)
    x0,y0,x1,y1 = framing["cap"][1]
    for stage, paths in frames.items():
        pixels = np.asarray(plate(paths["cap"])).astype(float)
        sy, sx = pixels.shape[0] / (y1-y0), pixels.shape[1] / (x1-x0)
        checks[stage] = {}
        for key in ("inserts", "untouched_roof"):
            measured = []
            for x, y, *_ in marks[key]:
                u, v = round((x-x0)*sx), round((y-y0)*sy)
                avg = pixels[v-1:v+2,u-1:u+2].mean((0, 1))
                reference = art[y,x,0] - art[y,x,2]
                measured.append(dict(at=[x,y], art=round(reference,2), rendered=round(avg[0]-avg[2],2)))
            checks[stage][key] = dict(values=measured, mean_error=round(float(np.mean([abs(p["art"]-p["rendered"]) for p in measured])),2))
    return checks


def embedded_images(path):
    data = path.read_bytes()
    n = struct.unpack_from("<I", data, 12)[0]
    document = json.loads(data[20:20+n])
    binary = memoryview(data)[28+n:]
    textures = []
    for item in document["images"]:
        view = document["bufferViews"][item["bufferView"]]
        start = view.get("byteOffset", 0)
        textures.append(sha256(binary[start:start+view["byteLength"]]).hexdigest())
    return sorted(textures)


def main():
    previous = read(PREVIOUS)
    for record in previous["study"].values():
        if file(ROOT / record["path"]) != record:
            raise ValueError("Delta 240 source changed")
    verified = read(OUT/"saved-checks.json")
    choices = read(OUT/"fitting-options.json")
    adjacent = read(OUT/"adjacent-sightlines.json")["native"]
    marks = read(TRACE)
    receipts = sorted(p for p in OUT.glob("roof-*.ledger-record.json") if not p.name.startswith("roof-boards-"))
    framing = {}
    for path in receipts:
        framing.update(read(path)["jobs"][0]["settings"].get("frames", {}))
    frames = {s: {k: OUT/f"{s}-{k}.png" for k in framing} for s in ("before", "after")}
    for side, val in adjacent["bow_roofs"].items():
        val["projected_center"] = read(ROOT/previous["sources"][0]["path"])["stations"][side]["revised"]["roof_by_view"]["bow"]
    fixed = next(r for r in choices if r["forward_m"] == 0)
    boards = {"roof": roof_board(frames), "placement": position_board(frames, framing, fixed["views"]),
              "whole": whole_board(frames, framing, adjacent["bow_roofs"])}
    gallery = OUT / "delta-roof-gallery.webp"
    with Image.open(frames["after"]["whole"]) as im:
        im.save(gallery, quality=94, method=6)
    outputs = [*boards.values(), gallery]
    token = sha256("".join(file(p)["sha256"] for p in outputs).encode()).hexdigest()[:12]
    sidecar = OUT / f"roof-boards-{token}.ledger-record.json"
    inputs = [*ARTWORK.values(), *[f for stage in frames.values() for f in stage.values()], TRACE,
              OUT/"fitting-options.json", OUT/"adjacent-sightlines.json", PREVIOUS]
    if not sidecar.exists():
        write(sidecar, dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[
            dict(id="aquila-260-roof-boards-"+token, provider="local", model="Pillow "+pillow_version, prompt=None,
                 created_at=datetime.now(timezone.utc).isoformat(), status="succeeded", settings=dict(credits=0),
                 inputs=[dict(path=Path(os.path.relpath(p, OUT)).as_posix()) for p in inputs], outputs=[p.name for p in outputs])]))
    after = verified["native"]["after"]
    exchange = ROOT / verified["exchange"]["model"]["path"]
    if embedded_images(exchange) != embedded_images(ROOT / previous["study"]["exchange"]["path"]):
        raise ValueError("The packed export does not preserve Delta 240's complete embedded texture set")
    package = gltf(exchange)
    package = {k: package[k] for k in ("meshes", "embedded_images", "triangles")}
    package["same_embedded_image_bytes_as_parent"] = True
    result = dict(round=260, local_date="2026-11-29", ship="delta-tree", credits=0,
                  authority="Jake approved continuing with the recommended Delta pass after round 259. Local art only.",
                  previous_review=file(PREVIOUS), parent=previous["study"], model={f: v["model"] for f,v in verified.items()},
                  viewer=VIEWER+"port-roof", parent_viewer=VIEWER+"tripo-foredeck", package=package,
                  trace=file(TRACE), artwork={v:file(p) for v,p in ARTWORK.items()}, gallery=file(gallery),
                  boards={k:file(p) for k,p in boards.items()}, frames={s:{k:file(f) for k,f in group.items()} for s,group in frames.items()},
                  framing=framing, fitting_options=choices, fitting_kept=fixed["views"], adjacent=adjacent,
                  two_format_checks=dict(original_meshes=verified["native"]["originals"], changed=verified["native"]["changed"],
                                         added=verified["native"]["added"], seated_points={s:len(v["contacts"]) for s,v in after["feet"].items()},
                                         fixed_lower_vertices={s:len(v["fixed_vertices"]) for s,v in after["feet"].items()},
                                         face_height_m=after["insert_face_above_cap_m"], untouched_marks=after["surfaces"]["untouched_roof"],
                                         roof_joints=after["roof_contacts"], roofs=after["roof_first_hits"], walkway=after["walkway"]),
                  rendered=rendered_colors(frames, framing, marks),
                  details=[file(OUT/n) for n in ("fitting-options.json","saved-checks.json","adjacent-sightlines.json")],
                  receipts=[file(p) for p in [*receipts,sidecar]], recipes=[file(Path(__file__).resolve().with_name("delta_port_roof.py")),file(Path(__file__).resolve())],
                  hub=dict(provider="openai",query='"Delta Tree" "bow fitting"',request_id="req_7fe66c26d4a34c63951b0a9ac14af0e4",outcome="empty"),
                  limits="The plan fixes the physical roof. The painted disk is a finish reference. Insert thickness and metal are interpretations.")
    browser = OUT/"viewer-check.json"
    if browser.exists():
        evidence = read(browser)
        if evidence["model_sha256"] != file(exchange)["sha256"] or evidence["boards"] != {k:file(p)["sha256"] for k,p in boards.items()}:
            raise ValueError("Browser evidence differs from the compared model or artwork")
        result["browser_check"] = file(browser)
    write(CHECKS, result)


if __name__ == "__main__":
    main()
