"""Blender 5.3. Filtered panel markings for the round 37 lofts.

The original hull positions and existing curved lips stay fixed. Map each
longitudinal section by nose distance and station around the profile. Paired
sides deliberately share the same marking. No replacement paint on the cabin.
"""

from contextlib import contextmanager
from math import sqrt

import bpy
import numpy as np


class glTF2ExportUserExtension:
    """Use one glTF texture per shared mask before the exporter serializes the scene."""

    def gather_gltf_hook(self, active, scenes, animations, settings):
        shared = {}

        def visit(node):
            if node.mesh:
                for primitive in node.mesh.primitives:
                    material = primitive.material
                    if not material or material.name not in COAT:
                        continue
                    info = material.pbr_metallic_roughness.base_color_texture
                    if info is None:
                        continue
                    texture = info.index
                    key = (id(texture.source), id(texture.sampler))
                    info.index = shared.setdefault(key, texture)
            for child in node.children or []:
                visit(child)

        for scene in scenes:
            for node in scene.nodes:
                visit(node)


@contextmanager
def export_extension():
    """Make the hook visible for this one background export. Never save preferences."""
    assert bpy.app.background
    addons = bpy.context.preferences.addons
    assert __name__ not in addons
    temp = addons.new()
    temp.module = __name__
    try:
        yield
    finally:
        addons.remove(temp)


WIDTH, HEIGHT = 4096, 2048
SPAN = 44.0
# Mesh ring size and row in the panel mask. Mirror the two center sections.
PROFILES = {
    "Delta • forebody": (34, 0, True),
    "Delta • arch": (21, 1, False),
    "Delta • cowl": (21, 2, False),
    "Glacier • continuous chine": (48, 0, True),
    "Glacier • swept blade": (20, 1, False),
}
CUTS = {
    "Delta": [("Prow joint", 12), ("Arch joint", 13), ("Cowl joint", 12)],
    "Glacier": [("Chine joint", 17), ("Blade joint", 12)],
}
# Center and half extents in the same section coordinates as the original hatches.
HATCHES = {
    "Delta": [
        (0, 13.63, 9.15, 0.754, 1.2),
        (2, -12.841, 4.006, 1.931, 1.839),
        (2, -10.928, 4.176, 0.28, 0.494),
    ],
    "Glacier": [(0, -12.276, 7.51, 1.661, 0.57)],
}
RELIEF = {
    "Nose panel",
    "Bow hatch",
    "Cowl hatch",
    "Cowl latch",
    "Aft panel",
    "Delta • honeycomb",
}
COAT = ("Porcelain", "Edge", "Flank", "Seam", "Band", "Wire")


def name(o):
    return o.name.split(".")[0]


def marking(name, gray):
    """Store a linear scalar field inside the kit so Unreal can filter its mips."""
    rows, cols = gray.shape
    bitmap = bpy.data.images.new(name, width=cols, height=rows, alpha=False)
    bitmap.colorspace_settings.name = "sRGB"
    data = np.empty((rows, cols, 4), dtype=np.float32)
    data[:, :, :3] = gray[:, :, None]
    data[:, :, 3] = 1
    bitmap.pixels.foreach_set(data.ravel())
    bitmap.update()
    bitmap.pack()
    return bitmap


def apply_mask(material, mask):
    tree = material.node_tree
    base = tree.nodes["Principled BSDF"].inputs["Base Color"]
    assert not base.is_linked
    tex = tree.nodes.new("ShaderNodeTexImage")
    tex.image = mask
    multiply = tree.nodes.new("ShaderNodeMix")
    multiply.data_type = "RGBA"
    multiply.blend_type = "MULTIPLY"
    multiply.inputs[0].default_value = 1.0
    multiply.inputs[6].default_value = base.default_value
    tree.links.new(tex.outputs["Color"], multiply.inputs[7])
    tree.links.new(multiply.outputs[2], base)


def panel_mask(side, objects):
    # Leave a gutter on all four edges of each row to avoid mip bleed.
    field = np.ones((HEIGHT, WIDTH), dtype=np.float32)
    x = ((np.arange(WIDTH, dtype=np.float32) + 0.5) / WIDTH - 0.5) * SPAN
    for row, (tag, last) in enumerate(CUTS[side]):
        lo = row * 640
        field_row = field[lo : lo + 640]
        t = ((np.arange(640, dtype=np.float32) + 0.5 - 48) / 22)[:, None]
        joints = {
            round(sum(v.co.x for v in o.data.vertices) / len(o.data.vertices), 3)
            for o in objects
            if name(o) == tag
        }
        assert len(joints) >= 2, tag
        for point in joints:
            # A 5 cm band at half intensity. Falloff across the edge limits shimmer.
            along = np.clip((last + 0.18 - t) / 0.32, 0, 1)
            strength = 0.54 * np.exp(-(((x - point) / 0.031) ** 2))
            np.minimum(field_row, 1 - strength * along, out=field_row)
        for i, cx, cy, rx, ry in HATCHES[side]:
            if row != i:
                continue
            # Rounded service hatches. Measure in metres along and across each section.
            across = 0.67 if side == "Delta" else 0.8
            a = np.abs(x - cx) - rx + 0.13
            b = (np.abs(t - cy) - ry) * across + 0.13
            edge = (
                np.hypot(np.maximum(a, 0), np.maximum(b, 0))
                + np.minimum(np.maximum(a, b), 0)
                - 0.13
            )
            np.minimum(
                field_row, 1 - 0.54 * np.exp(-((edge / 0.035) ** 2)), out=field_row
            )
        if side == "Glacier" and row == 0:
            rim = np.hypot((x - 9.039) / 0.681, t / 1.1) - 1
            np.minimum(
                field_row, 1 - 0.43 * np.exp(-((rim / 0.078) ** 2)), out=field_row
            )
        if side == "Delta" and row in (0, 2):
            # Two lines were narrow bands of actual hull faces. Extend their
            # falloff onto the adjacent panels without moving those faces.
            axis = 5.5 if row == 0 else 7.5
            strength = 0.38 * np.exp(-(((t - axis) / 0.54) ** 2))
            np.minimum(field_row, 1 - strength, out=field_row)
    return marking(side + "PanelMask", field)


