#!/usr/bin/env python3
"""tests/oracle/statistics.json: columns and what NumPy says of the values left when missing ones and NaN are taken out.

  tools/oracle/.venv/bin/python -I tools/oracle/make_statistics_oracle.py
"""
import json
import pathlib
import random
import warnings

import numpy as np

warnings.simplefilter("ignore")
assert np.__version__ == "2.5.3"
OUT = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "statistics.json"
rng = random.Random(1511)


def statistics(x):
    """Each number as float.hex, or None where there is none: of no values, of one (the sample's deviation), of equal ones (the shape)."""
    if len(x) == 0:
        return {}
    out = {"sum": np.sum(x, dtype=float), "mean": np.mean(x)}
    if x.dtype != bool:
        out |= {"populationDeviation": np.std(x), "median": np.median(x), "lowerQuartile": np.percentile(x, 25), "upperQuartile": np.percentile(x, 75)}
        if len(x) > 1:
            out["sampleDeviation"] = np.std(x, ddof=1)
        d = x - np.mean(x)
        m2 = np.mean(d**2)
        if m2 > 0 and x.min() < x.max():
            out |= {"skewness": np.mean(d**3) / m2**1.5, "excessKurtosis": np.mean(d**4) / m2**2 - 3}
    return {name: float(v).hex() for name, v in out.items()}


def reals(n, *special):
    return [rng.choice(special) if special and rng.random() < 0.3 else rng.gauss(3, 50) for _ in range(n)]


def main():
    columns = [("real", v) for v in (
        [], [2.5], [float("nan")], [1.0, 2.0], [0.1] * 7, [0.1] * 200, reals(3), reals(8), reals(100), reals(129, None, float("nan")), reals(1000, None),
        reals(700, 1e9, -1e-9, None, float("nan")), [None, None], [1e200, -1e200, 3.0], [1.0, float("inf"), 2.0], [-0.0, 0.0, None])]
    columns += [("integer", v) for v in ([], [7], [None, 3, 5], [4] * 9, [rng.randint(-1000, 1000) for _ in range(500)], [rng.choice([None, 1, 2, 3]) for _ in range(77)])]
    columns += [("boolean", v) for v in ([], [True], [rng.choice([None, True, False, False]) for _ in range(90)])]
    cases = []
    for kind, v in columns:
        x = np.array([u for u in v if u is not None and u == u], dtype={"real": float, "integer": np.int64, "boolean": bool}[kind])
        written = [None if u is None else float(u).hex() if kind == "real" else int(u) for u in v]
        cases.append({"type": kind, "rows": written, "statistics": statistics(x)})
    # long ones, made by the test in the same way: (i * 7919) % 10007, and a tenth of it
    whole = np.arange(30000) * 7919 % 10007
    long = {"integer": statistics(whole), "real": statistics(whole * 0.1)}
    OUT.write_text(json.dumps({"columns": cases, "long": long}, separators=(",", ":")) + "\n")
    print(len(cases), "columns")


main()
