"""Verify the middle crossing on the reopened native scene and exchange model."""
from collections import Counter
from math import atan, degrees

import bpy
import numpy as np
from mathutils.kdtree import KDTree

from glacier_middle_crossing import (BRIDGE, EXCHANGE, NATIVE, OUT, PARENT, ROOT_END, TIP_START,
                                    arch, named_trees, parent_ends, review, sample_sets, trial_mesh)
from glacier_bow_verify import triangle_data
from glacier_stern_clearance import Surface, nearest_edges, nearest_vertices


def target_surface(name):
    item = arch.obj(name)
    item.data.calc_loop_triangles()
    return Surface(arch.points(item), np.array([p.vertices[:] for p in item.data.loop_triangles]))


def clearance(crossing, name):
    target = target_surface(name)
    if crossing.tree.overlap(target.tree):
        raise ValueError(f"Crossing intersects {name}")
    axis = target.xyz.mean(axis=0) - crossing.xyz.mean(axis=0)
    axis /= np.linalg.norm(axis)
    distance, witness = nearest_vertices(crossing, target, axis, 1e6)
    distance, reverse = nearest_vertices(target, crossing, -axis, distance, flipped=True)
    distance, witness = nearest_edges(crossing, target, axis, distance, reverse if reverse is not None else witness)
    if abs(np.linalg.norm(np.array(witness[0]) - witness[1])-distance) > .002:
        raise ValueError("Invalid nearest point pair")
    return round(distance, 4)


