"""Make local starboard armor maps from the approved drawings with separate physical surface response."""
from pathlib import Path

import cv2
import numpy as np
from PIL import Image

from hull_surface_orbit import OUT, SHIPS, receipt
from paired_hull_evidence import reference, write


# Coordinates on the 900-pixel review of the 1703-pixel-wide starboard original.
# Top and bottom track the solid painted side, inside background and below the instruments.
GLACIER_BOUNDS = [
    (53,128,219),(88,127,220),(145,117,224),(198,112,232),(245,109,242),
    (291,119,249),(350,122,254),(405,119,257),(465,125,256),(514,135,257),
    (558,138,258),(606,136,266),(652,141,265),(695,150,267),(747,155,265),
    (785,173,265),(810,191,267),(837,207,270),(850,216,271),(864,242,274),(878,257,273)]


def to_image(path,data):
    Image.fromarray(np.clip(np.rint(data),0,255).astype("uint8")).save(path)
    return path


def metal_maps(folder, key, rgb, rough, metal, height, strength, wrap=False):
    border=cv2.BORDER_WRAP if wrap else cv2.BORDER_REPLICATE
    padded=cv2.copyMakeBorder(height.astype("float32"),1,1,1,1,border)
    dx=(padded[1:-1,2:]-padded[1:-1,:-2])*.5
    dy=(padded[2:,1:-1]-padded[:-2,1:-1])*.5
    n=np.dstack((-dx*strength,dy*strength,np.ones_like(dx)))
    n/=np.linalg.norm(n,axis=2,keepdims=True)
    return [to_image(folder/(key+"-color.png"),rgb),
            to_image(folder/(key+"-orm.png"),np.dstack((np.full_like(rough,255),rough*255,metal*255))),
            to_image(folder/(key+"-normal.png"),(n+1)*127.5)]


def glacier(folder):
    art=np.asarray(Image.open(reference(SHIPS[1],"starboard")).convert("RGB"))
    x,top,bottom=np.array(GLACIER_BOUNDS).T
    u=np.linspace(x[0],x[-1],1664,dtype="float32")
    t=np.linspace(0,1,320,dtype="float32")[:,None]
    sy=(1-t)*np.interp(u,x,top)+t*np.interp(u,x,bottom)
    scale=art.shape[1]/900
    raw=cv2.remap(art,np.broadcast_to(u*scale,sy.shape).astype("float32"),(sy*scale).astype("float32"),cv2.INTER_LINEAR).astype(float)
    lum=raw@np.array([.2126,.7152,.0722])
    # Retain painted panel seams. Compress the broad directional shading for rotating lights.
    diffuse=raw*.87+np.array([20,23,28])
    large=cv2.GaussianBlur(lum,(0,0),18)
    diffuse-=np.clip(large-96,-62,60)[:,:,None]*.16
    shade=np.clip((lum-50)/120,0,1)
    recess=np.clip((cv2.GaussianBlur(lum,(0,0),2.8)-lum-4)/35,0,1)
    rough=.59-.13*shade+.075*recess
    metal=.39+.12*shade-.10*recess
    # Use local line relief only. Large painted bands do not become physical bumps.
    height=np.clip((lum-cv2.GaussianBlur(lum,(0,0),1.8))/42,-.65,.65)
    return metal_maps(folder,"glacier-starboard",diffuse,rough,metal,height,.26)


def delta(folder):
    # Steel sample lies inside an uninterrupted lower armor panel in the starboard source.
    src=np.asarray(Image.open(reference(SHIPS[0],"starboard")).convert("RGB"))
    ratio=src.shape[1]/900
    x0,y0,x1,y1=np.rint(np.array([547,263,621,274])*ratio).astype(int)
    sample=cv2.cvtColor(src[y0:y1,x0:x1],cv2.COLOR_RGB2GRAY).astype("float32")
    # Opposed copies meet at the boundaries. Grain is separate from the modeled panels.
    sample=np.concatenate([sample,sample[:,::-1]],axis=1)
    sample=np.concatenate([sample,sample[::-1]],axis=0)
    grain=cv2.resize(sample,(384,128),interpolation=cv2.INTER_CUBIC)
    grain=np.tile(np.clip((grain-np.median(grain))/max(np.std(grain),1),-2,2),(4,2))
    yy,xx=np.indices(grain.shape); h,w=grain.shape
    ystep=64
    near=np.minimum(yy%ystep,(-yy)%ystep).astype(float)
    row=yy//ystep
    panel=np.zeros_like(grain); fasteners=np.zeros_like(grain)
    for i in range(h//ystep):
        select=row==i
        offset=(i%2)*48+(i%4)*12
        # Stagger panel ends while retaining a periodic boundary at the repeat.
        phase=(xx-offset)%192
        near[select]=np.minimum(near[select],np.minimum(phase,192-phase)[select])
        panel[select]=(2.4*np.sin((np.floor((xx-offset)/192)%4)*np.pi/2+i*1.73))[select]
        near_pin=(np.minimum(abs(phase-7),abs(phase-185))**2+
                  np.minimum(abs(yy%ystep-7),abs(yy%ystep-57))**2)
        fasteners[select]=np.exp(-near_pin[select]/2.0)
    seam=np.exp(-(near/1.05)**2)
    edge=np.exp(-((near-2.2)/1.0)**2)
    arr=[]
    for key,tint in (("delta-graphite",[73,76,81]),("delta-brushed",[132,128,121])):
        diffuse=np.array(tint)+(grain*3.9+panel-seam*18+edge*4-fasteners*14)[:,:,None]
        rough=.53+seam*.13+grain*.012-panel*.004
        metal=.55-.19*seam+.004*panel
        height=-seam*.9-fasteners*.50+edge*.08
        arr+=metal_maps(folder,key,diffuse,rough,metal,height,.62,wrap=True)
    return arr


if __name__=="__main__":
    folder=OUT/"materials"
    folder.mkdir(parents=True,exist_ok=True)
    for ship,generate in zip(SHIPS,(delta,glacier)):
        outputs=generate(folder)
        receipt(folder,ship,"Pillow and OpenCV","local artwork-derived PBR maps",
                [reference(ship,"starboard"),Path(__file__)],outputs,
                dict(source_view="starboard",channels=["base color","roughness and metallic","tangent normal"]))
    write(folder/"sampling.json",dict(glacier_source_width_display_px=900,glacier_bounds=GLACIER_BOUNDS,
                                      delta_sample_display_px=[547,263,621,274],delta_physical_repeat_m=[128,85.3333]))
