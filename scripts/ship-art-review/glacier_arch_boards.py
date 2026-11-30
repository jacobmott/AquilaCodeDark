"""Draw the round 244 comparisons from the saved local frames and mesh measurements."""
from datetime import datetime, timezone
from hashlib import sha256
from pathlib import Path
import json
import os

from PIL import Image, ImageDraw, ImageFont, ImageOps


ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / "Assets/ShipConcepts"
OUT = ART / "glacier-arch-r244/glacier-tongue"
PANEL = ART / "turnaround-sheets-r190/glacier-tongue"
PAINT = ART / "sunburst-r144/41-glacier-tongue.png"
TRIALS = OUT / "angle-trials.json"
INK, TEXT, MUTED, MINT, GOLD = "#111e28","#f2f1eb","#bfccd1","#8dd9cf","#ffd06f"
FIELD = "#263742"
SANS = Path("C:/Windows/Fonts")
SOURCES = set()


def read_image(path):
    SOURCES.add(path)
    with Image.open(path) as image:
        return image.convert("RGBA")


def word(canvas, xy, value, size=23, color=TEXT, bold=False):
    font = ImageFont.truetype(str(SANS/("segoeuib.ttf" if bold else "segoeui.ttf")),size)
    ImageDraw.Draw(canvas).text(xy,value,fill=color,font=font,anchor="lt")


