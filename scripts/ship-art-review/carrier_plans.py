"""Draw the actual lower decks against horizontal and transverse sections of the reviewed hulls."""
import json
from hashlib import file_digest
import re

import numpy as np
from PIL import Image, ImageDraw

from carrier_sections import CORES, OUT, ROOT, PORT, entry_sections, floor_area, intersections, shell_clearance, source_pair, stations
from hangar_footprint import measure, plane_segments, section_mask
from hull_surface_orbit import font

INK="#edf4f6"
MUTED="#b4c8d0"
BG="#111c24"
HULL="#557487"
FLOOR="#ffbb65"
SHIP_NAMES={"Delta":"Delta Tree","Glacier":"Glacier Tongue"}


def evidence(path):
    with path.open("rb") as src:
        return dict(path=path.relative_to(ROOT).as_posix(),bytes=path.stat().st_size,
                    sha256=file_digest(src,"sha256").hexdigest())


def plan_mask(x,d,rows):
    entry=np.zeros(np.broadcast_shapes(x.shape,d.shape),bool)
    for radius,start,end,_ in entry_sections():
        entry|=(abs(x)<radius)&(d>=start)&(d<end)
    room=(x>=rows[0,0])&(x<=rows[-1,0])&(d>=np.interp(x,rows[:,0],rows[:,1]))&(d<np.interp(x,rows[:,0],rows[:,2]))
    return entry|room


def hull_section(draw,canvas,original,ship,rows,where,position,width,caption):
    verts=(original.xyz.astype(np.float64)-PORT[ship])*[-1,-1,1]
    faces=verts[original.tri][:,:,[1,2,0]]
    choose=(faces[:,:,2].min(1)<where)&(faces[:,:,2].max(1)>where)
    # Each contour is an actual mesh / plane intersection. Winding fills closed loops by object.
    pieces=[plane_segments(faces[choose&(original.ids==i)],where) for i in np.unique(original.ids[choose])]
    lines=np.concatenate(pieces)
    x0,y0=position
    draw.text((x0,y0),caption,font=font(25),fill=INK)
    left,right=lines[:,:,0].min()-12.,lines[:,:,0].max()+12.
    bottom,top=lines[:,:,1].min()-9.,lines[:,:,1].max()+7.
    scale=min(width/(right-left),220./(top-bottom))
    w,h=round((right-left)*scale),round((top-bottom)*scale)
    base_x=x0+(width-w)//2
    base_y=y0+55+(220-h)//2
    origin=np.array([left+.45/scale,bottom+.33/scale])
    filled=np.zeros((h,w),bool)
    for part in pieces:
        filled|=section_mask(part,origin,1/scale,h,w)
    base=np.full((h,w,3),(17,28,36),np.uint8)
    base[filled]=(59,80,94)
    canvas.paste(Image.fromarray(base[::-1]),(base_x,base_y))
    def pix(point):
        return (base_x+(point[0]-left)*scale,base_y+h-(point[1]-bottom)*scale)
    for segment in lines:
        draw.line([pix(p) for p in segment], fill="#698493",width=1)
    outside,inside,outer_roof,inner_roof=[np.interp(where,rows[:,0],rows[:,i]) for i in (1,2,3,4)]
    i=np.searchsorted(rows[:,0],where)
    a,b=rows[i-1],rows[i]
    t=(where-a[0])/(b[0]-a[0])
    diagonal=(a[1]*(1-t)+b[2]*t,a[3]*(1-t)+b[4]*t)
    room=[(outside,0),(inside,0),(inside,inner_roof),diagonal,(outside,outer_roof)]
    for radius,start,end,height in reversed(entry_sections()):
        if abs(where)<radius:
            room.extend([(end,height),(start,height)])
    if abs(where)<42:
        room.append((0,0))
    draw.polygon([pix(p) for p in room],fill=FLOOR)
    draw.line([pix((0 if abs(where)<42 else outside,0)),pix((inside,0))],fill="#fff0c9",width=2)
    return dict(x_from_port_m=where,outboard_depth_m=outside,inboard_depth_m=inside,
                outer_roof_m=outer_roof,inner_roof_m=inner_roof)


