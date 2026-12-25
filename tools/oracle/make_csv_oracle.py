#!/usr/bin/env python3
"""tests/oracle/csv.json: texts that are awkward to split into fields, and the rows Python's csv module reads from them
(its default, lenient reading; strict=False).

  tools/oracle/.venv/bin/python -I tools/oracle/make_csv_oracle.py
"""
import csv
import io
import json
import pathlib
import random

OUT = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "csv.json"

WRITTEN = [
    "", "\n", "a", "a\n", "a,b\n1,2\n", "a,b\r\n1,2\r\n", "a,b\r1,2\r", "a\n\nb", "\n\n", "\r\n\r\n", "\r\r\n\n",
    ",", ",\n", ",,\n,", '""', '"",""\n', '"a,b",c\n', '"a\nb",c\n', '"a\r\nb"\r\nc', '"say ""hi"""\n', '"a"b,c\n', '"a"b"c",d\n',
    'a"b,c"\n', ' "a",b\n', '"a" ,b\n', '"open,\nnever closed\n', '"', '""a', '"""', '""""', 'a,"', "a\0b,c\n", "\ufeffa,b\n1,2\n", '\ufeff"a",b\n',
    "\u00f1,\u6f22\u5b57,\U0001d49c\n", "a\u2028b,c\x0bd\x0ce\x85f\n",
]


def rows(text, delimiter, quote):
    # (the byte order mark is not part of the first field: the encoding "utf-8-sig" removes it)
    stream = io.StringIO(text.removeprefix("\ufeff"), newline="")
    how = {"quotechar": quote} if quote else {"quoting": csv.QUOTE_NONE}
    return list(csv.reader(stream, delimiter=delimiter, **how))


def main():
    rng = random.Random(15)
    cases = [(text, ",", '"') for text in WRITTEN]
    for _ in range(3000):
        delimiter, quote = rng.choice([(",", '"'), (",", '"'), (";", '"'), ("\t", '"'), ("|", "'"), (",", "")])
        pieces = [delimiter, delimiter, quote or '"', quote or '"', "\n", "\r", "\r\n", "a", "1.5", " ", ",", "\u00e9", (quote or '"') * 2]
        cases.append(("".join(rng.choice(pieces) for _ in range(rng.randrange(1, 16))), delimiter, quote))
    OUT.write_text(json.dumps([{"text": t, "delimiter": d, "quote": q, "rows": rows(t, d, q)} for t, d, q in cases], separators=(",", ":")) + "\n")
    print(len(cases), "texts")


main()
