"""Measure Glacier's marked spots in the exported meshes and compare the actual renders under both lights."""
from collections import Counter
from datetime import datetime, timezone
from pathlib import Path
import os

import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageOps, __version__ as pillow_version

from hull_surface_orbit import Hull, raster
from paired_hull_evidence import ART, BACK, GOLD, INK, ROOT, label, read, rec, reference, write


SHIP = "glacier-tongue"
OUT = ART / "glacier-smooth-r269"
PROOF = ROOT / "Docs/Testing/research-battleship-glacier-smooth-deck.json"
PARENT = read(ROOT / "Docs/Testing/research-battleship-hull-surface-review.json")["ships"][SHIP]
DELTA = read(ROOT / "Docs/Testing/research-battleship-delta-courtyard-cleanup.json")
SIZE = (1040,808)
CROWN = "Inhabited crown · pressure galleries"
SHELL = "Layered shell and recessed port wall"
ARROWS = {"forward_port":[274,519], "aft_port":[386,653], "mast_deck":[843,555]}
SCRIPT = Path(__file__).resolve()


def screen(hull, pose):
    basis = np.array([pose["right"], -np.array(pose["up"]), pose["back"]])
    projected = (hull.xyz-pose["focus"]) @ basis.T
    projected[:,:2] = projected[:,:2]*pose["rate"]+np.array(SIZE)*.5
    faces = raster(np.ascontiguousarray(projected,dtype=np.float32), hull.tri, *SIZE)
    return faces


def shade_detail(path, mask):
    rgb = np.asarray(Image.open(path).convert("RGB"),float)
    lum = rgb @ np.array([.2126,.7152,.0722])
    ripple = np.abs(lum-cv2.GaussianBlur(lum,(0,0),3.))
    return round(float(ripple[mask].mean()),3)


def rim_clearance(hull, faces, rim, pose):
    # An oblique view can see the underside of a real rim beyond the upper silhouette.
    # Reconstruct each visible point and test the vertical separation to the skin above it.
    y,x = np.nonzero(rim)
    if not len(x):
        return None
    tris = hull.xyz[hull.tri[faces[y,x]]].astype(float)
    basis = np.array([pose["right"],-np.array(pose["up"])])
    projected = ((tris-pose["focus"])@basis.T)*pose["rate"]+np.array(SIZE)/2
    rhs = np.c_[x,y]-projected[:,0,:]
    ab = np.linalg.solve((projected[:,1:]-projected[:,:1]).transpose(0,2,1),rhs[:,:,None])[:,:,0]
    samples = tris[:,0] + ab[:,:1]*(tris[:,1]-tris[:,0]) + ab[:,1:]*(tris[:,2]-tris[:,0])
    skin = hull.xyz[hull.tri[hull.ids==hull.names.index(SHELL)]].astype(float)
    a = skin[:,0]; b=skin[:,1]-a; c=skin[:,2]-a
    det = b[:,0]*c[:,1]-c[:,0]*b[:,1]
    safe = abs(det)>1.e-8
    denominator = np.where(safe,det,1)
    clearance = []
    for px,py,pz in samples:
        dx,dy = px-a[:,0],py-a[:,1]
        u = (dx*c[:,1]-dy*c[:,0])/denominator
        v = (b[:,0]*dy-b[:,1]*dx)/denominator
        inside = safe&(u>=-1.e-7)&(v>=-1.e-7)&(u+v<=1.0000001)
        if not np.any(inside):
            continue
        highest = np.max((a[:,2]+u*b[:,2]+v*c[:,2])[inside])
        clearance.append(float(highest-pz))
    return dict(with_skin_overhead=len(clearance),minimum_depth_m=round(min(clearance),3) if clearance else None)