def cells():
    # Same flat-topped lattice as the original inlay, clipped by the existing rim.
    x = (np.arange(2048, dtype=np.float32) + 0.5) / 2048 * 20 - 9
    y = ((np.arange(1024, dtype=np.float32) + 0.5) / 1024 * 10 + 3)[:, None]
    radius = 0.985
    pitch = radius * sqrt(3)
    dx = np.abs(x - np.round(x / (1.5 * radius)) * (1.5 * radius))
    dy = np.abs(
        (y - 0.5 * pitch * (np.round(x / (1.5 * radius)) % 2) + pitch * 0.5) % pitch
        - pitch * 0.5
    )
    # The nearest center may lie in the adjacent column.
    a = np.minimum(0.5 * pitch - dy, 0.5 * pitch - 0.5 * dy - 0.5 * sqrt(3) * dx)
    b = np.minimum(
        dy, 0.5 * pitch - 0.5 * (0.5 * pitch - dy) - 0.5 * sqrt(3) * (1.5 * radius - dx)
    )
    border = np.maximum(a, b)
    return marking("DeltaCellMask", 1 - 0.30 * np.exp(-((border / 0.033) ** 2)))


def map_section(obj):
    mesh = obj.data
    assert not mesh.uv_layers
    layer = mesh.uv_layers.new(name="UVMap", do_init=False)
    profile = PROFILES.get(name(obj))
    field = name(obj) == "Delta • collector"
    if profile:
        count, row, mirror = profile
        assert len(mesh.vertices) % count == 0
    coords = []
    for v in mesh.vertices:
        if profile:
            index = v.index % count
            if mirror:
                index = min(index, count - index)
            if name(obj) == "Delta • forebody":
                index = {5: 5.20, 6: 5.80}.get(index, index)
            elif name(obj) == "Delta • cowl":
                if 7 <= index <= 8:
                    index = 7.5 + (index - 7.5) * 0.32
                elif index > 8:
                    index += 2
            coords.append((0.5 + v.co.x / SPAN, (640 * row + 48 + 22 * index) / HEIGHT))
        elif field:
            coords.append(((v.co.x + 9) / 20, (abs(v.co.y) - 3) / 10))
        else:
            coords.append((0.025, 0.97))
    for face in mesh.polygons:
        is_cell = field and mesh.materials[face.material_index].name == "Cell"
        for i in face.loop_indices:
            layer.data[i].uv = (
                coords[mesh.loops[i].vertex_index]
                if profile or is_cell
                else (0.025, 0.97)
            )


def finish(side, outer):
    """Swap only stand-alone strokes for filtered markings, in memory."""
    mask = panel_mask(side, outer)
    removed = RELIEF | {tag for tag, _ in CUTS[side]}
    retained = [o for o in outer if name(o) not in removed]
    skipped = [o for o in outer if name(o) in removed]
    assert all({m.name for m in o.data.materials} <= {"Seam", "Grid"} for o in skipped)
    for o in retained:
        map_section(o)
    if side == "Delta":

        def paint(key):
            return bpy.data.materials[key].node_tree.nodes["Principled BSDF"].inputs

        paint("Seam")["Base Color"].default_value = paint("Porcelain")[
            "Base Color"
        ].default_value
    for key in COAT:
        if any(key in obj.data.materials for obj in retained):
            apply_mask(bpy.data.materials[key], mask)
    if side == "Delta":
        apply_mask(bpy.data.materials["Cell"], cells())
    # Cull the far side of the tinted dome. Preserve the front, its normals and its rim.
    glass = bpy.data.materials["FlightGlass"]
    glass.use_backface_culling = True
    shader = glass.node_tree.nodes["Principled BSDF"].inputs
    shader["Alpha"].default_value = 0.215
    shader["Base Color"].default_value = (
        (0.218, 0.157, 0.109, 1.0) if side == "Delta" else (0.172, 0.375, 0.519, 1.0)
    )
    shader["Roughness"].default_value = 0.24
    for obj in skipped:
        obj.data.calc_loop_triangles()
    return retained, sum(len(obj.data.loop_triangles) for obj in skipped)
