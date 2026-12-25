#!/usr/bin/env python3
"""tests/oracle/table_values.json: the numbers Python's float() and int() read from texts (as the bits of the double), and the
times numpy.datetime64 reads from ISO 8601 texts.

  tools/oracle/.venv/bin/python -I tools/oracle/make_table_values_oracle.py
"""
import json
import pathlib
import random
import re
import struct
import warnings

import numpy as np

OUT = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "table_values.json"
rng = random.Random(1505)

WRITTEN = """0 -0 +0 0.0 -0.0 1. .5 . - + -. 1e 1e+ e5 .e5 1e5 1E5 1e+5 1e-5 +1 -1 ++1 +-1 1- 007 -007 0x10 0x1p3 1d5 1,5 1_000 1__0 nan(1)
inf -inf +inf INF Infinity -infinity infinit infinityy nan NaN -nan +NAN na 1e400 -1e400 1e-400 -1e-400 2e-324 3e-324 4.9e-324 2.4703282292062327e-324
2.4703282292062328e-324 2.2250738585072014e-308 2.2250738585072011e-308 1.7976931348623157e308 1.7976931348623158e308 1.7976931348623159e308
9007199254740993 9007199254740992.5 9223372036854775807 9223372036854775808 -9223372036854775808 -9223372036854775809 18446744073709551616
0.1 0.30000000000000004 1e22 1e23 123456789012345678901234567890 0e999999999999 0.0e-999999999999 1e99999999999999999999 1e-99999999999999999999
1.5f 1.5L 1.5.5 1e5.5 true 12:30 2026-12-25 \u22121 \u0661\u0662""".split()
SPACES = ["", " ", "1 2", " 1", "1 ", "\t1\t", "\u00a01.5\u00a0", "\u20031\u3000", "\x0b1\x0c", "\x1c1\x1f", "\x851", "\u200b1", "- 1", "1\0", "\ufeff1"]


def random_number():
    kind = rng.randrange(6)
    if kind == 0:  # any double, shortest
        return repr(struct.unpack("<d", rng.randbytes(8))[0])
    if kind == 1:  # what instruments write
        return f"{rng.uniform(-1e4, 1e4):.{rng.randrange(0, 9)}f}"
    if kind == 2:
        return f"{rng.uniform(-10, 10) * 10.0 ** rng.randrange(-30, 30):.{rng.randrange(0, 17)}e}"
    if kind == 3:  # next to half way between two doubles: rounding needs every digit
        x = abs(struct.unpack("<d", rng.randbytes(8))[0])
        if not 1e-300 < x < 1e300:
            x = rng.random()
        from decimal import Decimal, localcontext
        with localcontext() as c:
            c.prec = 60
            half = (Decimal(x) + Decimal(float(np.nextafter(x, np.inf)))) / 2
            return f"{half:.{rng.randrange(20, 45)}e}"
    if kind == 4:  # subnormals
        return repr(struct.unpack("<d", struct.pack("<Q", rng.getrandbits(rng.randrange(1, 53)) | rng.getrandbits(1) << 63))[0])
    return str(rng.randrange(-(10 ** rng.randrange(1, 22)), 10 ** rng.randrange(1, 22)))


def as_float(text):
    # a table keeps as text what Python takes but nobody writes as a number: 1_000, digits of other scripts
    if "_" in text or re.search(r"[^\x00-\x7f]", text.strip()):
        return None
    try:
        x = float(text)
    except ValueError:
        return None
    return "nan" if x != x else struct.pack(">d", x).hex()


def as_int(text):
    if as_float(text) is None:
        return None
    try:
        n = int(text)
    except ValueError:
        return None
    return str(n) if -(2**63) <= n < 2**63 else None


def as_time(text):
    # numpy.datetime64 to the nanosecond, except the forms and dates a table does not take as times
    if not re.fullmatch(r"\d{4}-\d\d(-\d\d([T ]\d\d(:\d\d(:\d\d(\.\d{1,9})?)?)?(Z|[+-]\d\d:\d\d)?)?)?", text, re.ASCII):
        return None
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")
        try:
            wide = np.datetime64(text, "s").astype(np.int64)
            t = np.datetime64(text, "ns").astype(np.int64)
        except ValueError:
            return None
    if abs(int(wide) - int(t) // 10**9) > 1 or not -9223372036 <= int(wide) < 9223372036:  # (it wrapped)
        return None
    return str(int(t))


TIMES = ["2026-12-25", "20261225", "2026-12", "2026", "2026-13", "2026-00", "2026-02-29", "2024-02-29", "1900-02-29", "2000-02-29", "2026-04-31",
         "2026-12-25T10", "2026-12-25T10:00", "2026-12-25 10:00:01", "2026-12-25T10:00:01.5", "2026-12-25T10:00:01.123456789", "2026-12-25T10:00:01.",
         "2026-12-25T10:00:01.1234567891", "2026-12-25T24:00", "2026-12-25T23:60", "2026-12-25T23:59:60", "2026-12-25T10:00Z", "2026-12-25T10:00+01:00",
         "2026-12-25T00:30-05:30", "2026-12-25T10Z", "2026-12-25T", "2026-12-25Z", "2026-W52-5", "25/12/2026", "1970-01-01", "1969-12-31T23:59:59.999999999",
         "1677-09-21", "1677-09-22", "1678-01-01", "2262-04-11", "2262-04-12", "2300-01-01", "1600-01-01", "0001-01-01", "9999-12-31", "2026-1-5", "NaT", ""]


def random_time():
    text = f"{rng.randrange(1600, 2320):04}-{rng.randrange(1, 13):02}-{rng.randrange(1, 32):02}"
    if rng.random() < 0.8:
        text += rng.choice("T ") + f"{rng.randrange(0, 25):02}:{rng.randrange(0, 60):02}"
        if rng.random() < 0.7:
            text += f":{rng.randrange(0, 60):02}"
            if rng.random() < 0.6:
                text += "." + "".join(rng.choice("0123456789") for _ in range(rng.randrange(1, 10)))
        text += rng.choice(["", "", "Z", "+05:30", "-11:00"])
    return text


numbers = WRITTEN + SPACES + [random_number() for _ in range(100000)]
times = TIMES + [random_time() for _ in range(5000)]
OUT.write_text(json.dumps({"numbers": [[t, as_float(t), as_int(t)] for t in numbers], "times": [[t, as_time(t)] for t in times]},
                          separators=(",", ":")) + "\n")
print(len(numbers), "numbers,", len(times), "times")