def inspect():
    old = Hull(ROOT / PARENT["model"]["exchange"]["path"])
    new = Hull(OUT / "final/glacier-tongue.glb")
    pose = read(OUT/"owner-pose.json")
    def labels(h):
        f = screen(h,pose)
        return f, np.array(h.names)[h.ids[f]], np.array([m["name"] for m in h.doc["materials"]])[h.materials[f]]
    f0, obj0, mat0 = labels(old)
    f1, obj1, mat1 = labels(new)
    yy,xx = np.indices(f0.shape)
    hits = {}
    for key, (x,y) in ARROWS.items():
        sel = (xx-x)**2+(yy-y)**2 <= 10**2
        expected = "Glacier command deck · satin silver" if key=="mast_deck" else "Glacier upper shoulder · port satin plating"
        expected_mesh = CROWN if key=="mast_deck" else SHELL
        assert np.all(f0[sel]>=0) and np.all(f1[sel]>=0)
        count = int(np.sum(sel & (obj1==expected_mesh) & (mat1==expected)))
        assert count >= .95*sel.sum(), (key, count, Counter(mat1[sel]))
        hits[key] = dict(center=[x,y],sampled=int(sel.sum()),matches=count,surface=expected,
                         previous={str(k):int(v) for k,v in Counter(mat0[sel]).items()})
    port = np.zeros(f0.shape,np.uint8)
    cv2.fillPoly(port,[np.asarray([(230,463),(303,481),(518,661),(454,706),(341,680),(239,548)],np.int32)],1)
    lining = lambda h,f,ob: (f>=0)&(ob==CROWN)&(h.normals[f,2]<-.50)&(port>0)
    old_back, new_back = lining(old,f0,obj0),lining(new,f1,obj1)
    before = int((old_back&(mat0=="glacier-tongue · case.001")).sum())
    after = int((new_back&(mat1=="Glacier command deck · graphite lining")).sum())
    assert before>1000 and after==0 and np.all(mat1[new_back]=="Glacier command deck · brushed rim"), (before,after)
    clearance = rim_clearance(new,f1,new_back,pose)
    if clearance and clearance["with_skin_overhead"]:
        assert clearance["minimum_depth_m"]>1, clearance
    roof = (obj0==CROWN)&(obj1==CROWN)&(mat0=="glacier-tongue · crown_shell")&(mat1=="Glacier command deck · satin silver")
    roof &= (xx>652)&(xx<1005)&(yy>499)&(yy<721)
    roof = cv2.erode(roof.astype("uint8"),np.ones((11,11),np.uint8)).astype(bool)
    assert roof.sum()>12000
    lights = {}
    for key in ("owner","turned"):
        a,b = [shade_detail(OUT/stage/(key+".png"),roof) for stage in ("before","final")]
        assert b<a*.50, (key,a,b)
        lights[key] = dict(before=a,after=b,drop_percent=round(100-100*b/a,1))
    top = {}
    for stage,h in (("before",old),("after",new)):
        p = h.xyz.copy()
        p[:,:2] = (p[:,:2]-[-180,94])*2
        f = raster(p,h.tri,290,62)
        top[stage] = {str(n):int(c) for n,c in Counter(np.array(h.names)[h.ids[f[f>=0]]]).items()}
    assert CROWN in top["before"] and CROWN not in top["after"], top
    for side in ("port","starboard"):
        coating = next(m for m in new.doc["materials"] if m["name"]==f"Glacier upper shoulder · {side} satin plating")
        pbr = coating["pbrMetallicRoughness"]
        for slot, suffix, channels in ((pbr["baseColorTexture"],"color",slice(None)),(pbr["metallicRoughnessTexture"],"orm",slice(1,3))):
            embedded = new.image(new.doc["textures"][slot["index"]]["source"]).convert("RGB")
            local = np.array(Image.open(OUT/f"{side}-{suffix}.png").convert("RGB"))
            assert np.array_equal(np.array(embedded)[:,:,channels],local[:,:,channels])
    dorsal = next(m for m in new.doc["materials"] if m["name"]=="Glacier upper deck · clean drawn plating")
    texture = dorsal["pbrMetallicRoughness"]["baseColorTexture"]["index"]
    assert np.array_equal(np.array(new.image(new.doc["textures"][texture]["source"]).convert("RGB")),
                          np.array(Image.open(OUT/"dorsal-satin.png").convert("RGB")))
    def side_pixels(h):
        p = np.column_stack((h.xyz[:,0]+650,250-h.xyz[:,2],-h.xyz[:,1])).astype(np.float32)
        f = raster(p,h.tri,1301,415)
        valid = (f>=0)&(np.indices(f.shape)[0]>=183)
        return valid&(np.asarray(h.names)[h.ids[f]]==SHELL)&(np.asarray([m["name"] for m in h.doc["materials"]])[h.materials[f]]=="Glacier hull · wrapped starboard armor")
    earlier_side, current_side = side_pixels(old),side_pixels(new)
    assert np.array_equal(earlier_side,current_side) and current_side.sum()>60000
    return dict(arrow_hits=hits,port_underside_pixels=dict(before=before,after=after),
                adjacent_brushed_rim=dict(pixels=int(new_back.sum()),clearance=clearance),independent_overhead=top,
                original_lower_starboard_samples=int(current_side.sum()),embedded_finish_maps_match=True,
                mast_surface_contrast=dict(samples=int(roof.sum()),measure="Mean absolute local luminance difference on the same deck field.",
                                           lights=lights))


