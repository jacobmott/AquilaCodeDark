"""Compare the source topology with shared normals across paint islands. No vertex welding in the export."""

import numpy as np


def blend(shell, tilt):
    m = shell.data
    (slot,) = [i for i, mat in enumerate(m.materials) if mat.name.startswith("tripo_")]
    tri = np.array([p.vertices[:] for p in m.polygons if p.material_index == slot], dtype=int)
    assert tri.shape[1] == 3
    xyz = np.asarray([v.co[:] for v in m.vertices])
    used, indices = np.unique(tri.flatten(), return_inverse=True)
    # Smooth a temporary geometry graph. Keep every original UV and material boundary.
    _, first, positions = np.unique(xyz[used].round(5), axis=0, return_index=True, return_inverse=True)
    pos = xyz[used[first]]
    cells = positions[indices].reshape((-1, 3))

    def normalized(a):
        return a / np.maximum(np.linalg.norm(a, axis=1)[:, None], 1.0e-12)

    def normals(p):
        a, b, c = p[cells].transpose(1, 0, 2)
        f = np.cross(b - a, c - a)
        n = np.zeros_like(p)
        for i in cells.T:
            np.add.at(n, i, f)
        return normalized(n)

    n = normals(pos)
    edges = np.unique(np.concatenate([cells[:, [i, (i + s) % 3]] for i in range(3) for s in (1, 2)]), axis=0)
    a, b = edges.T
    length = np.linalg.norm(pos[a] - pos[b], axis=1)
    w = np.exp(-((length / 0.90) ** 2)) * np.clip(((n[a] * n[b]).sum(1) - 0.30) / 0.55, 0, 1)
    den = np.bincount(a, w, minlength=len(pos))[:, None]

    def relax(v):
        t = np.zeros_like(pos)
        np.add.at(t, a, v[b] * w[:, None])
        return (t + v * 2) / (den + 2)

    if tilt:
        # Limit correction to the component normal to the skin. Pin rims and fitted dimensions.
        center = pos.copy()
        freeze = np.any((pos < pos.min(0) + 0.045) | (pos > pos.max(0) - 0.045), axis=1)
        boundary, counts = np.unique(
            np.sort(np.concatenate([cells[:, [i, (i + 1) % 3]] for i in range(3)]), axis=1),
            axis=0,
            return_counts=True,
        )
        freeze[boundary[counts != 2].flatten()] = True
        for _ in range(6):
            step = np.clip(((relax(pos) - pos) * n).sum(1), -0.035, 0.035)[:, None]
            pos[~freeze] += (0.7 * step * n)[~freeze]
        xyz[used] = pos[positions]
        m.vertices.foreach_set("co", xyz.astype("f").ravel())
        m.update()
        n = normals(pos)
        print("Maximum movement", np.linalg.norm(pos - center, axis=1).max(), flush=True)
    for _ in range(4):
        n = normalized(relax(n))
    previous = np.asarray([v.vector[:] for v in m.corner_normals])
    vertex_n = np.zeros_like(xyz)
    vertex_n[used] = n[positions]
    for f in m.polygons:
        if f.material_index == slot:
            f.use_smooth = True
            previous[list(f.loop_indices)] = vertex_n[list(f.vertices)]
    m.normals_split_custom_set(previous.tolist())
    m.update()
    if tilt:
        tree = m.materials[slot].node_tree
        p = tree.nodes.get("Principled BSDF")
        for name in ["Normal", "Metallic", "Roughness"]:
            for link in list(p.inputs[name].links):
                tree.links.remove(link)
        p.inputs["Metallic"].default_value = 0.36
        p.inputs["Roughness"].default_value = 0.32
