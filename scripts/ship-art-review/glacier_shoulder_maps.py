"""Bake clean upper-shoulder paint from traced plan boundaries, fading into the existing Glacier finish."""
from datetime import datetime, timezone
from hashlib import sha256
from pathlib import Path
import os

import cv2
import numpy as np
from PIL import Image, __version__ as pillow_version

from hull_surface_orbit import Hull
from paired_hull_evidence import ART, ROOT, read, rec, reference, write


OUT = ART / "glacier-smooth-r269"
SHIP = "glacier-tongue"
PARENT = read(ROOT / "Docs/Testing/research-battleship-hull-surface-review.json")["ships"][SHIP]["model"]
CELL_W, CELL_H = 32, 52
# Inner edge of the blue outer stripes, in the 1706 x 633 overhead drawing. Port is down in that drawing.
BOUNDARY = {
    "port": [(500,452),(600,481),(655,481),(710,462),(777,463),(830,468),(870,462),
             (914,453),(960,452),(1000,457),(1040,465),(1100,471),(1155,465),(1220,459),
             (1270,465),(1360,465),(1450,457)],
    "starboard": [(500,143),(600,124),(655,117),(710,123),(780,116),(830,140),(870,153),
                  (910,151),(960,135),(1000,122),(1040,118),(1100,120),(1160,118),(1210,127),
                  (1280,112),(1360,117),(1450,120)],
}


def smooth(lo, hi, value):
    t = np.clip((value - lo) / (hi - lo), 0, 1)
    return t*t*(3 - 2*t)


def traced(side, position):
    x, y = np.array(BOUNDARY[side]).T
    slopes = np.gradient(y, x)
    slopes[1:-1] = np.where(np.diff(y)[:-1] * np.diff(y)[1:] <= 0, 0, slopes[1:-1])
    i = np.clip(np.searchsorted(x, position) - 1, 0, len(x)-2)
    length = x[i+1] - x[i]
    t = np.clip((position - x[i]) / length, 0, 1)
    return ((2*t**3-3*t*t+1)*y[i] + (t**3-2*t*t+t)*length*slopes[i]
            + (-2*t**3+3*t*t)*y[i+1] + (t**3-t*t)*length*slopes[i+1])


class Source:
    def __init__(self):
        self.hull = Hull(ROOT / PARENT["exchange"]["path"])
        self.materials = {m["name"]:m for m in self.hull.doc["materials"]}
        self.cache = {}

    def sample(self, slot, uv, default):
        if slot is None:
            return np.broadcast_to(np.asarray(default, float), (*uv.shape[:2],3))
        idx = self.hull.doc["textures"][slot["index"]]["source"]
        if idx not in self.cache:
            self.cache[idx] = np.asarray(self.hull.image(idx).convert("RGB"))
        img = self.cache[idx]
        u = (uv[:,:,0] * img.shape[1] - .5).astype("float32")
        v = ((1 - uv[:,:,1]) * img.shape[0] - .5).astype("float32")
        return cv2.remap(img, u, v, cv2.INTER_LINEAR, borderMode=cv2.BORDER_WRAP).astype(float)

    def finish(self, name, uv):
        m = self.materials[name]
        pbr = m["pbrMetallicRoughness"]
        factor = np.asarray(pbr.get("baseColorFactor", [1]*4)[:3])
        color = self.sample(pbr.get("baseColorTexture"), uv, [255]*3) * factor**(1/2.2)
        orm = self.sample(pbr.get("metallicRoughnessTexture"), uv, [255]*3).copy()
        orm *= [1, pbr.get("roughnessFactor",1), pbr.get("metallicFactor",1)]
        light = self.sample(m.get("emissiveTexture"), uv, [255]*3) * m.get("emissiveFactor", [0]*3)
        return color, orm, light


def makeup(cell, side, source, s, t):
    def interp(corners):
        a,b,c,d = np.asarray(corners)
        return (1-t)*((1-s)*a+s*b) + t*((1-s)*c+s*d)
    xyz = interp(cell["points"])
    x, y, _ = xyz.transpose(2,0,1)
    u, v = 850.5-x*(1623/1280), 302+y*(1623/1280)
    boundary = traced(side,u)
    distance = v-boundary if side == "port" else boundary-v
    blue = smooth(-.7,.7,distance)[:,:,None]
    # The painting shows two broad colors. Lighting, roughness and the shell supply their highlights.
    silver = np.array([182.,191.,201.])
    enamel = np.array([79.,101.,128.])
    color = silver*(1-blue) + enamel*blue
    # Sparse plate joints follow drawn transverse breaks. No scan noise, grit or scratches baked into the coat.
    for station, slant in ((686,-.21),(792,.16),(926,-.13),(1062,.17),(1193,-.16),(1327,.11)):
        joint = 1 - smooth(.17,1.05,np.abs(u-station-slant*(v-boundary)))
        color *= (1 - .095*joint)[:,:,None]
    orm = np.zeros_like(color)
    orm[:] = (255,101,132)
    orm[:,:,1] += 4*blue[:,:,0]
    old_color, old_orm, old_light = source.finish(cell["material"], interp(cell["uv"]))
    weight = smooth(-410,-295,x) * (1-smooth(120,245,x))
    edge = cell["edge"] + t[:,:,0]
    if side == "port":
        weight *= smooth(2,3.22,edge)
    else:
        weight *= smooth(23,24.2,edge) * (1-smooth(26.5,27,edge))
        weight *= smooth(.72,.91,cell["normal_z"])
    w = weight[:,:,None]
    return dict(color=old_color*(1-w)+color*w, orm=old_orm*(1-w)+orm*w, emission=old_light*(1-w))