def make_plan(ship):
    source,cut=source_pair(ship)
    rows=stations(ship)
    step=.5
    previous=json.loads((ROOT/"Docs/Testing/native-lower-hangar-area.json").read_bytes())
    _,masks=measure(source,cut,PORT[ship],previous["sections_width_start_end_m"],step)
    artx=-650.+step*.47+np.arange(masks[0].shape[1])*step
    arty=-275.+step*.39+np.arange(masks[0].shape[0])*step
    x=PORT[ship][0]-artx[None,:]
    depth=PORT[ship][1]-arty[:,None]
    deck=plan_mask(x,depth,rows)
    hull=masks[1]|deck
    outline=masks[0]|deck
    area=floor_area(rows)
    hull_area=float(hull.sum())*step**2
    whole_area=float(outline.sum())*step**2
    pct=100*area/hull_area
    whole=100*area/whole_area
    # A floor-height check alone would miss a roof cutting through a recessed side bay.
    crossings={str(margin):int(intersections(cut,ship,margin).sum()) for margin in (0.,.20)}
    if any(crossings.values()) or pct<20. or whole<20.:
        raise ValueError(f"{ship} fit or floor target failed: {crossings}, {pct}, {whole}")
    if abs(float(deck.sum())*step**2-area)>area*.001:
        raise ValueError(f"{ship} floor polygon and sampled mask disagree.")
    rgb=np.full((*deck.shape,3),(17,28,36),np.uint8)
    rgb[outline]=(52,70,83);rgb[hull]=(85,116,135);rgb[deck]=(255,187,101)
    canvas=Image.new("RGB",(1580,920),BG)
    draw=ImageDraw.Draw(canvas)
    draw.text((48,26),SHIP_NAMES[ship],font=font(46),fill=INK)
    draw.text((50,95),"Lower hangar   /   Plan and hull sections",font=font(24),fill=MUTED)
    draw.line((46,145,1530,145),fill="#344854",width=2)
    plan=Image.fromarray(rgb[::-1,::-1]).resize((1000,423),Image.Resampling.LANCZOS)
    canvas.paste(plan,(44,164))
    def chart(px,dd):
        return (44+(650.-PORT[ship][0]+px)*1000/1300,164+(275.-PORT[ship][1]+dd)*423/550)
    code=(ROOT/"native/Aquila/Source/Aquila/AquilaCarrierHangar.cpp").read_text(encoding="utf-8")
    parked=re.search(ship+r"Berths\[\]=\{(.*?)\};", code, re.S)[1]
    berths=[]
    for at,scale,name in re.findall(r'\{(-?[\d.]+),([\d.]+),TEXT\("([^"]+)"\)\}',parked):
        at,scale=float(at),float(scale)
        inner=np.interp([at-34*scale,at+34*scale],rows[:,0],rows[:,2]).min()
        ctr=inner-46*scale-4.
        glyph=[(0,-34),(8,-21),(9,-8),(32,2),(32,10),(10,9),(7,24),(0,34),(-7,24),(-10,9),(-32,10),(-32,2),(-9,-8),(-8,-21)]
        draw.polygon([chart(at+u*scale,ctr+v*scale) for u,v in glyph],fill="#62492e")
        berths.append(dict(label=name,x_m=at,depth_m=ctr,scale=scale))
    for d in range(6,129,9):
        draw.line((chart(0,d),chart(0,d+4)),fill="#fff2d7",width=2)
    sample_x=-265 if ship=="Delta" else -260
    for at,tag in ((sample_x,"A"),(-.37,"B")):
        px,_=chart(at,0)
        occupied=np.flatnonzero(outline[:,abs(artx-(PORT[ship][0]-at)).argmin()])
        top=164+423*(1-(occupied[-1]+1)/len(arty))
        base=164+423*(1-occupied[0]/len(arty))
        for y in range(round(top-4),round(base+5),9):
            draw.line((px,y,px,y+4),fill="#e1eef0",width=2)
        draw.text((px,top-7),tag,anchor="ms",font=font(19),fill=INK)
    draw.text((1080,188),f"{pct:.1f}%",font=font(55),fill=FLOOR)
    draw.text((1083,258),"of hull area at floor height",font=font(21),fill=INK)
    draw.text((1083,312),f"{area:,.1f} m²  •  hangar floor",font=font(22),fill=INK)
    draw.text((1083,355),f"{whole:.1f}% of the whole underside",font=font(21),fill=MUTED)
    for i,(color,label) in enumerate(((FLOOR,"Hangar and entrance"),("#62492e","Parked craft (symbols)"),(HULL,"Hull at floor height"),("#344653","Full outline from below"))):
        draw.rectangle((1084,426+i*35,1103,439+i*35),fill=color)
        draw.text((1116,418+i*35),label,font=font(19),fill=MUTED)
    draw.text((50,559),"Bow",font=font(18),fill=MUTED)
    draw.text((1040,559),"Stern",anchor="ra",font=font(18),fill=MUTED)
    draw.line((46,602,1530,602),fill="#344854",width=2)
    a=hull_section(draw,canvas,source,ship,rows,sample_x,(47,623),721,"A    Through the forward storage wing")
    b=hull_section(draw,canvas,source,ship,rows,-.37,(806,623),725,"B    Through the side entrance")
    target=OUT/(ship.lower()+"-carrier-sections.png")
    canvas.save(target)
    return dict(name=SHIP_NAMES[ship],hangar_m2=area,hull_at_floor_m2=hull_area,section_share_pct=pct,
                whole_underside_m2=whole_area,whole_underside_share_pct=whole,sampled_deck_m2=float(deck.sum())*step**2,
                added_outside_previous_floor_envelope_m2=float((deck&~masks[1]).sum())*step**2,
                main_hall_length_m=rows[-1,0]-rows[0,0],main_hall_roof_range_m=[rows[:,3:].min(),rows[:,3:].max()],
                hall_skin_triangle_intersections_by_clearance_m=crossings,
                main_hall_outer_envelope=shell_clearance(source,ship),previous_floor_m2=previous["hangar_floor_m2"],
                stored_berths=berths,cut_sections=[a,b],figure=evidence(target))


if __name__=="__main__":
    OUT.mkdir(exist_ok=True,parents=True)
    results={ship:make_plan(ship) for ship in CORES}
    print({key:(s["hangar_m2"],s["section_share_pct"],s["whole_underside_share_pct"]) for key,s in results.items()})
    (OUT/"sections.json").write_text(json.dumps(results,indent=2)+"\n",encoding="utf-8")
