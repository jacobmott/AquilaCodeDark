"""Check packaged camera samples against the accepted pressure hull and the playable hangar void."""
import csv
from functools import lru_cache
import json
import math
import re

import numpy as np

from camera_pressure_hull import pressure_geometry
from hangar_mesh import PORT, ROOT

HULLS = {"delta": "Delta", "glacier": "Glacier"}


@lru_cache(maxsize=2)
def geometry(slug):
    ship = HULLS[slug]
    approved = json.loads((ROOT / "Docs/Testing/native-lower-hangar.json").read_bytes())["source_checks"][ship]["clean_source"]
    pos, idx = pressure_geometry(ship, approved)
    points = (np.column_stack((pos[:, 0], -pos[:, 2], pos[:, 1])) - PORT[ship]) * (-1., -1., 1.)
    faces = points[idx.reshape(-1, 3)]
    stations = (ROOT / "native/Aquila/Source/Aquila/AquilaCarrierStations.inl").read_text()
    deck = np.array([list(map(float, row.split(","))) for row in re.findall(r"CARRIER_STATION\("+ship+r",([^)]*)\)", stations)])
    return faces, faces.min(1), faces.max(1), deck, approved


def in_hangar(deck, x, depth, z):
    if z < 0. or depth < 0.:
        return False
    if depth <= 58. and abs(x) <= 42. and z <= (40. if depth < 36. else 32.):
        return True
    if 58. <= depth <= 82. and abs(x) <= 73. and z <= 32.:
        return True
    for left, right in zip(deck, deck[1:]):
        if not left[0] <= x <= right[0]:
            continue
        # Intersect the same authored facets independently, using plane equations.
        a = np.array((left[0], left[1], left[3]))
        b = np.array((right[0], right[1], right[3]))
        c = np.array((right[0], right[2], right[4]))
        d = np.array((left[0], left[2], left[4]))
        for triangle in ((a, b, c), (a, c, d)):
            t = np.array(triangle)
            edge = np.roll(t, -1, axis=0) - t
            if np.all(edge[:, 0]*(depth-t[:, 1])-edge[:, 1]*(x-t[:, 0]) >= -1.e-7):
                normal = np.cross(t[1]-t[0], t[2]-t[0])
                return z <= t[0, 2]-(normal[0]*(x-t[0, 0])+normal[1]*(depth-t[0, 1]))/normal[2]
    return False


def in_pressure_hull(slug, x, depth, z):
    faces, low, high, deck, _ = geometry(slug)
    if in_hangar(deck, x, depth, z):
        return False
    # A submillimetre horizontal bias avoids counting a ray exactly along two welded edges.
    x += .000013
    depth += .000019
    f = faces[(low[:, 0] <= x) & (x <= high[:, 0]) & (low[:, 1] <= depth) & (depth <= high[:, 1]) & (high[:, 2] > z)]
    u, v = f[:, 1]-f[:, 0], f[:, 2]-f[:, 0]
    dx, dy = x-f[:, 0, 0], depth-f[:, 0, 1]
    det = u[:, 0]*v[:, 1]-u[:, 1]*v[:, 0]
    finite = np.abs(det) > 1.e-10
    s = (dx*v[:, 1]-dy*v[:, 0])/np.where(finite, det, 1.)
    t = (u[:, 0]*dy-u[:, 1]*dx)/np.where(finite, det, 1.)
    intersects = finite & (s>=0.) & (t>=0.) & (s+t<1.) & (f[:, 0, 2]+s*u[:, 2]+t*v[:, 2]>z)
    return bool(np.sign(det[intersects]).sum() > 0)


def check_run(run, *, require_clear=True):
    results = {}
    for slug in HULLS:
        if not in_pressure_hull(slug, 12.4, 144.7, 90.3):
            raise ValueError(f"Deep carrier sample outside the source pressure hull: {slug}")
        for stage in ("berth", "departure"):
            name = f"{slug}-{stage}"
            with (run / f"{name}-orbits.csv").open(encoding="utf-8-sig", newline="") as stream:
                rows = list(csv.DictReader(stream))
            if len(rows) != 648:
                raise ValueError(f"Missing camera sweep samples: {name}")
            counts = {}
            for prefix in ("request", "eye"):
                inside = [row for row in rows if in_pressure_hull(slug, *(float(row[f"{prefix}_{field}"]) for field in ("x", "depth", "z")))]
                counts[prefix+"_inside"] = len(inside)
                if prefix=="eye" and inside:
                    counts["first_penetration"] = inside[0]
            corners_inside=0
            side_entries=0
            for row in rows:
                yaw,pitch=map(math.radians,(float(row["yaw"]),float(row["pitch"])))
                cy,sy,cp,sp=math.cos(yaw),math.sin(yaw),math.cos(pitch),math.sin(pitch)
                forward=np.array((cp*cy,-cp*sy,sp))
                eye=np.array([float(row["eye_"+k]) for k in ("x","depth","z")])
                center=eye+float(row["near_m"])*forward
                right=float(row["half_width"])*np.array((-sy,-cy,0.))
                up=float(row["half_height"])*np.array((-sp*cy,sp*sy,cp))
                corners_inside+=sum(in_pressure_hull(slug,*point) for point in (center+right+up,center+right-up,center-right+up,center-right-up))
                if stage=="departure" and in_hangar(geometry(slug)[3],*eye):
                    wanted=np.array([float(row["request_"+k]) for k in ("x","depth","z")])
                    focus=wanted+float(row["range"])*forward
                    gate=focus+(eye-focus)*(-focus[1]/(eye[1]-focus[1]))
                    side_entries+=int(focus[1]>=0. or abs(gate[0])>42. or not 0.<gate[2]<32.)
            counts["near_corners_inside"]=corners_inside
            counts["side_wall_entries"]=side_entries
            results[name] = dict(samples=len(rows), **counts)
    (run/"carrier-volume-checks.json").write_text(json.dumps(results,indent=2)+"\n",encoding="utf-8")
    if require_clear and any(x["eye_inside"] or x["near_corners_inside"] or x["side_wall_entries"] or not x["request_inside"] for x in results.values()):
        raise ValueError(f"Camera entered the authored carrier hull. Inspect {run/'carrier-volume-checks.json'}")
    return results


