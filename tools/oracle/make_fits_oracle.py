#!/usr/bin/env python3
"""tests/oracle/fits/: FITS files, and in fits.json the values that astropy reads from their tables.

  python -m venv VENV; VENV/bin/pip install astropy==8.0.3
  VENV/bin/python -I tools/oracle/make_fits_oracle.py
"""
import io
import json
import pathlib
import warnings

import numpy as np
from astropy.io import fits

OUT = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "fits"
N = 12


def binary():
    r = np.random.default_rng(18)
    ints = lambda bits: np.concatenate([[-2 ** (bits - 1), 2 ** (bits - 1) - 1, 0], r.integers(-2 ** (bits - 1), 2 ** (bits - 1) - 1, N - 3)])
    unsigned = lambda bits: np.concatenate([[0, 2 ** bits - 1], r.integers(0, 2 ** bits - 1, N - 2, dtype=np.uint64)]).astype(np.uint64)
    real = r.normal(size=N) * 10.0 ** r.integers(-30, 30, N)
    real[1], real[2], real[3] = np.nan, np.inf, -0.0
    col = fits.Column
    columns = [
        col("flag", "L", array=r.integers(0, 2, N).astype(bool)),
        col("byte", "B", array=np.arange(N, dtype=np.uint8) * 23),
        col("signed byte", "B", bzero=-128, array=np.arange(N, dtype=np.int8) * 20 - 120),
        col("short", "I", null=-32768, array=ints(16).astype(np.int16), unit="count"),
        col("long", "J", array=ints(32).astype(np.int32)),
        col("longlong", "K", array=ints(64)),
        col("ushort", "I", bzero=2 ** 15, array=unsigned(16).astype(np.uint16)),
        col("ulong", "J", bzero=2 ** 31, array=unsigned(32).astype(np.uint32)),
        col("ulonglong", "K", bzero=2 ** 63, array=(unsigned(62)).astype(np.uint64)),
        col("float", "E", array=real.astype(np.float32), unit="mJy"),
        col("double", "D", array=real),
        col("scaled", "I", array=np.arange(N, dtype=np.int16) * 3 - 10),
        col("text", "9A", array=["", "a", "  b ", "123456789", "x y", "1", "2", "NA", "c", "d", "e", "f"]),
        col("vector", "3E", array=np.arange(3 * N, dtype=np.float32).reshape(N, 3) / 7),
        col("bits", "11X", array=r.integers(0, 2, (N, 11)).astype(bool)),
        col("complex", "C", array=np.arange(N) * (1 + 2j)),
        col("variable", "PE()", array=np.array([np.arange(i % 3, dtype=np.float32) for i in range(N)], dtype=object)),
        col("last", "J", array=np.arange(N)),
    ]
    table = fits.BinTableHDU.from_columns(columns, name="OBJECTS")
    table.header["TTYPE10"] = ("float", "peak flux density")
    table.header["TSCAL12"], table.header["TZERO12"] = 0.01, 5.0  # (astropy does not write such a column by itself)
    table.header["EPOCH"] = (2016.0, "[yr] of the positions")
    table.header["OBSERVER"] = ("O'Neil & co", "who it was")
    table.header["LONGTEXT"] = "x" * 150 + " & end"
    table.header["GOOD"] = True
    table.header["HIERARCH long key word"] = (7, "of a convention")
    table.header["COMMENT"] = "first"
    table.header["COMMENT"] = "second"
    table.header["HISTORY"] = "made here"
    empty = fits.BinTableHDU.from_columns([col("x", "D", array=np.zeros(0))])
    many = fits.BinTableHDU.from_columns([col("n", "J", array=np.arange(500))], name="many", ver=2)
    return fits.HDUList([fits.PrimaryHDU(np.zeros((5, 7), np.int16)), table, fits.ImageHDU(np.zeros((3, 3))), empty, many])


def text():
    col = fits.Column
    columns = [
        col("name", "A7", array=["a", " b", "seven77"]),
        col("i", "I6", null="***", array=[1, -20, 3]),
        col("f", "F8.3", array=[1.5, -2.25, 1000.125], unit="m"),
        col("e", "E15.7", array=[1e-30, 2.5e20, -1]),
        col("d", "D%d.%d" % (25, 17), array=[0.1, 1e300, -3.3]),
    ]
    return fits.HDUList([fits.PrimaryHDU(), fits.TableHDU.from_columns(columns, name="ASCII")])


def said(v):
    if isinstance(v, (bool, np.bool_)):
        return bool(v)
    if isinstance(v, (str, np.str_)):
        return str(v)
    if isinstance(v, np.integer):
        return {"integer": str(int(v))}
    return {"real": float(v).hex()}


def main():
    OUT.mkdir(exist_ok=True)
    out = {}
    for name, hdus in (("binary", binary()), ("text", text())):
        stream = io.BytesIO()
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            hdus.writeto(stream)
        (OUT / f"{name}.fits").write_bytes(stream.getvalue())
        out[name] = []
        for hdu in fits.open(io.BytesIO(stream.getvalue()), uint=True, character_as_bytes=False):
            if not isinstance(hdu, (fits.BinTableHDU, fits.TableHDU)):
                continue
            columns = []
            for c in hdu.columns:
                values = hdu.data[c.name]
                if c.name in ("complex", "variable"):
                    continue
                parts = [(c.name, values)] if values.ndim == 1 else [(f"{c.name}[{k}]", values[:, k]) for k in range(values.shape[1])]
                columns += [{"name": n, "unit": c.unit or "", "values": [said(v) for v in vs]} for n, vs in parts]
            out[name].append({"name": hdu.name, "columns": columns, "cards": [[k, str(v), c] for k, v, c in hdu.header.cards]})
    (OUT / "fits.json").write_text(json.dumps(out, separators=(",", ":")) + "\n")


if __name__ == "__main__":
    main()
