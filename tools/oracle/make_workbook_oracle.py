#!/usr/bin/env python3
"""tests/oracle/workbooks/: Excel workbooks, and in workbooks.json the values that openpyxl reads from them.

  python -m venv VENV; VENV/bin/pip install openpyxl==3.1.5
  VENV/bin/python -I tools/oracle/make_workbook_oracle.py
"""
import datetime
import io
import json
import math
import pathlib
import random
import zipfile

import openpyxl
import openpyxl.chart
from openpyxl.cell.rich_text import CellRichText, TextBlock
from openpyxl.cell.text import InlineFont
from openpyxl.utils.datetime import CALENDAR_MAC_1904

OUT = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "workbooks"
DAY = datetime.datetime


def plain():
    book = openpyxl.Workbook()
    s = book.active
    s.title = "stars & more"
    s.append(["id", "flux", "ok", "seen", "name", "code", None, "n"])
    rng = random.Random(18)
    for i in range(40):
        s.append([i - 3, rng.uniform(-1, 1) * 10.0 ** rng.randrange(-300, 300), i % 3 == 0, DAY(1901, 3, 1) + datetime.timedelta(milliseconds=rng.randrange(10 ** 13)),
                  rng.choice(["a", "\u6f22\u5b57 \u00e9", " spaces ", "two\nlines", "<&>\"'"]), f"{i:05d}", None, rng.choice([1.0, 2.5, 3])])
    s["B5"] = s["E7"] = s["D9"] = None
    s["A44"] = 7  # after an empty row
    two = book.create_sheet("second")
    two["C4"], two["D4"] = "x", "y"  # not in the corner
    for i in range(5):
        two.cell(5 + i, 3, i)
        two.cell(5 + i, 4, i / 8)
    hidden = book.create_sheet("hidden")
    hidden.sheet_state = "hidden"
    hidden.append([1, 2])
    hidden.append([3, 4])
    book.create_sheet("empty")
    chart = openpyxl.chart.BarChart()
    chart.add_data(openpyxl.chart.Reference(two, min_col=4, min_row=4, max_row=9), titles_from_data=True)
    book.create_chartsheet("chart").add_chart(chart)
    return book


def dates(epoch):
    book = openpyxl.Workbook()
    if epoch:
        book.epoch = CALENDAR_MAC_1904
    s = book.active
    s.append(["days", "formatted", "duration", "time"])
    formats = ["yyyy-mm-dd", "mm-dd-yy", "d-mmm", "h:mm AM/PM", "m/d/yy h:mm", "[$-409]d-mmm", "yyyy;@", 'yyyy" year"', "mmm", "s.000"]
    values = [1, 2, 58.25, 59, 59.5, 60, 60.5, 61, 61.75, 2.0000001, 367, 45000.123456789, 45000.9999999999, 20000.5] + [random.Random(4).uniform(61, 90000) for _ in range(40)]
    for i, v in enumerate(values):
        s.append([v, v, v, v % 1])
        s.cell(i + 2, 2).number_format = formats[i % len(formats)]
        s.cell(i + 2, 3).number_format = ["[h]:mm:ss", "[mm]:ss", "[Red]0", '"day" 0', "0\\d", "0_d", '#,##0 "m"'][i % 7]
        s.cell(i + 2, 4).number_format = "h:mm:ss"
    return book


def rich():
    book = openpyxl.Workbook()
    s = book.active
    s.append(["text", "formula", "mixed"])
    s.append([CellRichText("plain ", TextBlock(InlineFont(b=True), "bold"), " end"), "=1+1", 1])
    s.append(["=A1", 2, "word"])
    return book


def said(value):
    if isinstance(value, bool) or value is None or isinstance(value, str):
        return value
    if isinstance(value, datetime.datetime):
        return {"time": value.isoformat()}
    if isinstance(value, datetime.time):
        return {"part": (value.hour * 3600 + value.minute * 60 + value.second) * 1000 + value.microsecond // 1000}
    if isinstance(value, datetime.timedelta):
        return {"duration": value.total_seconds()}
    return {"number": float(value).hex()}


class Unseekable(io.RawIOBase):
    """A stream that cannot go back, for which zip files are written with the sizes after the data."""

    def __init__(self):
        self.kept = b""

    def writable(self):
        return True

    def write(self, data):
        self.kept += bytes(data)
        return len(data)


def main():
    OUT.mkdir(exist_ok=True)
    out = {}
    for name, book, streamed in (("plain", plain(), False), ("dates1900", dates(False), True), ("dates1904", dates(True), False), ("rich", rich(), False)):
        stream = io.BytesIO()
        book.save(stream)
        # the same entries with a date that does not change
        kept = Unseekable() if streamed else io.BytesIO()
        with zipfile.ZipFile(stream) as old, zipfile.ZipFile(kept, "w", zipfile.ZIP_DEFLATED) as new:
            for entry in old.namelist():
                data = old.read(entry)
                if entry == "docProps/core.xml":
                    continue
                new.writestr(zipfile.ZipInfo(entry), data, zipfile.ZIP_DEFLATED)
        content = kept.kept if streamed else kept.getvalue()
        (OUT / f"{name}.xlsx").write_bytes(content)
        read = openpyxl.load_workbook(io.BytesIO(content), data_only=True)
        out[name] = [{"name": s.title, "state": s.sheet_state, "rows": [[said(c) for c in row] for row in s.iter_rows(min_row=1, min_col=1, values_only=True)]} for s in read.worksheets]
    (OUT / "workbooks.json").write_text(json.dumps(out, separators=(",", ":")) + "\n")


if __name__ == "__main__":
    main()
