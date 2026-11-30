"""Fit and check Glacier's middle crossing with its two original sockets fixed."""
from collections import Counter
from hashlib import sha256
from itertools import product
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

sys.path.insert(0, str(Path(__file__).resolve().parent))
import glacier_whole_review as review
from glacier_whole_review import arch, stern


ROUND = 256
OUT = arch.ART / "glacier-middle-crossing-r256/glacier-tongue"
NATIVE = OUT / "glacier-middle-crossing.blend"
EXCHANGE = NATIVE.with_suffix(".glb")
PARENT = review.SOURCES["working"]
PROOF = review.TESTS / "research-battleship-glacier-whole-review.json"
BRIDGE = arch.CROSSINGS[0]
ROOT_END, TIP_START = .16, .92
# The artwork's clear sector begins below the passage and ends at the blade.
# Leave the shuttle, its glow, the small antenna and the blade edge outside.
PAINTED_GAP = [(683, 542, 565), (700, 535, 567), (719, 532, 565), (740, 533, 563),
               (759, 533, 557), (778, 532, 544), (791, 532, 536)]


def rings_and_faces(ends, rise, crest, thickness, sweep, lift_start, sweep_crest):
    start, end = ends
    stations = np.unique(np.round(np.r_[0., ROOT_END, sweep_crest, .84, np.linspace(ROOT_END, TIP_START, 30),
                                          np.linspace(lift_start, crest, 9), np.linspace(crest, TIP_START, 9), 1.], 7))
    sides = len(start)
    rings = []
    for t in stations:
        ring = start + t * (end-start)
        if ROOT_END < t < TIP_START:
            # Ease the full octagonal section into a narrower central span.
            blend = smooth(min((t-ROOT_END)/(.54-ROOT_END), (TIP_START-t)/(TIP_START-.54)))
            center = ring.mean(axis=0)
            ring = center + (ring-center) * (1 + blend * (thickness-1))
            lift = eased_ramp(min((t-lift_start)/(crest-lift_start), (TIP_START-t)/(TIP_START-crest)))
            ring[:,2] += rise * lift
            # Sweep the middle fore or aft. Fade before the outer plan witness.
            if t < .84:
                u = min((t-ROOT_END)/(sweep_crest-ROOT_END), (.84-t)/(.84-sweep_crest))
                ring[:, 0] -= sweep*smooth(u)
        rings.append(ring)
    faces = [list(reversed(range(sides)))]
    for i in range(len(rings)-1):
        a, b = i*sides, (i+1)*sides
        for j in range(sides):
            k = (j+1) % sides
            faces.extend(((a+j, a+k, b+k), (a+j, b+k, b+j)))
    faces.append(list(range((len(rings)-1)*sides, len(rings)*sides)))
    return np.array(rings), faces, stations


def smooth(u):
    u = max(0., min(1., u))
    return u*u*(3-2*u)


def eased_ramp(u):
    # A constant grade through most of the flight, with rounded transitions.
    u = max(0., min(1., u))
    ease = .18
    if u < ease:
        return u*u / (2*ease*(1-ease))
    if u > 1-ease:
        return 1 - (1-u)**2 / (2*ease*(1-ease))
    return (u-ease/2)/(1-ease)


def trial_mesh(ends, row):
    return rings_and_faces(ends, row["rise_m"], row["crest"], row["section_fraction"],
                           row["aft_sweep_m"], row["lift_start"], row["sweep_crest"])


def parent_ends():
    obj = arch.obj(BRIDGE)
    if len(obj.data.vertices) != 16 or len(obj.data.polygons) != 10:
        raise ValueError("The source no longer has two octagonal caps")
    return np.split(arch.points(obj), 2)


def tree(rings, faces):
    return BVHTree.FromPolygons(rings.reshape(-1, 3).tolist(), faces)


def named_trees():
    return {o.name: arch.tree(o.name) for o in bpy.context.scene.objects
            if o.type == "MESH" and not o.hide_render and o.name != BRIDGE}


def column_points(rows):
    return [(x+.5, y+.5) for x, first, last in rows for y in range(first, last+1)]


def painted_grid(step, offset):
    xp, tops, bottoms = np.array(PAINTED_GAP).T
    cols = [(x, int(np.ceil(np.interp(x, xp, tops))), int(np.floor(np.interp(x, xp, bottoms))))
            for x in range(int(xp[0])+offset, int(xp[-1])+1, step)]
    return [(x+.5, y+.5) for x, top, bottom in cols for y in range(top+offset%2, bottom+1, step)]


def sample_sets():
    painted = arch.read(arch.ROOT / review.EARLIER["measurements"]["path"])["editable"]["views"]["painting"]["rows"]
    xs, tops, bottoms = np.array([(m["source_x"], m["source_roof"], m["source_floor"]) for m in painted]).T
    glass = [(x, (1-f)*np.interp(x,xs,tops) + f*np.interp(x,xs,bottoms))
             for x in range(int(xs[0]), int(xs[-1])+1, 3) for f in (.24,.5,.76)]
    room = [(x+.5, y+.5) for x in range(642,696,4) for y in range(502,529,4)]
    sets = {k: (k, column_points(rows)) for k, rows in review.SKY.items()}
    sets.update(fit_field=("painting", painted_grid(5, 0)), reserve_field=("painting", painted_grid(4, 2)),
                glass=("painting", glass), room=("painting", room))
    return sets


