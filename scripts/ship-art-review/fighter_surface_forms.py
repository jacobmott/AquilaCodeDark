"""Fighter studies. Plate lofts in metres following the two approved plan views.
Right-handed, x toward nose, y toward port. Materials and lines are geometry.
"""

import itertools
from bisect import bisect_right
from math import cos, exp, pi, sin, sqrt

import bpy
from mathutils import Vector

TAU = pi * 2


def paints(warm):
    def paint(name, color, metal=0.46, rough=0.31, emit=0.0):
        m = bpy.data.materials.new(name)
        m.diffuse_color = (*color, 1)
        p = m.node_tree.nodes.get("Principled BSDF").inputs
        p["Base Color"].default_value = m.diffuse_color
        p["Metallic"].default_value = metal
        p["Roughness"].default_value = rough
        if emit:
            p["Emission Color"].default_value = m.diffuse_color
            p["Emission Strength"].default_value = emit

    paint("Porcelain", (0.575, 0.489, 0.415) if warm else (0.54, 0.578, 0.675), 0.52, 0.287)
    paint("Edge", (0.73, 0.637, 0.517) if warm else (0.692, 0.745, 0.84), 0.62, 0.252)
    paint("Flank", (0.38, 0.313, 0.269) if warm else (0.315, 0.36, 0.474), 0.53, 0.34)
    paint("Keel", (0.143, 0.117, 0.098) if warm else (0.019, 0.039, 0.088), 0.45, 0.34)
    paint("Band", (0.53, 0.295, 0.116) if warm else (0.07, 0.142, 0.276), 0.58, 0.272)
    paint("Wire", (0.88, 0.51, 0.215) if warm else (0.224, 0.389, 0.61), 0.75, 0.23)
    paint("Gutter", (0.063, 0.047, 0.038) if warm else (0.035, 0.05, 0.082), 0.48, 0.34)
    paint("Seam", (0.153, 0.111, 0.084) if warm else (0.102, 0.132, 0.171), 0.56, 0.312)
    paint("Belly", (0.07, 0.058, 0.052) if warm else (0.042, 0.062, 0.105), 0.38, 0.36)
    paint("Black", (0.016, 0.013, 0.012) if warm else (0.01, 0.017, 0.032), 0.33, 0.39)
    paint("Cell", (0.091, 0.085, 0.09), 0.36, 0.392)
    paint("Grid", (0.045, 0.042, 0.049), 0.38, 0.422)
    paint("Pulse", (1.0, 0.393, 0.055) if warm else (0.082, 0.591, 1.0), 0.16, 0.22, 6.0)
    paint("Collar", (0.289, 0.214, 0.156) if warm else (0.071, 0.093, 0.133), 0.64, 0.33)


def stations(*rows):
    """Cubic Hermite interpolation with limited slopes at profile extrema."""
    rows = sorted(rows)
    axis = [a[0] for a in rows]
    width = [b - a for a, b in itertools.pairwise(axis)]
    slopes = [tuple((v - u) / dx for u, v in zip(a[1:], b[1:])) for a, b, dx in zip(rows, rows[1:], width)]
    tan = (
        [slopes[0]]
        + [
            tuple(2 * u * v / (u + v) if u * v > 0 else 0.0 for u, v in zip(a, b))
            for a, b in itertools.pairwise(slopes)
        ]
        + [slopes[-1]]
    )

    def sample(x):
        i = min(len(rows) - 2, max(0, bisect_right(axis, x) - 1))
        dx = width[i]
        t = min(1.0, max(0.0, (x - axis[i]) / dx))
        s = t * t * (3 - 2 * t)
        return tuple(
            (1 - s) * a + s * b + dx * t * (1 - t) * ((1 - t) * da - t * db)
            for a, b, da, db in zip(rows[i][1:], rows[i + 1][1:], tan[i], tan[i + 1])
        )

    return sample


def series(a, b, n):
    return [a + (b - a) * i / n for i in range(n + 1)]


def mesh(name, vertices, faces, mats, reverse=False, flat=0):
    m = bpy.data.meshes.new(name)
    m.from_pydata(vertices, [], [f[::-1] for f in faces] if reverse else faces)
    indices = list(dict.fromkeys(mats))
    for tag in indices:
        m.materials.append(bpy.data.materials[tag])
    if m.validate():
        raise ValueError(name)
    for f, mat in zip(m.polygons, mats, strict=True):
        f.material_index = indices.index(mat)
        f.use_smooth = f.index < len(faces) - flat
    m.update()
    o = bpy.data.objects.new(name, m)
    bpy.context.scene.collection.objects.link(o)
    return o


