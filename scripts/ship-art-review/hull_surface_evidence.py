"""Publish the locally checked round into the working report's normal model and comparison format."""
from pathlib import Path
import sys

from PIL import Image, ImageDraw, __version__ as pillow_version

from hull_surface_files import CURRENT, OUT, PARENT, ROOT, model
from hull_surface_orbit import ANGLES, SHIPS, receipt
from paired_hull_evidence import BACK, GOLD, INK, PANEL, SUB, label, read, rec, reference, write


PROOF=ROOT/"Docs/Testing/research-battleship-hull-surface-review.json"
NAMES={"delta-tree":"Delta Tree","glacier-tongue":"Glacier Tongue"}


def paste(board,path,rect):
    x,y,w,h=rect
    with Image.open(path) as source:
        im=source.convert("RGBA"); im.thumbnail((w,h),Image.Resampling.LANCZOS)
    board.paste(im,(x+(w-im.width)//2,y+(h-im.height)//2),im)


def boards(ship):
    final=OUT/ship/CURRENT[ship]
    old=OUT/ship/"before"
    name=NAMES[ship]
    camera=read(final/"detail-view.json")
    source=reference(ship,"starboard")
    sampled=final/"detail-source.webp"
    with Image.open(source) as im:
        im.crop(camera["source_crop"]).resize((1060,484),Image.Resampling.LANCZOS).save(sampled,quality=95,method=5)
    gallery=final/"gallery.webp"
    with Image.open(final/"painting.png") as im:
        bg=Image.new("RGB",im.size,PANEL);bg.paste(im,mask=im.getchannel("A"));bg.save(gallery,quality=94,method=5)

    keys=["surface","port-surface" if ship=="delta-tree" else "turned-light","joint"]
    titles=["Starboard hull","Port hull from below" if ship=="delta-tree" else "Same surface with the lights turned",
            "Courtyard rib and deck seats" if ship=="delta-tree" else "Arch seams and sockets"]
    board=Image.new("RGB",(1978,2074),BACK); draw=ImageDraw.Draw(board)
    label(draw,(28,20),name,43,INK,True)
    label(draw,(29,78),"Original starboard drawing",25,SUB,True)
    paste(board,source,(29,113,1920,318))
    y=450
    for key,title in zip(keys,titles):
        label(draw,(30,y),title,26,INK,True)
        for i,(caption,folder) in enumerate((("Study 265",old),("Study 266",final))):
            x=29+i*971
            label(draw,(x,y+43),caption,23,GOLD if i else SUB)
            draw.rectangle((x,y+77,x+945,y+516),fill=PANEL)
            paste(board,folder/(key+".png"),(x,y+77,945,439))
        y+=538
    boardfile=final/"comparison.webp"
    board.save(boardfile,quality=94,method=5)
    # Whole-ship painting and independent low camera, including areas not used to select the finish.
    broad=Image.new("RGB",(1950,1002),BACK); d=ImageDraw.Draw(broad)
    label(d,(26,16),name,36,INK,True)
    for i,(title,folder) in enumerate((("Original painting",None),("Study 265",old),("Study 266",final))):
        x=25+i*642; label(d,(x,77),title,24,GOLD if i==2 else SUB,True)
        paste(broad,reference(ship,"painting") if folder is None else folder/"painting.png",(x,113,624,386))
    label(d,(27,537),"Lower rear quarter" if ship=="glacier-tongue" else "Lower forward quarter",26,INK,True)
    for i,folder in enumerate((old,final)):
        x=27+i*955;label(d,(x,585),"Study 265" if i==0 else "Study 266",21,GOLD if i else SUB)
        paste(broad,folder/"rake.png",(x,619,930,350))
    whole=final/"whole-hull.webp";broad.save(whole,quality=93,method=5)
    inputs=[Path(__file__),source,reference(ship,"painting"),final/"detail-view.json"]
    inputs += [folder/(key+".png") for folder in (old,final) for key in [*keys,"painting","rake"]]
    receipt(final,"report-boards","Pillow",pillow_version,inputs,[boardfile,whole,sampled,gallery],dict(comparison_parent=265))
    return boardfile,whole,sampled,gallery


def build():
    parent=read(PARENT)
    ships={}
    for ship,stage in CURRENT.items():
        directory=OUT/ship/stage
        board,whole,source,gallery=boards(ship)
        artifact=lambda f:rec(directory/f)
        checks=read(directory/"reopened.json")
        data=parent["ships"][ship]
        viewer=data["viewer"].replace("survey-decks","surface-finish")
        native=model(ship,stage); exchange=model(ship,stage,"exchange")
        ships[ship]=dict(viewer=viewer,close_up=viewer+"&view=working",parent_viewer=data["viewer"],
            parent_focus=data["viewer"]+"&view=working&focusRound=266",parent=data["model"],
            model=dict(native=rec(native),exchange=rec(exchange)),package=checks["package"],board=rec(board),whole=rec(whole),
            gallery=rec(gallery),source_detail=rec(source),detail_camera=artifact("detail-view.json"),
            layout=rec(native.parent/"layout.json"),reopened=artifact("reopened.json"),pixels=artifact("visible-surfaces.json"),
            clay=artifact("clay-orbit.webp"),orbit=artifact("orbit.json"),older_clay=rec(OUT/ship/"before/clay-orbit.webp"),
            baseline=rec(OUT/ship/"before/native-contacts.json"),contacts={k:artifact(k+"-contacts.json") for k in ("native","exchange")},
            original_art={k:rec(reference(ship,k)) for k in ("painting","starboard","port","top","underside")},
            renders={k:[rec(f) for f in sorted(folder.glob("*.png"))] for k,folder in (("before",OUT/ship/"before"),("after",directory))})
    scripts=["hull_surface_files","hull_surface_orbit","hull_surface_contacts","hull_surface_maps","hull_surface_refit",
             "hull_surface_study","hull_surface_pixels","verify_hull_surface","hull_surface_evidence"]
    delta=read(OUT/"delta-tree"/CURRENT["delta-tree"]/"visible-surfaces.json")
    glacier=read(OUT/"glacier-tongue"/CURRENT["glacier-tongue"]/"visible-surfaces.json")
    window_totals={stage:sum(v["window_pixels_obstructed_by_belts"] for v in rows.values()) for stage,rows in delta["windows"].items()}
    write(PROOF,dict(round=266,local_date="2026-11-29",authority="Jake asked for local texture improvements and a rotating exterior check on both current ships.",
        window_totals=window_totals,glacier_light_checks=glacier["painted_band_brightness_correlation"],
        ships=ships,angles_degrees=ANGLES,criteria=dict(
            outline="Two-sided GLB triangles from 38 directions per ship. Count detached islands of at least four pixels at 966 by 622.",
            high_resolution="Retest the four apparent Delta mast islands at 3864 by 2488. Both reopened models also check physical mount intersections.",
            seams="Compare the real starboard drawing with the same visible Glacier surface in the studio, under turned lights, and from below.",
            limits="Coverage is sampled. Recessed trim, lenses and some overlapping internal layers remain separate pieces. Glacier's port dome height and Delta's stern beam retain their previous drawing disagreements."),
        recipes=[rec(Path(__file__).with_name(n+".py")) for n in scripts],
        textures=[rec(p) for p in sorted((OUT/"materials").glob("*.png"))],sampling=rec(OUT/"materials/sampling.json"),
        delta_trials=[rec(model("delta-tree",stage,k)) for stage in ("after","seated") for k in ("native","exchange")],
        ledger=[rec(p) for p in sorted(OUT.rglob("*.ledger-record.json"))],parent=rec(PARENT)))


if __name__=="__main__":
    if sys.argv[1:]==["--attach-browser"]:
        proof=read(PROOF)
        for key,file in (("browser_check","viewer-check.json"),("workspace_browser","workspace-browser.json")):
            if (OUT/file).exists(): proof[key]=rec(OUT/file)
        write(PROOF,proof)
    else:
        build()
