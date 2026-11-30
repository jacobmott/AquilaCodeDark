"""Bake clean Delta finishes from the accepted UV layout and its original stamped relief."""
from datetime import datetime, timezone
import os
from pathlib import Path

import cv2
import numpy as np
from PIL import Image, __version__ as pillow_version

from hull_surface_maps import metal_maps
from hull_surface_orbit import Hull
from paired_hull_evidence import ART, ROOT, read, rec, reference, write


OUT = ART / "delta-clean-finish-r270"
MAPS = OUT / "maps"
SHIP = "delta-tree"
PARENT = ROOT / "Docs/Testing/research-battleship-delta-courtyard-cleanup.json"
SWATCH = ART / "modeling-references-r150/delta-tree/22-materials-lit.png"
RIM = "Delta · warm alloy deck plates"
FLOOR = "Delta · slate floors with bronze seams"

# Original image, clean color, roughness, metallic. Sister finishes retain their own metal and hue.
STAMPED = {
    "Delta stern · machined color": ("drive-steel", (87, 89, 91), .39, .62),
    "Delta stern · drive_ceramic color": ("drive-ceramic", (166, 153, 133), .42, .38),
    "Delta stern · pressure color": ("drive-alloy", (156, 148, 135), .39, .52),
    "Delta stern · case color": ("drive-case", (60, 65, 70), .43, .57),
    "delta-tree · bronze_drive finish": ("bronze", (159, 132, 93), .35, .73),
    "delta-tree · case finish": ("case", (79, 83, 87), .43, .54),
    "delta-tree · machined finish": ("machined", (111, 113, 113), .36, .67),
    "delta-tree · pressure finish": ("pressure", (184, 176, 162), .41, .46),
    "delta-tree · drive_ceramic finish": ("ceramic", (177, 165, 144), .41, .36),
    "delta-tree · canopy_shell finish": ("canopy", (159, 151, 139), .38, .53),
    "Delta arrival ivory · drive_ceramic": ("arrival-ivory", (196, 174, 142), .40, .40),
    "Delta arrival ivory · pressure": ("arrival-alloy", (207, 182, 149), .38, .51),
    "delta-graphite-color": ("lower-graphite", (80, 85, 93), .43, .56),
    "delta-brushed-color": ("lower-returns", (142, 142, 140), .36, .63),
}

TILED = {
    "delta-ivory": ("ivory", (180, 172, 158), .40, .48),
    "delta-shoulder": ("slate", (88, 93, 101), .42, .49),
    "delta-return": ("iron", (119, 117, 112), .40, .58),
}


def receipt(label, inputs, outputs, settings):
    folder = outputs[0].parent
    dest = folder / (label + ".ledger-record.json")
    relative = lambda p: Path(os.path.relpath(p, folder)).as_posix()
    job = dict(id="aquila-270-" + label + "-" + rec(outputs[0])["sha256"][:12], provider="pillow-local",
               model=f"Pillow {pillow_version}, OpenCV {cv2.__version__}", status="succeeded", prompt=None,
               created_at=datetime.now(timezone.utc).isoformat(), settings=dict(local=True, credits=0, **settings),
               inputs=[dict(path=relative(p)) for p in inputs], outputs=[relative(p) for p in outputs])
    history = read(dest)["jobs"] if dest.exists() else []
    if not any(all(row.get(k) == v for k,v in job.items() if k != "created_at") for row in history):
        write(dest, dict(schema="asset-ledger.record/1", project="aquila-code-dark-game", jobs=[*history, job]))


