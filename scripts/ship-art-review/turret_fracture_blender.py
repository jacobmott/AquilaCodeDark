"""Split the two fitted game barrels at matching irregular edges; chip their own painted sleeves."""
from datetime import datetime, timezone
import hashlib
import json
from math import cos, pi, sin
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / "Assets/ShipConcepts"
SEGMENTS = 48


class Surface:
    def __init__(self):
        self.points, self.faces, self.styles = [], [], []

    def point(self, xyz):
        self.points.append(tuple(xyz))
        return len(self.points) - 1

    def face(self, indices, material, smooth=False):
        self.faces.append(indices)
        self.styles.append((material, smooth))

    def strip(self, a, b, material, smooth=False):
        for j in range(len(a) - 1):
            self.face((a[j], a[j + 1], b[j + 1], b[j]), material, smooth)

    def finish(self, name, materials):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self.points, [], self.faces)
        for material in materials:
            mesh.materials.append(material)
        for polygon, (index, smooth) in zip(mesh.polygons, self.styles):
            polygon.material_index, polygon.use_smooth = index, smooth
        bm = bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=.000001)
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
        bm.to_mesh(mesh)
        bm.free()
        mesh.update()
        obj = bpy.data.objects.new(name, mesh)
        bpy.context.collection.objects.link(obj)
        return obj


def metal(name, color, metallic, roughness):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1.)
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Roughness"].default_value = roughness
    return mat


def fracture(label, glacier, tube, head, raw, oxide):
    points = [tube.matrix_world @ v.co for v in tube.data.vertices]
    x0, x1 = min(p.x for p in points), max(p.x for p in points)
    cy = (min(p.y for p in points) + max(p.y for p in points)) / 2
    cz = (min(p.z for p in points) + max(p.z for p in points)) / 2
    radius = (max(p.z for p in points) - cz) / 1.17
    assert .43 < x1 < .45 and .020 < radius < .029, (tube.name, x0, x1, cy, cz, radius)
    graphite, seam, trim = tuple(tube.data.materials)
    paint = head.data.materials[-1]
    materials = [graphite, seam, trim, raw, oxide, paint]
    phase = (0 if label == "B" else 13) + (5 if glacier else 0)
    # A few long tears with shorter ragged edges. The detached shell sectors reuse the same vertices.
    teeth = (.54, .64, .50, .36, .69, .56, .59, .42, .49, .72, .54, .45)

    def cut(j):
        k = (j + phase) % SEGMENTS
        i, f = divmod(k, 4)
        i = int(i)
        return teeth[i] + (teeth[(i + 1) % len(teeth)] - teeth[i]) * f / 4 + .012 * sin(k * 3)

    def vertex(j, t, r):
        a = 2 * pi * j / SEGMENTS
        # Longitudinal splits wander sideways along the tip.
        a += .13 * sin(a * 3 + phase) * (t - cut(j))
        return (x0 + (x1 - x0) * t, cy + radius * r * cos(a), cz + radius * r * sin(a))

    stump = Surface()
    def ring(surface, indices, along, size):
        return [surface.point(vertex(j, along(j), size(j))) for j in indices]

    indices = range(SEGMENTS + 1)
    previous = None
    for t, r, style in ((0., 1.17, 0), (.16, 1.16, 0), (.19, 1.04, 1)):
        row = ring(stump, indices, lambda j: t, lambda j: r)
        if previous is not None:
            stump.strip(previous, row, style, True)
        previous = row
    collar = ring(stump, indices, lambda j: cut(j) - .065, lambda j: 1.02)
    lip = ring(stump, indices, cut, lambda j: 1.09 + .12 * sin(j * 2 * pi / 12 + phase))
    bore = ring(stump, indices, lambda j: cut(j) - .018, lambda j: .69 + .08 * sin(j * 2 * pi / 12 + phase))
    back = ring(stump, indices, lambda j: .12, lambda j: .63)
    stump.strip(previous, collar, 0, True)
    stump.strip(collar, lip, 4)
    stump.strip(lip, bore, 3)
    stump.strip(bore, back, 1, True)
    stump.face(tuple(back[:-1]), 1)

    # Scribe two unequal cracks into the finish behind the torn edge.
    for j0, length in ((7 + phase, .17), (28 + phase, .11)):
        last = None
        for step, offset in enumerate((0., .64, -.45, 1.1)):
            j = j0 + offset
            t = cut(j0) - .045 - length * step / 3
            half = .63 - .17 * step
            row = [stump.point(vertex(j + d, t, 1.045)) for d in (-half, half)]
            if last:
                stump.strip(last, row, 1)
            last = row

    parts = []
    for sector, (lo, hi) in enumerate(((0, 17), (17, 35), (35, SEGMENTS))):
        piece, rows, inner = Surface(), [], []
        indices = range(lo, hi + 1)
        # Outer tube, muzzle trim, inner bore, and both torn edges form one solid piece.
        profile = ((cut, 1.01, 3), (.785, .96, 0), (.80, .9, 1), (.835, .9, 1), (.84, .96, 1),
                   (.943, .94, 0), (.948, 1., 2), (.991, 1., 2), (1., .95, 2))
        for along, r, style in profile:
            station = along if callable(along) else lambda j: along
            row = ring(piece, indices, station, lambda j: r)
            bore = ring(piece, indices, station, lambda j: .69 if r == .95 else .67)
            if rows:
                piece.strip(rows[-1], row, style, True)
                piece.strip(bore, inner[-1], 1, True)
            rows.append(row)
            inner.append(bore)
        piece.strip(rows[-1], inner[-1], 2)
        piece.strip(inner[0], rows[0], 3)
        for end in (0, -1):
            for i in range(len(rows) - 1):
                piece.face((rows[i][end], rows[i+1][end], inner[i+1][end], inner[i][end]), 3)
        parts.append(piece.finish(f"Shard{label}{sector}", materials))

    # Sample the adjacent painted sleeve itself. Each released flake shares its scar's footprint.
    verts = [head.matrix_world @ v.co for v in head.data.vertices]
    tree = BVHTree.FromPolygons(verts, [tuple(p.vertices) for p in head.data.polygons])
    nose = max(p.x for p in verts)
    for n, (dx, dy, size) in enumerate(((-1.55, .42, .93), (-.60, -.28, .62))):
        # Glacier's forked brow ends behind the central crest. Find a continuous patch on this side.
        for inset in range(16):
            center = (nose + radius * (dx - inset * .24), cy + radius * dy)
            sample = []
            for u, v in ((.84, .04), (.38, .57), (-.17, .42), (-.91, .22),
                         (-.54, -.29), (-.04, -.54), (.57, -.28)):
                x, y = center[0] + radius * size * u, center[1] + radius * size * v
                point, normal, _, _ = tree.ray_cast(Vector((x, y, .55)), Vector((0, 0, -1)))
                if point is None or normal.z < .40:
                    break
                sample.append(point + normal * .0009)
            if len(sample) == 7 and max(p.z for p in sample) - min(p.z for p in sample) < radius * .8:
                break
        else:
            raise ValueError(f"Missing connected sleeve patch on {head.name}, {label}{n}")
        mid = sum(sample, Vector()) / len(sample)
        chip = Surface()
        for mesh, lift, outside, middle in ((stump, .001, 3, 4), (chip, .002, 5, 5)):
            edge = [mesh.point(p + Vector((0, 0, lift))) for p in sample]
            inner = [mesh.point(p.lerp(mid, .25) + Vector((0, 0, lift + .0004))) for p in sample]
            mesh.strip(edge + edge[:1], inner + inner[:1], outside)
            center_id = mesh.point(mid + Vector((0, 0, lift + .001)))
            for i, a in enumerate(inner):
                mesh.face((a, inner[(i + 1) % len(inner)], center_id), middle)
            if mesh is chip:
                under = [mesh.point(p - Vector((0, 0, .002))) for p in sample]
                mesh.strip(under + under[:1], edge + edge[:1], 3)
                mesh.face(tuple(reversed(under)), 3)
        parts.append(chip.finish(f"Chip{label}{n}", materials))
    return [stump.finish("Stump" + label, materials), *parts]