def strip(name, rings, tags, side=1, closed=True, caps=False, loop=False):
    k = len(rings[0])
    assert len(tags) == k - int(not closed)
    verts = [(x, y * side, z) for r in rings for x, y, z in r]
    verts_count = len(verts)
    faces, colors = [], []
    for i in range(len(rings) - int(not loop)):
        here, there = i * k, ((i + 1) * k) % verts_count
        for j, tag in enumerate(tags):
            b = (j + 1) % k
            faces.append((here + j, there + j, there + b, here + b))
            colors.append(tag)
    if caps:
        faces += [tuple(range(k)), tuple(range(verts_count - 1, verts_count - k - 1, -1))]
        colors += [tags[0]] * 2
    return mesh(name, verts, faces, colors, side < 0, 2 if caps else 0)


def tube(name, points, r, mat, side=1, closed=False, n=6):
    rings = []
    for i, p in enumerate(points):
        v = Vector(points[(i + 1) % len(points) if closed else min(i + 1, len(points) - 1)])
        v -= Vector(points[i - 1 if i or closed else 0])
        v.normalize()
        a = v.cross(Vector((0, 0, 1))).normalized() if abs(v.z) < 0.99 else v.orthogonal().normalized()
        b = a.cross(v)
        rings.append([Vector(p) + r * (a * cos(t) + b * sin(t)) for t in series(0, TAU, n)[:-1]])
    strip(name, rings, [mat] * n, side, caps=not closed, loop=closed)


def plate(name, spans, profile, colors, side=1):
    rings = [[(x, y, z) for y, z in profile(x)] for x in spans]
    # Roll the aft edge into an inset dark end plate.
    x0 = rings[0][0][0]
    cy = sum(p[1] for p in rings[0]) / len(rings[0])
    cz = sum(p[2] for p in rings[0]) / len(rings[0])

    def back(dx, scale):
        return [(x0 + dx, cy + (y - cy) * scale, cz + (z - cz) * scale) for _, y, z in rings[0]]

    rings = [back(0.0, 0.54), back(0.009, 0.609), back(0.048, 0.719), back(0.134, 0.869)] + rings[1:]
    obj = strip(name, rings, colors, side, caps=True)
    m = obj.data
    for tag in ["Belly", "Gutter", "Keel"]:
        if tag not in m.materials:
            m.materials.append(bpy.data.materials[tag])
    for i in range(2 * len(colors)):
        m.polygons[i].material_index = m.materials.find("Gutter" if i >= len(colors) else "Keel")
    m.polygons[-2].material_index = m.materials.find("Belly")
    return obj


def spine(name, xs, half, colors):
    def section(x):
        r = half(x)
        return r + [(-y, z) for y, z in r[-2:0:-1]]

    return plate(name, xs, section, colors + colors[::-1])


def pod(name, side, y, z, w, h, xs, exponent=0.68, count=32):
    """Rounded rectangular panel or nacelle along x. One finish per longitudinal band."""

    def power(x):
        return (1 if x >= 0 else -1) * abs(x) ** exponent

    rings = [
        [(x, y + w * scale * power(sin(t)), z + h * scale * power(cos(t))) for t in series(0, TAU, count)[:-1]]
        for x, scale, _ in xs
    ]
    o = strip(name, rings, [xs[-1][2]] * count, side, caps=True)
    m = o.data
    for i, (_, _, tag) in enumerate(xs[1:]):
        if tag not in m.materials:
            m.materials.append(bpy.data.materials[tag])
        for f in range(i * count, (i + 1) * count):
            m.polygons[f].material_index = m.materials.find(tag)
    m.polygons[-2].material_index = m.materials.find(xs[1][2])


def wing_root(name, side, forward, aft):
    # Bridge runs across y. Round the inner corners into both the hull and blade.
    rings = []
    for u in series(0, 1, 24):
        rear = forward < -8.0
        y = 3.31 + u * (4.19 if rear else 4.81)
        d = abs(2 * u - 1)
        z = (-0.144 + 0.584 * u) if rear else (-0.56 - 0.55 * u + 0.13 * cos(pi * u))
        w = 0.399 + 0.184 * d * d
        f = forward + 1.601 * d**3
        a = aft - (0.94 if rear else 1.93) * d**3
        # y then decreasing x gives a top normal.
        rings.append(
            [
                (x, y, z + v * w)
                for x, v in [
                    (f, 0.14),
                    (f - 0.061, 0.63),
                    (f - 0.14, 0.83),
                    (f - 0.27, 0.912),
                    (f - 0.42, 0.958),
                    (0.5 * (f + a), 1.04),
                    (a + 0.42, 0.95),
                    (a + 0.19, 0.826),
                    (a + 0.057, 0.53),
                    (a, 0.19),
                    (a, -0.51),
                    (a + 0.21, -0.83),
                    ((a + f) / 2, -1),
                    (f - 0.17, -0.82),
                    (f, -0.48),
                ]
            ]
        )
    strip(
        name,
        rings,
        [
            "Flank",
            "Edge",
            "Porcelain",
            "Porcelain",
            "Porcelain",
            "Porcelain",
            "Porcelain",
            "Edge",
            "Flank",
            "Keel",
            "Keel",
            "Keel",
            "Keel",
            "Keel",
            "Flank",
        ],
        side,
        caps=True,
    )


