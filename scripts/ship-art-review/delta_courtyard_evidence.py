"""Check what replaced the old strips at the reported camera and build Delta's local review boards."""
from collections import Counter
from datetime import datetime, timezone
from hashlib import sha256
import os
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageOps, __version__ as pillow_version

from hull_surface_orbit import Hull, raster
from hull_surface_pixels import belt_pixels
from paired_hull_evidence import ART, BACK, GOLD, INK, ROOT, label, read, rec, reference, write


OUT = ART / "courtyard-review-r267"
SHIP = "delta-tree"
PROOF = ROOT / "Docs/Testing/research-battleship-delta-courtyard-cleanup.json"
PARENT = read(ROOT / "Docs/Testing/research-battleship-hull-surface-review.json")["ships"]
SCRIPT = Path(__file__).resolve()
SIZE = (636, 510)
PLAN = (353, 62, 915, 605)


def mesh_payload(hull, node):
    primitives = hull.doc["meshes"][node["mesh"]]["primitives"]
    pieces = []
    for prim in primitives:
        fields = {**prim["attributes"], "indices": prim["indices"]}
        streams = {name: sha256(hull.array(idx).tobytes()).hexdigest() for name, idx in fields.items()}
        pieces.append((hull.doc["materials"][prim["material"]]["name"], streams))
    return pieces, node.get("translation")


def deck_material(hull):
    mat = next(m for m in hull.doc["materials"] if m["name"] == "Delta · slate floors with bronze seams")
    pbr = mat["pbrMetallicRoughness"]
    result = {}
    for key, texture in (("color", pbr["baseColorTexture"]), ("metallic_roughness", pbr["metallicRoughnessTexture"]),
                         ("normal", mat["normalTexture"])):
        source = hull.doc["textures"][texture["index"]]["source"]
        img = hull.image(source)
        result[key] = dict(size=list(img.size), rgba_sha256=sha256(img.convert("RGBA").tobytes()).hexdigest())
    return dict(material=mat["name"], normal_scale=mat["normalTexture"].get("scale", 1), maps=result)


def first_surfaces(hull, pose, name_ids):
    axes = np.asarray([pose["right"], -np.array(pose["up"]), pose["back"]])
    p = (hull.xyz - pose["focus"]) @ axes.T
    p[:, :2] = p[:, :2] * pose["rate"] + np.array(SIZE) / 2
    faces = raster(np.ascontiguousarray(p, dtype=np.float32), hull.tri, *SIZE)
    result = np.full(faces.shape, -1, np.int16)
    covered = faces >= 0
    result[covered] = np.array([name_ids[n] for n in hull.names], np.int16)[hull.ids[faces[covered]]]
    return result


def corroborate():
    parent = Hull(ROOT / PARENT[SHIP]["model"]["exchange"]["path"])
    final = Hull(OUT / "delta-tree.glb")
    parent_nodes = {n["name"]: n for n in parent.doc["nodes"]}
    for node in final.doc["nodes"]:
        assert mesh_payload(parent, parent_nodes[node["name"]]) == mesh_payload(final, node), node["name"]
    maps = deck_material(final)
    assert deck_material(parent) == maps
    ids = {name: i for i, name in enumerate(parent.names)}
    pose = read(OUT / "owner-view.json")
    old = first_surfaces(parent, pose, ids)
    new = first_surfaces(final, pose, ids)
    removed = read(OUT / "layout.json")["removed"]
    was_rib = np.isin(old, [ids[n] for n in removed])
    assert np.array_equal(old[~was_rib], new[~was_rib])
    assert not np.any(old[was_rib] == new[was_rib])
    counts = lambda a: {parent.names[int(k)] if k >= 0 else "sky": int(v) for k, v in Counter(a.tolist()).most_common()}
    visible = counts(old[was_rib])
    uncovered = counts(new[was_rib])
    assert {f"Starboard courtyard rib {n}" for n in range(1, 6)} <= visible.keys()
    assert "Recessed deck between branches" in uncovered
    windows = belt_pixels(final)
    assert windows == belt_pixels(parent)
    assert all(v["window_pixels_obstructed_by_belts"] == 0 for v in windows.values())
    return dict(identical_glb_mesh_payloads=len(final.names), floor_finish=maps,
                screenshot_size=SIZE, old_visible_strip_pixels=visible, now_visible=uncovered,
                all_other_visible_surfaces_match=True, retained_lower_hull_samples=windows)


