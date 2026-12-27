#!/usr/bin/env python3
"""Write tests/oracle/angles.json: the levels that the locators of mpl_toolkits.axisartist.angle_helper choose for many
ranges, and the labels its formatters give them (matplotlib 3.11.2).

  tools/oracle/.venv/bin/python -I tools/oracle/make_angles.py
"""
import json
import pathlib
import random

import matplotlib
from mpl_toolkits.axisartist import angle_helper as ah

assert matplotlib.__version__ == "3.11.2"
random.seed(23)
# Each limit of the tables of steps, just below it, on it and above it, in each unit
LIMITS = [1.5, 2.5, 3, 3.5, 4.5, 5, 5.5, 7, 8, 10, 11, 13, 14, 15, 18, 20, 21, 25, 36, 40, 45, 70, 120, 270, 520]
KINDS = {"HMS": (15, 3600), "HM": (15, 60), "H": (15, 1), "DMS": (1, 3600), "DM": (1, 60), "D": (1, 1)}
cases = []
for kind, (unit, threshold) in KINDS.items():
    ranges = []
    for part in {1, 60, threshold}:
        for limit in LIMITS:
            for by in (0.99, 1, 1.002, 1.01):
                ranges.append((1, 0.0, limit * by * unit / part))
    for _ in range(90):
        start, width = random.uniform(-400, 400), 10 ** random.uniform(-5.5, 2.9)
        ranges.append((random.randint(1, 12), start, start + width))
        ranges.append((random.randint(1, 12), start, start - width))
    for width in (0.0004, 0.003, 0.02, 0.3, 2, 40):  # up to zero, and across it
        ranges += [(4, -width * unit, 0.0), (4, -width * unit, width * unit / 3)]
    for nbins, v1, v2 in ranges:
        for last in (True, False):
            locator = getattr(ah, "Locator" + kind)(nbins, last)
            try:
                levels, n, factor = locator(v1, v2)
            except (IndexError, ValueError):  # (a range too wide for the table)
                continue
            if n > 24:
                continue
            labels = getattr(ah, "FormatterHMS" if unit == 15 else "FormatterDMS")()("bottom", factor, levels)
            cases.append([kind, nbins, last, v1, v2, [float(v) for v in levels], float(factor), labels])
out = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "angles.json"
out.write_text("[\n" + ",\n".join(json.dumps(c, separators=(",", ":")) for c in cases) + "\n]\n")
print(len(cases), "cases")
