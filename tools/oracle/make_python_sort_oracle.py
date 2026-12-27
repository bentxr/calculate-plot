"""Orders of Python's sorted() with NaN among the keys, for tests/test_python_sort.cpp: tests/oracle/python_sort.json."""
import json
import pathlib
import random

r = random.Random(24)
cases = []
for i in range(600):
    n = r.choice([0, 1, 2, 3, 4, 5, 7, 10, 20, 40, 63])
    keys = [float("nan") if r.random() < r.choice([0, .1, .4]) else float(r.randint(0, r.choice([2, 9, 100]))) for _ in range(n)]
    if i % 4 == 0:
        keys.sort(reverse=i % 8 == 0)
    reverse = r.random() < .5
    order = sorted(range(n), key=lambda k: keys[k], reverse=reverse)
    cases.append({"keys": [None if k != k else k for k in keys], "reverse": reverse, "order": order})
out = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "python_sort.json"
out.write_text(json.dumps({"cases": cases}, separators=(",", ":")) + "\n")