def build(slug, ship):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    source = ART / "turret-design-r333" / slug / "studio/combat-parts.glb"
    folder = ART / "carrier-barrel-fracture-r339" / slug
    folder.mkdir(parents=True, exist_ok=True)
    bpy.ops.import_scene.gltf(filepath=str(source))
    original = list(bpy.context.scene.objects)
    raw = metal("Freshly torn alloy", (.59, .63, .66), .68, .32)
    oxide = metal("Fractured graphite", (.105, .086, .077), .42, .60)
    parts = []
    for label in ("B", "A"):
        parts.extend(fracture(label, ship == "Glacier", bpy.data.objects["BurstBarrel" + label],
                              bpy.data.objects["HeadBurstTurret"], raw, oxide))
    for obj in original:
        bpy.data.objects.remove(obj, do_unlink=True)
    output = folder / (ship + "Fracture.glb")
    bpy.ops.export_scene.gltf(filepath=str(output), export_format="GLB")
    now = datetime.now(timezone.utc)
    job = {"id": f"{ship}-barrel-fracture-{now:%Y%m%dT%H%M%S%fZ}", "provider": "local", "model": "Blender " + bpy.app.version_string,
           "prompt": None, "settings": {"parts": [p.name for p in parts], "source_sha256": hashlib.sha256(source.read_bytes()).hexdigest()},
           "inputs": [{"path": "../../turret-design-r333/" + slug + "/studio/combat-parts.glb", "role": "Approved fitted surfaces"}],
           "outputs": [output.name], "status": "succeeded", "created_at": now.isoformat(),
           "note": "Deterministic local mesh authoring. No prompt or provider job."}
    (folder / (job["id"] + ".ledger-record.json")).write_text(json.dumps(
        {"schema": "asset-ledger.record/1", "project": "aquila-code-dark-game", "jobs": [job]}, indent=2), encoding="utf-8")


for slug, ship in (("delta-tree", "Delta"), ("glacier-tongue", "Glacier")):
    build(slug, ship)
