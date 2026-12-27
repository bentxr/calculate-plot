#!/usr/bin/env python3
"""tests/oracle/parquet/: the same table in Parquet files of every kind, and in parquet.json its values, as pyarrow reads them.

  python -m venv VENV; VENV/bin/pip install pyarrow==27.0.0 numpy
  VENV/bin/python -I tools/oracle/make_parquet_oracle.py
"""
import datetime
import decimal
import json
import pathlib
import uuid

import numpy as np
import pyarrow as pa
import pyarrow.parquet as pq

OUT = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "parquet"
N = 60
LEFT_OUT = ("list", "map", "binary", "duration list")


def table():
    r = np.random.default_rng(18)
    some = lambda values, every: [None if i % every == every - 1 else v for i, v in enumerate(values)]
    signed = lambda bits: [-2 ** (bits - 1), 2 ** (bits - 1) - 1, 0] + [int(v) for v in r.integers(-2 ** (bits - 1), 2 ** (bits - 1) - 1, N - 3)]
    unsigned = lambda bits: [0, 2 ** bits - 1] + [int(v) for v in r.integers(0, 2 ** bits - 1, N - 2, dtype=np.uint64)]
    real = r.normal(size=N) * 10.0 ** r.integers(-30, 30, N)
    real[1], real[2], real[3], real[4] = np.nan, np.inf, -0.0, -np.inf
    words = ["", "a", "naïve \u5929\u6587", "beta", "beta gamma", "beta gamma delta"]
    day = datetime.datetime(2026, 1, 2, 3, 4, 5, 678901)
    times = [day + datetime.timedelta(days=int(d), microseconds=int(m)) for d, m in zip(r.integers(-80000, 80000, N), r.integers(0, 10 ** 9, N))]
    big = decimal.Decimal("12345678901234567890123456789.123456789")
    columns = {
        "flag": pa.array(some([bool(b) for b in r.integers(0, 2, N)], 7), pa.bool_()),
        "runs": pa.array([i // 30 % 2 == 0 for i in range(N)], pa.bool_()),
        "int8": pa.array(signed(8), pa.int8()),
        "int16": pa.array(some(signed(16), 5), pa.int16()),
        "int32": pa.array(signed(32), pa.int32()),
        "int64": pa.array(some(signed(64), 9), pa.int64()),
        "steady": pa.array([10 ** 12 + 1000 * i for i in range(N)], pa.int64()),
        "uint8": pa.array(unsigned(8), pa.uint8()),
        "uint32": pa.array(unsigned(32), pa.uint32()),
        "uint64": pa.array(some(unsigned(63), 4), pa.uint64()),
        "half": pa.array(np.concatenate([[0, -0.0, np.inf, np.nan, 6e-8, 65504], r.normal(size=N - 6)]).astype(np.float16), pa.float16()),
        "float": pa.array(some(real.astype(np.float32), 6), pa.float32()),
        "double": pa.array(real, pa.float64()),
        "word": pa.array(some([words[i] for i in r.integers(0, len(words), N)], 8), pa.string()),
        "text": pa.array([f"row {i:04} of {'x' * (i % 5)}" for i in range(N)], pa.string()),
        "bytes that are text": pa.array([f"b{i}".encode() for i in range(N)], pa.binary()),
        "binary": pa.array([bytes([i, 255, 0]) for i in range(N)], pa.binary()),
        "fixed": pa.array([f"{i:04}".encode() for i in range(N)], pa.binary(4)),
        "date": pa.array(some([t.date() for t in times], 10), pa.date32()),
        "millis": pa.array([t.replace(microsecond=t.microsecond // 1000 * 1000) for t in times], pa.timestamp("ms")),
        "micros": pa.array(some(times, 3), pa.timestamp("us", tz="UTC")),
        "nanos": pa.array([1767323045123456789 + i * 987654321987 for i in range(N)], pa.timestamp("ns")),
        "time": pa.array([t.time() for t in times], pa.time64("us")),
        "small decimal": pa.array(some([decimal.Decimal(int(v)).scaleb(-2) for v in r.integers(-10 ** 6, 10 ** 6, N)], 11), pa.decimal128(9, 2)),
        "decimal": pa.array([(big / (i + 1) * (-1) ** i).quantize(decimal.Decimal("1e-9"), context=decimal.Context(prec=60)) for i in range(N)], pa.decimal128(38, 9)),
        "large decimal": pa.array([decimal.Decimal(7 ** (i % 80)) for i in range(N)], pa.decimal256(76, 0)),
        "nothing": pa.array([None] * N, pa.null()),
        "all missing": pa.array([None] * N, pa.float64()),
        "list": pa.array([[1.5] * (i % 3) for i in range(N)], pa.list_(pa.float64())),
        "map": pa.array([[("k", i)] for i in range(N)], pa.map_(pa.string(), pa.int32())),
        "struct": pa.array([None if i % 13 == 12 else {"x": i, "y": None if i % 4 == 0 else i / 2} for i in range(N)], pa.struct([("x", pa.int32()), ("y", pa.float64())])),
        "last": pa.array(range(N), pa.int32()),
    }
    return pa.table(columns).replace_schema_metadata({"telescope": "of 2 m", "empty": ""})


def files():
    plain = {"use_dictionary": False}
    yield "dictionary", {"compression": "none"}
    yield "plain", {**plain, "compression": "none", "data_page_version": "1.0"}
    yield "pages2", {**plain, "compression": "snappy", "data_page_version": "2.0"}
    # (each codec, over pages that get shorter and pages that do not)
    for codec in ("snappy", "gzip", "brotli", "zstd", "lz4"):
        yield codec, {"compression": codec, "data_page_version": "1.0"}
    delta = {name: "DELTA_BINARY_PACKED" for name in ("int8", "int16", "int32", "int64", "steady", "uint8", "uint32", "uint64", "date", "millis", "micros", "nanos", "time", "last")}
    strings = {"word": "DELTA_BYTE_ARRAY", "text": "DELTA_BYTE_ARRAY", "bytes that are text": "DELTA_LENGTH_BYTE_ARRAY", "binary": "DELTA_LENGTH_BYTE_ARRAY", "fixed": "DELTA_BYTE_ARRAY", "decimal": "DELTA_BYTE_ARRAY"}
    split = {name: "BYTE_STREAM_SPLIT" for name in ("half", "float", "double", "small decimal", "large decimal")}
    for version in ("1.0", "2.0"):
        yield f"encodings{version[0]}", {**plain, "compression": "zstd", "data_page_version": version, "column_encoding": {**delta, **strings, **split, "flag": "RLE", "runs": "RLE"}}
    yield "split", {**plain, "compression": "none", "column_encoding": {name: "BYTE_STREAM_SPLIT" for name in ("int32", "int64", "fixed", "float", "double")}}
    yield "int96", {**plain, "compression": "none", "use_deprecated_int96_timestamps": True}


def said(v):
    if v is None or isinstance(v, (bool, str)):
        return v
    if isinstance(v, bytes):
        return v.decode()
    if isinstance(v, int):
        return {"integer": str(v)}
    if isinstance(v, (float, np.floating)):
        return {"real": float(v).hex()}
    if isinstance(v, decimal.Decimal):
        return {"real": float(v).hex()}
    if isinstance(v, datetime.time):
        return {"real": float(((v.hour * 60 + v.minute) * 60 + v.second) + decimal.Decimal(v.microsecond).scaleb(-6)).hex()}
    raise TypeError(type(v))


def values(name, column):
    if pa.types.is_date(column.type) or pa.types.is_timestamp(column.type):
        # (nanoseconds since 1970)
        many = {"date32[day]": 86400 * 10 ** 9, "timestamp[ms]": 10 ** 6, "timestamp[us, tz=UTC]": 1000, "timestamp[ns]": 1}[str(column.type)]
        whole = column.cast(pa.int32() if pa.types.is_date(column.type) else pa.int64()).to_pylist()
        return {"name": name, "values": [None if v is None else {"time": str(v * many)} for v in whole]}
    return {"name": name, "values": [said(v) for v in column.to_pylist()]}


def main():
    OUT.mkdir(exist_ok=True)
    t = table()
    names = []
    for name, options in files():
        pq.write_table(t, OUT / f"{name}.parquet", row_group_size=35, data_page_size=200, write_batch_size=16, dictionary_pagesize_limit=400 if name == "dictionary" else 10 ** 6, **options)
        read = pq.read_table(OUT / f"{name}.parquet")
        assert read.num_rows == N and all(read[c].equals(t[c]) for c in t.column_names if c not in ("half", "float", "double") and read[c].type == t[c].type), name
        names.append(name)
    columns = []
    for name in t.column_names:
        column = t[name].combine_chunks()
        if name in LEFT_OUT:
            continue
        if name == "struct":
            columns += [values(f"struct.{part}", pa.array([None if v is None else v[part] for v in column.to_pylist()], kind)) for part, kind in (("x", pa.int32()), ("y", pa.float64()))]
        else:
            columns.append(values(name, column))
    ids = pa.table({"id": pa.array([uuid.UUID(int=i * 10 ** 30).bytes for i in range(3)], pa.uuid()), "big": pa.array([1, 2 ** 64 - 1, None], pa.uint64()), "far": pa.array([0, None, 32503680000000], pa.timestamp("ms"))})
    ids = ids.cast(pa.schema([pa.field(f.name, f.type, metadata={"unit": "K", "description": "how far"} if f.name == "far" else None) for f in ids.schema]))
    pq.write_table(ids, OUT / "rounded.parquet")
    pq.write_table(t.slice(0, 0).select(["flag", "word"]), OUT / "empty.parquet")
    # (a million rows would be too much here: dictionary, runs and pages of more than the sample)
    pq.write_table(pa.table({"n": pa.array(range(500)), "same": pa.array([3] * 500)}), OUT / "many.parquet", data_page_size=300)
    (OUT / "parquet.json").write_text(json.dumps({"files": names, "columns": columns, "ids": [str(uuid.UUID(int=i * 10 ** 30)) for i in range(3)]}, separators=(",", ":")) + "\n")


if __name__ == "__main__":
    main()
