#!/usr/bin/env python3
"""Regenerate tests/table_scripts: the scripts that the library exports for figures over tables (written by the test program,
which holds the cases), and ref.png, what matplotlib 3.11.2 draws with them. The script that reads the CSV files beside it
and the one that holds the data must draw the same.

  LC_ALL=C.UTF-8 MPL_IGNORE_SYSTEM_FONTS=1 tools/oracle/.venv/bin/python -I tools/oracle/make_table_scripts.py \\
      build/native/tests/calculate-plot-tests
"""
import io
import os
import pathlib
import runpy
import subprocess
import sys

if os.environ.get("MPL_IGNORE_SYSTEM_FONTS") != "1" or os.environ.get("LC_ALL") != "C.UTF-8":
    sys.exit("set MPL_IGNORE_SYSTEM_FONTS=1 and LC_ALL=C.UTF-8")

import matplotlib

matplotlib.use("agg")
import matplotlib.pyplot as plt  # noqa: E402
import numpy as np  # noqa: E402
from PIL import Image  # noqa: E402

CASES = pathlib.Path(__file__).resolve().parents[2] / "tests" / "table_scripts"


def drawn(script):
    plt.close("all")
    plt.rcdefaults()
    runpy.run_path(str(script), run_name="calculate_plot_oracle")
    out = io.BytesIO()
    plt.gcf().savefig(out, format="png")
    return np.asarray(Image.open(out).convert("RGBA"))


assert matplotlib.__version__ == "3.11.2", matplotlib.__version__
subprocess.run([sys.argv[1], "--gtest_filter=TableScripts.AreTheOnesThatMatplotlibRan", "--gtest_brief=1"], check=True,
               env={**os.environ, "CALCULATE_PLOT_WRITE_SCRIPTS": "1"})
for case in sorted(CASES.iterdir()):
    image = drawn(case / "beside.py")
    if not np.array_equal(image, drawn(case / "inline.py")):
        sys.exit(f"{case.name}: the two scripts do not draw the same")
    Image.fromarray(image, "RGBA").save(case / "ref.png", optimize=True)
    print(f"{case.name}: {image.shape[1]}x{image.shape[0]}")
