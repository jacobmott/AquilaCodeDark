"""Register four concept views and reconstruct an editable outer-shell study for each carrier."""
from datetime import datetime, timezone
import json
from pathlib import Path

import cv2
import numpy as np
from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / "Assets/ShipConcepts/turret-design-r333"
WORK = ROOT / ".runtime/carrier-turret-design-r333"
VIEWS = ("top", "side", "front", "rear")
# Point measurements in the unscaled 627-pixel quadrants. Barrel and collar marks
# anchor the new exterior independently of the old turret's silhouette.
MARKS = {
    "delta-tree": dict(body_start=146, collar_x=(145,598), collar_side_top=403, root=154, fairing_end=242),
    "glacier-tongue": dict(body_start=151, collar_x=(174,562), collar_side_top=390, root=201, fairing_end=227),
}


def write(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n")


def bounds(mask):
    ys, xs = np.nonzero(mask)
    return [int(xs.min()), int(ys.min()), int(xs.max()), int(ys.max())]


class Projection:
    def __init__(self, rgb):
        raw = np.uint8(rgb.min(axis=2) < 226)
        contours = cv2.findContours(raw, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)[0]
        mask = np.zeros(raw.shape, np.uint8)
        cv2.drawContours(mask, [max(contours, key=cv2.contourArea)], -1, 1, cv2.FILLED)
        self.mask = mask.astype(bool)
        self.box = bounds(mask)
        self.rgb = rgb
        # Extend the last colored texel past the contour. A slightly different drawn
        # outline in another projection must not paint the white sheet onto the mesh.
        inner = cv2.erode(mask, np.ones((5,5), np.uint8)).astype(bool)
        _, labels = cv2.distanceTransformWithLabels(np.uint8(~inner), cv2.DIST_L2, 5, labelType=cv2.DIST_LABEL_PIXEL)
        lut = np.zeros((labels.max()+1,3), np.uint8)
        lut[labels[inner]] = rgb[inner]
        self.padded = lut[labels]

    def sample(self, x, y):
        return cv2.remap(self.padded, np.float32(x), np.float32(y), cv2.INTER_LINEAR,
                         borderMode=cv2.BORDER_REPLICATE).astype(np.float32)

    def edge(self, bottom=False):
        rows = np.argmax(self.mask[::-1] if bottom else self.mask, axis=0)
        if bottom:
            rows = self.mask.shape[0]-1-rows
        valid = np.flatnonzero(np.any(self.mask, axis=0))
        return cv2.GaussianBlur(np.interp(np.arange(self.mask.shape[1]), valid, rows[valid])[None,:],
                                (0,0), 1.6).ravel()


def eased(v):
    t = np.clip(v,0,1)
    return t*t*(3-2*t)


class Shell:
    def __init__(self, slug, views):
        self.slug, self.views, self.marks = slug, views, MARKS[slug]
        top, side, front, _ = (views[k] for k in VIEWS)
        self.tip, top_y, self.tail, bottom_y = top.box
        col = np.flatnonzero(top.mask[:,self.tip+16])
        groups = np.split(col, np.where(np.diff(col)>1)[0]+1)
        assert len(groups)==2 and all(len(g)>7 for g in groups)
        a,b = (float((g[0]+g[-1])/2) for g in groups)
        self.cy = (a+b)/2
        self.halfwidth = (bottom_y-top_y)/2
        self.scale = min(.53/(2*self.halfwidth), .88/(self.tail-self.tip))
        self.spacing = (b-a)*self.scale
        self.barrel_radius = np.mean([g[-1]-g[0]+1 for g in groups])*self.scale/2
        self.pivot_x = np.mean(self.marks["collar_x"])
        self.side_scale = (self.tail-self.tip)/(side.box[2]-side.box[0])
        self.zscale = self.scale*self.side_scale
        self.base_y = side.box[3]
        barrel = np.flatnonzero(side.mask[:,side.box[0]+16])
        self.hinge = (self.base_y-(barrel[0]+barrel[-1])/2)*self.zscale
        self.collar_h = (self.base_y-self.marks["collar_side_top"])*self.zscale
        self.upper = side.edge()
        self.lower = side.edge(bottom=True)
        self.span = (top.edge(bottom=True)-top.edge())*.5
        self.max_z = (self.base_y-side.box[1])*self.zscale
        self.pockets = None
        if slug == "delta-tree":
            mask = np.uint8(top.rgb.mean(axis=2) < 99)
            _, labels = cv2.connectedComponents(mask)
            wells = np.uint8(np.isin(labels, [labels[215,320], labels[449,320]]))
            wells = cv2.morphologyEx(wells, cv2.MORPH_CLOSE, np.ones((7,7), np.uint8))
            contour_mask = np.zeros_like(wells)
            outlines = cv2.findContours(wells, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)[0]
            cv2.drawContours(contour_mask, outlines, -1, 1, cv2.FILLED)
            inner = cv2.distanceTransform(contour_mask, cv2.DIST_L2, 5)
            outer = cv2.distanceTransform(1-contour_mask, cv2.DIST_L2, 5)
            self.pockets = cv2.GaussianBlur(inner-outer, (0,0), 2.5)
        self.blue = None
        if slug=="glacier-tongue":
            rgb = side.rgb.astype(float)
            blue = (rgb[:,:,2]-rgb[:,:,0]>12) & (rgb[:,:,0]<175) & side.mask
            valid = np.flatnonzero(blue.sum(axis=0)>7)
            edge = np.argmax(blue,axis=0)
            self.blue = cv2.GaussianBlur(np.interp(np.arange(blue.shape[1]),valid,edge[valid])[None,:],
                                         (0,0),2).ravel()

    def coordinates(self, u, theta):
        side = self.views["side"]
        px = self.marks["body_start"]+(self.tail-self.marks["body_start"])*u
        sx = side.box[0]+(px-self.tip)/self.side_scale
        ix = np.arange(len(self.span))
        topz = (self.base_y-np.interp(sx,ix,self.upper))*self.zscale
        bottomz = np.maximum(self.collar_h*.94,(self.base_y-np.interp(sx,ix,self.lower))*self.zscale)
        topz = np.maximum(topz,bottomz+.007)
        is_delta = self.blue is None
        width = np.interp(px,ix,self.span)*self.scale*(.947 if is_delta else .989)
        # Round both end caps. The two mouth fairings are separate solids.
        taper = np.sqrt(np.clip(u/(.035 if is_delta else .075),0,1)*np.clip((1-u)/.012,0,1))
        width *= taper
        c, s = np.cos(theta), np.sin(theta)
        radial = lambda n,p: np.sign(n)*np.abs(n)**(2/p)
        y = width * radial(c,2.45 if is_delta else 2.9)
        zmid = (topz+bottomz)/2
        z = zmid + radial(s,2.25 if is_delta else 2.6)*(topz-bottomz)*taper/2
        # Recess the two dark Delta fields seen overhead. Glacier's overhang follows
        # the photographed silver/indigo boundary along its flank.
        top_yy = self.cy-y/self.scale
        if is_delta:
            pocket = cv2.remap(self.pockets, px.astype(np.float32), top_yy.astype(np.float32), cv2.INTER_LINEAR)
            z -= .0055*eased((pocket+8)/20)*eased((s+.03)/.36)*taper
        else:
            seam = (self.base_y-np.interp(sx,ix,self.blue))*self.zscale
            lip = np.exp(-((z-seam-.006)/.008)**2)-.48*np.exp(-((z-seam+.006)/.007)**2)
            y += np.sign(c)*.008*lip*np.abs(c)**2*taper
        return np.stack([(self.pivot_x-px)*self.scale,y,z],axis=-1)

    def surface(self, nx, nt):
        u, angle = np.meshgrid(np.linspace(0,1,nx), np.linspace(0,2*np.pi,nt))
        return self.coordinates(u,angle)

    def texture(self):
        points = self.surface(1024,768)
        x,y,z = points.transpose(2,0,1)
        # Under studio lighting use clean pigment regions traced from the drawings.
        # Copying four independently lit renders embeds highlights and duplicate barrel mouths in the finish.
        px = self.pivot_x-x/self.scale
        yy = self.cy-y/self.scale
        theta = np.linspace(0,2*np.pi,len(points))[:,None]
        sky = np.sin(theta)*np.ones_like(x)
        def mix(a,b,weight):
            return np.asarray(a)*(1-weight[:,:,None])+np.asarray(b)*weight[:,:,None]
        if self.pockets is not None:
            distance = cv2.remap(self.pockets,px.astype(np.float32),yy.astype(np.float32),cv2.INTER_LINEAR)
            visible = eased((sky+.05)/.20)
            rgb = mix([211,202,187],[154,120,78],eased((distance+8)/2)*visible)
            rgb = mix(rgb,[56,55,60],eased((distance+.5)/2)*visible)
            # Retain the fine engraved seams from the plan without the drawing's lighting.
            top = self.views["top"]
            value = cv2.cvtColor(top.rgb,cv2.COLOR_RGB2GRAY).astype(np.float32)
            detail = np.clip(value-cv2.GaussianBlur(value,(0,0),3.5),-18,12)
            line = cv2.remap(detail,px.astype(np.float32),yy.astype(np.float32),cv2.INTER_LINEAR)
            rgb += line[:,:,None]*(.76*eased((sky-.23)/.32)*eased((px-240)/32))[:,:,None]
        else:
            side = self.views["side"]
            sx = side.box[0]+(px-self.tip)/self.side_scale
            seam = (self.base_y-np.interp(sx,np.arange(len(self.blue)),self.blue))*self.zscale
            rgb = mix([43,56,83],[199,203,211],eased((z-seam+.001)/.003))
            rgb = mix(rgb,[46,49,59],np.exp(-((z-seam)/.0018)**2)*.65)
            top = self.views["top"]
            value = cv2.cvtColor(top.rgb,cv2.COLOR_RGB2GRAY).astype(np.float32)
            detail = np.clip(value-cv2.GaussianBlur(value,(0,0),4),-27,12)
            line = cv2.remap(detail,px.astype(np.float32),yy.astype(np.float32),cv2.INTER_LINEAR)
            rgb += line[:,:,None]*(eased((sky-.30)/.35)*eased((px-223)/24))[:,:,None]
            rgb_side = side.rgb.astype(float)
            warm = np.uint8((rgb_side[:,:,0]>193)&(rgb_side[:,:,0]-rgb_side[:,:,2]>23)&side.mask)
            lamps = cv2.remap(warm.astype(np.float32),sx.astype(np.float32),
                              (self.base_y-z/self.zscale).astype(np.float32),cv2.INTER_LINEAR)
            rgb = mix(rgb,[245,204,138],lamps*eased((seam-z)/.012))
        rgb[:,0] = rgb[:,1]
        rgb[:,-1] = rgb[:,-2]
        return Image.fromarray(np.uint8(np.clip(rgb[::-1],0,255)))


def prepare(slug):
    folder = ASSETS/slug
    with Image.open(folder/"orthographic.png") as image:
        sheet = np.asarray(image.convert("RGB"))
    h,w = sheet.shape[:2]
    assert w==h==1254
    views = {}
    for i,name in enumerate(VIEWS):
        y,x = divmod(i,2)
        rgb = sheet[y*(h//2):(y+1)*(h//2),x*(w//2):(x+1)*(w//2)]
        views[name] = Projection(rgb)
        Image.fromarray(rgb).save(folder/(name+".png"))
    fit = Shell(slug,views)
    study = WORK/slug
    study.mkdir(parents=True,exist_ok=True)
    np.save(study/"surface.npy",fit.surface(153,129))
    fit.texture().save(folder/"shell-color.png")
    marks=fit.marks
    seat = dict(scale_per_plan_pixel=fit.scale,pivot_plan_x=fit.pivot_x,muzzle_y_separation=fit.spacing,
                barrel_radius=fit.barrel_radius,hinge_z=fit.hinge,collar_height=fit.collar_h,
                collar_rx=np.ptp(marks["collar_x"])*fit.scale/2,
                collar_ry=fit.halfwidth*fit.scale*(.997 if slug=="delta-tree" else .93),
                muzzle_x=(fit.pivot_x-fit.tip)*fit.scale,root_x=(fit.pivot_x-marks["root"])*fit.scale,
                fairing_end_x=(fit.pivot_x-marks["fairing_end"])*fit.scale,
                raw_view_bounds={k:v.box for k,v in views.items()},
                side_pixels_to_plan=fit.side_scale,front_pixels_to_plan=2*fit.halfwidth/(views['front'].box[2]-views['front'].box[0]),
                sheet_marks=marks)
    write(study/"fit.json",seat)
    write(folder/"projection.ledger-record.json",dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",
          jobs=[dict(id="r333-"+slug+"-aligned-projections",provider="local",model="OpenCV and Pillow",
          prompt=None,created_at=datetime.now(timezone.utc).isoformat(),status="succeeded",
          inputs=[dict(path="orthographic.png",role="Four generated elevations")],
          outputs=[v+".png" for v in VIEWS]+["shell-color.png"],
          note="Lossless quadrant crops and a clean pigment atlas traced from the registered views.")]))
    print(slug,"new muzzle spacing",round(fit.spacing,4),"front scale",round(seat["front_pixels_to_plan"],3))


if __name__ == "__main__":
    for ship in MARKS:
        prepare(ship)