def picture(board, draw, caption, im, x, y, w, h):
    label(draw, (x, y), caption, 23, INK, True)
    fitted = ImageOps.contain(im.convert("RGB"), (w, h), Image.Resampling.LANCZOS)
    board.paste(fitted, (x + (w - fitted.width) // 2, y + 39 + (h - fitted.height) // 2))


def boards():
    screenshot = OUT / "owner-courtyard.png"
    before, after = OUT / "before", OUT / "final"
    top = reference(SHIP, "top")
    board = Image.new("RGB", (1952, 610), BACK)
    draw = ImageDraw.Draw(board)
    label(draw, (28, 22), "Delta Tree  /  Starboard courtyard", 32, GOLD, True)
    for index, (caption, source) in enumerate((("Jake’s screenshot", screenshot), ("Earlier model", before / "owner.png"),
                                               ("Repaired model", after / "owner.png"))):
        picture(board, draw, caption, Image.open(source), 28 + 638 * index, 81, 620, 481)
    main = OUT / "owner-comparison.webp"
    board.save(main, quality=92, method=5)
    board = Image.new("RGB", (1664, 1062), BACK)
    draw = ImageDraw.Draw(board)
    label(draw, (28, 22), "Delta Tree  /  Foredeck from three directions", 32, GOLD, True)
    panels = (("Overhead drawing", Image.open(top).crop(PLAN)), ("Repaired model · overhead", Image.open(after / "plan.png")),
              ("Starboard · reverse angle", Image.open(after / "reverse.png")), ("Port courtyards", Image.open(after / "port-wells.png")))
    for i, (caption, image) in enumerate(panels):
        picture(board, draw, caption, image, 28 + 817 * (i % 2), 80 + 485 * (i // 2), 790, 435)
    sides = OUT / "courtyard-views.webp"
    board.save(sides, quality=91, method=5)
    gallery = OUT / "delta-gallery.webp"
    Image.open(after / "painting.png").convert("RGB").save(gallery, quality=91, method=5)
    inputs = [SCRIPT, screenshot, top, before / "owner.png"] + [after / (n + ".png") for n in ("owner", "plan", "reverse", "port-wells", "painting")]
    rel = lambda file: Path(os.path.relpath(file, OUT)).as_posix()
    job = dict(id="aquila-267-delta-boards-" + rec(main)["sha256"][:12], provider="pillow-local", model=pillow_version,
               status="succeeded", prompt=None, created_at=datetime.now(timezone.utc).isoformat(),
               inputs=[dict(path=rel(file)) for file in inputs], outputs=[rel(file) for file in [main, sides, gallery]],
               settings=dict(local=True, credits=0, screenshot_camera="six marks, one held out"))
    receipt = OUT / "boards.ledger-record.json"
    jobs = read(receipt)["jobs"] if receipt.exists() else []
    if not any(all(j.get(k) == v for k, v in job.items() if k != "created_at") for j in jobs):
        write(receipt, dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[*jobs, job]))
    return dict(board=rec(main), sides=rec(sides), gallery=rec(gallery))


def main():
    for ship in (SHIP, "glacier-tongue"):
        for record in PARENT[ship]["model"].values():
            assert rec(ROOT / record["path"]) == record
    screenshot = rec(OUT / "owner-courtyard.png")
    assert screenshot["sha256"] == "9c25e5bbb412331f624cf54453f6ef4526dc61fb251c11f4abf6c1e5a439ccd5"
    pixels = corroborate()
    write(OUT / "pixels.json", pixels)
    url = "hull-review.html?ship=delta-tree&round=223&reference=courtyard-floors"
    drawing = {k: rec(reference(SHIP, k)) for k in ("painting", "top")}
    proof = dict(round=267, local_date="2026-11-29", ship=SHIP, local_credits=0, blender="5.3.0",
                 viewer=url, close_up=url + "&view=working", parent_focus=PARENT[SHIP]["close_up"] + "&focusRound=267",
                 parent=PARENT[SHIP]["model"], glacier=PARENT["glacier-tongue"]["model"], source_detail=screenshot,
                 drawing=drawing, detail_camera=rec(OUT / "detail-view.json"), pose=rec(OUT / "owner-view.json"),
                 model=dict(native=rec(OUT / "delta-tree.blend"), exchange=rec(OUT / "delta-tree.glb")),
                 layout=rec(OUT / "layout.json"), reopened=rec(OUT / "reopened.json"), pixels=rec(OUT / "pixels.json"),
                 visible_strip_pixels=sum(pixels["old_visible_strip_pixels"].values()), **boards())
    proof["receipts"] = [rec(f) for f in sorted(OUT.rglob("*.ledger-record.json"))]
    proof["recipes"] = [rec(SCRIPT.with_name(name)) for name in ("delta_courtyard_review.py", "verify_delta_courtyard.py", SCRIPT.name)]
    viewer_check = OUT / "viewer-check.json"
    if viewer_check.is_file():
        checks = read(viewer_check)["hashes"]
        for key, row in (("model", proof["model"]["exchange"]), ("parent", proof["parent"]["exchange"]),
                         ("glacier", proof["glacier"]["exchange"]), ("camera", proof["detail_camera"]),
                         ("screenshot", screenshot), ("gallery", proof["gallery"]), ("board", proof["board"]), ("sides", proof["sides"])):
            assert checks[key] == row["sha256"]
        proof["viewer_check"] = rec(viewer_check)
    write(PROOF, proof)
    print("Matched screenshot. Exposed surfaces:", pixels["now_visible"], flush=True)


if __name__ == "__main__":
    main()