def panel(board, draw, title, image, x, y, width, height):
    label(draw,(x,y),title,24,INK,True)
    pic = ImageOps.contain(image.convert("RGB"),(width,height),Image.Resampling.LANCZOS)
    board.paste(pic,(x+(width-pic.width)//2,y+41+(height-pic.height)//2))


def boards():
    before, final = OUT/"before", OUT/"final"
    board = Image.new("RGB",(1960,638),BACK)
    draw = ImageDraw.Draw(board)
    label(draw,(27,21),"Glacier Tongue  /  Upper deck",32,GOLD,True)
    for i,(name,path) in enumerate((("Jake’s marked view",OUT/"owner-top.png"),("Earlier model",before/"owner.png"),
                                   ("Smooth deck and shoulders",final/"owner.png"))):
        panel(board,draw,name,Image.open(path),27+i*644,81,622,490)
    comparison = OUT/"deck-comparison.webp"
    board.save(comparison,quality=93,method=5)
    sources = reference(SHIP,"top"),reference(SHIP,"painting")
    board = Image.new("RGB",(1700,1045),BACK)
    draw = ImageDraw.Draw(board)
    label(draw,(28,20),"Glacier Tongue  /  Shape and finish",32,GOLD,True)
    samples = [
        ("Overhead drawing · shoulder bands",Image.open(sources[0]).crop((500,43,1460,512))),
        ("Opposite quarter",Image.open(final/"reverse.png")),
        ("Earlier mast deck · lights turned",Image.open(before/"turned.png").crop((617,442,1040,775))),
        ("Repaired mast deck · same light",Image.open(final/"turned.png").crop((617,442,1040,775))),
    ]
    for i,(name,photo) in enumerate(samples):
        panel(board,draw,name,photo,27+(i%2)*842,79+(i//2)*483,811,427)
    angles = OUT/"lighting-and-plan.webp"
    board.save(angles,quality=92,method=5)
    gallery = OUT/"gallery.webp"
    Image.open(final/"painting.png").convert("RGB").save(gallery,quality=92,method=5)
    paths = [comparison,angles,gallery]
    inputs = [SCRIPT, OUT/"owner-top.png", sources[0], before/"owner.png", final/"owner.png", final/"reverse.png",
              before/"turned.png",final/"turned.png",final/"painting.png"]
    relative = lambda p: Path(os.path.relpath(p,OUT)).as_posix()
    record = OUT/"boards.ledger-record.json"
    job = dict(id="aquila-269-glacier-boards-"+rec(comparison)["sha256"][:12],provider="pillow-local",model=pillow_version,
               status="succeeded",prompt=None,created_at=datetime.now(timezone.utc).isoformat(),settings=dict(local=True,credits=0),
               inputs=[dict(path=relative(p)) for p in inputs],outputs=[relative(p) for p in paths])
    jobs = read(record)["jobs"] if record.exists() else []
    if not any(all(r.get(k)==v for k,v in job.items() if k!="created_at") for r in jobs):
        write(record,dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[*jobs,job]))
    return dict(board=rec(comparison),angles=rec(angles),gallery=rec(gallery))


def main():
    for source in (PARENT,DELTA):
        for record in source["model"].values():
            assert rec(ROOT/record["path"])==record
    screenshot = rec(OUT/"owner-top.png")
    assert screenshot["sha256"]=="75d713a9dfabc72798e8e9d85c9a152b2ae5ba1b1da001e0daa4021b31eb1d4d"
    pixels = inspect()
    write(OUT/"pixels.json",pixels)
    viewer = "hull-review.html?ship=glacier-tongue&round=216&reference=smooth-deck"
    final = OUT/"final"
    proof = dict(round=269,local_date="2026-11-29",local_credits=0,ship=SHIP,blender="5.3.0",viewer=viewer,
                 close_up=viewer+"&view=working",parent_focus=PARENT["viewer"]+"&view=working&focusRound=269",
                 delta_viewer=DELTA["viewer"]+"&pairRound=269",parent=PARENT["model"],delta=DELTA["model"],
                 model=dict(native=rec(final/"glacier-tongue.blend"),exchange=rec(final/"glacier-tongue.glb")),
                 sources={key:rec(reference(SHIP,key)) for key in ("painting","top")},source_detail=screenshot,
                 pose=rec(OUT/"owner-pose.json"),detail_camera=rec(final/"detail-view.json"),layout=rec(final/"layout.json"),
                 reopened=rec(final/"reopened.json"), dorsal_finish=rec(OUT/"dorsal-filter.json"),
                 pixels=rec(OUT/"pixels.json"),**boards())
    proof["recipes"]=[rec(SCRIPT.with_name(s)) for s in ("glacier_smooth_deck.py","glacier_shoulder_maps.py","verify_glacier_smooth_deck.py",SCRIPT.name)]
    proof["receipts"]=[rec(p) for p in sorted(OUT.rglob("*.ledger-record.json"))]
    qa = OUT/"viewer-check.json"
    if qa.is_file():
        hashes=read(qa)["hashes"]
        for key,row in (("model",proof["model"]["exchange"]),("parent",proof["parent"]["exchange"]),
                        ("delta",proof["delta"]["exchange"]),("camera",proof["detail_camera"]),("source",screenshot),
                        ("gallery",proof["gallery"]),("board",proof["board"]),("angles",proof["angles"])):
            assert hashes[key]==row["sha256"],key
        proof["viewer_check"]=rec(qa)
    write(PROOF,proof)
    print("Port underside, lights and marked materials:",pixels["port_underside_pixels"],pixels["mast_surface_contrast"],flush=True)


if __name__=="__main__":
    main()
