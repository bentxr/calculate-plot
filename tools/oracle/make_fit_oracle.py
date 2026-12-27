#!/usr/bin/env python3
"""tests/oracle/fit.json: what numpy.polyfit fits to points, and the curve that np.linspace and np.polyval make of it."""
import json
import pathlib
import warnings

import numpy as np

OUT = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "fit.json"


def main():
    r = np.random.default_rng(19)
    x = r.uniform(-3, 8, 60)
    days = 2461000.5 + np.arange(50) * 1.25
    cases = [
        ("a line", x, 2 * x - 1 + r.normal(size=60), 1),
        ("the mean", x, x + r.normal(size=60), 0),
        ("a parabola", x, x**2 - 3 * x + r.normal(size=60), 2),
        ("degree 5", x, np.sin(x), 5),
        ("degree 9", x, np.sin(x) + r.normal(size=60) / 10, 9),
        ("two points", np.array([1.0, 2.5]), np.array([3.0, -1.0]), 1),
        ("days", days, np.sin(days / 9), 1),
        ("days, too close for a parabola", days, np.sin(days / 9), 2),
        ("small numbers", x * 1e-20, x * 3e-20 + 1e-21, 1),
        ("large numbers", x * 1e30, x**3 * 3e30 + r.normal(size=60) * 1e30, 3),
        ("fewer points than terms", np.array([1.0, 2.0]), np.array([3.0, 5.0]), 3),
        ("one place", np.full(5, 2.0), np.arange(5.0), 1),
        ("one point", np.array([4.0]), np.array([7.0]), 1),
        ("many", r.normal(size=5000), r.normal(size=5000), 3),
    ]
    out = []
    for name, x, y, degree in cases:
        with warnings.catch_warnings(record=True) as warned:
            warnings.simplefilter("always")
            c = np.polyfit(x, y, degree)
        powers = np.vander(x, degree + 1)
        well = bool(np.linalg.cond(powers / np.sqrt((powers**2).sum(axis=0))) < 1e6)
        places = np.linspace(x.min(), x.max(), 200)
        out.append({"name": name, "degree": degree, "poor": bool(warned), "well": well, "x": [v.hex() for v in x.tolist()], "y": [v.hex() for v in y.tolist()], "coefficients": [v.hex() for v in c.tolist()],
                    "places": [v.hex() for v in places.tolist()], "values": [v.hex() for v in np.polyval(c, places).tolist()], "deviation": float(np.sqrt(np.mean((y - np.polyval(c, x)) ** 2))).hex()})
    OUT.write_text(json.dumps(out, separators=(",", ":")) + "\n")


if __name__ == "__main__":
    main()
