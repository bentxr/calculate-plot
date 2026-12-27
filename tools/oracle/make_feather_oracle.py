#!/usr/bin/env python3
"""tests/oracle/feather/: the same table in Feather files (Arrow's file format) of every kind, another one in the first version of
Feather, and in feather.json their values, as pyarrow reads them.

  python -m venv VENV; VENV/bin/pip install pyarrow==27.0.0 numpy
  VENV/bin/python -I tools/oracle/make_feather_oracle.py
"""
import datetime
import decimal
import json
import pathlib
import warnings

import numpy as np
import pyarrow as pa
import pyarrow.feather as feather
import pyarrow.ipc as ipc

OUT = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "feather"
N = 60
LEFT_OUT = ("list", "map", "binary", "sparse", "dense", "months", "list view", "runs", "large list", "words", "binary category")


def table():
    r = np.random.default_rng(18)
    some = lambda values, every: [None if i % every == every - 1 else v for i, v in enumerate(values)]
    signed = lambda bits: [-2 ** (bits - 1), 2 ** (bits - 1) - 1, 0] + [int(v) for v in r.integers(-2 ** (bits - 1), 2 ** (bits - 1) - 1, N - 3)]
    real = r.normal(size=N) * 10.0 ** r.integers(-30, 30, N)
    real[1], real[2], real[3] = np.nan, np.inf, -0.0
    words = ["", "a", "naïve \u5929\u6587", "a text of more than twelve bytes"]
    text = some([words[i] for i in r.integers(0, 4, N)], 8)
    day = datetime.datetime(2026, 1, 2, 3, 4, 5, 678901)
    times = [day + datetime.timedelta(days=int(d), microseconds=int(m)) for d, m in zip(r.integers(-80000, 80000, N), r.integers(0, 10 ** 9, N))]
    seconds = [t.replace(microsecond=0) for t in times]
    lists = [[float(i)] * (i % 3) for i in range(N)]
    numbers = pa.array(range(N), pa.int32())
    columns = [
        ("flag", pa.array(some([bool(b) for b in r.integers(0, 2, N)], 7), pa.bool_())),
        *((f"int{bits}", pa.array(some(signed(bits), 5), getattr(pa, f"int{bits}")())) for bits in (8, 16, 32, 64)),
        *((f"uint{bits}", pa.array([0, 2 ** min(bits, 63) - 1] + [int(v) for v in r.integers(0, 2 ** min(bits, 63) - 1, N - 2)], getattr(pa, f"uint{bits}")())) for bits in (8, 16, 32, 64)),
        ("half", pa.array(r.normal(size=N).astype(np.float16), pa.float16())),
        ("float", pa.array(some(real.astype(np.float32), 6), pa.float32())),
        ("double", pa.array(real, pa.float64())),
        ("text", pa.array(text, pa.string())),
        ("large text", pa.array(text, pa.large_string())),
        ("view", pa.array(text, pa.string_view())),
        ("binary", pa.array([bytes([i, 255, 0]) for i in range(N)], pa.binary())),
        ("bytes that are text", pa.array([f"b{i}".encode() for i in range(N)], pa.large_binary())),
        ("fixed", pa.array(some([f"{i:04}".encode() for i in range(N)], 9), pa.binary(4))),
        ("category", pa.array(text, pa.string()).dictionary_encode()),
        ("small category", pa.DictionaryArray.from_arrays(pa.array(some([i % 3 for i in range(N)], 4), pa.uint8()), pa.array([1.5, None, 2.5]))),
        ("binary category", pa.DictionaryArray.from_arrays(pa.array([i % 2 for i in range(N)], pa.int8()), pa.array([b"\xff", b"x"]))),
        ("date", pa.array(some([t.date() for t in times], 10), pa.date32())),
        ("date64", pa.array([t.date() for t in times], pa.date64())),
        ("seconds", pa.array(seconds, pa.timestamp("s"))),
        ("millis", pa.array(some(seconds, 3), pa.timestamp("ms"))),
        ("micros", pa.array(times, pa.timestamp("us", tz="UTC"))),
        ("nanos", pa.array([1767323045123456789 + i * 987654321987 for i in range(N)], pa.timestamp("ns"))),
        ("time32", pa.array([t.time() for t in seconds], pa.time32("s"))),
        ("time64", pa.array([t.time() for t in times], pa.time64("us"))),
        ("duration", pa.array([datetime.timedelta(milliseconds=i * 1001) for i in range(N)], pa.duration("ms"))),
        ("decimal", pa.array(some([decimal.Decimal(int(v)).scaleb(-3) for v in r.integers(-10 ** 15, 10 ** 15, N)], 11), pa.decimal128(30, 3))),
        ("small decimal", pa.array([decimal.Decimal(i - 30).scaleb(-2) for i in range(N)], pa.decimal32(7, 2))),
        ("large decimal", pa.array([decimal.Decimal(-(7 ** i)) for i in range(N)], pa.decimal256(76, 0))),
        ("nothing", pa.array([None] * N, pa.null())),
        ("list", pa.array(lists, pa.list_(pa.float64()))),
        ("large list", pa.array(lists, pa.large_list(pa.float64()))),
        ("list view", pa.array(lists, pa.list_view(pa.float64()))),
        ("map", pa.array([[("k", i)] for i in range(N)], pa.map_(pa.string(), pa.int32()))),
        ("vector", pa.array(some([[i, None if i == 7 else i + 0.5, -i] for i in range(N)], 13), pa.list_(pa.float32(), 3))),
        ("words", pa.array([[["a"], ["b"]]] * N, pa.list_(pa.list_(pa.string()), 2))),
        ("sparse", pa.UnionArray.from_sparse(pa.array([i % 2 for i in range(N)], pa.int8()), [numbers, pa.array(text)])),
        ("dense", pa.UnionArray.from_dense(pa.array([0] * N, pa.int8()), numbers, [numbers, pa.array(["x"])])),
        ("runs", pa.RunEndEncodedArray.from_arrays(pa.array([10, N], pa.int32()), pa.array([1.5, 2.5]))),
        ("months", pa.array([(i, 2, 3) for i in range(N)], pa.month_day_nano_interval())),
        ("struct", pa.array([None if i % 13 == 12 else {"x": i, "in": {"y": None if i % 4 == 0 else str(i)}} for i in range(N)], pa.struct([("x", pa.int32()), ("in", pa.struct([("y", pa.string())]))]))),
        ("last", numbers),
    ]
    schema = pa.schema([pa.field(name, a.type, metadata={"unit": "mJy", "description": "peak flux"} if name == "double" else None) for name, a in columns], metadata={"telescope": "of 2 m"})
    return pa.table([a for _, a in columns], schema=schema)


