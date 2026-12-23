#!/usr/bin/env python3
"""Records hash(frozenset(...)) of sets of glyph indices, which names the font subsets of a PDF file.

Run: tools/oracle/.venv/bin/python -I tools/oracle/make_set_hash_oracle.py
"""
import json
import pathlib
import platform
import random

ROOT = pathlib.Path(__file__).resolve().parents[2]
rng = random.Random(20261223)
cases = [[], [0], [1], [65535], list(range(256))]
for n in (1, 2, 3, 4, 5, 7, 8, 9, 20, 31, 64, 150, 256):
    for _ in range(12):
        cases.append([rng.randrange(0, 65536) for _ in range(n)])
cases.append([5, 5, 7, 5, 7])  # values given more than once count once
out = ROOT / "tests" / "oracle" / "set_hash.json"
out.write_text(json.dumps({"python": platform.python_version(),
                           "cases": [{"values": c, "hash": str(hash(frozenset(c)) % 2**64)} for c in cases]},
                          separators=(",", ":")) + "\n")
print(f"{out}: {len(cases)} cases")