def paste(canvas, im, x, y, w, h):
    background = Image.new("RGBA",im.size,FIELD)
    background.alpha_composite(im)
    frame = ImageOps.contain(background,(w,h),Image.Resampling.LANCZOS)
    canvas.paste(FIELD,(x,y,x+w,y+h))
    canvas.paste(frame,(x+(w-frame.width)//2,y+(h-frame.height)//2))


def bar(im, left, right, y):
    draw=ImageDraw.Draw(im)
    draw.line((left,y,right,y),fill=GOLD,width=2)
    for x in (left,right):
        draw.ellipse((x-2,y-2,x+2,y+2),fill=GOLD)


def aperture(trials):
    card=Image.new("RGB",(1744,1044),INK)
    word(card,(32,24),"Glacier’s survey arch",40,bold=True)
    word(card,(32,82),"Gold marks the longest clear run on the measured model row. The mast and deck can block part of the opening.",22,MUTED)
    labels=["Artwork","Editable 216","37.4° turn","27° turn"]
    for j,label in enumerate(labels):
        word(card,(32+425*j,139),label,25,MINT,True)
    groups=[
        ("port","Port side",PANEL/"port.png",(1050,52,1400,222),(1000,62),[1177,1254],125),
        ("stern","Straight from the stern",PANEL/"stern.png",(754,26,1106,225),(485,116),[891,982],125),
        ("painting","Original painting angle",PAINT,(554,203,805,341),(554,203),None,None),
    ]
    for i,(view,title,source,box,origin,source_span,art_y) in enumerate(groups):
        y=189+i*271
        word(card,(32,y),title,24,bold=True)
        picture=read_image(source).crop(box)
        if source_span:
            bar(picture,source_span[0]-box[0],source_span[1]-box[0],art_y-box[1])
        paste(card,picture,32,y+38,403,175)
        word(card,(32,y+222),f"{source_span[1]-source_span[0]+1} px marked in drawing" if source_span else "Unmarked painting",20,MUTED)
        for j,(label,key) in enumerate((("baseline","0"),("tripo-turn","37.4"),("study","27.0")),1):
            im=read_image(OUT/f"{label}-{view}.png")
            sample=trials[key]["openings"][view][1]
            if sample["interval"]:
                a,b=sample["interval"]
                bar(im,(a+.5-origin[0])*2,(b+.5-origin[0])*2,(sample["row"]+.5-origin[1])*2)
            paste(card,im,32+j*425,y+38,403,175)
            n=sample["clear_px"]
            word(card,(32+j*425,y+222),f"{n} px clear" if n else "No clear pixels on this row",20,GOLD if j==3 else MUTED)
    word(card,(32,1007),"Fixed model cameras across each row. The stern drawing has its own scale.",19,MUTED)
    card.save(OUT/"arch-comparison.webp",quality=93,method=6)


def blade(trials):
    card=Image.new("RGB",(1584,638),INK)
    word(card,(32,24),"Blade length and crossing positions from above",37,bold=True)
    word(card,(32,80),"All three hulls use the same bow, stern and scale. Gold ticks mark the crossing centers at drawing row 536.",21,MUTED)
    drawing = dict(tips_px=[543,1578],span_pct=63.77,crossings=[None,dict(centers_px=[738,1213],spacing_pct=29.27)])
    strips = [("Drawing",PANEL/"top.png",drawing),("Editable 216",OUT/"baseline-top.png",trials["0"]["plan"]),
              ("Blade study",OUT/"study-top.png",trials["27.0"]["plan"])]
    for i,(label,path,plan) in enumerate(strips):
        y=135+i*159
        word(card,(32,y+10),label,25,MINT,True)
        word(card,(32,y+51),f'Blade   {plan["span_pct"]:.1f}%',22)
        word(card,(32,y+85),f'Crossings   {plan["crossings"][1]["spacing_pct"]:.1f}%',22)
        im=read_image(path).crop((0,443,1706,618))
        d=ImageDraw.Draw(im)
        for x in plan["crossings"][1]["centers_px"]:
            d.line((x,81,x,104),fill=GOLD,width=4)
        for x in plan["tips_px"]:
            d.line((x,155,x,172),fill=MINT,width=3)
        paste(card,im,258,y,1292,141)
    word(card,(32,610),"Lengths are shares of the 1,280 m hull. Crossing spacing is measured center to center.",18,MUTED)
    card.save(OUT/"blade-comparison.webp",quality=93,method=6)


def whole():
    card=Image.new("RGB",(1704,726),INK)
    word(card,(30,25),"What changes in the original painting",38,bold=True)
    word(card,(30,82),"Both local studies carry the same 27° arch. Only the third column takes its blade length from the overhead drawing.",22,MUTED)
    painting=Image.new("RGBA",(1152,1152),FIELD)
    painting.alpha_composite(read_image(PAINT),(64,64))
    imgs=[painting,read_image(OUT/"arch-only-whole.png"),read_image(OUT/"study-whole.png")]
    labels=["Original artwork","27° arch with Glacier 216 blade","27° arch with drawn plan blade"]
    for j,(im,label) in enumerate(zip(imgs,labels)):
        x=30+j*555
        word(card,(x,141),label,23,MINT,True)
        paste(card,im.crop((40,215,1140,825)),x,184,535,305)
        paste(card,im.crop((650,523,810,622)),x,506,256,163)
        if j:
            word(card,(x+270,534),"Arrival doorway",22)
            word(card,(x+270,569),"16 of 16 marks",20,MUTED)
            word(card,(x+270,598),"see the interior.",20,MUTED)
        else:
            word(card,(x+270,534),"Arrival doorway",22)
            word(card,(x+270,571),"Same crop in",20,MUTED)
            word(card,(x+270,600),"all three views.",20,MUTED)
    word(card,(30,689),"The plan blade reaches 260 px farther toward the bow and 71 px lower than its painted tip.",22,GOLD)
    card.save(OUT/"painting-comparison.webp",quality=93,method=6)


def main():
    trials=json.loads(TRIALS.read_bytes())
    aperture(trials)
    blade(trials)
    whole()
    for label in ("arch-only","study"):
        read_image(OUT/f"{label}-whole.png").save(OUT/f"{label}-viewer.webp",quality=90,method=6)
    products=["arch-comparison.webp","blade-comparison.webp","painting-comparison.webp","arch-only-viewer.webp","study-viewer.webp"]
    record=dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[dict(
        id="aquila-244-boards-"+sha256((OUT/products[0]).read_bytes()).hexdigest()[:12],
        provider="local",model="Pillow",prompt=None,status="succeeded",created_at=datetime.now(timezone.utc).isoformat(),
        settings=dict(round=244,local=True,credits=0),outputs=products,
        inputs=[dict(path=Path(os.path.relpath(p,OUT)).as_posix()) for p in sorted(SOURCES|{TRIALS})])])
    (OUT/"boards.ledger-record.json").write_text(json.dumps(record,indent=2)+"\n",encoding="utf-8")


if __name__ == "__main__":
    main()
