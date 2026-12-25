#!/usr/bin/env python3
"""tests/oracle/expression_syntax.json: expressions over a table's columns, and the tree Python's parser makes of each
with the place of every part (bytes), or null where Python has none or the library refuses it by design.

  tools/oracle/.venv/bin/python -I tools/oracle/make_expression_syntax_oracle.py
"""
import ast
import io
import json
import math
import pathlib
import random
import re
import struct
import tokenize
import warnings

OUT = pathlib.Path(__file__).resolve().parents[2] / "tests" / "oracle" / "expression_syntax.json"

COLUMNS = ["x", "flux", "n_2", "my flux", "\u0394m", "index", "it's"]
FUNCTIONS = {name: (1, 1) for name in (
    "sqrt square exp exp2 expm1 log log2 log10 log1p cbrt sin cos tan arcsin arccos arctan sinh cosh arcsinh arccosh "
    "arctanh deg2rad rad2deg radians degrees abs floor ceil trunc sign isnan isfinite isinf").split()}
FUNCTIONS |= {"round": (1, 2), "arctan2": (2, 2), "hypot": (2, 2), "minimum": (2, 2), "maximum": (2, 2), "where": (3, 3), "clip": (3, 3)}
CONSTANTS = {"pi": math.pi, "e": math.e, "nan": math.nan, "inf": math.inf}
BINARY = {ast.Add: "+", ast.Sub: "-", ast.Mult: "*", ast.Div: "/", ast.FloorDiv: "//", ast.Mod: "%", ast.Pow: "**",
          ast.BitAnd: "&", ast.BitOr: "|"}
COMPARE = {ast.Lt: "<", ast.LtE: "<=", ast.Gt: ">", ast.GtE: ">=", ast.Eq: "==", ast.NotEq: "!="}
UNARY = {ast.USub: "neg", ast.UAdd: "pos", ast.Invert: "~", ast.Not: "~"}


class Refused(Exception):
    pass


def bits(value):
    return struct.pack(">d", value).hex()


class Writer:
    def __init__(self, text):
        self.bytes = text.encode()

    def in_parentheses(self, n):
        return (self.bytes[: n.col_offset].rstrip(b" \t").endswith(b"(")
                and self.bytes[n.end_col_offset:].lstrip(b" \t").startswith(b")"))

    def write(self, n):
        """name[begin:end](arguments): `and`, `or` and `not` are written as &, | and ~, a < b < c as (a < b) & (b < c)."""
        place = f"[{n.col_offset}:{n.end_col_offset}]"
        call = lambda name, args: f"{name}{place}({','.join(self.write(a) for a in args)})"
        match n:
            case ast.Constant(value=bool(v)):
                return ("true" if v else "false") + place
            case ast.Constant(value=int(v)):
                if v >= 2**63:
                    raise Refused
                return f"{v}{place}"
            case ast.Constant(value=float(v)):
                return bits(v) + place
            case ast.Constant(value=str(v)):
                return "text:" + v + place
            case ast.Name(id="index"):
                return "index" + place
            case ast.Name(id=name) if name in COLUMNS and name.isascii():
                return "column:" + name + place
            case ast.Attribute(value=ast.Name(id="np"), attr=name) if name in CONSTANTS:
                return bits(CONSTANTS[name]) + place
            case ast.Call(func=ast.Name(id="col"), args=[ast.Constant(value=str(name))], keywords=[]) if name in COLUMNS:
                return "column:" + name + place
            case ast.Call(func=ast.Attribute(value=ast.Name(id="np"), attr=name), args=args, keywords=[]) if name in FUNCTIONS:
                low, high = FUNCTIONS[name]
                if not low <= len(args) <= high:
                    raise Refused
                return call(name, args)
            case ast.UnaryOp(op=op, operand=a):
                return call(UNARY[type(op)], [a])
            case ast.BinOp(op=op, left=a, right=b) if type(op) in BINARY:
                return call(BINARY[type(op)], [a, b])
            case ast.BoolOp(op=op, values=values):
                return call("&" if isinstance(op, ast.And) else "|", values)
            case ast.Compare(left=a, ops=ops, comparators=rest):
                operands = [a, *rest]
                if any(type(op) not in COMPARE for op in ops):
                    raise Refused
                # x > 1 & y < 2 means x > (1 & y) < 2: refused, since it is never what was meant
                for o in operands:
                    if isinstance(o, ast.BinOp) and isinstance(o.op, (ast.BitAnd, ast.BitOr)) and not self.in_parentheses(o):
                        raise Refused
                pairs = [f"{COMPARE[type(op)]}{place}({self.write(l)},{self.write(r)})" for l, op, r in zip(operands, ops, operands[1:])]
                return pairs[0] if len(pairs) == 1 else f"&{place}({','.join(pairs)})"
        raise Refused


def refused_spelling(text):
    """Comments, numbers in other bases, and strings with a prefix, three quotes, a second string beside them or other
    escapes than \\\\ \\' \\" \\n \\r \\t: Python, but not taken."""
    tokens = list(tokenize.generate_tokens(io.StringIO(text).readline))
    for t, following in zip(tokens, tokens[1:]):
        if t.type in (tokenize.COMMENT, tokenize.FSTRING_START) or (t.type == tokenize.NUMBER and re.match("0[xXoObB]", t.string)):
            return True
        if t.type == tokenize.STRING:
            if t.string[0] not in "'\"" or t.string[:3] in ("'''", '"""') or following.type == tokenize.STRING:
                return True
            if re.search(r"\\[^\\\'\"nrt]", t.string.replace("\\\\", "")):
                return True
    return False