def glacier():
    # Width, crown, upper ridge, lower chine, keel. Plan and profile use independent stations.
    deck = stations(
        (-16.7, 2.96, 2.69, 1.58, 0.44, -2.83),
        (-16.24, 3.18, 2.932, 1.97, 0.29, -3.1),
        (-14, 3.56, 3.46, 2.36, 0.17, -3.45),
        (-10.8, 3.91, 3.878, 2.481, 0.44, -3.76),
        (-8, 3.84, 4.19, 2.06, 0.11, -3.96),
        (-5.4, 4.32, 4.19, 1.75, -0.37, -4.15),
        (-3, 4.47, 3.61, 1.83, -0.25, -4.51),
        (0.23, 4.61, 2.99, 1.72, -0.049, -4.93),
        (3.4, 4.72, 2.46, 1.14, -0.42, -4.86),
        (6.7, 4.085, 2.04, 0.875, -0.77, -4.43),
        (9.5, 3.139, 1.64, 0.41, -0.63, -4.14),
        (11.8, 2.594, 1.06, -0.32, -1.18, -3.94),
        (15.3, 1.711, -0.013, -1.15, -1.86, -3.601),
        (18.9, 0.662, -1.644, -2.26, -2.62, -3.18),
        (20.34, 0.21, -2.66, -2.8, -2.94, -3.011),
        (20.5, 0.063, -2.891, -2.93, -2.95, -2.97),
    )
    stripe = stations(
        (-16.7, 0.031),
        (-11.7, 0.03),
        (-9.5, 0.041),
        (-7, 0.28),
        (-5, 0.55),
        (-2, 0.704),
        (1, 0.68),
        (4, 0.61),
        (6, 0.46),
        (7.9, 0.048),
        (20.5, 0.047),
    )

    def top(x):
        w, c, h, k, b = deck(x)
        v = stripe(x)[0]
        outside = 0.855
        # Recess the cockpit floor below the seat. Keep the rail level at the glass.
        drop = max(0.0, min(1.0, (x + 5.8) * 1.23, (7.62 - x) * 1.32))
        rim = lambda u: c - (c - h) * (0.32 * u + 0.68 * u * u)

        def at(u, dz=0):
            return (w * u, rim(u) + dz * (c - h))

        return [
            (0, c - 1.77 * drop),
            (w * v * 0.634, rim(v * 0.634) - 1.62 * drop),
            (w * v * 0.822, rim(v * 0.822) - 0.28 * drop),
            at(v * 0.86),
            at(v * 0.924, -0.017),
            at(v, -0.016),
            at(v + 0.008),
            at(v + (outside - v) * 0.53),
            at(outside, 0.052),
            at(0.928, 0.106),
            at(0.96, 0.105),
            (0.967 * w, h + 0.026 * (c - h)),
            (0.956 * w, h - 0.1 * (h - k)),
            (0.924 * w, h - 0.37 * (h - k)),
            (0.954 * w, h - 0.717 * (h - k)),
            (0.998 * w, k + 0.122 * (h - k)),
            (w, k + 0.038 * (h - k)),
            (0.998 * w, k),
            (0.975 * w, k - 0.04 * (k - b)),
            (0.932 * w, k - 0.146 * (k - b)),
            (0.842 * w, k - 0.506 * (k - b)),
            (0.7 * w, k - 0.834 * (k - b)),
            (0.503 * w, k - 0.976 * (k - b)),
            (0.272 * w, b),
            (0, b),
        ]

    spine(
        "Glacier • continuous chine",
        series(-16.7, 20.5, 124),
        top,
        ["Porcelain"] * 3
        + ["Band", "Band", "Wire"]
        + ["Porcelain"] * 4
        + [
            "Edge",
            "Flank",
            "Flank",
            "Flank",
            "Flank",
            "Flank",
            "Flank",
            "Edge",
            "Belly",
            "Keel",
            "Keel",
            "Keel",
            "Keel",
            "Keel",
        ],
    )
    # A narrow inspection recess centred on the crest.
    nose = []
    for t in series(0, TAU, 48)[:-1]:
        x = 9.039 + 0.681 * cos(t)
        w, c, h, _k, _b = deck(x)
        y = 0.326 * sin(t)
        u = abs(y) / w
        nose.append((x, y, c - (c - h) * (0.31 * u + 0.69 * u * u) + 0.004))
    tube("Nose panel", nose, 0.019, "Seam", closed=True)
    tube("Access", [(x, 0, deck(x)[1] + 0.008) for x in series(8.727, 9.353, 14)], 0.094, "Gutter")
    # Swept double tips, bridge windows and a continuous blue stripe through the reverse curve.
    blade = stations(
        (-20.48, 6.17, 6.21, 2.73, 0.053, 0.37),
        (-19.28, 6.35, 6.97, 2.215, 0.335, 0.37),
        (-16, 6.74, 8.69, 0.944, 0.814, 0.53),
        (-12, 7.02, 10.38, -0.12, 1.392, 0.677),
        (-8.4, 7.41, 11.02, -0.887, 1.525, 0.613),
        (-5.84, 7.49, 10.78, -1.145, 1.425, 0.48),
        (-2, 7.535, 9.721, -1.329, 1.053, 0.345),
        (0.3, 7.423, 8.824, -1.568, 0.656, 0.388),
        (1.9, 7.332, 8.49, -1.74, 0.54, 0.56),
        (3.2, 7.29, 8.22, -1.76, 0.469, 0.61),
        (3.81, 7.32, 7.941, -1.75, 0.434, 0.673),
        (4.47, 7.39, 7.59, -1.743, 0.18, 0.69),
    )

    def skin(x):
        l, r, z, h, t = blade(x)

        def v(u, k):
            return (l + u * (r - l), z + h * k)

        return [
            v(0, -0.18),
            v(0.018, 0.042),
            v(0.065, 0.403),
            v(0.128, 0.715),
            v(0.236, 0.87),
            v(t - 0.099, 0.95),
            v(t - 0.091, 0.943),
            v(t + 0.102, 0.87),
            v(t + 0.111, 0.87),
            v(0.827, 0.651),
            v(0.956, 0.26),
            v(0.998, 0.055),
            v(1, -0.08),
            v(0.955, -0.248),
            v(0.685, -0.712),
            v(0.476, -0.96),
            v(0.383, -1),
            v(0.27, -0.951),
            v(0.158, -0.728),
            v(0.026, -0.34),
        ]

    for s in (-1, 1):
        wing_root("Forward bridge", s, -2.53, -4.74)
        wing_root("Aft bridge", s, -12.96, -14.94)
        plate(
            "Glacier • swept blade",
            series(-20.48, 4.47, 108),
            skin,
            [
                "Flank",
                "Edge",
                "Porcelain",
                "Porcelain",
                "Porcelain",
                "Wire",
                "Band",
                "Wire",
                "Porcelain",
                "Porcelain",
                "Porcelain",
                "Edge",
                "Flank",
                "Flank",
                "Flank",
                "Keel",
                "Keel",
                "Keel",
                "Keel",
                "Flank",
            ],
            s,
        )
        for x in [-15.01, -11.3, -4.1, 0.74]:
            tube("Blade joint", [(x, y, z + 0.008) for y, z in skin(x)[1:13]], 0.014, "Seam", s)
        detail_box("Aft panel", top, -12.276, 1.661, 7.51, 0.57, s)
        for x in [-14.4, -10.2, 7.888, 11.67, 15.15]:
            tube("Chine joint", [(x, y, z + 0.008) for y, z in top(x)[:18]], 0.014, "Seam", s)
        pod(
            "Glacier • exhaust",
            s,
            1.32,
            0.51,
            1.22,
            1.961,
            [
                (-20.484, 0.563, "Black"),
                (-20.47, 0.641, "Gutter"),
                (-20.39, 0.762, "Band"),
                (-20.26, 0.864, "Flank"),
                (-20.026, 0.932, "Collar"),
                (-19.515, 0.986, "Collar"),
                (-17.02, 1.0, "Collar"),
                (-16.95, 1.0, "Black"),
                (-16.52, 1.0, "Collar"),
                (-15.44, 0.9, "Collar"),
            ],
        )
        pod(
            "Aperture",
            s,
            1.32,
            0.51,
            0.43,
            1.044,
            [(-20.5, 0.76, "Pulse"), (-20.474, 0.949, "Pulse"), (-20.281, 1.0, "Wire")],
        )
        pod(
            "Dorsal lamp",
            s,
            1.32,
            2.36,
            0.44,
            0.126,
            [
                (-19.923, 0.21, "Pulse"),
                (-19.71, 0.88, "Pulse"),
                (-19.429, 1.0, "Pulse"),
                (-17.666, 1.0, "Pulse"),
                (-17.403, 0.88, "Pulse"),
                (-17.21, 0.05, "Pulse"),
            ],
        )
        # Mount fairings meet the unchanged inlay centers.
        pod(
            "Glacier • insert surround",
            s,
            7.75,
            -1.73,
            0.392,
            0.421,
            [(1.28, 0.54, "Flank"), (2.67, 0.92, "Flank"), (3.74, 0.971, "Flank"), (4.059, 0.782, "Wire")],
            0.89,
        )