def stamped_depth(image):
    # Integrate the two slope channels of the original normal, with periodic boundaries.
    # Plate joints, stamped covers, vents and flush screws survive independently of the dirty color map.
    n = np.asarray(image.convert("RGB"), dtype=np.float32) / 127.5 - 1
    gx, gy = -n[:,:,0] / n[:,:,2], n[:,:,1] / n[:,:,2]
    dx = 1j * np.sin(2 * np.pi * np.fft.fftfreq(n.shape[1]))
    dy = 1j * np.sin(2 * np.pi * np.fft.fftfreq(n.shape[0]))[:,None]
    div = np.fft.fft2(gx - np.median(gx)) * dx.conj() + np.fft.fft2(gy - np.median(gy)) * dy.conj()
    h = np.fft.ifft2(div / (abs(dx)**2 + abs(dy)**2 + .0001)).real.astype(np.float32)
    mid, low = np.percentile(h, (50, 1))
    return np.clip((mid-h-.055) / max(mid-low-.055, .1), 0, 1)


def drawn_joints(image):
    # Isolate the original dark linework from the mottling between it.
    lum = cv2.cvtColor(np.asarray(image.convert("RGB")), cv2.COLOR_RGB2GRAY)
    smoothed = cv2.bilateralFilter(lum, 7, 12, 3)
    base = cv2.morphologyEx(smoothed, cv2.MORPH_CLOSE, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (11, 11)))
    return np.clip((base.astype(np.float32)-smoothed-5)/33, 0, 1)


def satin(key, rgb, rough, metal, depth):
    y = np.arange(depth.shape[0], dtype=np.float32)[:,None]
    brush = .42 * np.cos(y * 2*np.pi / 8) + .21 * np.cos(y * 2*np.pi / 16)
    diffuse = np.asarray(rgb) + (brush - depth * min(54, min(rgb)*.44))[:,:,None]
    return metal_maps(MAPS, key, diffuse, rough + .13*depth, metal - .17*depth, -.56*depth, .45, wrap=True)


def footprint(hull, name, width, height):
    index = next(i for i, m in enumerate(hull.doc["materials"]) if m["name"] == name)
    triangles = hull.tri[(hull.materials == index) & (hull.normals[:,2] > .15)]
    uv = np.rint(hull.uv[triangles] * [width, height] * 16).astype(np.int32)
    mask = np.zeros((height, width), np.uint8)
    for polygon in uv:
        cv2.fillConvexPoly(mask, polygon, 255, lineType=cv2.LINE_AA, shift=4)
    return mask


def station_cover():
    # The overhead drawing gives each station a ring of fasteners and a segmented cover around its bearing.
    # Every station samples this 512-pixel plate in its own local UVs, including the partly covered port fitting.
    v, u = (np.indices((512,512), dtype=np.float32) + .5 - 256) / (512*.46)
    r, a = np.hypot(u,v), np.arctan2(v,u)
    def ring(radius, width):
        return np.exp(-((r-radius)/width)**2)
    def inside(a, b):
        return np.clip((r-a)*200,0,1) * np.clip((b-r)*200,0,1)
    outer = inside(.77,.91)
    bearing = inside(.25,.34)
    brass = ring(.885,.009) + ring(.335,.008)
    seams = np.maximum.reduce([ring(.773,.008), ring(.917,.009), ring(.352,.009),
                               np.exp(-(np.sin(a*4+.24)*r/.014)**2)*inside(.353,.767)])
    # Tangential distance from the nearest of the eight circular retaining screws.
    theta = (a + np.pi/8) % (np.pi/4) - np.pi/8
    screw = np.exp(-((r-.837)**2 + (.837*theta)**2)/.017**2)
    hatch = (1.2*np.cos(8*a) + .55*np.cos(107*r))*inside(.353,.766)
    rgb = (np.array([178,172,161]) + hatch[:,:,None] - outer[:,:,None]*[25,25,23]
           - bearing[:,:,None]*[26,25,20] - seams[:,:,None]*39 - screw[:,:,None]*[69,66,59]
           - brass[:,:,None]*[11,24,40])
    return metal_maps(MAPS, "station-cover", rgb, .385+.10*seams+.12*screw-.037*outer,
                      .54+.065*outer+.13*brass-.18*screw, -.46*seams-.77*screw+.18*outer, .70)


