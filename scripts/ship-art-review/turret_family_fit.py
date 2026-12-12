"""Register the six single-barrel and energy studies to the existing carrier fittings."""
from io import BytesIO
import json

import cv2
import numpy as np
from PIL import Image

from carrier_rig_geometry import read_array, unpack
from turret_concept_fit import ASSETS, WORK, eased


# The ordinary mounts provide the available half-length and vertical clearance.
FAMILIES = {
    "kinetic-cannon": ("KineticCannon", "KineticBarrel", .5405, .215),
    "plasma-caster": ("PlasmaCaster", "PlasmaSlide", .4194, .19),
    "pulse-repeater": ("PulseRepeater", "PulseSlide", .37, .231),
}

def pulse_ports(x,y,z,triangles,samples,ship):
    # Rasterize the visible face. A vertex median is biased toward edges with dense triangles.
    resolution=450
    sy=(resolution-1)/np.ptp(y)
    sz=(resolution-1)/np.ptp(z)
    v=np.stack([(y-y.min())*sy,(z.max()-z)*sz],axis=1).round().astype("int32")
    face=np.zeros((resolution,resolution,3),dtype="uint8")
    depth=np.full((resolution,resolution),np.nan,dtype="float32")
    forward=x[triangles].mean(1)
    hues=samples[triangles].mean(1).astype(int).tolist()
    pixels=v[triangles]
    for index in np.argsort(forward):
        cv2.fillConvexPoly(face,pixels[index],hues[index])
        cv2.fillConvexPoly(depth,pixels[index],float(forward[index]))
    yy,xx=np.indices(depth.shape)
    r,g,b=face.astype(float).transpose(2,0,1)
    luma=.299*r+.587*g+.114*b
    centers=[]
    for center in (.21,.5,.79):
        window=(np.abs(xx/resolution-center)<.114)&(yy/resolution>.36)&(yy/resolution<.78)&np.isfinite(depth)
        glass=(np.minimum(g,b)-r>22) if ship=="glacier-tongue" else luma<np.percentile(luma[window],53)
        mask=(window&glass).astype("uint8")
        mask=cv2.morphologyEx(mask,cv2.MORPH_CLOSE,np.ones((11,7),np.uint8))
        outlines=cv2.findContours(mask,cv2.RETR_EXTERNAL,cv2.CHAIN_APPROX_SIMPLE)[0]
        if not outlines: raise ValueError(f"No visible pulse port at {center} on {ship}")
        px,pz,w,h=cv2.boundingRect(max(outlines,key=cv2.contourArea))
        cx,cz=px+(w-1)*.5,pz+(h-1)*.5
        depth_patch=depth[max(0,round(cz)-5):round(cz)+6,max(0,round(cx)-5):round(cx)+6]
        centers.append((float(np.nanmedian(depth_patch)),float(cx/sy+y.min()),float(z.max()-cz/sz)))
    return centers