def build(side):
    paints(side == "Delta")
    if side == "Delta":
        delta()
    else:
        glacier()


def delta():
    # Integrated nose and centre section. The descending crown leaves a dark valley
    # between the nacelles aft of the coaming.
    form = stations(
        (-16.98, 1.6, -0.31, -1.11, -3.04),
        (-16.49, 3.26, 0.15, -0.65, -3.21),
        (-14.0, 4.71, 0.49, -0.17, -3.64),
        (-10.0, 5.3, 0.58, 0.322, -4.02),
        (-7.0, 5.01, 0.804, 0.61, -4.68),
        (-5.27, 4.66, 1.308, 1.08, -5.22),
        (-3.2, 4.211, 3.28, 1.6, -5.76),
        (-1.86, 3.96, 4.021, 1.71, -5.97),
        (0.23, 3.89, 4.142, 1.72, -6.13),
        (2.67, 3.893, 3.858, 1.36, -6.11),
        (5.32, 3.935, 3.411, 0.94, -6.003),
        (8, 3.878, 3.003, 0.182, -5.807),
        (11.56, 3.682, 2.044, -0.85, -5.442),
        (14.68, 3.301, 0.582, -1.693, -5.081),
        (16.82, 2.15, -0.796, -2.377, -4.68),
        (18.4, 1.148, -2.08, -2.89, -4.24),
        (18.92, 0.48, -2.949, -3.186, -3.761),
        (19.0, 0.173, -3.22, -3.36, -3.551),
    )

    def crown(x):
        w, c, h, b = form(x)
        drop = max(0.0, min(1.0, (x + 2.4), 13.96 - x))
        half = 2.637 * sqrt(max(0.081, 1.0 - ((x - 5.304) / 8.47) ** 2))
        u = min(0.662, half / w)
        cut = c - h

        def at(y, d, off=0.0):
            blend = max(0.0, min(1.0, (x - 12.4) * 0.42))
            return w * y, c - cut * (d * (1.0 - blend) + blend * (0.89 * y**2.72 + 0.11 * y**8)) - off

        return [
            at(0, 0, 1.72 * drop),
            at(0.43 * u, 0.044, 1.67 * drop),
            at(0.811 * u, 0.088, 1.33 * drop),
            at(0.961 * u, 0.117, 0.26 * drop),
            at(u, 0.142),
            at(u + 0.007, 0.152),
            at(u + 0.019, 0.16),
            at(0.72, 0.196),
            at(0.859, 0.41),
            at(0.94, 0.679),
            at(0.99, 0.943),
            (w, h),
            (0.976 * w, h - 0.31 * (h - b)),
            (0.862 * w, h - 0.625 * (h - b)),
            (0.666 * w, h - 0.86 * (h - b)),
            (0.416 * w, h - 0.97 * (h - b)),
            (0.24 * w, b),
            (0.0, b),
        ]

    spine(
        "Delta • forebody",
        series(-16.98, 19.0, 154),
        crown,
        ["Porcelain"] * 4 + ["Edge", "Seam", "Edge"] + ["Porcelain"] * 4 + ["Flank"] * 3 + ["Keel"] * 3,
    )
    # Plan stations for the swept perimeter. Arch falls to the lamps at each tip.
    outline = stations(
        (-17.0, 6.888),
        (-16.0, 7.8),
        (-14.0, 10.08),
        (-11.52, 13.655),
        (-9.18, 17.081),
        (-8.24, 17.695),
        (-7.82, 17.77),
        (-7.29, 17.81),
        (-7.03, 17.62),
        (-6.64, 16.748),
        (-5.08, 15.118),
        (-2.306, 13.066),
        (1.96, 10.19),
        (5.72, 7.846),
        (9.74, 5.707),
        (12.7, 4.271),
        (14.4, 3.41),
        (15.628, 1.951),
    )
    curve = stations(
        (-17.0, -0.46),
        (-12.0, 0.345),
        (-9.77, 1.083),
        (-7.32, 1.931),
        (-5.0, 2.112),
        (-1.0, 2.033),
        (3.0, 1.741),
        (7.0, 1.17),
        (10.5, 0.414),
        (13.0, -0.416),
        (15.628, -2.06),
    )

    def roof(x, y):
        d = y - 3.0
        return (
            curve(x)[0]
            - 0.48 * d
            - 0.0029 * d * d
            + 0.992 * (1 - exp(-max(0.0, d) * 0.274))
            - 0.18 * max(0.0, x - 11.0)
        )

    def wing(x):
        inner, outer = 1.94, outline(x)[0]
        depth = min(1.0, max(0.19, (outer - inner) / 3.0))

        def at(t, h):
            y = inner + (outer - inner) * t
            return y, roof(x, y) + h * depth

        return [
            at(0.0, -0.145),
            at(0.084, -0.04),
            at(0.182, 0),
            at(0.294, 0),
            at(0.39, 0),
            at(0.54, 0),
            at(0.694, 0),
            at(0.771, 0),
            at(0.879, 0),
            at(0.927, -0.007),
            at(0.964, -0.053),
            at(0.991, -0.139),
            at(1.0, -0.317),
            at(0.999, -0.587),
            at(0.94, -0.914),
            at(0.817, -1.088),
            at(0.63, -1.281),
            at(0.414, -1.682),
            at(0.266, -2.355),
            at(0.08, -3.08),
            at(0.0, -3.16),
        ]

    shoulder = stations(
        (-19.0, 3.939, 5.74, 4.243, 1.45, -0.097),
        (-18.59, 3.898, 6.435, 4.498, 1.461, -1.189),
        (-17.4, 3.851, 7.23, 4.946, 1.677, -2.081),
        (-15.2, 3.768, 8.367, 5.307, 1.711, -2.63),
        (-12.5, 3.747, 8.69, 5.387, 1.624, -2.226),
        (-10.43, 3.768, 8.951, 5.183, 1.617, -1.638),
        (-8.65, 3.65, 8.294, 4.71, 1.476, -1.041),
        (-7.5, 3.477, 6.874, 4.154, 1.453, -0.4),
        (-6.145, 3.049, 5.104, 3.902, 1.602, 0.361),
        (-4.61, 2.164, 4.38, 3.88, 1.881, 0.97),
        (-3.032, 1.018, 3.941, 3.934, 1.915, 1.3),
        (-1.748, 0.46, 3.514, 3.89, 1.766, 1.498),
        (-0.07, 0.223, 2.91, 2.45, 1.7, 1.214),
    )

    def ridge(x):
        left, right, c, h, base = shoulder(x)
        k = c - h

        def at(t, a):
            return left + (right - left) * t, c - k * a

        return [
            at(0, 0.23),
            at(0.031, 0.109),
            at(0.116, 0.035),
            at(0.27, 0.003),
            at(0.471, 0.044),
            at(0.652, 0.135),
            at(0.789, 0.244),
            at(0.812, 0.27),
            at(0.818, 0.275),
            at(0.913, 0.399),
            at(0.98, 0.53),
            at(1.0, 0.688),
            at(1.0, 0.716),
            at(0.993, 0.746),
            at(0.978, 0.826),
            (0.82 * right + 0.18 * left, base + 0.38 * (h - base)),
            ((left + right) / 2, base),
            (left + 0.011, base),
            (left, h),
            (left, h + 0.61 * k),
            (left, h + 0.69 * k),
        ]

    for s in (-1, 1):
        plate(
            "Delta • arch",
            series(-17.0, 15.628, 154),
            wing,
            ["Porcelain"] * 11 + ["Edge", "Band", "Gutter"] + ["Flank"] * 4 + ["Keel"] * 3,
            s,
        )
        plate(
            "Delta • cowl",
            series(-19.0, -0.07, 96),
            ridge,
            [
                "Edge",
                "Porcelain",
                "Porcelain",
                "Porcelain",
                "Porcelain",
                "Porcelain",
                "Porcelain",
                "Seam",
                "Porcelain",
                "Porcelain",
                "Porcelain",
                "Edge",
                "Band",
                "Gutter",
                "Keel",
                "Keel",
                "Keel",
                "Keel",
                "Gutter",
                "Band",
                "Edge",
            ],
            s,
        )
        for x in [-15.03, -10.64, -8.927]:
            tube("Cowl joint", [(x, y, z + 0.007) for y, z in ridge(x)[:12]], 0.017, "Seam", s)
        for x in [-11.052, -8.09, -4.83, 0.82, 5.43]:
            tube("Arch joint", [(x, y, z + 0.003) for y, z in wing(x)[2:13]], 0.016, "Seam", s)
        for x in [14.66, 17.927]:
            tube("Prow joint", [(x, y, z + 0.008) for y, z in crown(x)[:13]], 0.013, "Seam", s)
        pod(
            "Delta • twin duct",
            s,
            1.986,
            2.161,
            1.688,
            1.687,
            [
                (-18.016, 0.738, "Black"),
                (-17.948, 0.863, "Gutter"),
                (-17.61, 0.943, "Flank"),
                (-17.238, 0.984, "Collar"),
                (-13.35, 1.0, "Collar"),
                (-13.255, 1.0, "Gutter"),
                (-13.172, 1.0, "Wire"),
                (-10.42, 1.0, "Flank"),
                (-10.22, 0.975, "Edge"),
                (-10.064, 0.922, "Band"),
                (-9.995, 0.84, "Gutter"),
                (-9.953, 0.779, "Wire"),
                (-9.949, 0.654, "Gutter"),
                (-9.94, 0.614, "Black"),
            ],
        )
        for end in [-18.027, -9.869]:
            for dz in (-0.468, 0.0, 0.468) if end < -15.0 else (-0.236, 0.236):
                pod(
                    "Lamella",
                    s,
                    1.986,
                    2.161 + dz,
                    0.86 - dz * dz * 0.4,
                    0.106,
                    [
                        (end - 0.132, 0.75, "Pulse"),
                        (end - 0.082, 1.0, "Pulse"),
                        (end + 0.082, 1.0, "Pulse"),
                        (end + 0.13, 0.71, "Pulse"),
                    ],
                )
        delta_panel(roof, s)
        fittings(roof, wing, crown, ridge, s)