def prepare_rays(sets, others):
    prepared = {}
    for key, (frame, points) in sets.items():
        view = arch.VIEWS[review.FRAMES[frame][0]]
        rays = []
        for x, y in points:
            origin = view.eye(x,y)
            nearest, surface = float("inf"), "sky"
            for name, target in others.items():
                depth = target.ray_cast(origin, view.direction)[3]
                if depth is not None and depth < nearest:
                    nearest, surface = depth, name
            rays.append((origin, view.direction, nearest, surface))
        prepared[key] = rays
    return prepared


def surfaces(candidate, rays):
    hits = []
    for origin, direction, other_depth, other in rays:
        distance = candidate.ray_cast(origin, direction)[3]
        hits.append(BRIDGE if distance is not None and distance < other_depth else other)
    return hits


def fit():
    arch.load(arch.ROOT / PARENT["native"]["path"])
    ends, others = parent_ends(), named_trees()
    rays = prepare_rays(sample_sets(), others)
    parent = arch.tree(BRIDGE)
    original = {key: surfaces(parent, sample) for key,sample in rays.items()}
    protected = {"glass": {arch.PASSAGE}, "room": {arch.HALL, "Port arrival · bulkhead lights and approach lamps"}}
    options = []
    for rise, crest, thickness, sweep, lift_start, sweep_crest in product(
            (12,18,24,30,36), (.58,.66,.74,.78), (1.,.80,.65), (-24,0,24,48,60), (.16,.32,.45), (.42,.56,.66)):
        if sweep == 0 and sweep_crest != .56:
            continue
        rings, faces, stations = rings_and_faces(ends, rise, crest, thickness, sweep, lift_start, sweep_crest)
        # End rings stay parallel. A monotonically advancing spine keeps
        # neighboring profiles from folding back through one another.
        forward = ends[1].mean(0)[:2] - ends[0].mean(0)[:2]
        if np.min(np.diff(rings.mean(axis=1)[:,:2] @ forward)) <= 0:
            continue
        candidate = tree(rings, faces)
        hits = {k: surfaces(candidate, rays[k]) for k in ("painting","port","stern","fit_field","glass","room")}
        lost = {k: sum(a in names and a != b for a,b in zip(original[k],hits[k],strict=True))
                for k,names in protected.items()}
        touches = sorted(name for name, surface in others.items() if candidate.overlap(surface))
        segments = np.diff(rings.mean(axis=1), axis=0)
        slope = np.max(np.abs(segments[:,2])/np.linalg.norm(segments[:,:2],axis=1))
        sky = {k: hits[k].count("sky") for k in ("painting","port","stern","fit_field")}
        valid = (not any(lost.values()) and touches == sorted((arch.SHELL, arch.BLADE))
                 and all(sky[k] >= original[k].count("sky") for k in ("port","stern")))
        options.append(dict(rise_m=rise, crest=crest, section_fraction=thickness, aft_sweep_m=sweep, lift_start=lift_start,
                            sweep_crest=sweep_crest,
                            sky=sky, lost=lost, touches=touches, valid=valid, max_grade=round(float(slope),4)))
    valid = [row for row in options if row["valid"]]
    if not valid:
        raise ValueError("No trial clears the attachment and visibility checks")
    # The traced sector decides between trials, with the old three columns
    # as a second check. The offset grid is scored only after this choice.
    selected = max(valid, key=lambda r: (r["sky"]["fit_field"], r["sky"]["painting"],
                                         -r["max_grade"], r["section_fraction"]))
    shape, faces, _ = trial_mesh(ends, selected)
    final_tree = tree(shape, faces)
    final = {k: dict(Counter(surfaces(final_tree, s))) for k,s in rays.items()}
    saved = dict(selected=selected, options=options, original={k:dict(Counter(v)) for k,v in original.items()},
                 selected_surfaces=final, painted_gap_trace=PAINTED_GAP, fixed_sleeves=[ROOT_END,TIP_START])
    arch.write(OUT/"shape-trials.json",saved)
    print("Selected", selected, "checks", final, flush=True)


def build():
    if NATIVE.exists() or EXCHANGE.exists():
        raise FileExistsError("The local crossing trial already exists")
    source = arch.ROOT / PARENT["native"]["path"]
    arch.load(source)
    obj = arch.obj(BRIDGE)
    trial = arch.read(OUT/"shape-trials.json")["selected"]
    rings, faces, _ = trial_mesh(parent_ends(), trial)
    mesh = bpy.data.meshes.new("Middle crossing with fixed sockets")
    mesh.from_pydata(rings.reshape(-1,3).tolist(), [], faces)
    for mat in obj.data.materials:
        mesh.materials.append(mat)
    mesh.update()
    obj.data = mesh
    bpy.context.view_layer.update()
    arch.export(EXCHANGE)
    bpy.ops.wm.save_as_mainfile(filepath=str(NATIVE), compress=True)
    stern.record("crossing-model", [NATIVE, EXCHANGE], [source, PROOF, stern.ORIGINAL],
                 dict(design=trial, fixed_sleeves=[ROOT_END,TIP_START]), directory=OUT, round_number=ROUND)


if __name__ == "__main__":
    for kind, record in PARENT.items():
        if sha256((arch.ROOT / record["path"]).read_bytes()).hexdigest() != record["sha256"]:
            raise ValueError("The reviewed source changed: "+kind)
    OUT.mkdir(parents=True, exist_ok=True)
    mode = sys.argv[sys.argv.index("--")+1]
    if mode == "render":
        stern.render((("trial", NATIVE),), directory=OUT, round_number=ROUND, crops=review.FRAMES)
    elif mode == "verify":
        from glacier_crossing_verify import verify
        verify()
    else:
        {"fit": fit, "build": build}[mode]()
