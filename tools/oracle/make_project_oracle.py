#!/usr/bin/env python3
"""tests/oracle/project-by-python.zip: a project file as Python's zipfile writes it, from the description of the form in
src/tables/project.cpp; and a check that Python reads the one that the library writes (tests/oracle/project.zip, written by
the test program from the same data).

  python3 -I tools/oracle/make_project_oracle.py build/native/tests/calculate-plot-tests
"""
import io
import json
import os
import pathlib
import struct
import subprocess
import sys
import zipfile

ORACLE = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle"


def texts(values):
    parts, ends = [v.encode() for v in values], []
    for p in parts:
        ends.append((ends[-1] if ends else 0) + len(p))
    return struct.pack(f"<{len(ends)}Q", *ends) + b"".join(parts)


FILES = {
    # a missing row is a 0 bit (the first row the lowest), before the values; its value is not read
    "tables/0/column-0": struct.pack("<3q", 1, -2**63, 2**63 - 1),
    "tables/0/column-1": bytes([0b101]) + struct.pack("<3d", 0.1, 7.0, float("inf")),
    "tables/0/column-2": bytes([0b011]) + bytes([1, 0, 0]),
    "tables/0/column-3": bytes([0b110]) + texts(["", "", "\u6f22 a"]),
    "tables/0/column-4": struct.pack("<3q", 0, -1, 1767225600000000000),
    "tables/0/subset-1": bytes([0b100]),
    "figures/0.json": b'{"version": 1,\n "calls": []}',
    "application": b"\x00\xffanything",
}
DOCUMENT = {
    "format": "calculate-plot project", "version": 1,
    "tables": [
        {"name": "my stars", "rows": 3, "columns": [
            {"name": "n", "type": "integer", "unit": "", "description": "", "missing": False},
            {"name": "flux \u0394", "type": "real", "unit": "mJy", "description": "at 5 GHz", "missing": True},
            {"name": "ok", "type": "boolean", "unit": "", "description": "", "missing": True},
            {"name": "kind", "type": "text", "unit": "", "description": "", "missing": True},
            {"name": "when", "type": "time", "unit": "", "description": "", "missing": False}],
         "subsets": [{"name": "large", "expression": "n > 0"}, {"name": "last"}, {"name": "both", "expression": "large & last"}]},
        {"name": "empty", "rows": 0, "columns": [], "subsets": []}],
    "figures": [{"name": "First"}],
}

out = io.BytesIO()
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    z.comment = b"by Python"
    z.writestr("tables/", b"")
    for name, contents in FILES.items():
        z.writestr(zipfile.ZipInfo(name, (2026, 12, 25, 0, 0, 0)), contents, zipfile.ZIP_DEFLATED if "column" in name else zipfile.ZIP_STORED)
    # written as a stream: its sizes come after it
    with z.open(zipfile.ZipInfo("document.json", (2026, 12, 25, 0, 0, 0)), "w") as f:
        f.write(json.dumps(DOCUMENT).encode())
(ORACLE / "project-by-python.zip").write_bytes(out.getvalue())

subprocess.run([sys.argv[1], "--gtest_filter=ProjectFiles.TheBytesThatPythonRead", "--gtest_brief=1"], check=True, env={**os.environ, "CALCULATE_PLOT_WRITE_PROJECT": "1"})
with zipfile.ZipFile(ORACLE / "project.zip") as z:
    assert z.testzip() is None
    assert json.loads(z.read("document.json")) == DOCUMENT, z.read("document.json")
    assert sorted(z.namelist()) == sorted([*FILES, "document.json"])
    for name, contents in FILES.items():
        # (a missing row's value: 0, NaN)
        assert name in ("tables/0/column-1",) or z.read(name) == contents, name
print("project.zip: as written")
