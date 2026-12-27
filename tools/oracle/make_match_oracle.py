#!/usr/bin/env python3
"""tests/oracle/match.json: which directions of two catalogues are near, and by how much, as astropy finds them
(search_around_sky), with some around the poles, on both sides of right ascension 0, and far from any.

  python -m venv VENV; VENV/bin/pip install astropy==8.0.3 scipy
  VENV/bin/python -I tools/oracle/make_match_oracle.py
"""
import json
import pathlib

import astropy.units as u
import numpy as np
from astropy.coordinates import SkyCoord

OUT = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "match.json"


def near(ra, dec, arcsec, r):  # each moved by up to so much
    angle, by = r.uniform(0, 2 * np.pi, len(ra)), r.uniform(0, arcsec, len(ra)) / 3600
    moved = SkyCoord(ra * u.deg, dec * u.deg).directional_offset_by(angle * u.rad, by * u.deg)
    return moved.ra.deg, moved.dec.deg


def main():
    r = np.random.default_rng(22)
    out = []
    for name, ra, dec, tolerance in [
        ("a field", r.uniform(150, 150.2, 300), r.uniform(2, 2.2, 300), 20),
        ("the north pole", r.uniform(0, 360, 200), 90 - r.uniform(0, 0.05, 200), 30),
        ("the south pole", r.uniform(0, 360, 200), -90 + r.uniform(0, 0.05, 200), 30),
        ("across 0", r.uniform(-0.1, 0.1, 200) % 360, r.uniform(-0.1, 0.1, 200), 15),
        ("the whole sky", r.uniform(0, 360, 300), np.degrees(np.arcsin(r.uniform(-1, 1, 300))), 5),
        ("wide", r.uniform(0, 360, 60), np.degrees(np.arcsin(r.uniform(-1, 1, 60))), 72000),
    ]:
        ra2, dec2 = near(ra, dec, tolerance * 1.5, r)
        a, b = SkyCoord(ra * u.deg, dec * u.deg), SkyCoord(ra2 * u.deg, dec2 * u.deg)
        apart = a[:, None].separation(b[None, :]).arcsec
        first, second = np.nonzero(apart <= tolerance)
        assert len(first) > 20 and np.min(np.abs(apart - tolerance)) > 1e-7 * tolerance
        out.append({"name": name, "tolerance": tolerance, "ra": ra.tolist(), "dec": dec.tolist(), "ra2": ra2.tolist(), "dec2": dec2.tolist(),
                    "pairs": [[int(i), int(j)] for i, j in zip(first, second)], "distances": apart[first, second].tolist()})
    OUT.write_text(json.dumps(out, separators=(",", ":")) + "\n")


if __name__ == "__main__":
    main()