def tree(text):
    try:
        with warnings.catch_warnings():
            warnings.simplefilter("error")  # (1if, "\d": Python only warns so far)
            body = ast.parse(text, mode="eval").body
        return None if refused_spelling(text) else Writer(text).write(body)
    except (SyntaxError, tokenize.TokenError, Refused, ValueError):
        return None


WRITTEN = """x|x + 1|2 * x ** 2|-x ** 2|2 ** -x|2 ** 3 ** 2|x - 1 - 2|x / 2 / 3|x // 2 % 3|- - x|+x|~(x > 1)|not x > 1|not not x > 1
(x > 1) & (flux < 2)|x > 1 & flux < 2|x > 1 and flux < 2|x > 1 or flux < 2 and n_2 == 3|1 < x < 3|1 < x <= flux != 3|(1 < x) < 3
x & 1 == 0|(x & 1) == 0|x == (x | 1)|x < flux | 1|not x|x == not flux|- not x|x and|x or or x|x &&flux|x || flux|!x|x = 1|x === 1|x <> 1
index|index + 1|col("index")|col("my flux")|col('my flux') * 2|col("it's")|col('it\\'s')|col("\u0394m")|\u0394m|col()|col(x)|col("no")|col("x", "x")|col("x",)|col|my flux
np.pi|np.e * x|np.nan|np.inf|np . pi|np.|np|np.no|np.sqrt|np.sqrt(x)|np.sqrt(x,)|np.sqrt( x + 1 )|np.sqrt()|np.sqrt(,)|np.sqrt(x, x)|np.sqrt(x|np.sqrt x|np.pi()
np.where(x > 1, flux, 0)|np.where(x > 1, flux)|np.round(x)|np.round(x, 2)|np.round(x, decimals=2)|np.clip(x, 0, 1)|np.clip(x, None, 1)|np.tanh(x)|sqrt(x)
1|007|00|0|1_000|1__0|1_|_1|1.|.5|1.5e3|1.5e|1e5|1E-5|1e+5|1_0.0_1e1_0|1._5|0x10|0b1|1j|1.5j|1e400|9223372036854775807|9223372036854775808|1.real|1..real|1 .real|1.2.3|1and 2|1 and 2|1if x else 2|1x
True|False|None|true|x if x else 1|lambda x: x|x is x|x in x|x not in x|x[0]|x.y|[x]|{x}|(x)|((x))|()|(|)|(x|x)|(x,)|x, x|x;|x:=1|(x:=1)|$x|x $|x @ x|x ^ 2|x << 1|x >> 1|x!=1|x ! = 1|x< =1
'a'|"a"|'a|a'|"a'b"|'a"b'|'a\\\\b'|'a\\nb'|'a\\tb'|'a\\rb'|'\\"'|'\\x41'|'\\d'|''|""|\"\"\"a\"\"\"|'a' 'b'|r'a'|b'a'|f'a'|u'a'|'\u00e9'|x == 'a'|'a' + 'b'
(x + 1) * 2|2 * (x + 1)|( x ) + ( 1 )|((x + 1)) * ((2))|-(x)|(x) ** (2)|(x)(1)|x (1)|x 1|1 x|x x|x\t+\t1\t|x\u00a0+ 1|x # y|x + + 1|x + * 1|x ** ** 2|* x|x *|"""


def random_tree(rng, depth):
    """An expression's text, with parentheses only here and there: precedence decides the rest."""
    if depth == 0 or rng.random() < 0.15:
        return rng.choice(["x", "flux", "n_2", "index", 'col("my flux")', 'col("\u0394m")', "1", "2", "0.5", "1e3", "np.pi", "'a\u00e9'", "True"])
    a, b = random_tree(rng, depth - 1), random_tree(rng, depth - 1)
    space = rng.choice(["", " ", "  "])
    kind = rng.random()
    if kind < 0.35:
        text = a + space + rng.choice(["+", "-", "*", "/", "//", "%", "**"]) + space + b
    elif kind < 0.5:
        text = f"({a}){space}{rng.choice('&|')}{space}({b})"
    elif kind < 0.55:
        text = a + space + rng.choice("&|") + space + b
    elif kind < 0.68:
        text = a + space + rng.choice(["<", "<=", ">", ">=", "==", "!="]) + space + b
    elif kind < 0.78:
        text = a + " " + rng.choice(["and", "or"]) + " " + b
    elif kind < 0.88:
        text = rng.choice(["-", "+", "~", "not ", "- "]) + a
    else:
        name = rng.choice(list(FUNCTIONS))
        text = f"np.{name}({space}{(',' + space).join([a, b, 'x'][: FUNCTIONS[name][1]])}{space})"
    return f"({space}{text})" if rng.random() < 0.35 else text


def main():
    rng = random.Random(15)
    texts = [t.lstrip(" ") for line in WRITTEN.split("\n") for t in line.split("|")]  # (Python takes a space before for indentation)
    texts += ["x | flux", "(x > 1) | (flux < 2)", "x > 1 | flux < 2", "x || flux", "x | | flux"]
    texts += [random_tree(rng, rng.randrange(1, 5)) for _ in range(3000)]
    pieces = ["x", "flux", "1", "2.5", "+", "-", "*", "/", "**", "//", "(", ")", "(", ")", "<", "==", "&", "|", "~", " ", " ", "not ", " and ", " or ",
              "np.", "sqrt", "np.sqrt(", "col(", '"x"', ",", "'", ".", "=", "np.pi", "e", "_"]
    texts += ["".join(rng.choice(pieces) for _ in range(rng.randrange(2, 9))).lstrip(" ") or "x" for _ in range(3000)]
    cases = [{"text": t, "tree": tree(t)} for t in texts]
    OUT.write_text(json.dumps({"columns": COLUMNS, "cases": cases}, separators=(",", ":")) + "\n")
    print(len(cases), "expressions,", sum(c["tree"] is not None for c in cases), "taken")


main()
