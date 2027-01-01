"""The contract expression language.

Expressions use a small subset of Python syntax. They are parsed into a typed
tree with three independent readers: a Z3 translator (`to_z3`), a concrete
evaluator (`evaluate`) used to double-check solver answers, and a printer.

A step semantics is assumed: a bare name is the value in the current step and
`pre(x)` is the value in the previous step.
"""
from __future__ import annotations

import ast
from dataclasses import dataclass
from typing import Any, Callable, Iterable, Optional

import z3


class ExprError(ValueError):
    pass


@dataclass(frozen=True)
class Ty:
    kind: str                      # bool | int | enum
    lo: int = None                 # type: ignore[assignment]  # an int always has both bounds, the others have none
    hi: int = None                 # type: ignore[assignment]
    values: tuple = ()
    name: str = ""
    unit: Optional[str] = None     # None = plain number, "*" = literal (fits any unit)

    def show(self) -> str:
        if self.kind == "bool":
            return "bool"
        if self.kind == "enum":
            return self.name or "{" + ", ".join(self.values) + "}"
        r = f"{self.lo}..{self.hi}"
        return f"{r} {self.unit}" if self.unit not in (None, "*") else r


BOOL = Ty("bool")


class E:
    """Immutable expression node. Nodes are interned, so equal trees are the same object."""
    __slots__ = ("op", "args", "ty", "_h", "_v", "_s", "__weakref__")
    op: str
    args: tuple
    ty: Ty
    _h: int
    _v: Optional[frozenset]
    _s: Optional[tuple[int, str]]
    _pool: dict = {}

    def __new__(cls, op: str, args: tuple, ty: Ty):
        # Children are already interned: identity is enough to recognise an equal tree.
        key = (op, tuple(id(a) if isinstance(a, E) else (type(a), a) for a in args), ty)
        hit = cls._pool.get(key)
        if hit is None:
            hit = object.__new__(cls)
            hit.op, hit.args, hit.ty, hit._h, hit._v, hit._s = op, args, ty, hash(key), None, None
            cls._pool[key] = hit
        return hit

    def __hash__(self):
        return self._h

    def __eq__(self, other):
        return self is other

    def __repr__(self):
        return f"E<{show(self)}>"

    def vars(self) -> frozenset:
        """Set of (name, is_pre) pairs."""
        if self._v is None:
            self._v = frozenset([self.args]) if self.op == "var" else \
                frozenset().union(*[a.vars() for a in self.args if isinstance(a, E)])
        return self._v


TRUE = E("const", (True,), BOOL)
FALSE = E("const", (False,), BOOL)


def _int(v: int, unit: Optional[str] = "*") -> E:
    return E("const", (v,), Ty("int", v, v, unit=unit))


def conj(xs: Iterable[E]) -> E:
    xs = [x for x in xs if x != TRUE]
    if any(x == FALSE for x in xs):
        return FALSE
    return TRUE if not xs else xs[0] if len(xs) == 1 else E("and", tuple(xs), BOOL)


def disj(xs: Iterable[E]) -> E:
    xs = [x for x in xs if x != FALSE]
    if any(x == TRUE for x in xs):
        return TRUE
    return FALSE if not xs else xs[0] if len(xs) == 1 else E("or", tuple(xs), BOOL)


def neg(x: E) -> E:
    if x == TRUE:
        return FALSE
    if x == FALSE:
        return TRUE
    return x.args[0] if x.op == "not" else E("not", (x,), BOOL)


def conjuncts(e: E) -> list[E]:
    if e.op == "and":
        return [c for a in e.args for c in conjuncts(a)]
    return [e]


def cases(e: E, guard: E = TRUE):
    """`implies(a, b and implies(c, d))` as separate rules: when a then b, when a and c then d."""
    rest = [a for a in e.args if a.op != "not"] if e.op == "or" else []
    if e.op == "and":
        for a in e.args:
            yield from cases(a, guard)
    elif len(rest) == 1 and len(e.args) > 1:
        yield from cases(rest[0], conj([guard, *[a.args[0] for a in e.args if a.op == "not"]]))
    else:
        yield guard, e


