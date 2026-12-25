#!/usr/bin/env python3
"""tests/oracle/regions.json: polygons and points, and which of the points matplotlib's Path.contains_points says are inside.

  MPL_IGNORE_SYSTEM_FONTS=1 tools/oracle/.venv/bin/python -I tools/oracle/make_regions_oracle.py
"""
import json
import pathlib
import random

import numpy as np
from matplotlib.path import Path

OUT = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "regions.json"


def main():
    rng = random.Random(1510)
    # corners on a grid of halves, where many points fall on the edges and corners; and elsewhere
    grid = lambda: rng.randint(-6, 6) / 2
    free = lambda: rng.uniform(-3, 3)
    points = [(grid(), grid()) for _ in range(120)] + [(free(), free()) for _ in range(60)]
    points += [(np.nan, 0.0), (0.0, np.nan), (np.inf, 0.0), (0.0, -np.inf), (-0.0, 0.0), (0.0, -0.0)]
    polygons = [[(0, 0), (1, 0), (1, 1), (0, 1)], [(0, 0), (1, 0), (1, 1), (0, 1), (0, 0)], [(0, 1), (1, 1), (1, 0), (0, 0)], [(0, 0), (2, 2), (2, 0), (0, 2)],
                [(0, 0), (1, 1), (2, 2)], [(-3, -3), (3, -3), (0, 3)], [(1, 1), (1, 1), (1, 1)]]
    for _ in range(80):
        coordinate = rng.choice([grid, free])
        polygons.append([(coordinate(), coordinate()) for _ in range(rng.randint(3, 12))])
    inside = [Path(p).contains_points(points).astype(int).tolist() for p in polygons]
    OUT.write_text(json.dumps({"points": [[float(v).hex() for v in p] for p in points],
                               "regions": [{"polygon": [[float(v) for v in c] for c in p], "inside": "".join(map(str, i))} for p, i in zip(polygons, inside)]},
                              separators=(",", ":")) + "\n")
    print(len(polygons), "polygons,", sum(map(sum, inside)), "of", len(polygons) * len(points), "inside")


main()