def delta_panel(roof, side):
    # Clockwise in plan. Recessed panel with a concentric rolled rim.
    outline = []
    for a, b, c, d in [
        ((10.32, 4.088), (6.22, 4.208), (0.724, 3.882), (-1.46, 4.329)),
        ((-1.46, 4.329), (-5.28, 4.917), (-7.147, 7.818), (-7.21, 9.793)),
        ((-7.21, 9.793), (-7.28, 11.66), (-5.801, 12.833), (-3.871, 12.31)),
        ((-3.871, 12.31), (-1.446, 11.946), (4.483, 7.63), (9.32, 4.88)),
        ((9.32, 4.88), (9.98, 4.493), (10.74, 4.046), (10.32, 4.088)),
    ]:
        for t in series(0, 1, 24)[:-1]:
            p = (
                Vector(a) * (1 - t) ** 3
                + 3 * Vector(b) * t * (1 - t) ** 2
                + 3 * Vector(c) * t * t * (1 - t)
                + Vector(d) * t**3
            )
            outline.append(tuple(p))

    def shrink(x, y, f, h):
        x, y = x * f, 7.351 + (y - 7.351) * f
        return x, y, roof(x, y) + h

    sections = (
        [(0.0004, 0.125)]
        + [(f, 0.125) for f in series(0.052, 0.892, 15)]
        + [
            (0.945, 0.125),
            (0.951, 0.15),
            (0.962, 0.223),
            (0.97, 0.32),
            (0.98, 0.357),
            (0.996, 0.368),
            (1.01, 0.34),
            (1.031, 0.239),
            (1.063, 0.163),
            (1.106, 0.041),
            (1.12, -0.06),
        ]
    )
    # Plan winds clockwise when traversing x,y. The raked wall faces inward.
    rows = [[shrink(x, y, t, h) for t, h in sections] for x, y in outline]
    strip(
        "Delta • collector",
        rows,
        ["Cell"] * 17 + ["Grid", "Gutter", "Gutter", "Band", "Wire", "Band"] + ["Porcelain"] * 4,
        side,
        closed=False,
        loop=True,
    )
    # Geometric hex tracery. Clip each grid segment to the curved field.
    poly = [shrink(x, y, 0.941, 0.0)[:2] for x, y in outline]

    def crosses(x, y):
        return (
            sum(
                (a[1] > y) != (b[1] > y) and x < (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]) + a[0]
                for a, b in zip(poly, poly[1:] + poly[:1])
            )
            % 2
        )

    lines = []

    def segment(a, b):
        ax, ay = a
        bx, by = b
        ea, eb = crosses(ax, ay), crosses(bx, by)
        if not ea and not eb:
            return
        if ea != eb:
            low, high = 0.0, 1.0
            for _ in range(10):
                m = (low + high) * 0.5
                if crosses(ax + (bx - ax) * m, ay + (by - ay) * m) == ea:
                    low = m
                else:
                    high = m
            if ea:
                bx, by = ax + (bx - ax) * low, ay + (by - ay) * low
            else:
                ax, ay = ax + (bx - ax) * high, ay + (by - ay) * high
        if (ax - bx) ** 2 + (ay - by) ** 2 > 0.0004:
            lines.append(
                [
                    (x, y, roof(x, y) + 0.138)
                    for x, y in [(ax + (bx - ax) * i / 3, ay + (by - ay) * i / 3) for i in range(4)]
                ]
            )

    radius = 0.985
    for col in range(-6, 9):
        for row in range(1, 9):
            x = radius * 1.5 * col
            y = radius * sqrt(3) * (row + 0.5 * (col % 2))
            pts = [(x + radius * cos(t), y + radius * sin(t)) for t in (0, pi / 3, 2 * pi / 3, pi)]
            for p, q in itertools.pairwise(pts):
                segment(p, q)
    verts, faces = [], []
    for line in lines:
        j = len(verts)
        dx, dy, _ = Vector(line[-1]) - Vector(line[0])
        length = sqrt(dx * dx + dy * dy)
        for x, y, z in line:
            for u in (-0.014, 0.014):
                xx, yy = x - u * dy / length, y + u * dx / length
                verts.append((xx, side * yy, roof(xx, yy) + 0.14))
        faces.extend([(i, i + 2, i + 3, i + 1) for i in range(j, j + 6, 2)])
    mesh("Delta • honeycomb", verts, faces, ["Grid"] * len(faces), side < 0)
    arc = []
    for t in series(0, 1, 96):
        x, y = (
            Vector((-5.79, 3.95)) * (1 - t) ** 3
            + 3 * Vector((-3.101, 9.211)) * t * (1 - t) ** 2
            + 3 * Vector((1.67, 9.169)) * t * t * (1 - t)
            + Vector((6.871, 6.702)) * t**3
        )
        if crosses(x, y):
            arc.append((x, y, roof(x, y) + 0.149))
    tube("Gold sweep", arc, 0.047, "Wire", side)