def check_turn_path(run, *, require_stop=True):
    """Compare the moving departure camera with the original mesh and flight-deck volume."""
    checks = {}
    for slug in HULLS:
        with (run / f"{slug}-turn.csv").open(encoding="utf-8-sig", newline="") as stream:
            path = list(csv.DictReader(stream))
        with (run / f"{slug}-departure-orbits.csv").open(encoding="utf-8-sig", newline="") as stream:
            lens = next(csv.DictReader(stream))
        near, width, height = (float(lens[k]) for k in ("near_m", "half_width", "half_height"))
        deck = geometry(slug)[3]

        def forbidden(pos):
            return in_hangar(deck, *pos) or in_pressure_hull(slug, *pos)

        def position(row, prefix):
            return np.array([float(row[prefix + k]) for k in ("_x", "_depth", "_z")])

        turns = [r for r in path if r["action"] == "turn"]
        holds = [r for r in path if r["action"] in ("hold", "mouse360")]
        if not turns or len(holds) != 9 or path[-1]["action"] != "past":
            raise ValueError(f"Incomplete departure orbit: {slug}")
        eyes_inside = corners_inside = 0
        between = {"turn": [0, 0], "zoom_out": [0, 0]}
        previous = position(path[0], "eye")
        for row in path:
            eye = position(row, "eye")
            yaw, pitch = (math.radians(float(row[k])) for k in ("yaw", "pitch"))
            cy, sy, cp, sp = math.cos(yaw), math.sin(yaw), math.cos(pitch), math.sin(pitch)
            center = eye + near * np.array((cp * cy, -cp * sy, sp))
            right = width * np.array((-sy, -cy, 0.))
            up = height * np.array((-sp * cy, sp * sy, cp))
            eyes_inside += int(forbidden(eye))
            corners_inside += sum(forbidden(center + x * right + y * up) for x in (-1, 1) for y in (-1, 1))
            if row["action"] in between:
                counts = between[row["action"]]
                divisions = int(math.ceil(np.linalg.norm(eye - previous) / 2.))
                for i in range(1, divisions):
                    counts[0] += 1
                    counts[1] += int(forbidden(previous + (eye - previous) * (i / divisions)))
            previous = eye
        radius = float(path[0]["range"])
        stop = turns[-1]
        reverse = next(r for r in path if r["action"] == "reverse")
        def angle_delta(a, b):
            return (float(b["yaw"]) - float(a["yaw"]) + 180.) % 360. - 180.

        result = dict(
            samples=len(path), turns=len(turns), radius_m=radius,
            flight_m=float(np.linalg.norm(position(stop, "focus") - position(path[0], "focus"))),
            max_turn_radius_change_m=max(abs(float(r["range"]) - radius) for r in turns),
            held_eye_motion_m=max(float(np.linalg.norm(position(r, "eye") - position(stop, "eye"))) for r in holds),
            first_reverse_deg=angle_delta(holds[-1], reverse), wide_radius_m=float(path[-1]["range"]),
            past_contact_deg=angle_delta(stop, path[-1]), eye_inside=eyes_inside, near_corners_inside=int(corners_inside),
            between_turn_samples=between["turn"][0], between_turn_inside=between["turn"][1],
            between_wheel_samples=between["zoom_out"][0], between_wheel_inside=between["zoom_out"][1],
        )
        if require_stop and (eyes_inside or corners_inside or any(inside for _, inside in between.values()) or result["flight_m"] <= 5.
                or result["max_turn_radius_change_m"] > .03 or result["held_eye_motion_m"] > .04
                or abs(result["first_reverse_deg"] + 3.) > .03 or abs(result["wide_radius_m"] - 3000.) > .05
                or abs(result["past_contact_deg"] - 45.) > .05):
            raise ValueError(f"Departure orbit failed: {slug}, {result}")
        checks[slug] = result
    (run / "turn-path-checks.json").write_text(json.dumps(checks, indent=2) + "\n", encoding="utf-8")
    return checks