def said(v):
    if v is None or isinstance(v, (bool, str)):
        return v
    if isinstance(v, bytes):
        return v.decode()
    if isinstance(v, int):
        return {"integer": str(v)}
    if isinstance(v, datetime.time):
        v = float(((v.hour * 60 + v.minute) * 60 + v.second) + decimal.Decimal(v.microsecond).scaleb(-6))
    if isinstance(v, datetime.timedelta):
        v = v.total_seconds()
    return {"real": float(v).hex()}


def columns(t):
    out = []
    for name in t.column_names:
        a = t[name].combine_chunks()
        if name in LEFT_OUT:
            continue
        kind = str(a.type)
        many = {"date32[day]": 86400 * 10 ** 9, "date64[ms]": 10 ** 6, "timestamp[s]": 10 ** 9, "timestamp[ms]": 10 ** 6, "timestamp[us, tz=UTC]": 1000, "timestamp[us]": 1000, "timestamp[ns]": 1}.get(kind)
        if many:
            whole = a.cast(pa.int32() if kind.startswith("date32") else pa.int64()).to_pylist()
            out.append({"name": name, "values": [None if v is None else {"time": str(v * many)} for v in whole]})
        elif name == "vector":
            out += [{"name": f"vector[{i}]", "values": [None if v is None else said(v[i]) for v in a.to_pylist()]} for i in range(3)]
        elif name == "struct":
            rows = a.to_pylist()
            out += [{"name": "struct.x", "values": [None if v is None else said(v["x"]) for v in rows]}, {"name": "struct.in.y", "values": [None if v is None else v["in"]["y"] for v in rows]}]
        else:
            out.append({"name": name, "values": [said(v) for v in a.to_pylist()]})
    return out


def main():
    OUT.mkdir(exist_ok=True)
    t = table()
    for codec in ("uncompressed", "lz4", "zstd"):
        feather.write_feather(t, OUT / f"{codec}.feather", compression=codec, chunksize=25)
    # a dictionary that grows from a batch to the next one
    schema = pa.schema([("word", pa.dictionary(pa.int8(), pa.string()))])
    with ipc.new_file(OUT / "growing.arrow", schema, options=ipc.IpcWriteOptions(emit_dictionary_deltas=True)) as out:
        for words in (["a", "b"], ["a", "b", "c"]):
            out.write_batch(pa.record_batch([pa.DictionaryArray.from_arrays(pa.array(range(len(words)), pa.int8()), pa.array(words))], schema=schema))
    names = ["flag", "int8", "int16", "int32", "int64", "uint8", "uint16", "uint32", "uint64", "float", "double", "text", "binary", "category", "date", "seconds", "millis", "nanos", "time32", "last"]
    first = t.select(names)
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        feather.write_feather(first, OUT / "first.feather", version=1)
    out = {"columns": columns(t), "first": columns(first), "left out": [n for n in t.column_names if n in LEFT_OUT]}
    (OUT / "feather.json").write_text(json.dumps(out, separators=(",", ":")) + "\n")


if __name__ == "__main__":
    main()