def detail_box(name, shape, x, length, u, width, side, wire=0.016):
    def power(a):
        return (1 if a > 0 else -1) * abs(a) ** 0.22

    pts = []
    for t in series(0, TAU, 64)[:-1]:
        f = x + length * power(cos(t))
        idx = u + width * power(sin(t))
        section = shape(f)
        point = Vector(section[int(idx)]).lerp(Vector(section[int(idx) + 1]), idx - int(idx))
        pts.append((f, point.x + 0.002, point.y + 0.008))
    tube(name, pts, wire, "Seam", side, closed=True)


def fittings(roof, wing, crown, ridge, side):
    # The existing lit insert fixes the angle and center of the surround.
    joins = stations(
        (2.21, 6.0, -0.34, 0.091),
        (3.7, 6.17, -0.79, 0.74),
        (5.773, 6.77, -1.94, 0.806),
        (6.8, 7.0, -2.23, 0.634),
        (7.314, 7.0, -2.23, 0.538),
    )
    rings = []
    for x in series(2.21, 7.314, 30):
        y, z, r = joins(x)
        rings.append([(x - 1.94 * r * sin(t), y + r * sin(t), z + r * cos(t)) for t in series(0, TAU, 32)[:-1]])
    strip("Delta • insert surround", rings, ["Flank"] * 11 + ["Keel"] * 10 + ["Flank"] * 11, side, caps=True)

    def lamp(path, r):
        tube("Light housing", path, r, "Gutter", side, n=12)
        tube(
            "Bronze lip",
            [(x + 0.04, y + 0.027, z + 0.041) for x, y, z in path[1:-1]],
            r * 0.843,
            "Band",
            side,
            n=12,
        )
        tube(
            "Running light",
            [(x + 0.089, y + 0.075, z + 0.06) for x, y, z in path[2:-2]],
            r * 0.481,
            "Pulse",
            side,
            n=12,
        )

    lamp([(x, y, z) for x in series(15.88, 17.692, 32) for y, z in [crown(x)[11]]], 0.151)
    lamp([(x, y, z) for x in series(-7.069, -6.506, 32) for y, z in [wing(x)[12]]], 0.159)
    detail_box("Cowl hatch", ridge, -12.841, 1.931, 4.006, 1.839, side, 0.021)
    detail_box("Cowl latch", ridge, -10.928, 0.28, 4.176, 0.494, side, 0.019)
    detail_box("Bow hatch", crown, 13.63, 0.754, 9.15, 1.2, side, 0.017)