def access_plates(room, route, scale):
    # Only complete, closed panels fit between the drawn sweeps and the well walls.
    # Chamfered covers borrow the shape of the silver plates in Delta's material drawing.
    height, width = room.shape
    joints, plates = np.zeros_like(room, np.uint8), np.zeros_like(room, np.uint8)
    outline = np.array([[-11,-6],[-7,-10],[7,-10],[11,-6],[11,5],[6,10],[-7,10],[-11,6]])
    placed = []
    for row, cy in enumerate(range(91,279,24)):
        for cx in range(185 + (row%2)*12,829,27):
            pair = [(cx,cy),(cx,586-cy)]
            polygons = [np.rint((outline+xy)*scale).astype(np.int32) for xy in pair]
            for xy, poly in zip(pair, polygons):
                x, y = np.rint(np.array(xy)*scale).astype(int)
                if room[y,x] < 13 or room[poly[:,1],poly[:,0]].min() < 3.4:
                    continue
                if route[y-3:y+4,x-3:x+4].max() > .15:
                    continue
                # The complete closed cover takes priority over optional floor courses underneath it.
                cv2.fillConvexPoly(plates, poly, 255, cv2.LINE_AA)
                cv2.polylines(joints,[poly],True,255, max(1,round(.47*scale)), cv2.LINE_AA)
                placed.append((x,y))
    if len(placed) < 8:
        raise ValueError("Too few complete service covers inside the actual deck wells")
    return joints.astype(np.float32)/255, plates.astype(np.float32)/255


def deck_atlases(hull):
    # The calibration matches the original 1231 by 723 deck charts. Double resolution keeps the inlays thin.
    w, h = 2462, 1446
    s = w / 1000
    rim = footprint(hull, RIM, w, h)
    floor = footprint(hull, FLOOR, w, h)
    pocket = np.minimum(floor, 255-rim)
    pocket = (cv2.GaussianBlur(pocket, (0,0), 1.6*s) > 127).astype(np.uint8)
    edge = cv2.distanceTransform(pocket, cv2.DIST_L2, cv2.DIST_MASK_PRECISE) / s
    y, x = np.indices((h,w), dtype=np.float32) / s
    # Short curved inlays follow the minor sweeps in each half of the plan. Every path continues into a wall.
    curves = [
        [(174,273), (246,275), (323,262), (303,212)],
        [(246,220), (327,231), (410,218), (377,164)],
        [(333,252), (433,248), (514,218), (492,165)],
        [(396,161), (459,153), (505,150), (526,120)],
        [(525,135), (568,244), (681,251), (642,161)],
        [(590,88), (613,118), (663,153), (693,136)],
        [(676,214), (701,173), (794,148), (837,170)],
    ]
    inlays = np.zeros((h,w), np.uint8)
    t = np.linspace(0,1,145)[:,None]
    basis = np.column_stack(((1-t)**3, 3*(1-t)**2*t, 3*(1-t)*t**2, t**3))
    for curve in curves:
        points = basis @ np.asarray(curve)
        for path in (points, np.column_stack((points[:,0], 586-points[:,1]))):
            coords = np.rint(path*s*16).astype(np.int32)
            cv2.polylines(inlays, [coords], False, 255, round(.78*s), cv2.LINE_AA, 4)
    route = cv2.GaussianBlur(inlays, (0,0), .31*s).astype(np.float32)/255
    rimline = np.exp(-((edge-4.4)/.47)**2)
    route = np.maximum(route, rimline*.58) * np.clip((edge-1.3)/2.5,0,1)

    # Recessed transverse joints have unequal pitches, with the deck's sweep increasing toward each outer bank.
    lateral = abs(y-293)
    position = x + .19*lateral + .00034*lateral**2
    pitch = (73, 63, 82, 69)
    cycle = position % sum(pitch)
    joints = np.minimum(cycle, sum(pitch)-cycle)
    for first in np.cumsum(pitch)[:-1]:
        joints = np.minimum(joints, abs(cycle-first))
    panel = np.exp(-(joints/.46)**2)
    course = np.floor(position/sum(pitch))*4 + np.digitize(cycle, np.cumsum(pitch)[:-1])
    sheen = (1.6*np.sin(course*2.15) + .48*np.cos(y*2*np.pi/3.9)).astype(np.float32)
    rim_inside = (cv2.GaussianBlur(rim,(0,0),1.2*s)>127).astype(np.uint8)
    rim_dist = cv2.distanceTransform(rim_inside,cv2.DIST_L2,cv2.DIST_MASK_PRECISE)/s
    ruled = np.exp(-((rim_dist-2.85)/.34)**2)
    engraving = np.maximum(ruled*.72, panel)
    plates = np.asarray([178, 171, 159], dtype=np.float32) + (sheen-32*engraving)[:,:,None]
    paths = metal_maps(MAPS, "foredeck-alloy", plates, .39+engraving*.12-sheen*.0015,
                       .57-engraving*.14, -.55*engraving, .57)
    # Fine slate panel joints and flush, muted bronze inlays each respond separately to the lights.
    radial = (y-293) + (x-410)*.075
    phase = (radial+7) % 42
    secondary = np.exp(-(np.minimum(phase,42-phase)/.31)**2)
    joints, covers = access_plates(edge, route, s)
    floor_seam = np.maximum(np.maximum(panel*.77, secondary*.63)*(1-covers), joints)
    slate = np.asarray([88, 93, 102], dtype=np.float32) + (sheen*.60+2.4*covers-floor_seam*19)[:,:,None]
    color = slate*(1-route[:,:,None]) + np.array([132,119,99])*route[:,:,None]
    paths += metal_maps(MAPS, "courtyard-slate", color, .45+.08*floor_seam-.10*route,
                        .40-.10*floor_seam+.22*route, -.30*floor_seam-.12*route, .39)
    return paths