def clean_dorsal(source):
    # The original dorsal chart includes both silver panels and dark window channels.
    # Repair isolated flecks on the panels. Leave the channel pixels, including lamps, at their original values.
    mat = source.materials["Glacier · traced dorsal plating"]
    tex = mat["pbrMetallicRoughness"]["baseColorTexture"]["index"]
    raw = np.array(source.hull.image(source.hull.doc["textures"][tex]["source"]).convert("RGB"))
    guide = cv2.medianBlur(raw,11)
    lum = lambda a: a @ np.array([.2126,.7152,.0722])
    base = lum(guide)
    broad = cv2.GaussianBlur(base,(0,0),5)
    silver = (base>109)&(broad>112)&(guide[:,:,2].astype(float)-guide[:,:,0]<21)
    delta = np.max(np.abs(raw.astype(float)-guide.astype(float)),axis=2)
    mask = (silver & (delta>13)).astype("uint8")
    total, regions, stats, _ = cv2.connectedComponentsWithStats(mask,8)
    specks = np.zeros(total,np.uint8)
    for i,(_,_,width,height,area) in enumerate(stats[1:], start=1):
        if area<=120 and max(width,height)<=22 and max(width,height)<=5*min(width,height):
            specks[i] = 1
    picked = cv2.dilate(specks[regions],np.ones((3,3),np.uint8))
    healed = raw.copy()
    healed[picked>0] = guide[picked>0]
    finish = cv2.bilateralFilter(healed,9,16,8).astype(float)
    weight = smooth(102,129,base)*smooth(106,133,broad)*(1-smooth(16,28,guide[:,:,2].astype(float)-guide[:,:,0]))
    # Only compress local grain. Continuous panel joints survive the edge-preserving filter.
    output = np.uint8(np.clip(np.round(raw*(1-weight[:,:,None])+finish*weight[:,:,None]),0,255))
    assert np.array_equal(output[weight==0],raw[weight==0])
    path = OUT/"dorsal-satin.png"
    Image.fromarray(output).save(path)
    write(OUT/"dorsal-filter.json",dict(source_image=source.hull.doc["images"][source.hull.doc["textures"][tex]["source"]]["name"],
          size=[raw.shape[1],raw.shape[0]],protected_original_pixels=int((weight==0).sum()),
          repaired_components=int(specks.sum()),changed_pixels=int(np.any(raw!=output,axis=2).sum())))
    return path


def bake():
    spec = read(OUT / "shoulders.json")
    source = Source()
    s, t = np.meshgrid((np.arange(CELL_W)+.5)/CELL_W, (np.arange(CELL_H)+.5)/CELL_H)
    outputs = []
    for side, chart in spec.items():
        ncol = chart["last"] - chart["first"] + 1
        nrow = chart["edges"][1] - chart["edges"][0] + 1
        shape = (nrow*CELL_H, ncol*CELL_W, 3)
        maps = {n:np.zeros(shape,np.uint8) for n in ("color","orm","emission")}
        for cell in chart["cells"]:
            x0 = (cell["station"]-chart["first"])*CELL_W
            y0 = (cell["edge"]-chart["edges"][0])*CELL_H
            for key, tile in makeup(cell,side,source,s[:,:,None],t[:,:,None]).items():
                maps[key][y0:y0+CELL_H,x0:x0+CELL_W] = np.uint8(np.clip(np.round(tile),0,255))
        for key, pixels in maps.items():
            path = OUT / f"{side}-{key}.png"
            Image.fromarray(pixels).save(path)
            outputs.append(path)
    outputs.append(clean_dorsal(source))
    inputs = [OUT/"shoulders.json", ROOT/PARENT["exchange"]["path"], reference(SHIP,"top"), Path(__file__).resolve()]
    rel = lambda p: Path(os.path.relpath(p,OUT)).as_posix()
    token = sha256("".join(rec(p)["sha256"] for p in outputs).encode()).hexdigest()[:12]
    job = dict(id="aquila-269-glacier-shoulders-"+token, status="succeeded",prompt=None,
               provider="pillow-local",model=pillow_version,created_at=datetime.now(timezone.utc).isoformat(),
               inputs=[dict(path=rel(p)) for p in inputs],outputs=[rel(p) for p in outputs],
               settings=dict(local=True,credits=0,source="traced port and starboard color boundaries"))
    receipt = OUT/"shoulder-maps.ledger-record.json"
    jobs = read(receipt)["jobs"] if receipt.is_file() else []
    if not any(all(old.get(k)==v for k,v in job.items() if k!="created_at") for old in jobs):
        write(receipt,dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[*jobs,job]))


if __name__ == "__main__":
    bake()
