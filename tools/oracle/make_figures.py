#!/usr/bin/env python3
"""Regenerate the figure corpus: tests/figures/<case>/fig.json is a figure file (written by hand);
this writes beside it fig.py (exported by calculate-plot's `cplot export-py`, so the exporter is
tested too), then runs that script with matplotlib 3.11.2 and records trace.json, ref.png,
svg-trace.json, ref.svg and the hashes of the PDF file (tests/pdf_hashes.txt) and of the EPS and PostScript files
(tests/ps_hashes.txt), as make_refs.py does for the renderer corpus.

  LC_ALL=C.UTF-8 MPL_IGNORE_SYSTEM_FONTS=1 tools/oracle/.venv/bin/python -I tools/oracle/make_figures.py \\
      build/native/cplot [case ...]

With --pdf-hashes or --ps-hashes instead of the program, only that file is written.
"""
import functools
import hashlib
import io
import json
import multiprocessing
import os
import pathlib
import runpy
import subprocess
import sys

if os.environ.get("MPL_IGNORE_SYSTEM_FONTS") != "1" or os.environ.get("LC_ALL") != "C.UTF-8":
    sys.exit("set MPL_IGNORE_SYSTEM_FONTS=1 and LC_ALL=C.UTF-8")

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import matplotlib  # noqa: E402

matplotlib.use("agg")
import matplotlib.pyplot as plt
from matplotlib.figure import Figure  # noqa: E402
from matplotlib.path import Path  # noqa: E402
import numpy as np  # noqa: E402
from PIL import Image  # noqa: E402

import record  # noqa: E402
import replay  # noqa: E402

FIGURES = HERE.parents[1] / "tests" / "figures"
SVG_METADATA = {"Creator": "calculate-plot", "Date": None}
# The PDF writer's fixed metadata (no date: the same figure gives the same bytes)
PDF_METADATA = {"Creator": "calculate-plot", "Producer": "calculate-plot", "CreationDate": None}
# The cases whose PDF is kept (pdf-trace.json, ref.pdf), and the SHA-256 of every case's PDF file
PDF_CASES = FIGURES.parent / "pdf_cases.txt"
PDF_HASHES = FIGURES.parent / "pdf_hashes.txt"
# The SHA-256 of every case's EPS file and of its PostScript file, both dated the start of 1970
PS_HASHES = FIGURES.parent / "ps_hashes.txt"
os.environ["SOURCE_DATE_EPOCH"] = "0"  # (read by the PDF and PostScript writers alone; the PDF's metadata has no date)


def run_script(path):
    """Runs an exported script as a module (not __main__, so it does not show) and returns its figure."""
    plt.close("all")
    plt.rcdefaults()
    # The unit paths that Path makes on first use keep the simplification settings of the rcParams
    # of that moment: a script that runs alone makes them with its own.
    Path._unit_rectangle = Path._unit_circle = Path._unit_circle_righthalf = None
    Path._unit_regular_polygons.clear()
    Path._unit_regular_stars.clear()
    Path.hatch.cache_clear()  # (lru_cache: a hatch path keeps the simplification settings of its first use)
    # to_rgba keeps what it has converted by (colour, alpha), and -0.0 finds what 0.0 left there
    matplotlib.colors._colors_full_map.cache.clear()
    # A script's savefig writes no file here: its keywords go to the saves that record the figure.
    given = {}
    savefig = Figure.savefig
    rc = {}

    def keep(self, fname, **kwargs):
        given.update(kwargs)
        rc.update(matplotlib.rcParams.copy())  # (a savefig in a with block saves with the rcParams there)

    Figure.savefig = keep
    try:
        namespace = runpy.run_path(str(path), run_name="calculate_plot_oracle")
    finally:
        Figure.savefig = savefig
    fig = namespace.get("fig") or plt.gcf()
    given.pop("format", None)
    matplotlib.rcParams._update_raw(rc)
    if given:
        fig.savefig = functools.partial(fig.savefig, **given)
    return fig


def pdf_hash(name):
    """The SHA-256 of the PDF file matplotlib writes for a case (its fig.py)."""
    out = io.BytesIO()
    run_script(FIGURES / name / "fig.py").savefig(out, format="pdf", metadata=PDF_METADATA)
    return name, hashlib.sha256(out.getvalue()).hexdigest()


def ps_hash(name):
    """The SHA-256 of the EPS file and of the PostScript file matplotlib writes for a case, with a space between."""
    digests = []
    for kind in ("eps", "ps"):
        out = io.BytesIO()
        run_script(FIGURES / name / "fig.py").savefig(out, format=kind, metadata={"Creator": "calculate-plot"})
        digests.append(hashlib.sha256(out.getvalue()).hexdigest())
    return name, " ".join(digests)


def write_hashes(path, function, names):
    """Records the hashes of these cases (of all without names) in a file of tests/."""
    hashes = dict(line.split(maxsplit=1) for line in path.read_text().splitlines()) if names and path.exists() else {}
    with multiprocessing.Pool(min(12, os.cpu_count())) as pool:
        hashes.update(pool.imap_unordered(function, names or [c.name for c in FIGURES.iterdir()], chunksize=4))
    path.write_text("".join(f"{name} {hashes[name]}\n" for name in sorted(hashes)))


def main(cplot, names):
    assert matplotlib.__version__ == "3.11.2", matplotlib.__version__
    for case in sorted(FIGURES.iterdir()) if not names else [FIGURES / n for n in names]:
        model = case / "fig.json"
        script = case / "fig.py"
        subprocess.run([cplot, "export-py", str(model), str(script)], check=True)

        fig = run_script(script)
        trace, rgba = record.record(fig)
        again = replay.replay(json.loads(json.dumps(trace)))
        if not np.array_equal(again, rgba):
            sys.exit(f"{case.name}: replaying the trace does not reproduce the figure")
        (case / "trace.json").write_text(json.dumps(trace, separators=(",", ":")) + "\n")
        Image.fromarray(rgba, "RGBA").save(case / "ref.png", optimize=True)
        (case / "ref.json").write_text(json.dumps({
            "width": int(rgba.shape[1]), "height": int(rgba.shape[0]),
            "rgba_sha256": hashlib.sha256(rgba.tobytes()).hexdigest()}, indent=1) + "\n")

        fig = run_script(script)
        matplotlib.rcParams["svg.hashsalt"] = "calculate-plot"
        svg_trace, svg = record.record_svg(fig, SVG_METADATA)
        (case / "svg-trace.json").write_text(json.dumps(svg_trace, separators=(",", ":")) + "\n")
        (case / "ref.svg").write_text(svg)
        pdf_cases = PDF_CASES.read_text().split() if PDF_CASES.exists() else []
        if case.name in pdf_cases:
            fig = run_script(script)
            pdf_trace, pdf = record.record_pdf(fig, PDF_METADATA)
            (case / "pdf-trace.json").write_text(json.dumps(pdf_trace, separators=(",", ":")) + "\n")
            (case / "ref.pdf").write_bytes(pdf)
        print(f"{case.name}: {len(trace['events'])} events, {rgba.shape[1]}x{rgba.shape[0]}")
    write_hashes(PDF_HASHES, pdf_hash, names)
    write_hashes(PS_HASHES, ps_hash, names)


if __name__ == "__main__":
    if sys.argv[1] == "--pdf-hashes":
        write_hashes(PDF_HASHES, pdf_hash, sys.argv[2:])
    elif sys.argv[1] == "--ps-hashes":
        write_hashes(PS_HASHES, ps_hash, sys.argv[2:])
    else:
        main(sys.argv[1], sys.argv[2:])