def main():
    entry = read(PARENT)["model"]["exchange"]
    file = ROOT / entry["path"]
    assert rec(file) == entry
    hull = Hull(file)
    MAPS.mkdir(parents=True, exist_ok=True)
    doc = hull.doc
    images = {im["name"]: i for i,im in enumerate(doc["images"])}
    specs, output, depths = {}, [], {}
    for mat in doc["materials"]:
        pbr = mat.get("pbrMetallicRoughness", {})
        texture = pbr.get("baseColorTexture")
        if texture is None:
            continue
        source = doc["images"][doc["textures"][texture["index"]]["source"]]["name"]
        if source in STAMPED:
            normal = doc["textures"][mat["normalTexture"]["index"]]["source"]
            if normal not in depths:
                depths[normal] = stamped_depth(hull.image(normal))
            spec, depth = STAMPED[source], depths[normal]
        elif source in TILED:
            spec, depth = TILED[source], drawn_joints(hull.image(images[source]))
        else:
            continue
        key = spec[0]
        if key not in specs.values():
            output += satin(*spec, depth)
        specs[mat["name"]] = key
    output += deck_atlases(hull)
    output += station_cover()
    specs.update({RIM: "foredeck-alloy", FLOOR: "courtyard-slate"})
    layout = MAPS / "assignments.json"
    write(layout, dict(materials=specs, station_finish="station-cover", source_ledger=entry, traced_from=rec(reference(SHIP,"top"))))
    output.append(layout)
    receipt("clean-finishes", [file, reference(SHIP,"painting"), reference(SHIP,"top"), SWATCH, Path(__file__)],
            output, dict(parent_materials=len(specs), atlases=sorted(set(specs.values()) | {"station-cover"}), local_station_covers=12))
    print(f"{len(specs)} original materials, {len(set(specs.values()))+1} clean finishes including twelve station covers")


if __name__ == "__main__":
    main()
