"""Make seamless hull finishes for the paired studies. Dimensions are in texture pixels."""
from pathlib import Path
from datetime import datetime, timezone
import hashlib
import json
import random

from PIL import Image, ImageDraw, ImageFilter, __version__ as pillow_version
import numpy as np


OUT = Path(__file__).resolve().parents[2] / "Assets/ShipConcepts/paired-hull-finish-r261/finishes"
PALETTES = {
    "delta-ivory": (148, 137, 122), "delta-shoulder": (76, 76, 78),
    "delta-floor": (113, 105, 96), "delta-return": (104, 96, 87),
    "glacier-silver": (164, 170, 177), "glacier-blue": (76, 90, 115),
    "glacier-iron": (74, 79, 88),
}


def swatch(key, base, seed):
    rng = random.Random(seed)
    gen = np.random.default_rng(seed)
    size = 768
    color = lambda k: tuple(max(0, min(255, int(v + k))) for v in base)
    img = Image.new("RGB", (size, size))
    draw = ImageDraw.Draw(img)
    for row in range(8):
        y = row * 96
        offset = rng.randint(12, 83)
        divs = np.array([0, rng.randint(122, 167), rng.randint(269, 331), rng.randint(459, 514), rng.randint(610, 669), size])
        for i, (l, r) in enumerate(zip(divs, divs[1:])):
            tone = rng.uniform(-10, 9)
            fittings = rng.choices(["inspection", "joint", "bare"], weights=[.25, .3, .45])[0]
            for shift in (-size, 0):
                x, end = int(l + offset + shift), int(r + offset + shift)
                chamfer = 5 + (row + i) % 7
                draw.rectangle((x, y, end, y+95), fill=color(tone-39))
                outline = [(x+2,y+2),(end-chamfer,y+2),(end-2,y+chamfer),(end-2,y+92),
                           (x+chamfer,y+92),(x+2,y+95-chamfer)]
                draw.polygon(outline, fill=color(tone))
                draw.line(outline[:3], fill=color(tone+11), width=1)
                for ax in (x+9, end-9):
                    for ay in (y+11, y+83):
                        draw.ellipse((ax-1,ay-1,ax+1,ay+1),fill=color(tone-40))
                if fittings=="inspection":
                    ax, ay = x+15, y+16
                    draw.rounded_rectangle((ax,ay,ax+24,ay+33), radius=3,fill=color(tone-9),outline=color(tone-31))
                    for j in range(4):
                        draw.line((ax+5,ay+8+j*4,ax+18,ay+8+j*4),fill=color(tone-31))
                elif fittings=="joint":
                    ax, ay = end-43, y+65
                    draw.polygon([(ax,ay),(ax+18,ay),(ax+22,ay+4),(ax+22,ay+10),(ax,ay+10)],fill=color(tone-12))
                    draw.line((ax+3,ay+3,ax+13,ay+3),fill=color(tone+25),width=2)
    # Periodic grain and oxidized patches survive grazing light without painted shadows.
    values = np.asarray(img, dtype=float)
    for cells, weight in ((12,3.8),(36,2.6),(96,1.8)):
        grid = gen.normal(128, 30, (cells, cells)).clip(0,255).astype("uint8")
        tiled = np.tile(grid, (3,3))
        broad = np.asarray(Image.fromarray(tiled).resize((size*3,size*3), Image.Resampling.BICUBIC), dtype=float)
        values += (broad[size:2*size,size:2*size,None]-128)*weight/28
    values += gen.normal(0,2.5,(size,size,1))
    Image.fromarray(values.clip(0,255).astype("uint8")).save(OUT / (key+".png"),optimize=True)


