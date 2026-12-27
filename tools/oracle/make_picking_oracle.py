#!/usr/bin/env python3
"""Records what matplotlib's artists contain (Artist.contains of the lines, collections, patches and images that are an Axes'
children) for positions of the pointer on figures of the corpus, on an emulated Qt canvas as make_navigation_oracle.py. Half
of the positions are random, half are near a vertex or an offset of an artist. Writes tests/oracle/picking.json: for each
position, [axes, child, indices] of each artist that contains it; and for some regions, which points Path.contains_points
finds inside.

  LC_ALL=C.UTF-8 MPL_IGNORE_SYSTEM_FONTS=1 tools/oracle/.venv/bin/python -I tools/oracle/make_picking_oracle.py
"""
import json
import pathlib
import random
import resource
import sys
import warnings

resource.setrlimit(resource.RLIMIT_AS, (4 << 30, 4 << 30))
HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import make_figures  # noqa: E402
import make_navigation_oracle as nav  # noqa: E402
import numpy as np  # noqa: E402
from matplotlib import collections, image, lines, patches  # noqa: E402
from matplotlib.path import Path  # noqa: E402

KINDS = (lines.Line2D, collections.Collection, patches.Patch, image.AxesImage)
WANTED = ("plot_", "scatter_", "bar", "hist", "step", "errorbar", "stem", "imshow", "pcolor", "matshow", "contour", "hexbin", "quiver",
          "barbs", "fill", "vlines", "hlines", "eventplot", "pie", "polar_", "log_", "twin", "tripcolor", "stairs", "boxplot", "dates")
CANVASES = [(640, 480, 1.0), (500, 420, 2.0)]
EACH = 30


def near(rng, ax):
    """A pixel by a vertex or an offset of one of the children, or None"""
    found = [a for a in ax.get_children() if isinstance(a, KINDS[:3]) and a is not ax.patch]
    if not found:
        return None
    a = rng.choice(found)
    if isinstance(a, collections.Collection) and len(a.get_offsets()) > 1:
        points = a.get_offset_transform().transform(np.ma.filled(a.get_offsets(), np.nan))
    elif isinstance(a, collections.Collection):
        paths = a.get_paths()
        if not paths:
            return None
        points = a.get_transform().transform_path(rng.choice(paths)).vertices
    else:
        points = a.get_transform().transform_path(a.get_path()).vertices
    points = points[np.isfinite(points).all(axis=1)]
    return None if len(points) == 0 else points[rng.randrange(len(points))]


def main():
    cases = sorted(d.name for d in make_figures.FIGURES.iterdir() if d.name.startswith(WANTED))
    rng = random.Random(20)
    out, skipped = [], []
    for case in cases:
        width, height, ratio = CANVASES[len(out) % 2]
        try:
            fig, canvas, _ = nav.setup(case, width, height, ratio)
        except Exception as e:  # (a figure that a canvas of another kind cannot draw)
            skipped.append(f"{case}: {type(e).__name__}")
            continue
        axes = fig.get_axes()
        if not axes:
            continue
        points, hits = [], []
        for k in range(EACH):
            at = near(rng, rng.choice(axes)) if k % 2 else None
            if at is None:
                p = (rng.uniform(0, width), rng.uniform(0, height))
            else:
                p = (at[0] / ratio + rng.uniform(-6, 6), canvas.get_width_height()[1] - at[1] / ratio + rng.uniform(-6, 6))
            p = (round(p[0], 2), round(p[1], 2))
            event = nav.event(canvas, "motion_notify_event", p, None, None)
            here = []
            with warnings.catch_warnings():
                warnings.simplefilter("ignore")
                for a, ax in enumerate(axes):
                    for c, child in enumerate(ax._children):
                        if isinstance(child, KINDS) and not child.get_animated():  # (a canvas does not draw those)
                            inside, info = child.contains(event)
                            if isinstance(child, patches.Patch) and child.get_path()._interpolation_steps > 1:
                                # (contains forgets that such a path is curved by a polar Axes: here, the region drawn)
                                drawn = child.get_transform().transform_path(child.get_path())
                                inside = drawn.contains_point((event.x, event.y), radius=child._process_radius(None))
                            if inside:
                                here.append([a, c, [int(i) for i in info.get("ind", [])]])
            points.append(p)
            hits.append(here)
        out.append({"case": case, "width": width, "height": height, "ratio": ratio, "points": points, "hits": hits})
    # Path.contains_points, for regions of 3 to 12 corners that may cross themselves, some on whole pixels as the points
    regions = []
    for k in range(60):
        at = (lambda: float(rng.randrange(20))) if k % 2 else (lambda: round(rng.uniform(0, 20), 3))
        corners = [(at(), at()) for _ in range(3 + k % 10)]
        points = [(at(), at()) for _ in range(40)]
        inside = Path(corners).contains_points(points)
        regions.append({"corners": corners, "points": points, "inside": [int(i) for i in inside]})
    path = HERE.parents[1] / "tests" / "oracle" / "picking.json"
    path.write_text(json.dumps({"_note": "matplotlib 3.11.2 Artist.contains (tools/oracle/make_picking_oracle.py)", "cases": out, "regions": regions},
                               separators=(",", ":")).replace('{"case"', '\n{"case"') + "\n")
    print(len(out), "figures,", sum(len(h) for c in out for h in c["hits"]), "hits of", sum(len(c["points"]) for c in out), "positions ->", path)
    print("skipped:", *skipped, sep="\n  ")


if __name__ == "__main__":
    main()