def prepare(ship, family):
    folder = ASSETS / ship / family / "studio"
    scratch = WORK / ship / family
    scratch.mkdir(parents=True, exist_ok=True)
    doc, buf = unpack(folder / "review.glb")
    prim = doc["meshes"][0]["primitives"][0]
    vertices = read_array(doc, buf, prim["attributes"]["POSITION"]).astype(float)
    uv = read_array(doc, buf, prim["attributes"]["TEXCOORD_0"])
    mat = doc["materials"][prim.get("material", 0)]["pbrMetallicRoughness"]
    texture = doc["textures"][mat["baseColorTexture"]["index"]]
    view = doc["bufferViews"][doc["images"][texture["source"]]["bufferView"]]
    start = view.get("byteOffset", 0)
    img = np.asarray(Image.open(BytesIO(buf[start:start+view["byteLength"]])).convert("RGB"))
    h, w = img.shape[:2]
    samples = img[(uv[:, 1]*h).astype(int).clip(0,h-1), (uv[:, 0]*w).astype(int).clip(0,w-1)].astype(float)
    # The three elevation models point +Z. A single-image study can face an arbitrary direction.
    depths = vertices[:, [0, 2]]
    if family == "plasma-caster":
        # The violet lens faces forward. Find its center relative to the upright symmetry axis.
        axis = np.linalg.eigh(np.cov(depths.T))[1][:, -1]
        centered = depths - (depths.max(0)+depths.min(0))*.5
        violet = (samples[:,2]-samples[:,1] > 11) & (samples[:,0]-samples[:,1] > 5)
        if violet.sum() < 40:
            raise ValueError(f"Cannot locate {ship} plasma lens")
        axis *= np.sign(np.median(centered[violet] @ axis))
        # The raw lens can sit behind long prongs. The open end is the end with a gap.
        forward = centered @ axis
        lateral = centered @ np.array([axis[1], -axis[0]])
        near_midline = np.abs(lateral) < .10*np.ptp(lateral)
        gaps = []
        for sign in (1, -1):
            tip = forward*sign
            subset = vertices[near_midline & (tip > np.max(tip)-.17*np.ptp(tip)), 1]
            counts = np.histogram(subset, bins=24, range=(vertices[:,1].min(), vertices[:,1].max()))[0]
            gaps.append(np.count_nonzero(counts[7:17] < 3))
        if gaps[1] > gaps[0]: axis = -axis
        # The forward axis follows the middle of the opening, perpendicular to the section through its lens.
    else:
        axis = np.array([0., 1.])
    # positive game Y uses Unreal's reflection of Blender Y.
    lateral_axis = np.array([axis[1], -axis[0]])
    x, y, z = depths @ axis, depths @ lateral_axis, vertices[:, 1]
    bottom, top = z.min(), z.max()
    height = top-bottom
    base = z < bottom+height*.065
    px = (x[base].min()+x[base].max())*.5
    py = (y[base].min()+y[base].max())*.5
    half = np.ptp(y)*.5
    name, moving, reach, depth = FAMILIES[family]
    if family == "kinetic-cannon":
        barrel = x > x.max()-np.ptp(x)*.08
        hinge_z = (z[barrel].max()+z[barrel].min())*.5
        centers = [(x.max(), (y[barrel].max()+y[barrel].min())*.5, hinge_z)]
        cut_x = x.min()+.79*np.ptp(x)
    elif family == "plasma-caster":
        lens = violet & (abs(y-py)<half*.52) & (z>bottom+.21*height) & (z<bottom+.83*height)
        chosen = np.stack([x[lens], y[lens], z[lens]], axis=1)
        if len(chosen) < 12: raise ValueError(f"No lens points on {ship}")
        hinge_z = float(np.median(chosen[:, 2]))
        cx = np.percentile(chosen[:,0], 95)
        centers = [(cx, float(np.median(chosen[:,1])), hinge_z)]
        cut_x = min(cx - .04*np.ptp(x), x.min()+.55*np.ptp(x))
    else:
        triangles=read_array(doc,buf,prim["indices"]).reshape(-1,3)
        centers=pulse_ports(x,y,z,triangles,samples,ship)
        hinge_z = centers[1][2]
        cut_x = x.min()+.59*np.ptp(x)
    scale = min(reach/max(x.max()-px, px-x.min()), .419/max(half,1e-6),
                depth/max(top-hinge_z, hinge_z-bottom))
    # Seat the base near the deck within the original stow envelope.
    shift_z = -hinge_z*scale
    tr = np.array([[axis[0], -axis[1], 0, -px],
                   [lateral_axis[0], -lateral_axis[1], 0, -py],
                   [0,0,1,-hinge_z],[0,0,0,1]])
    tr[:3] *= scale
    base_fraction = {"kinetic-cannon":.155, "plasma-caster":.135, "pulse-repeater":.135}[family]
    tips = [dict(x=float((tx-px)*scale), lateral=float(-(ty-py)*scale), height=float(tz*scale+shift_z))
            for tx,ty,tz in centers]
    seat = dict(game_family=name, moving=moving, matrix=tr.tolist(),
                collar_z=float((bottom+height*base_fraction)*scale+shift_z), split_x=float((cut_x-px)*scale),
                muzzles=tips, reference_triangles=int(doc["accessors"][prim["indices"]]["count"]//3))
    (scratch / "studio-seat.json").write_text(json.dumps(seat,indent=2)+"\n",encoding="utf8")
    # Leave grooves and paint boundaries intact. Remove baked speckle before lighting this model in the game.
    clean = cv2.bilateralFilter(cv2.medianBlur(img,3),9,34,6).astype(float)
    red, green, blue = clean.transpose(2,0,1)
    luminance = .299*red+.587*green+.114*blue
    if ship=="delta-tree":
        bright, dark = [219,209,195], [62,60,62]
        accent = eased((red-blue-15)/29)*eased((145-luminance)/54)
    else:
        bright, dark = [202,208,220], [42,54,76]
        accent = eased((blue-red-17)/35)*eased((141-luminance)/45)
    paint = eased((luminance-75)/83)[:,:,None]
    coat = (1-paint)*np.array(dark) + paint*np.array(bright)
    clean_accent = np.array([151,116,77] if ship=="delta-tree" else [53,68,101])
    coat = coat*(1-accent[:,:,None]) + clean_accent*accent[:,:,None]
    glass = np.maximum.reduce([eased((blue-green-12)/24)*eased((red-green-5)/16),
                               eased((np.minimum(green,blue)-red-24)/30),
                               eased((red-blue-45)/40)*eased((luminance-125)/42)])
    rgb = coat*.85+clean*.15
    rgb = np.clip(rgb*(1-glass[:,:,None])+clean*glass[:,:,None],0,255).astype("uint8")
    Image.fromarray(rgb).save(folder / "clean-color.png")
    print(ship,family, np.round(axis,2), tips, flush=True)


if __name__ == "__main__":
    for ship in ("delta-tree","glacier-tongue"):
        for family in FAMILIES:
            if (ASSETS/ship/family/"studio/review.glb").is_file():
                prepare(ship, family)
