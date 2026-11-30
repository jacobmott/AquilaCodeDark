"""Build new independent files from verified local parents. Never open a parent for writing."""
from hashlib import sha256
from pathlib import Path
import sys
import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from paired_hull_review import OUT, arch, delta, model, parent, receipt, render


def build(ship, export):
    source = parent(ship)
    arch.load(source)
    bpy.context.preferences.filepaths.save_version=0
    if ship == "delta-tree":
        import delta_foredeck_and_exhausts as design
    else:
        import glacier_swept_galleries as design
    design.build()
    bpy.context.view_layer.update()
    native,exchange=(model(ship,key) for key in ("native","exchange"))
    folder = native.parent
    folder.mkdir(parents=True,exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(native),compress=True,relative_remap=True)
    if not export:
        render(ship,"after",["painting","top","quarter"],preview=True)
        return
    # The sources contain repeated references to the exact same packed texture.
    seen={}
    for image in sorted(bpy.data.images,key=lambda i:i.name):
        if image.source!="FILE" or not image.packed_file:
            continue
        k=(sha256(image.packed_file.data).digest(),image.colorspace_settings.name,image.alpha_mode,tuple(image.size))
        if k in seen:
            image.user_remap(seen[k])
        else:
            seen[k]=image
    (delta.fit.export_ship if ship=="delta-tree" else arch.export)(exchange)
    receipt(folder,"models","blender",bpy.app.version_string,
            [source,Path(design.__file__),Path(__file__),Path(__file__).with_name("paired_hull_mesh.py"),
             OUT/"finishes/finishes.ledger-record.json"],[native,exchange],units="m",packed=True)


if __name__=="__main__":
    ship,stage=sys.argv[sys.argv.index("--")+1:]
    build(ship,stage=="final")