def trimmed_art(ship,view,finish,regions,holes,keep=.90):
    """Retain surface paint only inside hand-marked solid panels; replace everything else with the finish."""
    art=OUT.parents[1]/"turnaround-sheets-r190"/ship/(view+".png")
    src=Image.open(art).convert("RGB")
    width,height=src.size
    scale=width/990
    mask=Image.new("L",src.size)
    draw=ImageDraw.Draw(mask)
    for polygon in regions:
        draw.polygon([(round(x*scale),round(y*scale)) for x,y in polygon],fill=255)
    for x,y,rx,ry in holes:
        draw.ellipse(tuple(round(a*scale) for a in (x-rx,y-ry,x+rx,y+ry)),fill=0)
    inner=mask.filter(ImageFilter.MinFilter(9)).filter(ImageFilter.GaussianBlur(5))
    period=118 if view=="port" else 182
    repeat=Image.open(OUT/(finish+".png")).resize((period,period),Image.Resampling.LANCZOS)
    fallback=Image.new("RGB",src.size)
    for y in range(0,height,period):
        for x in range(0,width,period):
            fallback.paste(repeat,(x,y))
    # Remove broad directional shading from the drawing and retain local plate grain and color.
    arr=np.asarray(src,dtype=float)
    blurred=np.asarray(src.filter(ImageFilter.GaussianBlur(34)),dtype=float)
    adjusted=arr*(.81+.19*128/np.maximum(45,blurred)) + 8
    corrected=Image.fromarray(np.clip(adjusted,0,255).astype("uint8"))
    name=ship+"-"+view+"-"+finish+".png"
    Image.composite(Image.blend(fallback,corrected,keep),fallback,inner).save(OUT/name,optimize=True)
    return name,art


def art_finishes():
    hull=[(37,173),(92,136),(167,107),(260,82),(390,63),(539,56),(675,50),(853,52),
          (874,75),(900,116),(890,222),(856,254),(675,278),(398,278),(240,253),(104,213)]
    # Exclude the arch, survey fittings, dome, reflector, machinery and original scene background.
    exclusions=[(552,173,43,44),(474,172,17,19),(622,173,16,18),(443,170,16,23),
                (683,132,49,48),(742,124,75,34),(767,165,39,60),(803,159,20,20),
                (839,171,28,29),(895,171,32,81)]
    blue=[(36,279),(125,248),(201,242),(283,207),(354,211),(456,181),(528,172),(610,159),
          (694,160),(755,152),(834,161),(858,177),(765,175),(715,196),(643,194),
          (566,202),(489,209),(425,220),(353,227),(299,239),(248,265),(198,279),(97,293),(36,295)]
    # Underside atlas contains only confirmed plate and equipment fields between the deck edges.
    underside=[(44,185),(107,154),(206,126),(348,99),(501,81),(714,76),(746,111),(738,273),
               (674,314),(417,308),(260,282),(133,248),(45,215)]
    flank_plate=[(551,201),(574,189),(600,181),(640,178),(685,172),(722,160),(750,158),
                 (790,173),(818,175),(849,170),(878,162),(857,178),(798,180),(764,182),
                 (742,204),(720,215),(677,215),(630,206),(588,201)]
    return [trimmed_art("glacier-tongue","top","glacier-silver",[hull],exclusions),
            trimmed_art("glacier-tongue","port","glacier-blue",[blue],[],.76),
            trimmed_art("glacier-tongue","port","glacier-silver",[flank_plate],[],.88),
            trimmed_art("delta-tree","underside","delta-return",[underside],[],.84)]


if __name__ == "__main__":
    OUT.mkdir(parents=True,exist_ok=True)
    for i,(key,base) in enumerate(PALETTES.items()):
        swatch(key,base,2610+i)
    sources=art_finishes()
    paths=[key+".png" for key in PALETTES]+[n for n,_ in sources]
    import os
    job=dict(id="aquila-261-hull-finishes-"+hashlib.sha256((OUT/paths[0]).read_bytes()).hexdigest()[:12],
             provider="pillow",model=pillow_version,prompt=None,status="succeeded",
             created_at=datetime.now(timezone.utc).isoformat(),inputs=[dict(path=Path(os.path.relpath(p,OUT)).as_posix()) for p in [Path(__file__).resolve()]+[p for _,p in sources]],
             outputs=paths,settings=dict(credits=0,local=True,seed=2610,size_px=768))
    (OUT/"finishes.ledger-record.json").write_text(json.dumps(dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]),indent=2)+"\n")
