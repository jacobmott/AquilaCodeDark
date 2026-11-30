"""Check the delivered Delta materials and prepare matched views for the local rotating model report."""
from functools import lru_cache
from hashlib import sha256
from pathlib import Path
import json

import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageOps

from delta_clean_maps import OUT, PARENT, RIM, FLOOR, SHIP, SWATCH, receipt
from delta_courtyard_evidence import mesh_payload
from glacier_smooth_evidence import shade_detail
from hull_surface_orbit import Hull, raster
from hull_surface_pixels import belt_pixels, project
from paired_hull_evidence import BACK, GOLD, INK, ROOT, art_frame, label, read, rec, reference, write


SCRIPT = Path(__file__).resolve()
PROOF = ROOT / "Docs/Testing/research-battleship-delta-clean-finish.json"
GLACIER = ROOT / "Docs/Testing/research-battleship-glacier-smooth-deck.json"


def image_hash(image):
    return sha256(image.convert("RGBA").tobytes()).hexdigest()


def signatures(hull):
    @lru_cache(None)
    def sample(index):
        tex = hull.doc["textures"][index]
        return dict(image=image_hash(hull.image(tex["source"])), sampler=hull.doc["samplers"][tex["sampler"]])

    def replace(o):
        if isinstance(o,dict):
            value={k:replace(v) for k,v in o.items()}
            if "index" in value:
                value["index"] = sample(value["index"])
            return value
        return o
    return {m["name"]:replace(m) for m in hull.doc["materials"]}


def check():
    old_file = ROOT / read(PARENT)["model"]["exchange"]["path"]
    old, new = Hull(old_file), Hull(OUT / "final/delta-tree.glb")
    layout = read(OUT / "final/layout.json")
    roofs = set(layout["station_covers"])
    old_nodes = {o["name"]:o for o in old.doc["nodes"]}
    assert set(old_nodes) == set(new.names)
    for node in new.doc["nodes"]:
        before, at = mesh_payload(old, old_nodes[node["name"]])
        after, now = mesh_payload(new,node)
        assert at == now
        audited = []
        for name, attrs in after:
            if node["name"] in roofs:
                attrs.pop("TEXCOORD_1", None)
                if name == layout["station_material"]:
                    name = RIM
            elif node["name"] in layout["inset_parts"] and name in layout["inset_finishes"]:
                name = layout["inset_finishes"][name]["parent"]
            audited.append((name,attrs))
        canonical = lambda x: sorted(json.dumps(p,sort_keys=True) for p in x)
        assert canonical(before) == canonical(audited), node["name"]
    before, after = signatures(old), signatures(new)
    assigned = {**layout["materials"], layout["station_material"]:"station-cover"}
    retained = set(before)-assigned.keys()
    assert all(after[n] == before[n] for n in retained)
    assert set(after) == set(before) | {layout["station_material"]} | set(layout["inset_finishes"])
    for name, settings in layout["inset_finishes"].items():
        pbr = after[name]["pbrMetallicRoughness"]
        assert not any("Texture" in k for k in pbr)
        assert np.allclose(pbr["baseColorFactor"],settings["color"])
        assert np.allclose([pbr["roughnessFactor"],pbr["metallicFactor"]],[settings["roughness"],settings["metallic"]])
    cached = {}
    for name, family in assigned.items():
        mat = after[name]
        pbr = mat["pbrMetallicRoughness"]
        for suffix, texture in (("color",pbr["baseColorTexture"]), ("orm",pbr["metallicRoughnessTexture"]),
                                ("normal",mat["normalTexture"])):
            file = OUT / "maps" / f"{family}-{suffix}.png"
            if file not in cached:
                with Image.open(file) as img:
                    cached[file] = image_hash(img)
            assert texture["index"]["image"] == cached[file], (name,suffix)
            assert texture.get("texCoord",0) == (1 if name == layout["station_material"] else 0)
    protected = [name for name, mat in before.items() if "emissiveTexture" in mat or any(mat.get("emissiveFactor",[]))]
    assert set(protected) <= retained
    geometry = project(new.xyz, (175,106,92), (.41,.85,.54), 295, (1100,610))
    faces = raster(geometry,new.tri,1100,610)
    mats = np.asarray([m["name"] for m in new.doc["materials"]])[new.materials[faces]]
    counts = {}
    for name in (RIM,FLOOR):
        mask = cv2.erode(((faces>=0)&(mats==name)).astype(np.uint8),np.ones((9,9),np.uint8)).astype(bool)
        assert mask.sum()>10000
        counts[name] = {"sample_pixels":int(mask.sum())}
        for view in ("close","turned"):
            a,b = [shade_detail(OUT/s/(view+".png"),mask) for s in ("before","final")]
            counts[name][view] = dict(before=a, after=b, texture_contrast_drop_percent=round(100*(1-b/a),1))
            assert b<a*.92, (name,view,a,b)
    windows = belt_pixels(new)
    reference_pixels = read(old_file.parent/"pixels.json")["retained_lower_hull_samples"]
    assert windows == reference_pixels
    return dict(identical_geometry_and_original_uvs=len(old_nodes), station_local_uvs=len(roofs), solid_inset_finishes=layout["inset_parts"],
                unchanged_materials=len(retained), unchanged_emissive_materials=sorted(protected),
                checked_color_orm_normal_files=len(cached), affected_meshes=layout["mesh_count"],
                painted_samples=counts, window_checks=windows)


