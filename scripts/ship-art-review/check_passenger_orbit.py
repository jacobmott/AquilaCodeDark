"""Check actual player-camera poses against every visible carrier mesh in the accepted GLB."""
import csv
import json

import numpy as np

from carrier_camera_envelope import NORMALS, WIDTH, sections, visible_triangles


def eye_clearance(points, profiles):
    clearance = np.full(len(points), np.inf)
    yz = points[:, 1:] @ NORMALS.T
    for index, limits in profiles:
        cap = np.maximum(index * WIDTH - points[:, 0], points[:, 0] - (index + 1) * WIDTH)
        clearance = np.minimum(clearance, np.maximum(cap, (yz - limits).max(1)))
    return clearance


def segment_contacts(start, end, profiles, padding):
    # Two endpoints outside a convex section can still have a segment through it.
    axes = np.concatenate(([[1., 0., 0.], [-1., 0., 0.]], np.column_stack((np.zeros(len(NORMALS)), NORMALS))))
    orig, direction = start @ axes.T, (end - start) @ axes.T
    hit = np.zeros(len(start), dtype=bool)
    positive, negative = direction > 1.e-9, direction < -1.e-9
    for index, limits in profiles:
        bound = np.r_[[(index + 1) * WIDTH, -index * WIDTH], limits] + padding
        room = bound - orig
        t = np.divide(room, direction, out=np.zeros_like(room), where=positive | negative)
        enter = np.maximum(0., np.where(negative, t, -np.inf).max(1))
        leave = np.minimum(1., np.where(positive, t, np.inf).min(1))
        hit |= (enter <= leave) & ~((~(positive | negative)) & (room < 0.)).any(1)
    return hit


def mesh_crossings(faces, start, end, possible):
    lo, hi = faces.min(1), faces.max(1)
    buckets = {}
    for i in range(int(np.floor(lo[:, 0].min() / WIDTH)), int(np.floor(hi[:, 0].max() / WIDTH)) + 1):
        buckets[i] = np.flatnonzero((hi[:, 0] >= i * WIDTH) & (lo[:, 0] <= (i + 1) * WIDTH))
    crossed = np.zeros(len(start), dtype=bool)
    for j in np.flatnonzero(possible):
        a, b = start[j], end[j]
        low, high = np.minimum(a, b), np.maximum(a, b)
        bins = [buckets[k] for k in range(int(np.floor(low[0] / WIDTH)), int(np.floor(high[0] / WIDTH)) + 1) if k in buckets]
        if not bins:
            continue
        idx = np.unique(np.concatenate(bins))
        tri = faces[idx[(lo[idx] <= high).all(1) & (hi[idx] >= low).all(1)]]
        edge1, edge2 = tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0]
        h = np.cross(b - a, edge2)
        determinant = (edge1 * h).sum(1)
        use = np.abs(determinant) > 1.e-8
        inv = np.divide(1., determinant, where=use, out=np.zeros_like(determinant))
        delta = a - tri[:, 0]
        q = np.cross(delta, edge1)
        u, v, t = inv * (delta * h).sum(1), inv * (q * (b - a)).sum(1), inv * (q * edge2).sum(1)
        crossed[j] = (use & (u >= 0.) & (v >= 0.) & (u + v <= 1.) & (t > 0.) & (t <= 1.)).any()
    return crossed


def check_ride(run, require_clear=True):
    results = {}
    for ship in ("Delta", "Glacier"):
        faces = visible_triangles(ship)
        profiles = list(sections(faces))
        with (run / f"{ship.lower()}-passenger-orbit.csv").open(encoding="utf-8-sig", newline="") as stream:
            rows = list(csv.DictReader(stream))
        def col(name):
            return np.array([float(row[name]) for row in rows])

        def vectors(prefix):
            return np.column_stack([col(prefix + "_" + axis) for axis in "xyz"])

        eyes = vectors("eye")
        clearance = eye_clearance(eyes, profiles)
        center = eyes + col("near")[:, None] * vectors("fwd")
        right = col("half_width")[:, None] * vectors("right")
        up = col("half_height")[:, None] * vectors("up")
        corners = np.vstack([eye_clearance(center + x * right + y * up, profiles) for x in (-1, 1) for y in (-1, 1)])
        trip = col("trip")
        same = (trip[:-1] == trip[1:]) & (np.diff(col("step")) == 1)
        contacts = same & segment_contacts(eyes[:-1], eyes[1:], profiles, 0.)
        crossed = mesh_crossings(faces, eyes[:-1], eyes[1:], contacts)
        outside = col("focus_depth") > 80.
        forward = vectors("fwd")
        turn = np.degrees(np.arccos(np.clip((forward[1:] * forward[:-1]).sum(1), -1., 1.)))
        moving_frames = [int((same & (trip[1:] == i) & (turn > .1)).sum()) for i in range(3)]
        result = dict(frames=len(rows), trips=len(set(trip)), visible_triangles=len(faces), sections=len(profiles),
                      frames_turning_by_trip=moving_frames,
                      exterior_flight_frames=int(outside.sum()), eye_inside=int((clearance <= 0.).sum()),
                      near_corners_inside=int((corners <= 0.).sum()), minimum_eye_clearance_m=float(clearance.min()),
                      minimum_corner_clearance_m=float(corners.min()), frame_paths=int(same.sum()),
                      frame_paths_inside=int(contacts.sum()), rendered_mesh_crossings=int(crossed.sum()),
                      crossings_with_shuttle_outside=int((crossed & outside[1:] & outside[:-1]).sum()),
                      eye_inside_with_shuttle_outside=int(((clearance <= 0.) & outside).sum()))
        if any(set(col("leg")[trip == i]) != {1., 2., 3.} for i in (0., 1., 2.)) or result["trips"] != 3:
            raise ValueError(f"Incomplete flight record for {ship}")
        if min(moving_frames) < 40:
            raise ValueError(f"Passenger inputs did not turn the player camera on every {ship} flight")
        results[ship] = result
    (run / "whole-carrier-checks.json").write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    if require_clear and any(r["eye_inside"] or r["near_corners_inside"] or r["frame_paths_inside"]
                             or r["minimum_eye_clearance_m"] < 4.9 for r in results.values()):
        raise ValueError(f"Exterior camera crossed the full carrier boundary: {results}")
    return results
