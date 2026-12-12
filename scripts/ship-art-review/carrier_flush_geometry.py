"""Flush carrier turntable. Dimensions here use the same local units as the four swappable heads."""

import math

import numpy as np


SIDES = 32
CUT = 64.0
RACE = 62.0
FLOOR = -46.0
HINGE = 28.0
LEAF = 54.0
HALF_WIDTH = 28.5
ANGLES = np.arange(SIDES) * math.tau / SIDES
# Polygon vertices lie half a sector on either side of each cutter plane.
NORMALS = np.column_stack((np.cos(ANGLES), np.sin(ANGLES), np.zeros(SIDES)))
UNIT_RING = np.column_stack((np.cos(ANGLES - math.pi / SIDES), np.sin(ANGLES - math.pi / SIDES)))
UNIT_RING /= math.cos(math.pi / SIDES)
B = np.array(((1.0, 0, 0), (0, 0, 1.0), (0, -1.0, 0)))


def rim(radius, z):
    return np.column_stack((UNIT_RING * radius, np.full(SIDES, z)))


def strip(shape, outer, inner, tile):
    for i in range(SIDES):
        j = (i + 1) % SIDES
        shape.face([outer[i], outer[j], inner[j], inner[i]], tile)


def parts(finish):
    from carrier_rig_geometry import Shape

    race, saddle = Shape(), Shape()
    # The stationary race is buried under the turntable. Only the cheek bearings stand above the deck.
    strip(race, rim(62.35, -2), rim(60.7, -2), 1)
    strip(race, rim(60.7, -2), rim(60.7, -3), 1)
    # Small painted sectors cover either side of the opening. The middle stays open for the gun.
    # The inset coaming surrounds two horizontal covers. Each retracts only on the side the head enters.
    sweep = sorted(
        set(
            [
                *(ANGLES - math.pi / SIDES),
                *[math.atan2(y * HALF_WIDTH, x * LEAF) for x in (-1, 1) for y in (-1, 1)],
            ]
        )
    )
    sweep = sorted({round(float(v % math.tau), 12) for v in sweep})
    outer, inner = [], []
    for a in sweep:
        direction = np.array([math.cos(a), math.sin(a)])
        edge = 62.0 / max(NORMALS[:, :2] @ direction)
        port = min(LEAF / max(1e-8, abs(direction[0])), HALF_WIDTH / max(1e-8, abs(direction[1])))
        outer.append([*(direction * edge), -1.6])
        inner.append([*(direction * port), -1.6])
    for i in range(len(sweep)):
        j = (i + 1) % len(sweep)
        saddle.face([outer[i], outer[j], inner[j], inner[i]], 5 + finish)
    leaf = Shape()
    leaf.face(
        [
            (-LEAF, -HALF_WIDTH, -1.65),
            (0, -HALF_WIDTH, -1.65),
            (0, HALF_WIDTH, -1.65),
            (-LEAF, HALF_WIDTH, -1.65),
        ],
        5 + finish,
    )
    for side in (-1, 1):
        outline = [
            (-20.0, -2.0),
            (20.0, -2.0),
            (18.0, 5.0),
            (10.0, HINGE + 2.0),
            (6.0, HINGE + 5.0),
            (-6.0, HINGE + 5.0),
            (-10.0, HINGE + 2.0),
            (-18.0, 5.0),
        ]
        near = [(x, side * 38.0, z) for x, z in outline]
        far = [(x, side * 43.0, z) for x, z in outline]
        if side < 0:
            near, far = far, near
        saddle.face(near, 0)
        saddle.face(far[::-1], 0)
        for i in range(len(outline)):
            j = (i + 1) % len(outline)
            saddle.face([near[i], far[i], far[j], near[j]], 2 if i in (2, 3, 4) else 0)
    suffix = str(finish) if finish else ""
    return {"InsetRace": race, "DeckSaddle" + suffix: saddle, "DeckCover" + suffix: leaf}


def cover_scales(geometry, pitch):
    # Two deck leaves close around the rotating head. Bound its swept cross-section at the cover plane.
    reach, depth = geometry["reach"], geometry["depth"]
    c, s = math.cos(pitch), math.sin(pitch)
    corners = [
        (x * c - z * s, x * s + z * c)
        for x, z in ((-reach, -depth), (reach, -depth), (reach, depth), (-reach, depth))
    ]
    threshold = -HINGE - 0.4
    candidates = list(corners)
    for i, (x, z) in enumerate(corners):
        q, h = corners[i - 1]
        if (h - threshold) * (z - threshold) < 0:
            candidates.append((q + (x - q) * (threshold - h) / (z - h), threshold))

    def opening(side):
        edge = max(side * x - 10 * max(0, z - threshold) for x, z in candidates)
        return max(0.002, min(1.0, 1.0 - max(0, edge + 1.2) / LEAF))

    return opening(1), opening(-1)


def station_frames(layout, survey):
    result = {}
    for seat in layout["seats"][:60]:
        n = seat["name"]
        fitted = survey[n]
        dx, dy, z = fitted["plane"]
        normal = np.array([-dx, -dy, 1.0])
        normal /= np.linalg.norm(normal)
        angle = math.radians(seat["yaw"])
        forward = np.array([math.cos(angle), math.sin(angle), 0.0])
        forward -= normal * forward.dot(normal)
        forward /= np.linalg.norm(forward)
        axes = np.column_stack((forward, np.cross(normal, forward), normal))
        scale = fitted["upper_scale"]
        result[n] = dict(
            center=[*fitted["xy"], z],
            axes=axes.tolist(),
            upper_scale=scale,
            metres_per_unit=0.4 * layout["length_m"] / 1360 * scale,
            rim_fit_max_m=fitted["max_error_m"],
        )
    return result


def rotation(matrix):
    # All authored seats face within a few degrees of the bow.
    w = math.sqrt(1.0 + np.trace(matrix)) / 2
    xyz = np.array([matrix[2, 1] - matrix[1, 2], matrix[0, 2] - matrix[2, 0], matrix[1, 0] - matrix[0, 1]]) / (
        4 * w
    )
    return [*xyz, w]