def shift_pre(e: E, constant: Callable[[str], bool], memo: Optional[dict] = None) -> E:
    """Rewrite `e` to talk about the previous step."""
    memo = {} if memo is None else memo
    if e not in memo:
        if e.op == "var":
            name, is_pre = e.args
            if is_pre and not constant(name):
                raise ExprError(f"pre() applied twice to {name}")
            memo[e] = e if constant(name) else E("var", (name, True), e.ty)
        else:
            memo[e] = E(e.op, tuple(shift_pre(a, constant, memo) if isinstance(a, E) else a for a in e.args), e.ty)
    return memo[e]


class Parser:
    """Parses expressions against a symbol table.

    lookup(name) -> ("signal", Ty) | ("def", source_text) | None
    """

    def __init__(self, lookup, constant=lambda n: False, units: Iterable[str] = ()):
        self.lookup, self.constant, self.units = lookup, constant, set(units)
        self._cache: dict[str, E] = {}
        self._stack: list[str] = []

    def parse(self, text) -> E:
        if isinstance(text, bool):
            return TRUE if text else FALSE
        text = " ".join(str(text).split())
        if text not in self._cache:
            try:
                tree = ast.parse(text, mode="eval").body
            except SyntaxError as x:
                raise ExprError(f"syntax error in `{text}`: {x.msg}") from None
            self._cache[text] = self._go(tree)
        return self._cache[text]

    def parse_bool(self, text) -> E:
        e = self.parse(text)
        if e.ty.kind != "bool":
            raise ExprError(f"`{text}` is {e.ty.show()}, expected a condition")
        return e

    # -- node handlers ----------------------------------------------------
    def _name(self, n) -> Optional[str]:
        if isinstance(n, ast.Name):
            return n.id
        if isinstance(n, ast.Attribute):
            base = self._name(n.value)
            return None if base is None else f"{base}.{n.attr}"
        return None

    def _go(self, n) -> E:
        if isinstance(n, (ast.Name, ast.Attribute)):
            return self._ref(self._name(n) or ast.unparse(n))
        if isinstance(n, ast.Constant):
            if isinstance(n.value, bool):
                return TRUE if n.value else FALSE
            if isinstance(n.value, int):
                return _int(n.value)
            if isinstance(n.value, str):
                return E("lit", (n.value,), Ty("enum", name="?"))
            raise ExprError(f"unsupported literal {n.value!r}")
        if isinstance(n, ast.BoolOp):
            xs = [self._bool(v) for v in n.values]
            return conj(xs) if isinstance(n.op, ast.And) else disj(xs)
        if isinstance(n, ast.UnaryOp):
            if isinstance(n.op, ast.Not):
                return neg(self._bool(n.operand))
            if isinstance(n.op, ast.USub):
                a = self._num(n.operand)
                if a.op == "const":
                    return _int(-a.args[0], a.ty.unit)
                return self._arith("sub", _int(0), a)
        if isinstance(n, ast.Compare):
            parts, left = [], n.left
            for op, right in zip(n.ops, n.comparators):
                parts.append(self._cmp(op, left, right))
                left = right
            return conj(parts)
        if isinstance(n, ast.BinOp):
            ops = {ast.Add: "add", ast.Sub: "sub", ast.Mult: "mul", ast.Mod: "mod", ast.FloorDiv: "div"}
            if type(n.op) in ops:
                return self._arith(ops[type(n.op)], self._num(n.left), self._num(n.right))
        if isinstance(n, ast.IfExp):
            c, a, b = self._bool(n.test), self._go(n.body), self._go(n.orelse)
            a, b = self._unify(a, b)
            ty = a.ty
            if ty.kind == "int":
                ty = Ty("int", min(a.ty.lo, b.ty.lo), max(a.ty.hi, b.ty.hi), unit=self._unit(a, b))
            return E("ite", (c, a, b), ty)
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name):
            return self._call(n.func.id, n.args)
        raise ExprError(f"unsupported syntax `{ast.unparse(n)}`")

    def _ref(self, name: str) -> E:
        hit = self.lookup(name)
        if hit is None:
            raise ExprError(f"unknown name `{name}`")
        kind, val = hit
        if kind == "signal":
            return E("var", (name, False), val)
        if name in self._stack:
            raise ExprError("circular definition: " + " -> ".join(self._stack + [name]))
        self._stack.append(name)
        try:
            return self.parse(val)
        finally:
            self._stack.pop()

    def _bool(self, n) -> E:
        e = self._go(n)
        if e.ty.kind != "bool":
            raise ExprError(f"`{ast.unparse(n)}` is {e.ty.show()}, expected a condition")
        return e

    def _num(self, n) -> E:
        e = self._go(n)
        if e.ty.kind != "int":
            raise ExprError(f"`{ast.unparse(n)}` is {e.ty.show()}, expected a number")
        return e

    def _unit(self, a: E, b: E) -> Optional[str]:
        u, v = a.ty.unit, b.ty.unit
        if u == "*":
            return v
        if v == "*" or u == v:
            return u
        raise ExprError(f"unit mismatch: {show(a)} [{u or 'plain'}] vs {show(b)} [{v or 'plain'}]")

    def _unify(self, a: E, b: E) -> tuple[E, E]:
        if a.op == "lit" and b.op == "lit":
            raise ExprError("comparison of two literals")
        if a.op == "lit":
            b, a = self._unify(b, a)
            return a, b
        if b.op == "lit":
            if a.ty.kind != "enum":
                raise ExprError(f"{show(a)} is {a.ty.show()}, not an enumeration")
            if b.args[0] not in a.ty.values:
                raise ExprError(f"'{b.args[0]}' is not a value of {a.ty.show()}")
            return a, E("const", (b.args[0],), a.ty)
        if a.ty.kind != b.ty.kind or (a.ty.kind == "enum" and a.ty.values != b.ty.values):
            raise ExprError(f"type mismatch: {show(a)} is {a.ty.show()}, {show(b)} is {b.ty.show()}")
        if a.ty.kind == "int":
            self._unit(a, b)
        return a, b

    def _cmp(self, op, ln, rn) -> E:
        if isinstance(op, (ast.In, ast.NotIn)):
            if not isinstance(rn, (ast.Set, ast.List, ast.Tuple)):
                raise ExprError("`in` needs a literal set such as {'A', 'B'}")
            left = self._go(ln)
            e = disj([E("eq", self._unify(left, self._go(x)), BOOL) for x in rn.elts])
            return neg(e) if isinstance(op, ast.NotIn) else e
        a, b = self._unify(self._go(ln), self._go(rn))
        if isinstance(op, ast.Eq):
            return E("eq", (a, b), BOOL)
        if isinstance(op, ast.NotEq):
            return neg(E("eq", (a, b), BOOL))
        if a.ty.kind != "int":
            raise ExprError(f"ordering comparison on {a.ty.show()}")
        if isinstance(op, ast.Lt):
            return E("lt", (a, b), BOOL)
        if isinstance(op, ast.LtE):
            return E("le", (a, b), BOOL)
        if isinstance(op, ast.Gt):
            return E("lt", (b, a), BOOL)
        if isinstance(op, ast.GtE):
            return E("le", (b, a), BOOL)
        raise ExprError("unsupported comparison")

    def _arith(self, op: str, a: E, b: E) -> E:
        al, ah, bl, bh = a.ty.lo, a.ty.hi, b.ty.lo, b.ty.hi
        if op in ("add", "sub"):
            unit = self._unit(a, b)
            lo, hi = (al + bl, ah + bh) if op == "add" else (al - bh, ah - bl)
        elif op == "mul":
            if a.op != "const" and b.op != "const" and a.op != "pow2" and b.op != "pow2":
                raise ExprError(f"non-linear product {show(a)} * {show(b)}; bound one side or use pow2()")
            if a.ty.unit not in (None, "*") and b.ty.unit not in (None, "*"):
                raise ExprError(f"product of two quantities with units: {show(a)} * {show(b)}")
            unit = b.ty.unit if a.ty.unit in (None, "*") else a.ty.unit
            if unit == "*" and None in (a.ty.unit, b.ty.unit):
                unit = None
            c = [al * bl, al * bh, ah * bl, ah * bh]
            lo, hi = min(c), max(c)
        else:
            if b.op not in ("const", "pow2") or bl <= 0:
                raise ExprError(f"{op} needs a positive constant or pow2() divisor")
            unit = a.ty.unit
            lo, hi = (0, bh - 1) if op == "mod" else (min(al // bl, al // bh), max(ah // bl, ah // bh))
        if a.op == b.op == "const":
            x, y = a.args[0], b.args[0]
            v = {"add": x + y, "sub": x - y, "mul": x * y, "mod": x % y if y else 0, "div": x // y if y else 0}[op]
            return _int(v, unit)
        return E(op, (a, b), Ty("int", lo, hi, unit=unit))

    def _call(self, f: str, args) -> E:
        def need(k):
            if len(args) != k:
                raise ExprError(f"{f}() takes {k} argument(s)")
        if f in self.units:
            need(1)
            a = self._num(args[0])
            if a.ty.unit not in (None, "*", f):
                raise ExprError(f"{f}() applied to a quantity in {a.ty.unit}")
            t = Ty("int", a.ty.lo, a.ty.hi, unit=f)
            return E("const", a.args, t) if a.op == "const" else E("cast", (a,), t)
        if f == "pre":
            need(1)
            return shift_pre(self._go(args[0]), self.constant)
        if f in ("rise", "fall", "changed", "stable"):
            need(1)
            x = self._go(args[0])
            p = shift_pre(x, self.constant)
            if f in ("rise", "fall"):
                if x.ty.kind != "bool":
                    raise ExprError(f"{f}() needs a condition")
                return conj([x, neg(p)]) if f == "rise" else conj([neg(x), p])
            eq = E("eq", (x, p), BOOL)
            return eq if f == "stable" else neg(eq)
        if f == "implies":
            need(2)
            return disj([neg(self._bool(args[0])), self._bool(args[1])])
        if f == "iff":
            need(2)
            return E("eq", (self._bool(args[0]), self._bool(args[1])), BOOL)
        if f in ("min", "max"):
            need(2)
            a, b = self._num(args[0]), self._num(args[1])
            c = E("le", (a, b), BOOL)
            g = min if f == "min" else max
            ty = Ty("int", g(a.ty.lo, b.ty.lo), g(a.ty.hi, b.ty.hi), unit=self._unit(a, b))
            return E("ite", (c, a, b) if f == "min" else (c, b, a), ty)
        if f == "pow2":
            need(1)
            a = self._num(args[0])
            if a.ty.lo < 0 or a.ty.hi > 128:
                raise ExprError(f"pow2() needs an exponent within 0..128, got {a.ty.show()}")
            if a.op == "const":
                return _int(2 ** a.args[0], None)
            return E("pow2", (a,), Ty("int", 2 ** a.ty.lo, 2 ** a.ty.hi))
        if f == "count":
            xs = [self._bool(a) for a in args]
            return E("count", tuple(xs), Ty("int", 0, len(xs)))
        raise ExprError(f"unknown function {f}()")


# -- printing -------------------------------------------------------------
_PREC = {"or": 1, "and": 2, "not": 3, "eq": 4, "lt": 4, "le": 4, "add": 5, "sub": 5, "mul": 6, "mod": 6, "div": 6}


def show(e: E, outer: int = 0) -> str:
    if e._s is None:
        e._s = _show(e)
    p, s = e._s
    return f"({s})" if p < outer else s


def _show(e: E) -> tuple[int, str]:
    p = _PREC.get(e.op, 9)
    if e.op == "const":
        s = {True: "true", False: "false"}.get(e.args[0], str(e.args[0])) if e.ty.kind == "bool" \
            else repr(e.args[0]) if e.ty.kind == "enum" else str(e.args[0])
    elif e.op == "lit":
        s = repr(e.args[0])
    elif e.op == "var":
        s = f"pre({e.args[0]})" if e.args[1] else e.args[0]
    elif e.op == "not":
        a = e.args[0]
        if a.op == "eq":
            s, p = f"{show(a.args[0], 5)} != {show(a.args[1], 5)}", 4
        else:
            s = f"not {show(a, 3)}"
    elif e.op in ("and", "or"):
        s = f" {e.op} ".join(show(a, p + (a.op in ("and", "or"))) for a in e.args)
    elif e.op in ("ite",):
        s = f"({show(e.args[1])} if {show(e.args[0])} else {show(e.args[2])})"
    elif e.op in ("pow2", "count"):
        s = f"{e.op}({', '.join(show(a) for a in e.args)})"
    elif e.op == "cast":
        s = f"{e.ty.unit}({show(e.args[0])})"
    else:
        sym = {"eq": "==", "lt": "<", "le": "<=", "add": "+", "sub": "-", "mul": "*", "mod": "%", "div": "//"}[e.op]
        s = f"{show(e.args[0], p + (p == 4))} {sym} {show(e.args[1], p + 1)}"
    return p, s


# -- concrete evaluation --------------------------------------------------
def evaluate(e: E, env: Callable[[str, bool], object]):
    g = lambda i: evaluate(e.args[i], env)
    op = e.op
    if op == "const":
        return e.args[0]
    if op == "var":
        return env(*e.args)
    if op == "not":
        return not g(0)
    if op == "and":
        return all(evaluate(a, env) for a in e.args)
    if op == "or":
        return any(evaluate(a, env) for a in e.args)
    if op == "count":
        return sum(bool(evaluate(a, env)) for a in e.args)
    if op == "ite":
        return g(1) if g(0) else g(2)
    if op == "cast":
        return g(0)
    if op == "pow2":
        return 2 ** g(0)
    a, b = g(0), g(1)
    return {"eq": lambda: a == b, "lt": lambda: a < b, "le": lambda: a <= b, "add": lambda: a + b,
            "sub": lambda: a - b, "mul": lambda: a * b, "mod": lambda: a % b, "div": lambda: a // b}[op]()


def compiled(es: list[E]):
    """`evaluate` for many formulas and many situations: a function from a lookup to the list of their values."""
    names: dict[tuple, str] = {}
    lines: list[str] = []
    at: dict[int, str] = {}

    def go(e):
        if id(e) in at:
            return at[id(e)]
        op, a = e.op, None
        if op == "const":
            out = repr(e.args[0])
        elif op == "var":
            out = names.setdefault(tuple(e.args), f"v{len(names)}")
        else:
            a = [go(x) for x in e.args]
            if op == "cast":
                out = a[0]
            else:
                out = f"t{len(lines)}"
                lines.append(f"  {out} = " + (
                    f" {op} ".join(a) if op in ("and", "or") else f"not {a[0]}" if op == "not" else " + ".join(f"bool({x})" for x in a) if op == "count" else
                    f"{a[1]} if {a[0]} else {a[2]}" if op == "ite" else f"2 ** {a[0]}" if op == "pow2" else
                    f"{a[0]} {dict(eq='==', lt='<', le='<=', add='+', sub='-', mul='*', mod='%', div='//')[op]} {a[1]}"))
        at[id(e)] = out
        return out
    result = [go(e) for e in es]
    head = [f"  {v} = look({n!r}, {pre!r})" for (n, pre), v in names.items()]
    scope: dict = {}
    exec("\n".join(["def run(look):", *head, *lines, f"  return [{', '.join(result)}]"]), scope)     # only operators, names and constants made above
    return scope["run"]


# -- Z3 translation -------------------------------------------------------
class Z3Env:
    """Maps signals to Z3 constants. Enumerations are encoded as bounded ints."""

    def __init__(self, tag: str = "", rename: Optional[Callable[[str, bool], str]] = None):
        self.rename = rename or (lambda n, p: f"{n}{'@pre' if p else ''}{tag}")
        self.consts: dict[tuple[str, bool], tuple[Any, Ty]] = {}
        self._memo: dict[E, Any] = {}
        self._decls: dict = {}

    def var(self, name: str, is_pre: bool, ty: Ty):
        key = (name, is_pre)
        if key not in self.consts:
            n = self.rename(name, is_pre)
            self.consts[key] = (z3.Bool(n) if ty.kind == "bool" else z3.Int(n), ty)
        return self.consts[key][0]

    def domain(self, keys=None) -> list:
        out = []
        for k, (c, ty) in self.consts.items():
            if keys is not None and k not in keys:
                continue
            if ty.kind == "int":
                out += [c >= ty.lo, c <= ty.hi]
            elif ty.kind == "enum":
                out += [c >= 0, c < len(ty.values)]
        return out

    def __call__(self, e: E):
        if e not in self._memo:
            self._memo[e] = self._go(e)
        return self._memo[e]

    def _go(self, e: E):
        op = e.op
        if op == "const":
            v = e.args[0]
            if e.ty.kind == "bool":
                return z3.BoolVal(v)
            return z3.IntVal(e.ty.values.index(v) if e.ty.kind == "enum" else v)
        if op == "var":
            return self.var(e.args[0], e.args[1], e.ty)
        a = [self(x) for x in e.args]
        if op == "not":
            return z3.Not(a[0])
        if op == "and":
            return z3.And(*a)
        if op == "or":
            return z3.Or(*a)
        if op == "count":
            return z3.Sum([z3.If(x, 1, 0) for x in a])
        if op == "ite":
            return z3.If(a[0], a[1], a[2])
        if op == "cast":
            return a[0]
        if op == "pow2":
            t = e.args[0].ty
            r = z3.IntVal(2 ** t.hi)
            for i in range(t.hi - 1, t.lo - 1, -1):
                r = z3.If(a[0] == i, z3.IntVal(2 ** i), r)
            return r
        x, y = a
        if op in ("mul", "mod", "div"):
            # A pow2() operand is expanded by cases, so the solver only sees linear terms.
            for i in (0, 1):
                if e.args[i].op == "pow2":
                    exp, t = self(e.args[i].args[0]), e.args[i].args[0].ty
                    f = lambda k: self._lin(op, *((z3.IntVal(k), y) if i == 0 else (x, z3.IntVal(k))))
                    r = f(2 ** t.hi)
                    for j in range(t.hi - 1, t.lo - 1, -1):
                        r = z3.If(exp == j, f(2 ** j), r)
                    return r
            return self._lin(op, x, y)
        return {"eq": lambda: x == y, "lt": lambda: x < y, "le": lambda: x <= y,
                "add": lambda: x + y, "sub": lambda: x - y}[op]()

    @staticmethod
    def _lin(op, x, y):
        return x * y if op == "mul" else x % y if op == "mod" else x / y

    def values(self, model) -> dict:
        """All values that the model names. Goes past the comfortable interface of Z3, which takes most of the time."""
        core, ctx, out = z3.z3core, model.ctx.ref(), {}
        for key, (c, ty) in self.consts.items():
            if key not in self._decls:
                self._decls[key] = c.decl()
            v = core.Z3_model_get_const_interp(ctx, model.model, self._decls[key].ast)
            if v:
                out[key] = core.Z3_get_bool_value(ctx, v) == 1 if ty.kind == "bool" else int(core.Z3_get_numeral_string(ctx, v))
                if ty.kind == "enum":
                    out[key] = ty.values[out[key]] if 0 <= out[key] < len(ty.values) else ty.values[0]
        return out

    def value(self, model, key):
        c, ty = self.consts[key]
        v = model.eval(c, model_completion=True)
        if ty.kind == "bool":
            return z3.is_true(v)
        i = v.as_long()
        return ty.values[i] if ty.kind == "enum" else i