def flat(image):
    rgba = image.convert("RGBA")
    base = Image.new("RGB",rgba.size,BACK)
    base.paste(rgba,mask=rgba.getchannel("A"))
    return base


def board(name, heading, rows, cols, w, h):
    poster = Image.new("RGB",(34+(w+18)*cols,84+(h+58)*((len(rows)+cols-1)//cols)),BACK)
    draw = ImageDraw.Draw(poster)
    label(draw,(27,21),heading,33,GOLD,True)
    for i,(title,image) in enumerate(rows):
        x, y = 26+(i%cols)*(w+18),80+(i//cols)*(h+58)
        label(draw,(x,y),title,23,INK,True)
        im = ImageOps.contain(flat(image),(w,h),Image.Resampling.LANCZOS)
        poster.paste(im,(x+(w-im.width)//2,y+35+(h-im.height)//2))
    dest = OUT / (name+".webp")
    poster.save(dest, quality=93, method=5)
    return dest


def boards():
    before, current = OUT / "before", OUT / "final"
    shot = lambda folder, view: Image.open(folder/(view+".png"))
    top = reference(SHIP,"top")
    whole = board("whole-comparison","Delta Tree  /  Exterior finish",[
        ("Original painting",art_frame(SHIP,"painting")),("Earlier Delta",shot(before,"painting")),
        ("Clean Delta",shot(current,"painting"))],3,640,437)
    details = board("finish-comparison","Delta Tree  /  Deck and engine collars",[
        ("Earlier port courtyard",shot(before,"close")),("Clean port courtyard",shot(current,"close")),
        ("Earlier engines",shot(before,"engines")),("Clean engines",shot(current,"engines"))],2,812,450)
    checks = board("light-comparison","Delta Tree  /  Drawing and lighting",[
        ("Overhead drawing · access covers",Image.open(top).crop((185,38,920,549))),
        ("Starboard courtyard",shot(current,"starboard")),
        ("Earlier plating · lights turned",shot(before,"turned")),("Clean plating · same light",shot(current,"turned"))],2,720,372)
    gallery, earlier = OUT / "gallery.webp", OUT / "earlier-close.webp"
    flat(shot(current,"painting")).save(gallery,quality=93,method=5)
    flat(shot(before,"close")).save(earlier,quality=95,method=5)
    files = [whole,details,checks,gallery,earlier]
    sources = [SCRIPT,reference(SHIP,"painting"),top]
    sources += [folder/(key+".png") for folder in (before,current) for key in ("painting","close","engines","turned")]
    receipt("review-boards", sources+[current/"starboard.png"],files,dict(matched_cameras=True,light_turn_degrees=86))
    return {k:rec(p) for k,p in zip(("whole","details","lighting","gallery","source_detail"), files)}


def main():
    parent, glacier = read(PARENT), read(GLACIER)
    for document in (parent,glacier):
        for row in document["model"].values():
            assert rec(ROOT/row["path"]) == row
    final = OUT / "final"
    pixels = check()
    pixel_file = final / "finish-checks.json"
    write(pixel_file,pixels)
    viewer = "hull-review.html?ship=delta-tree&round=223&reference=clean-finish"
    proof = dict(round=270,local_date="2026-11-29",local_credits=0,blender="5.3.0",viewer=viewer,
                 close_up=viewer+"&view=working",parent_focus=parent["viewer"]+"&view=working&focusRound=270",
                 glacier_viewer=glacier["viewer"]+"&pairRound=270",parent=parent["model"],glacier=glacier["model"],
                 model=dict(native=rec(final/"delta-tree.blend"),exchange=rec(final/"delta-tree.glb")),
                 detail_camera=rec(final/"detail-view.json"),layout=rec(final/"layout.json"),checks=rec(pixel_file),
                 reopened=rec(final/"reopened.json"),maps=rec(OUT/"maps/assignments.json"),
                 references=[rec(reference(SHIP,k)) for k in ("painting","top","stern")]+[rec(SWATCH)], **boards())
    proof["views"] = {k:[rec(OUT/stage/(k+".png")) for stage in ("before","final")]
                      for k in ("painting","close","turned","starboard","engines","top","underside")}
    proof["receipts"] = [rec(p) for folder in (OUT,OUT/"maps",OUT/"before",final) for p in sorted(folder.glob("*.ledger-record.json"))]
    proof["recipes"] = [rec(SCRIPT.with_name(n)) for n in ("delta_clean_maps.py","delta_clean_finish.py","verify_delta_clean_finish.py",SCRIPT.name)]
    if (OUT/"viewer-check.json").is_file():
        qa = read(OUT/"viewer-check.json")["hashes"]
        expected = {"model":proof["model"]["exchange"],"parent":proof["parent"]["exchange"],"glacier":proof["glacier"]["exchange"],
                    "source":proof["source_detail"],"camera":proof["detail_camera"],**{n:proof[n] for n in ("gallery","whole","details","lighting")}}
        assert all(qa[k] == v["sha256"] for k,v in expected.items())
        proof["viewer_check"] = rec(OUT/"viewer-check.json")
    write(PROOF,proof)
    print(pixels["painted_samples"], flush=True)


if __name__ == "__main__":
    main()
