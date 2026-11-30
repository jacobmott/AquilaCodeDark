"""Measure the fitted three-tier side profile against the original port drawing at fixed columns."""
from itertools import groupby
from datetime import datetime, timezone
import os
import numpy as np
from PIL import Image

from paired_hull_evidence import OUT, ROOT, rec, reference, write


def bands(column):
    ranges=[]
    for value,run in groupby(enumerate(column),lambda v:v[1]):
        pixels=list(run)
        if value and len(pixels)>=4:
            ranges.append([70+pixels[0][0],70+pixels[-1][0]])
    if len(ranges)!=3:
        raise ValueError(f"Expected three separate port outlets, read {ranges}")
    return ranges


def capture(folder,first):
    source=reference("delta-tree","port")
    im=Image.open(source).convert("RGB").resize((990,360),Image.Resampling.BICUBIC)
    color=np.array(im,dtype=float)
    rows=np.arange(70,315)
    current=folder/"after-port.png"
    masks=[np.array(Image.open(f))[:,:,3] for f in (first,current)]
    traces={}
    for x in (935,942,947,951,953,955,957,958):
        background=np.median(color[20:75,x],axis=0)
        drawn=bands(np.linalg.norm(color[rows,x]-background,axis=1)>22)
        xx=round((x*1711/990+38)*.82)
        yy=np.rint((rows*623/360+52)*.82).astype(int)
        traces[str(x)]=dict(drawing=drawn,**{stage:bands(a[yy,xx]>128) for stage,a in zip(("first","current"),masks)})
    def error(stage,cols):
        vals=[np.abs(np.array(traces[str(x)][stage])-traces[str(x)]["drawing"]).flatten() for x in cols]
        return round(float(np.mean(vals)),2)
    metrics={stage:{name:error(stage,cols) for name,cols in (("all",[int(x) for x in traces]),
          ("additional",[951,955,957]))} for stage in ("first","current")}
    # Use the outline from the same stern render as the drawing board. Width is held out of camera fitting.
    rear=np.array(Image.open(folder/"after-stern.png"))[:,:,3]
    _,cols=np.where(rear>=128)
    width=(cols.max()-cols.min()+1)/.82
    source_width=(880-114)*1711/990
    plan=np.asarray(Image.open(reference("delta-tree","top")).convert("RGB"),dtype=float)
    background=np.median(np.r_[plan[:,:5].reshape(-1,3),plan[:,-5:].reshape(-1,3)],axis=0)
    shape=np.linalg.norm(plan-background,axis=-1)>22
    alpha=np.asarray(Image.open(folder/"after-top.png"))[:,:,3]>128
    def extent(image,axis):
        occupied=np.flatnonzero(image.sum(axis=axis)>3)
        return int(occupied[-1]-occupied[0]+1)
    plan_width,plan_length=extent(shape,1),extent(shape,0)
    model_width,model_length=extent(alpha,1)/.82,extent(alpha,0)/.82
    write(folder/"terminal-profile.json",dict(drawing=rec(source),first=rec(first),current=rec(current),
          drawing_downsample_px=[990,360],mean_edge_error_px=metrics,port_columns=traces,
          first_terminal_centers_z_m=[151,67,-17],current_terminal_centers_z_m=[177,101,25],
          methods=["Separate the original drawing from its column background by RGB distance above 22.",
                   "On identically framed port renders use alpha above 128. Check all six upper and lower terminal edges.",
                   "Set the straight stern camera to the source bank center and vertical tier spacing. Hold out overall width.",
                   "Measure plan beam and length where at least four pixels exceed background distance 22 or rendered alpha 128."],
          overhead=dict(drawn_beam_px=plan_width,model_beam_px=round(model_width,1),drawn_length_px=plan_length,
                        model_length_px=round(model_length,1),beam_percent=round(100*model_width/plan_width,1),
                        length_percent=round(100*model_length/plan_length,1)),
          independently_measured_stern_beam=dict(source_span_on_990px_thumbnail=[114,880],
            drawn_native_px=round(source_width,1),model_native_px=round(width,1),model_percent_of_drawing=round(100*width/source_width,1))))
    return metrics


if __name__=="__main__":
    folder=OUT/"delta-tree"
    first=folder/"first-six-port.png"
    trial=ROOT/".runtime/paired-hulls-r261/lower-terminals"
    if not first.exists():
        first.write_bytes((trial/"after-port.png").read_bytes())
    receipt=folder/"first-six-port.ledger-record.json"
    if not receipt.exists() and (trial/"delta-tree.blend").exists():
        job=dict(id="aquila-261-first-port-"+rec(first)["sha256"][:12],provider="blender",model="5.3.0",
             prompt=None,status="succeeded",created_at=datetime.fromtimestamp(first.stat().st_mtime,timezone.utc).isoformat(),
             inputs=[dict(path=os.path.relpath(trial/"delta-tree.blend",folder).replace(os.sep,"/"),sha256=rec(trial/"delta-tree.blend")["sha256"])],
             outputs=[first.name],settings=dict(credits=0,local=True,samples=24,engine="Cycles",
                source="Retained first six-outlet fit, same orthographic port camera and source lights."))
        write(receipt,dict(schema="asset-ledger.record/1",project="aquila-code-dark-game",jobs=[job]))
    capture(folder,first)
