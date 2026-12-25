#!/usr/bin/env python3
"""tests/oracle/expression_values.json: a small table and expressions over it with the columns NumPy makes of them, or
null where NumPy or Python raises an error or the library refuses by design (the reasons are at `check`).

  tools/oracle/.venv/bin/python -I tools/oracle/make_expression_values_oracle.py
"""
import ast
import json
import operator
import pathlib
import random
import resource
import struct
import warnings

import numpy as np

resource.setrlimit(resource.RLIMIT_AS, (4 << 30, 4 << 30))
warnings.simplefilter("ignore")
assert np.__version__ == "2.5.3"
OUT = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "expression_values.json"

ROWS = 24
rng = random.Random(1508)
BIG = 2**63 - 1


def reals():
    special = [0.0, -0.0, 1.0, -1.0, 2.0, 0.5, float("nan"), float("inf"), float("-inf"), 5e-324, 1e300, -1e-300, 2.0**53, 2.5, -2.5]
    return np.array([rng.choice(special) if rng.random() < 0.4 else rng.uniform(-20, 20) for _ in range(ROWS)])


def integers(low, high, special):
    return np.array([rng.choice(special) if rng.random() < 0.3 else rng.randint(low, high) for _ in range(ROWS)], dtype=np.int64)


def times():
    return np.array(["2026-%02d-%02dT%02d:30:00.5" % (rng.randint(1, 3), rng.randint(1, 28), rng.randint(0, 23)) for _ in range(ROWS)], dtype="datetime64[ns]")


def texts():
    return np.array([rng.choice(["", "a", "b", "ab", "\u00e9", "\u6f22", "\U0001d49c", "B"]) for _ in range(ROWS)])


COLUMNS = {
    "i": integers(-9, 9, [0, 1, 2]), "j": integers(0, 5, [0, 1, 2]), "k": integers(-10**18, 10**18, [BIG, -BIG - 1, 2**53 + 1, -1, 0]),
    "f": reals(), "g": reals(), "b": np.array([rng.random() < 0.5 for _ in range(ROWS)]), "c": np.array([rng.random() < 0.5 for _ in range(ROWS)]),
    "s": texts(), "u": texts(), "t": times(), "v": times(),
}
MISSING = {name: np.zeros(ROWS, dtype=bool) for name in COLUMNS}
for name in ("j", "g", "c", "u", "v"):  # a missing row holds what the library's columns hold there
    MISSING[name] = np.array([rng.random() < 0.2 for _ in range(ROWS)])
    COLUMNS[name][MISSING[name]] = {"g": float("nan"), "u": "", "v": np.datetime64(0, "ns")}.get(name, 0)
COLUMNS["t"][3] = COLUMNS["v"][3]


class Refused(Exception):
    pass


def kind(v):
    if isinstance(v, (bool, int, float, str)) and not isinstance(v, np.generic):
        return {bool: "bool", int: "int64", float: "float64", str: "text"}[type(v)]
    d = np.asarray(v).dtype
    return "text" if d.kind == "U" else str(d)


def check(v):
    """What no column can hold: complex numbers, whole numbers beyond 64 bits, int8 and float16 (NumPy's answers to some
    arithmetic of booleans), differences of times."""
    if isinstance(v, int) and not isinstance(v, bool) and not -BIG - 1 <= v <= BIG:
        raise Refused
    if isinstance(v, complex) or kind(v) not in ("bool", "int64", "float64", "text", "datetime64[ns]"):
        raise Refused
    return v


BINARY = {ast.Add: operator.add, ast.Sub: operator.sub, ast.Mult: operator.mul, ast.Div: operator.truediv, ast.FloorDiv: operator.floordiv,
          ast.Mod: operator.mod, ast.Pow: operator.pow, ast.BitAnd: operator.and_, ast.BitOr: operator.or_}
COMPARE = {ast.Lt: operator.lt, ast.LtE: operator.le, ast.Gt: operator.gt, ast.GtE: operator.ge, ast.Eq: operator.eq, ast.NotEq: operator.ne}


def arithmetic(op, a, b):
    kinds = {kind(a), kind(b)}
    if "datetime64[ns]" in kinds or ("text" in kinds and (kinds != {"text"} or op is not ast.Add)):
        raise Refused  # (t + 1 is a nanosecond later; "a" * 2)
    if op is ast.Div and all(isinstance(v, int) for v in (a, b)) and max(abs(a), abs(b)) > 2**53:
        raise Refused  # (Python divides whole numbers exactly)
    if op is ast.Pow and all(isinstance(v, (int, float)) and not isinstance(v, np.generic) for v in (a, b)):
        if isinstance(b, int) and abs(a) > 1 and b > 64:
            raise Refused  # (more than 64 bits, and Python would compute them all)
        if any(isinstance(v, float) and np.isinf(v) for v in (a, b)):
            raise Refused
    return BINARY[op](a, b)


def comparison(op, a, b):
    kinds = {kind(a), kind(b)}
    if "datetime64[ns]" in kinds and "text" in kinds:  # a text written beside a time is read as one
        a, b = (np.datetime64(v, "ns") if isinstance(v, str) else v for v in (a, b))
        if "text" in {kind(a), kind(b)}:
            raise Refused
    elif len(kinds) > 1 and kinds & {"text", "datetime64[ns]"}:
        raise Refused  # (NumPy's == is always False there)
    return COMPARE[op](a, b)