def attachments(ends, shape, stations):
    obj = arch.obj(BRIDGE)
    expected = shape.reshape(-1, 3)
    lookup = KDTree(len(expected))
    for index, p in enumerate(expected):
        lookup.insert(p, index)
    lookup.balance()
    xyz = arch.points(obj)
    matches = [lookup.find(p) for p in xyz]
    idx = np.array([m[1] for m in matches])
    if len(np.unique(idx)) != len(expected) or max(m[2] for m in matches) > .0005:
        raise ValueError("Saved mesh differs from the fitted cross sections")
    t = stations[idx//8]
    fixed = (t <= ROOT_END) | (t >= TIP_START)
    u = t[fixed,None]
    linear = ends[0][idx[fixed]%8]*(1-u) + ends[1][idx[fixed]%8]*u
    sleeve_error = np.linalg.norm(xyz[fixed]-linear, axis=1).max()
    if sleeve_error > .0005:
        raise ValueError("A protected sleeve moved")
    tree = arch.tree(BRIDGE)
    sockets = {}
    for name, target in named_trees().items():
        overlap = tree.overlap(target)
        if not overlap:
            continue
        face_ids = {a for a,_ in overlap}
        contact_stations = [t[v] for face in face_ids for v in obj.data.polygons[face].vertices]
        sockets[name] = [float(min(contact_stations)), float(max(contact_stations))]
    if sockets != {arch.SHELL: [0., ROOT_END], arch.BLADE: [TIP_START, 1.]}:
        raise ValueError(f"Unexpected contact outside the two fixed sleeves: {sockets}")
    vertices, triangles = triangle_data(obj)
    edges = Counter(tuple(sorted((int(t[i]), int(t[(i+1)%3])))) for t in triangles for i in range(3))
    if min(edges.values()) != 2 or max(edges.values()) != 2 or len(vertices)-len(edges)+len(triangles) != 2:
        raise ValueError("Saved crossing is not a closed, welded tube")
    crossing = target_surface(BRIDGE)
    line = np.diff(shape.mean(axis=1), axis=0)
    angle = np.max(abs(line[:,2])/np.linalg.norm(line[:,:2], axis=1))
    straight = np.linalg.norm(ends[1].mean(axis=0) - ends[0].mean(axis=0))
    return dict(cap_vertices=16, fixed_ring_vertices=int(len(np.unique(idx[fixed]))),
                max_sleeve_shift_m=round(float(sleeve_error),6), contacts=sockets, closed=True,
                fixed_lengths_m=[round(straight*ROOT_END,3), round(straight*(1-TIP_START),3)],
                max_centerline_slope_deg=round(degrees(atan(angle)),2),
                clearance_m={name:clearance(crossing,name) for name in (arch.COLLAR,arch.PASSAGE,arch.HALL)})


def additional_samples():
    sets = sample_sets()
    # Independent regions on the same drawings. The lower stern rectangle is
    # below the drawn lower crossing; a raised beam might close sky elsewhere.
    sets.update(port_below_door=("port", [(x+.5,y+.5) for x in range(920,988,4) for y in range(503,524,4)]),
                stern_below_lower_bridge=("stern", [(x+.5,y+.5) for x in range(517,574,4) for y in range(567,614,4)]),
                stern_lower_bridge=("stern", [(x+.5,y+.5) for x in range(511,579,4) for y in range(535,548,4)]))
    graph = bpy.context.evaluated_depsgraph_get()
    results = {}
    for key, (frame, points) in sets.items():
        view = arch.VIEWS[review.FRAMES[frame][0]]
        results[key] = [review.first_surface(view, x, y, graph) for x,y in points]
    return results, sets


def verify():
    design = arch.read(OUT/"shape-trials.json")
    arch.load(arch.ROOT / PARENT["native"]["path"])
    ends = parent_ends()
    shape, _, stations = trial_mesh(ends, design["selected"])
    saved = {}
    for kind, trial in (("native",NATIVE), ("exchange",EXCHANGE)):
        pair = {}
        for stage,path in (("working",arch.ROOT/PARENT[kind]["path"]), ("trial",trial)):
            captured = review.capture(path, kind=="native")
            witnesses, sets = additional_samples()
            captured["witnesses"] = witnesses
            if stage == "trial":
                captured["attachments"] = attachments(ends,shape,stations)
                for key, expected in design["selected_surfaces"].items():
                    if dict(Counter(witnesses[key])) != expected:
                        raise ValueError(f"Saved {kind} differs from the shape fit at {key}")
            pair[stage] = captured
        before, after = pair["working"], pair["trial"]
        a, b = before["mesh_sha256"], after["mesh_sha256"]
        if a.keys() != b.keys() or [n for n in a if a[n]!=b[n]] != [BRIDGE]:
            raise ValueError("A mesh other than the middle crossing changed")
        for key in ("openings","doorway","contacts","dimensions_m","painting_blade_tip_px","mesh_count"):
            if before["controls"][key] != after["controls"][key]:
                raise ValueError(f"Earlier hull check changed: {key}")
        if before["lighting"] != after["lighting"]:
            raise ValueError("Lighting changed")
        if before["views"]["stern"]["outlet_centers"] != after["views"]["stern"]["outlet_centers"]:
            raise ValueError("Stern outlet hidden")
        saved[kind]=pair
    for stage in ("working","trial"):
        a,b=(saved[kind][stage] for kind in ("native","exchange"))
        for k in ("views","witnesses","controls"):
            if a[k] != b[k]:
                raise ValueError(f"Reopened formats disagree at {stage} {k}")
    for k,a in saved["native"]["trial"]["attachments"]["clearance_m"].items():
        if abs(a-saved["exchange"]["trial"]["attachments"]["clearance_m"][k]) > .002:
            raise ValueError(f"Reopened clearances differ at {k}")
    traces = {}
    for key, (frame,points) in sets.items():
        pre,post=(saved["native"][stage]["witnesses"][key] for stage in ("working","trial"))
        traces[key] = dict(view=frame, pixels=points, working=dict(Counter(pre)), trial=dict(Counter(post)),
                           newly_clear=sum(a!="sky" and b=="sky" for a,b in zip(pre,post,strict=True)),
                           newly_covered=sum(a=="sky" and b!="sky" for a,b in zip(pre,post,strict=True)))
    arch.write(OUT/"reopened.json", dict(formats=saved, samples=traces))
