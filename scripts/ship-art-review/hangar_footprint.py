"""Measure the lower hangar against each hull at the sill and in underside projection."""
from collections import Counter
from hashlib import file_digest
import json
from pathlib import Path
import re

import numpy as np
from numba import njit
from PIL import Image, ImageDraw

from hull_surface_orbit import Hull, font

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / ".runtime/hangar-area-r276"
BUILD = ROOT / "Docs/Testing/native-lower-hangar.json"
LAYOUT = ROOT / ".runtime/hangar-deck-r275/Aquila/Source/Aquila/AquilaHangarDeck.cpp"


def read_hull(record, expected_hash):
    path = ROOT / record
    with path.open("rb") as src:
        if file_digest(src, "sha256").hexdigest() != expected_hash:
            raise ValueError(f"Different ship geometry: {path}")
    return Hull(path)


def floor_sections():
    code = LAYOUT.read_text(encoding="utf-8")
    back = float(re.search(r"BayDepth = ([\d.]+);", code)[1])
    return [(2*float(half), float(start), back if end == "BayDepth" else float(end))
            for half, start, end in re.findall(r"Section\(([\d.]+),([\d.]+),([\d.]+|BayDepth),[\d.]+\);", code)]


@njit(cache=True)
def project(vertices, triangles, origin, step, level, height, width):
    """Classify pixel-center rays by whether they hit any faces above or below the floor."""
    mask = np.zeros((height, width), np.uint8)
    for indices in triangles:
        a, b, c = vertices[indices[0]], vertices[indices[1]], vertices[indices[2]]
        ux, uy, uz = b-a
        vx, vy, vz = c-a
        det = ux*vy-uy*vx
        if abs(det)<1.e-11:
            continue
        row0 = max(0, int(np.ceil((min(a[1],b[1],c[1])-origin[1])/step)))
        row1 = min(height-1, int(np.floor((max(a[1],b[1],c[1])-origin[1])/step)))
        col0 = max(0, int(np.ceil((min(a[0],b[0],c[0])-origin[0])/step)))
        col1 = min(width-1, int(np.floor((max(a[0],b[0],c[0])-origin[0])/step)))
        for j in range(row0, row1+1):
            dy = origin[1]+j*step-a[1]
            for k in range(col0, col1+1):
                dx = origin[0]+k*step-a[0]
                s, t = (dx*vy-dy*vx)/det, (ux*dy-uy*dx)/det
                if s>=0 and t>=0 and s+t<=1:
                    z = a[2]+s*uz+t*vz
                    mask[j,k] |= 1 if z<level else 2
    return mask


def plane_segments(triangles, level):
    following = np.roll(triangles, -1, axis=1)
    crosses = (triangles[:,:,2]>level) != (following[:,:,2]>level)
    a, b = triangles[crosses], following[crosses]
    points = a[:,:2] + (b-a)[:,:2]*((level-a[:,2])/(b-a)[:,2])[:,None]
    segments = points.reshape(-1,2,2)
    normal = np.cross(triangles[:,1]-triangles[:,0], triangles[:,2]-triangles[:,0])
    tangent = np.stack((-normal[:,1],normal[:,0]), axis=1)
    reverse = ((segments[:,1]-segments[:,0])*tangent).sum(axis=1)<0
    segments[reverse] = segments[reverse,::-1]
    return segments


@njit(cache=True)
def section_mask(lines, origin, step, height, width):
    change = np.zeros((height,width), np.int16)
    for line in lines:
        (x0,y0),(x1,y1) = line
        if y0==y1:
            continue
        first = max(0,int(np.ceil((min(y0,y1)-origin[1])/step)))
        stop = min(height,int(np.ceil((max(y0,y1)-origin[1])/step)))
        for j in range(first,stop):
            x = x0+(x1-x0)*(origin[1]+j*step-y0)/(y1-y0)
            k = int(np.ceil((x-origin[0])/step))
            if 0<=k<width:
                change[j,k] += 1 if y1>y0 else -1
    mask = np.zeros((height,width),np.bool_)
    for j in range(height):
        winding = 0
        for k in range(width):
            winding += change[j,k]
            mask[j,k] = winding!=0
    return mask


