"""Register the fighter drawings for Studio and pack the same four guides into Blender."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2] / "Assets/ShipConcepts/fighter-design-r379"
CANVAS = 768
# Top points toward the top of the sheet. The front elevations show some upper surface.
# Bounds surround every tip, including the thin forward ends of Glacier's side blades.
SHEETS = {
    "delta-tree": (38, [(36, 24, 593, 618), (641, 225, 1236, 417),
                        (23, 806, 603, 1067), (649, 844, 1235, 1012)]),
    "glacier-tongue": (41, [(153, 8, 475, 602), (626, 246, 1239, 394),
                           (52, 795, 581, 1136), (664, 790, 1213, 1051)]),
}


def register(folder, length, boxes):
    from PIL import Image
    target = folder / "studio"
    target.mkdir(exist_ok=True)
    with Image.open(folder / "sheet.png") as source:
        crops = [source.convert("RGB").crop(box) for box in boxes]
    top = crops[0]
    scale = CANVAS * .80 / top.height
    beam = length * top.width / top.height
    views = []
    for name, crop, span in zip(("top", "left", "front", "back"), crops,
                                (top.width, top.height, top.width, top.width)):
        width = round(span * scale)
        height = round(crop.height * width / crop.width)
        canvas = Image.new("RGB", (CANVAS, CANVAS), crop.getpixel((0, 0)))
        canvas.paste(crop.resize((width, height), Image.Resampling.LANCZOS),
                     ((CANVAS - width) // 2, (CANVAS - height) // 2))
        path = target / (name + ".png")
        canvas.save(path)
        views.append(dict(view=name, file=path.name, width=width, height=height,
                          sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
    registration = dict(length_m=length, beam_m=beam, canvas_m=length * CANVAS/(top.height*scale),
                        boxes=boxes, views=views, source="../sheet.png",
                        scale_basis="Provisional duel length. Top controls beam, port controls height.")
    (target / "registration.json").write_text(json.dumps(registration, indent=2) + "\n", encoding="utf8")


def pack_blend(folder):
    import bpy
    from mathutils import Matrix, Quaternion, Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    registration = json.loads((folder / "studio/registration.json").read_bytes())
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene["provisional_length_m"] = registration["length_m"]
    scene["gate_width_m"] = 84
    scene["gate_height_m"] = 32
    refs = bpy.data.collections.new("Registered fighter drawings")
    scene.collection.children.link(refs)
    axes = {"top": ((1, 0, 0), (0, 1, 0)), "left": ((0, -1, 0), (0, 0, 1)),
            "front": ((-1, 0, 0), (0, 0, 1)), "back": ((1, 0, 0), (0, 0, 1))}
    for row in registration["views"]:
        name = row["view"]
        x, y = map(Vector, axes[name])
        obj = bpy.data.objects.new(name.title() + " guide", None)
        refs.objects.link(obj)
        obj.empty_display_type = "IMAGE"
        obj.data = bpy.data.images.load(str(folder / "studio" / row["file"]))
        obj.empty_display_size = registration["canvas_m"]
        obj.rotation_euler = Matrix((x, y, x.cross(y))).transposed().to_euler()
        obj.show_empty_image_only_axis_aligned = True
        obj.empty_image_side = "FRONT"
        obj.empty_image_depth = "BACK"
        obj.hide_select = True
    for name in ("concept.png", "sheet.png"):
        bpy.data.images.load(str(folder / name)).use_fake_user = True
    for img in bpy.data.images:
        img.pack()
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == "VIEW_3D":
                view = area.spaces.active.region_3d
                view.view_rotation = Quaternion((1, 0, 0, 0))
                view.view_distance = registration["length_m"] * 1.4
                view.view_perspective = "ORTHO"
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(folder / "fighter-references.blend"))


if __name__ == "__main__":
    if "--" in sys.argv:
        pack_blend(ROOT / sys.argv[sys.argv.index("--") + 1])
    else:
        blender = os.environ.get("AQUILA_BLENDER", "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe")
        for ship, (length, boxes) in SHEETS.items():
            register(ROOT / ship, length, boxes)
            subprocess.run([blender, "--background", "--factory-startup", "--python-exit-code", "1",
                            "--python", str(Path(__file__).resolve()), "--", ship], check=True)
