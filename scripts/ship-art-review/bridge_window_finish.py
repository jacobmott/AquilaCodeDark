"""Bake Glacier's plated bridge finish using window strips from its owned stern drawing."""
from datetime import datetime, timezone
from pathlib import Path
import os

import numpy as np
from PIL import Image, ImageDraw, __version__
from paired_hull_evidence import ART, ROOT, rec, write


def build():
    folder=ART/"paired-stern-detail-r262/glacier-tongue"
    folder.mkdir(parents=True,exist_ok=True)
    source=ART/"turnaround-sheets-r190/glacier-tongue/stern.png"
    drawing=Image.open(source).convert("RGB")
    # Three individual window bays on the lower bridge. Trim away the posts,
    # both rails and every sky pixel before laying glass into its frame.
    windows=[drawing.crop(bounds) for bounds in ((500,537,516,548),(524,537,538,548),(545,537,560,548))]
    image=Image.new("RGB",(768,256),(84,86,89))
    draw=ImageDraw.Draw(image)
    for i in range(4):
        x=i*192
        roof=(131+i%3*5,135+i%3*5,141+i%3*5)
        draw.rectangle((x,0,x+190,98),fill=roof)
        draw.polygon([(x+8,12),(x+111,12),(x+122,21),(x+176,21),(x+176,75),(x+160,83),(x+8,83)],
                     fill=tuple(c-8 for c in roof),outline=(92,96,103),width=2)
        draw.line((x+16,85,x+155,85),fill=(172,172,168),width=2)
        draw.rectangle((x+2,101,x+189,178),fill=(66,69,73))
        draw.rectangle((x+4,103,x+187,109),fill=(158,160,160))
        draw.rectangle((x+7,112,x+184,166),fill=(28,33,39))
        glass=windows[i%3].resize((170,45),Image.Resampling.BICUBIC)
        image.paste(glass,(x+11,116))
        for a in (x+9,x+95,x+179):
            draw.rectangle((a,115,a+2,161),fill=(49,54,60))
        draw.rectangle((x+4,169,x+187,175),fill=(124,125,124))
        draw.rectangle((x+3,182,x+188,253),fill=(80+i%2*6,85+i%2*6,90+i%2*6))
        draw.line((x+4,192,x+171,192,x+182,199),fill=(114,118,119),width=2)
        for u in (x+7,x+181):
            for v in (9,85,188,242):
                draw.ellipse((u-2,v-2,u+2,v+2),fill=(75,69,62),outline=(144,136,120))
        draw.rectangle((x,0,x+2,255),fill=(42,46,49))
        draw.line((x+4,0,x+4,255),fill=(151,151,149),width=1)
    noise=np.random.default_rng(262).normal(0,2.3,(256,768,1))
    pixels=np.clip(np.asarray(image,dtype=float)+noise,0,255).astype(np.uint8)
    output=folder/"bridge-plate.png"
    Image.fromarray(pixels).save(output)
    relative=lambda path:Path(os.path.relpath(path,folder)).as_posix()
    job=dict(id="aquila-262-bridge-plate-"+rec(output)["sha256"][:12],provider="pillow",model=__version__,
             created_at=datetime.now(timezone.utc).isoformat(),status="succeeded",prompt=None,
             inputs=[dict(path=relative(p)) for p in (source,Path(__file__))],outputs=[output.name],
             settings=dict(local=True,credits=0,source="Three interior glazing strips and authored metal panel borders."))
    write(folder/"bridge-plate.ledger-record.json",dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]))


if __name__=="__main__":
    build()