def measure(source, cut, port, sections, step):
    # Shared origin and scale on both drawings. Axes are Blender X (length) and Y (beam).
    origin = np.array([-650.+step*.47, -275.+step*.39])
    width, height = round(1300/step), round(550/step)
    level = port[2]+.0023  # interior limit at the upper face of the floor, avoiding coplanar seams
    assert np.all(source.xyz[:,:2].min(0)>=origin-step) and np.all(source.xyz[:,:2].max(0)<origin+[1300,550])
    x = origin[0]+np.arange(width)*step
    y = origin[1]+np.arange(height)*step
    floor = np.zeros((height,width),bool)
    for breadth,start,end in sections:
        floor |= (abs(x-port[0])<breadth/2)[None,:] & ((y<=port[1]-start)&(y>port[1]-end))[:,None]
    counted = floor.copy()
    closed = floor.copy()
    verts = source.xyz.astype(np.float64)
    faces = verts[source.tri]
    crossing = (faces[:,:,2].min(1)<level)&(faces[:,:,2].max(1)>level)
    open_count = 0
    for node in np.unique(source.ids[crossing]):
        selected = source.ids==node
        lines = plane_segments(faces[selected&crossing],level)
        ends = Counter(map(tuple,np.rint(lines.reshape(-1,2)*1000.).astype(np.int64)))
        if all(count%2==0 for count in ends.values()):
            mask = section_mask(lines,origin,step,height,width)
            closed |= mask
        else:
            # Open trim sheets have no unique interior. Require skin on both sides of
            # the cutting plane within this same source object, then union the result once.
            mask = project(verts,source.tri[selected],origin,step,level,height,width)==3
            open_count += 1
        counted |= mask
    all_skin = project(verts,source.tri,origin,step,level,height,width)
    # The farthest possible envelope also admits vertical gaps between separate parts.
    broad = (all_skin==3)|floor
    profile = (project(cut.xyz.astype(np.float64),cut.tri,origin,step,level,height,width)>0)|floor
    area = lambda mask: round(float(np.count_nonzero(mask))*step**2,3)
    return dict(step_m=step,section_area_m2=area(counted),closed_components_and_floor_m2=area(closed),
                vertical_envelope_and_floor_m2=area(broad),open_objects=open_count,
                whole_projection_m2=area(profile),sampled_floor_m2=area(floor)), (profile,counted,floor)


def main():
    data = json.loads(BUILD.read_bytes())
    sections = floor_sections()
    assert sections and sections[0][1]==0 and all(a[2]==b[1] for a,b in zip(sections,sections[1:]))
    floor_area = sum(breadth*(end-start) for breadth,start,end in sections)
    summary = dict(round=276,local_date="2026-11-29",sections_width_start_end_m=sections,hangar_floor_m2=floor_area,ships={})
    OUT.mkdir(parents=True,exist_ok=True)
    plan = Image.new("RGB",(1370,720),"#101b22")
    draw = ImageDraw.Draw(plan)
    for i,(ship,label) in enumerate((("Delta","Delta Tree"),("Glacier","Glacier Tongue"))):
        check = data["source_checks"][ship]
        source = read_hull(check["clean_source"]["path"],check["clean_source"]["sha256"])
        cut = read_hull(check["derived_path"],check["derived_sha256"])
        port = data["imported"][ship]["portal_art_m"]
        runs = []
        for step in (1.,.5):
            reading, masks = measure(source,cut,port,sections,step)
            runs.append(reading)
        section = 100*floor_area/reading["section_area_m2"]
        whole = 100*floor_area/reading["whole_projection_m2"]
        bounds = [100*floor_area/reading[k] for k in ("vertical_envelope_and_floor_m2","closed_components_and_floor_m2")]
        summary["ships"][ship] = dict(label=label,port_xyz_m=port,section_share_pct=section,
                                      whole_underside_share_pct=whole,section_sensitivity_pct=bounds,
                                      source_sha256=check["clean_source"]["sha256"], game_mesh_sha256=check["derived_sha256"],
                                      samples=runs)
        region = np.full((*masks[0].shape,3),(16,27,34),np.uint8)
        for mask,color in zip(masks,((50,68,80),(107,145,161),(255,186,87))):
            region[mask] = color
        panel = Image.fromarray(region[::-1]).resize((641,271),Image.Resampling.LANCZOS)
        # Draw both ships at one scale, with port at the top and the bow at right.
        left = 30+i*677
        plan.paste(panel,(left,244))
        draw.text((left,149),label,font=font(38),fill="#ecf4f5")
        draw.text((left,207),f"About {section:.0f}% at hangar height",font=font(24),fill="#ffcc87")
    draw.text((30,35),"How much of the lower hull is hangar?",font=font(46),fill="#ecf4f5")
    draw.text((31,100),"Both ships at the same scale",font=font(23),fill="#abc4ce")
    for x,color,caption in ((31,"#ffba57","Hangar floor"),(330,"#6b91a1","Hull at hangar height"),(805,"#324450","Whole ship from below")):
        draw.rectangle((x,559,x+28,578),fill=color)
        draw.text((x+43,550),caption,font=font(23),fill="#e5eff1")
    draw.line((32,647,32+round(200*641/1300),647),fill="#afcbd2",width=3)
    draw.text((32,658),"200 m",font=font(17),fill="#afcbd2")
    fig = OUT/"lower-hangar-area.png"
    plan.save(fig)
    summary.update(figure=fig.relative_to(ROOT).as_posix(), floor_layout=LAYOUT.relative_to(ROOT).as_posix(),
                   method="Gross plan area at the sill. Combine closed section contours of the reviewed hull components with the built floor. Estimate the contribution of open trim using skin above and below within each individual object. Count overlaps once. For the whole underside, project the adapted game mesh and floor vertically.",
                   scope="Ratios compare horizontal areas. Usable internal floors and enclosed volumes are not established by these models.")
    proof = ROOT/"Docs/Testing/native-lower-hangar-area.json"
    proof.write_text(json.dumps(summary,indent=2)+"\n",encoding="utf-8",newline="\n")
    for name,row in summary["ships"].items():
        print(name,row["section_share_pct"],row["whole_underside_share_pct"],row["section_sensitivity_pct"],row["samples"][-1])


if __name__=="__main__":
    main()