def condition(v):
    """`and`, `or` and `not` are of conditions, and work on each row."""
    if kind(v) != "bool":
        raise Refused
    return v


def evaluate(n):
    match n:
        case ast.Constant(value=v):
            return check(v)
        case ast.Name(id="index"):
            return np.arange(ROWS)
        case ast.Name(id=name):
            return COLUMNS[name]
        case ast.UnaryOp(op=ast.Not(), operand=a):
            return np.logical_not(condition(evaluate(a))) if not isinstance(v := evaluate(a), bool) else not v
        case ast.UnaryOp(op=op, operand=a):
            v = evaluate(a)
            if isinstance(op, ast.Invert) and isinstance(v, bool):
                raise Refused  # (~True is -2)
            return check({ast.USub: operator.neg, ast.UAdd: operator.pos, ast.Invert: operator.invert}[type(op)](v))
        case ast.BinOp(op=op, left=a, right=b):
            return check(arithmetic(type(op), evaluate(a), evaluate(b)))
        case ast.BoolOp(op=op, values=values):
            out = condition(evaluate(values[0]))
            for v in values[1:]:
                out = (operator.and_ if isinstance(op, ast.And) else operator.or_)(out, condition(evaluate(v)))
            return out
        case ast.Compare(left=a, ops=ops, comparators=rest):
            operands = [evaluate(o) for o in (a, *rest)]
            out = comparison(type(ops[0]), *operands[:2])
            for op, l, r in zip(ops[1:], operands[1:], operands[2:]):
                out = out & comparison(type(op), l, r)
            return out
    raise Refused


def used(n):
    return [m.id for m in ast.walk(n) if isinstance(m, ast.Name) and m.id in COLUMNS]


def answer(text):
    body = ast.parse(text, mode="eval").body
    try:
        missing = np.zeros(ROWS, dtype=bool)
        for name in used(body):
            missing |= MISSING[name]
        value = evaluate(body)
    except (Refused, TypeError, ValueError, ZeroDivisionError, OverflowError):
        return None
    return written(np.broadcast_to(np.asarray(value), ROWS), missing)


def written(a, missing):
    cell = {"b": lambda v: int(v), "i": lambda v: str(int(v)), "f": lambda v: struct.pack(">d", v).hex(), "U": str, "M": lambda v: str(int(v.astype(np.int64)))}[a.dtype.kind]
    return {"type": {"b": "boolean", "i": "integer", "f": "real", "U": "text", "M": "time"}[a.dtype.kind],
            "rows": [None if m else cell(v) for v, m in zip(a, missing)]}


ATOMS = ["i", "j", "k", "f", "g", "b", "c", "s", "u", "t", "v", "index", "2", "-1", "0", "3", "0.5", "2.0", "-1.0", "1.5", "True", "'a'", "'2026-02-01'", "7", "1e10", "9007199254740993"]
WEIGHTS = [6, 4, 3, 6, 4, 4, 2, 2, 1, 2, 1, 2, 3, 2, 2, 1, 2, 1, 1, 1, 1, 2, 2, 1, 1, 1]


def tree(depth):
    if depth == 0 or rng.random() < 0.1:
        return rng.choices(ATOMS, WEIGHTS)[0]
    a, b = tree(depth - 1), tree(depth - 1)
    r = rng.random()
    if r < 0.6:
        return f"({a}) {rng.choice(['+', '-', '*', '/', '//', '%', '**'])} ({b})"
    if r < 0.68:
        return f"({a}) {rng.choice('&|')} ({b})"
    if r < 0.82:
        return f"({a}) {rng.choice(['<', '<=', '>', '>=', '==', '!='])} ({b})"
    if r < 0.86:
        return f"({a}) < ({b}) <= ({tree(depth - 1)})"
    if r < 0.92:
        return f"({a}) {rng.choice(['and', 'or'])} ({b})"
    return f"{rng.choice(['-', '+', '~', 'not '])}({a})"


def main():
    pairs = [f"{a} {op} {b}" if not a.startswith("-") or op != "**" else f"({a}) {op} {b}" for a in ATOMS for b in ATOMS
             for op in ("+", "-", "*", "/", "//", "%", "**", "&", "|", "<", "==", "and")]
    texts = pairs + [f"{op}{a}" for op in ("-", "+", "~", "not ") for a in ATOMS]
    # as many as are asked for of those that are taken, and a few of the others
    taken = refused = 0
    while taken < 2000:
        text = tree(rng.randrange(2, 5))
        if answer(text) is not None:
            taken += 1
        elif refused < 500:
            refused += 1
        else:
            continue
        texts.append(text)
    columns = [{"name": name, **written(a, MISSING[name])} for name, a in COLUMNS.items()]
    cases = [{"text": t, "column": answer(t)} for t in dict.fromkeys(texts)]
    OUT.write_text(json.dumps({"columns": columns, "operators": cases}, separators=(",", ":"), ensure_ascii=False) + "\n")
    print(len(cases), "expressions,", sum(c["column"] is not None for c in cases), "taken")


main()
