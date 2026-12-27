#!/usr/bin/env python3
"""tests/oracle/votable/: VOTables, and in votable.json the values that astropy reads from them.

  python -m venv VENV; VENV/bin/pip install astropy==8.0.3
  VENV/bin/python -I tools/oracle/make_votable_oracle.py
"""
import io
import json
import pathlib
import warnings

import numpy as np
from astropy.io.votable import parse, tree

OUT = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "votable"
N = 12
LEFT_OUT = ("complex", "variable")  # (what no column can hold)


def document():
    r = np.random.default_rng(18)
    ints = lambda bits: np.concatenate([[-2 ** (bits - 1), 2 ** (bits - 1) - 1, 0], r.integers(-2 ** (bits - 1), 2 ** (bits - 1) - 1, N - 3)])
    real = r.normal(size=N) * 10.0 ** r.integers(-30, 30, N)
    real[1], real[2], real[3], real[4] = np.nan, np.inf, -0.0, -np.inf
    texts = ["", "a", "  b ", "123456789", "x y", "1", "<&>", "NA", "c", "d", "e", "f"]
    columns = [  # name, datatype, arraysize, unit, values, those missing
        ("flag", "boolean", None, None, r.integers(0, 2, N).astype(bool), [3]),
        ("bit", "bit", None, None, r.integers(0, 2, N).astype(bool), []),
        ("byte", "unsignedByte", None, None, np.arange(N) * 23, []),
        ("short", "short", None, "K", ints(16), [5]),
        ("int", "int", None, None, ints(32), []),
        ("long", "long", None, None, ints(64), [2]),
        ("float", "float", None, "mJy", real.astype(np.float32), []),
        ("double", "double", None, "deg", real, [6]),
        ("letter", "char", None, None, list("abcdefghijkl"), []),
        ("fixed", "char", "9", None, texts, []),
        ("free", "char", "*", None, texts, []),
        ("bounded", "char", "20*", None, texts, []),
        ("wide", "unicodeChar", "*", None, ["\u03b1 Cen", "\u5929", "", "e\u0301"] + texts[4:], []),
        ("wide fixed", "unicodeChar", "5", None, ["\u03b1", "\u5929\u6587", "", "abcde"] + ["q"] * (N - 4), []),
        ("vector", "float", "3", None, (np.arange(3 * N) / 7).reshape(N, 3), []),
        ("matrix", "short", "2x2", None, np.arange(4 * N).reshape(N, 2, 2), []),
        ("bits", "bit", "11", None, r.integers(0, 2, (N, 11)).astype(bool), []),
        ("complex", "floatComplex", None, None, np.arange(N) * (1 + 2j), []),
        ("variable", "int", "*", None, [np.ma.array(np.arange(i % 3, dtype=np.int32), mask=np.zeros(i % 3, bool)) for i in range(N)], []),
        ("last", "int", None, None, np.arange(N), []),
    ]
    votable = tree.VOTableFile(version="1.4")
    resource = tree.Resource(name="results")
    votable.resources.append(resource)
    table = tree.TableElement(votable, name="objects")
    resource.tables.append(table)
    for name, datatype, arraysize, unit, values, missing in columns:
        given = {k: v for k, v in (("arraysize", arraysize), ("unit", unit)) if v}
        field = tree.Field(votable, name=name, datatype=datatype, ID=name.replace(" ", "_"), **given)
        if missing and datatype in ("short", "long"):
            field.values.null = -999
        table.fields.append(field)
    table.create_arrays(N)
    for name, datatype, arraysize, unit, values, missing in columns:
        name = name.replace(" ", "_")
        for i in range(N):
            table.array.data[name][i] = values[i]  # (as it is, a masked one too)
            if i in missing:
                table.array.mask[name][i] = True
    many = tree.TableElement(votable, name="many")
    resource.tables.append(many)
    many.fields.append(tree.Field(votable, name="n", datatype="int"))
    many.create_arrays(500)
    many.array["n"] = np.arange(500)
    return votable


def said(v, masked):
    if masked:
        return None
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
    for form in ("tabledata", "binary", "binary2"):
        stream = io.BytesIO()
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            document().to_xml(stream, tabledata_format=form)
            (OUT / f"{form}.vot").write_bytes(stream.getvalue())
            read = parse(io.BytesIO(stream.getvalue()))
        out[form] = []
        for table in read.iter_tables():
            columns = []
            for field in table.fields:
                if field.name in LEFT_OUT:
                    continue
                values, mask = np.asarray(table.array[field.ID].data), np.ma.getmaskarray(table.array[field.ID])
                shape = values.shape[1:]
                values, mask = values.reshape(len(values), -1), mask.reshape(len(values), -1)
                for k in range(values.shape[1]):
                    columns.append({"name": field.name + (f"[{k}]" if shape else ""), "unit": str(field.unit or ""), "values": [said(v, m) for v, m in zip(values[:, k], mask[:, k])]})
            out[form].append({"name": table.name, "columns": columns})
    (OUT / "votable.json").write_text(json.dumps(out, separators=(",", ":")) + "\n")


if __name__ == "__main__":
    main()
