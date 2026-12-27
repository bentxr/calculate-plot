#!/usr/bin/env python3
"""Write tests/oracle/proj3d.json: the projection of matplotlib 3.11.2's Axes3D (get_proj) for views of every kind (each vertical
axis, rolls, elevations beyond the poles, focal lengths, orthographic, box aspects, limits of any size and reversed), its viewing
axes, and what proj_transform makes of a point alone and of several; and art3d._norm_angle.

  tools/oracle/.venv/bin/python -I tools/oracle/make_proj3d_oracle.py
"""
import json
import pathlib

import numpy as np
import matplotlib

matplotlib.use("agg")
import matplotlib.pyplot as plt  # noqa: E402
from mpl_toolkits.mplot3d import art3d, proj3d  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parents[2]
assert matplotlib.__version__ == "3.11.2"
rng = np.random.default_rng(2401)


def h(values):
    return [float.hex(float(v)) for v in np.ravel(values)]


views = []
fig = plt.figure()
ax = fig.add_subplot(projection="3d")
for i in range(400):
    elev, azim, roll = (30, -60, 0) if i == 0 else (float(rng.choice([0, 90, -90, 180, 45])), float(rng.choice([0, 90, -45, 180])), float(rng.choice([0, 90, -30]))) if i % 8 == 1 else rng.uniform(-400, 400, 3)
    if i % 3 == 0:
        roll = 0
    ax.view_init(elev=elev, azim=azim, roll=roll, vertical_axis="xyz"[int(rng.integers(3))] if i else "z")
    if i % 4 == 3:
        ax.set_proj_type("ortho")
    else:
        ax.set_proj_type("persp", focal_length=None if i % 4 == 0 else float(rng.uniform(0.1, 5)))
    aspect = None if i % 5 < 2 else rng.uniform(0.2, 6, 3)
    zoom = 1 if i % 3 else float(rng.uniform(0.3, 2))
    ax.set_box_aspect(aspect, zoom=zoom)
    scale = 10.0 ** rng.integers(-6, 7)
    limits = [0, 1] * 3 if i == 0 else [v for _ in range(3) for v in rng.uniform(-1, 1, 2) * scale]
    for k, name in enumerate("xyz"):
        getattr(ax, f"set_{name}lim")(limits[2 * k], limits[2 * k + 1])
    limits = ax._get_scaled_limits()
    M = ax.get_proj()
    points = rng.uniform(-1.5, 1.5, (int(rng.integers(2, 6)), 3)) * scale
    views.append({"elev": h(ax.elev)[0], "azim": h(ax.azim)[0], "roll": h(ax.roll)[0], "vertical": int(ax._vertical_axis),
                  "focal": h(ax._focal_length)[0], "box": h(ax._box_aspect), "limits": h(limits), "M": h(M),
                  "axes": h([ax._view_u, ax._view_v, ax._view_w]), "points": h(points),
                  "projected": h(np.transpose(proj3d.proj_transform(*points.T, M))),
                  "alone": h(np.ravel(proj3d.proj_transform(*points[:1].T, M)))})
angles = [0, 180, -180, 360, 540, -540, 1e-17, -1e-17, 179.99999999999997, *rng.uniform(-2000, 2000, 60)]
out = {"views": views, "angles": [h([a, art3d._norm_angle(a)]) for a in angles]}
(ROOT / "tests/oracle/proj3d.json").write_text(json.dumps(out, separators=(",", ":")) + "\n")
print(len(views), "views")
