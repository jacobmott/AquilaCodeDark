"""Record the source measurements and small metal-only swatches for the dorsal fittings."""
from datetime import datetime, timezone
import os
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter, __version__

from paired_hull_evidence import ART, ROOT, rec, reference, write


OUT = ART / "dorsal-instruments-r265"
DELTA = "delta-tree"
GLACIER = "glacier-tongue"
DELTA_COLUMNS = ((931, 947), (962, 978), (990, 1007), (1010, 1027), (1033, 1048))
PORT_COLUMNS = (916, 928, 938, 948, 956, 965, 974, 982, 993, 1003, 1014, 1021)
# Each rectangle lies on the native drawing. Keep markings and windows out of the metal samples.
SWATCHES = {
    "delta-pewter": (DELTA, "top", (904, 269, 918, 280), (153, 149, 146)),
    "delta-slate": (DELTA, "top", (1025, 372, 1037, 382), (95, 94, 97)),
    "glacier-ceramic": (GLACIER, "top", (928, 269, 943, 281), (181, 182, 187)),
}


def amber_centers(image, band):
    results = {}
    for left, right in DELTA_COLUMNS:
        top, bottom = band
        rgb = image[top:bottom, left:right]
        bright = (rgb[:, :, 0] - rgb[:, :, 2] > 33) & (rgb[:, :, 0] > 150) & (rgb[:, :, 1] > 108)
        ys = np.nonzero(bright)[0]
        results[str((left + right) // 2)] = round(float(ys.mean() + top), 3)
    return results


def texture(file, source, rect, tint):
    crop = Image.open(source).convert("L").crop(rect)
    # Opposed copies meet at identical edges. Retain low-amplitude surface variation only.
    w, h = crop.size
    tile = Image.new("L", (2 * w, 2 * h))
    for x in (0, 1):
        for y in (0, 1):
            stamp = crop.transpose(Image.Transpose.FLIP_LEFT_RIGHT) if x else crop
            stamp = stamp.transpose(Image.Transpose.FLIP_TOP_BOTTOM) if y else stamp
            tile.paste(stamp, (x * w, y * h))
    grain = np.asarray(tile.resize((192, 192), Image.Resampling.BICUBIC).filter(ImageFilter.GaussianBlur(.6)), float)
    grain = np.clip((grain - np.median(grain)) / max(np.std(grain), 1), -2, 2)
    Image.fromarray(np.round(np.asarray(tint) + grain[:, :, None] * 5).astype("uint8")).save(file)


def radial_finish(file, inner, outer, tint):
    src=np.asarray(Image.open(reference(DELTA,"top")).convert("RGB"),float)
    angle=np.deg2rad(np.linspace(82,164,384,endpoint=False))
    rad=np.linspace(outer,inner,108)[:,None]
    x=980.5+rad*np.cos(angle); y=336.5+rad*np.sin(angle)
    ix=x.astype(int); iy=y.astype(int)
    tx=(x-ix)[:,:,None]; ty=(y-iy)[:,:,None]
    raw=(1-ty)*((1-tx)*src[iy,ix]+tx*src[iy,ix+1])+ty*((1-tx)*src[iy+1,ix]+tx*src[iy+1,ix+1])
    # Preserve panel markings inside the chosen roof course, with the broad painted lighting removed.
    residual=raw-np.median(raw,axis=1,keepdims=True)
    rgba=np.clip(np.asarray(tint)+np.clip(residual,-48,36)*.92,0,255).astype("uint8")
    Image.fromarray(np.concatenate((rgba,rgba[:,::-1]),axis=1)).save(file)


def build():
    OUT.mkdir(parents=True, exist_ok=True)
    delta = np.asarray(Image.open(reference(DELTA, "port")).convert("RGB"), float)
    ice = np.asarray(Image.open(reference(GLACIER, "port")).convert("RGB"), float)
    profile = {}
    for u in PORT_COLUMNS:
        column = ice[130:202, u-1:u+2].mean(axis=(1, 2))
        profile[str(u)] = int(np.flatnonzero(column > 95)[0]) + 130
    painting = np.asarray(Image.open(reference(GLACIER, "painting")).convert("RGB"), float)
    painted_profile = {}
    for u in (537, 542, 548, 554, 560, 565, 570, 576, 582):
        column = painting[276:330, u-1:u+2].mean(axis=(1, 2))
        painted_profile[str(u)] = int(np.flatnonzero(column > 110)[0]) + 276
    marks = {
        "delta_port": {"lower": amber_centers(delta, (265, 277)), "upper": amber_centers(delta, (227, 238)),
                       "fit_column": "970", "independent_columns": ["939", "998", "1018", "1040"]},
        "glacier_port_cap": profile,
        "glacier_painted_cap": painted_profile,
        "glacier_top": {"center": [958.5, 298.5], "outer_seat_radius_px": 62.1,
                        "visible_ceramic_radius_px": 57, "method": "Outer circle on the original overhead drawing; inner ceramic measured separately."},
        "swatches": {k: dict(source=rec(reference(s, v)), rect=rect, tint=tint) for k,(s,v,rect,tint) in SWATCHES.items()},
    }
    marks["terrace_roof_sectors"]={"center_px":[980.5,336.5],"angles_degrees":[82,164],
                                   "lower_radii_px":[99,113],"upper_radii_px":[53,75]}
    files = [OUT / "art-marks.json"]
    write(files[0], marks)
    for name, (ship, view, rect, tint) in SWATCHES.items():
        file = OUT / (name + ".png")
        texture(file, reference(ship, view), rect, tint)
        files.append(file)
    for key,radii,tint in (("lower",(99,113),(158,149,139)),("upper",(53,75),(142,139,141))):
        file=OUT/("delta-"+key+"-plates.png")
        radial_finish(file,*radii,tint)
        files.append(file)
    sources = [reference(s, v) for s in (DELTA, GLACIER) for v in ("painting", "top", "port")]
    rel = lambda p: Path(os.path.relpath(p, OUT)).as_posix()
    job = dict(id="aquila-265-dorsal-art-" + rec(files[0])["sha256"][:12], provider="pillow", model=__version__,
               prompt=None, status="succeeded", created_at=datetime.now(timezone.utc).isoformat(),
               inputs=[dict(path=rel(p)) for p in [Path(__file__), *sources]], outputs=[rel(p) for p in files],
               settings=dict(local=True, credits=0))
    write(OUT / "drawing.ledger-record.json", dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[job]))


if __name__ == "__main__":
    build()
