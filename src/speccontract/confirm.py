"""What no proof can settle: the goal behind a request, and what a person expects in a concrete situation.

Goals are written before the contracts and tied to properties, so a request that defeats its own goal is found by proof.

Situations are concrete examples chosen by the solver. Every condition of a requirement that comes from a person's request
is shown both ways, true and false, each time where it alone decides, and as close to its limit as the contracts allow.
What the person answers is kept and proved again with every build: a later requirement cannot silently change it.
"""
from __future__ import annotations

import multiprocessing as mp
import re
from dataclasses import dataclass, field
from multiprocessing.pool import Pool

import z3

from . import second
from .expr import BOOL, FALSE, TRUE, E, ExprError, Z3Env, _int, evaluate, neg, shift_pre, show
from .model import Clause, Issue, Project
from .verify import Model, _fmt, _imp, _label, _names, _solver, workers

OPEN, APPROVED = "확인 필요", "승인"
LEFT = "맡김"                   # a person was asked and left it to us
SHOWN = "보임"                  # it was on a list that a person saw, and they did not object
KEPT = "자동 보관"              # no person has seen it; it only tells when a later change alters the outcome
STATUS = {"goal": (OPEN, APPROVED), "situation": (OPEN, APPROVED, KEPT), "decision": (OPEN, APPROVED, LEFT, SHOWN)}
WORDS = ("forbidden", "allowed")


def requests(p: Project) -> set[str]:
    """What people asked for, as opposed to sentences taken from a document."""
    return {s["id"] for s in p.inventory().get("statements", []) if s.get("kw") == "request"}


def _all(zs):
    """cvc5 cannot read a conjunction of nothing."""
    return z3.And(*zs) if zs else z3.BoolVal(True)


def _and(*es: E) -> E:
    return E("and", es, BOOL) if len(es) > 1 else es[0]


def _not(e: E) -> E:
    return E("not", (e,), BOOL)


def _src(x) -> list[str]:
    v = x.get("src") or []
    return [v] if isinstance(v, str) else list(v)


def _signed(where: str, x: dict, what: str) -> list[Issue]:
    if x.get("status") not in STATUS[what]:
        return [Issue("error", f"{what}-status", where, f"status must be one of {', '.join(STATUS[what])}")]
    if x["status"] not in (OPEN, KEPT) and not x.get("by"):
        return [Issue("error", f"{what}-status", where, f"`{x['status']}` needs a person, but `by` does not say who")]
    return []


# -- choices that nobody asked for ----------------------------------------------
def level(d: dict) -> int:
    """1: a person must decide | 2: a person sees what was chosen | 3: only written down. Unless said otherwise, a person must decide."""
    return d.get("level", 1)


def check_decisions(p: Project) -> list[Issue]:
    out = []
    for d in p.decisions():
        i = str(d.get("id", "?"))
        out += [Issue("warn", x.code, x.where, x.msg) if d.get("status") == APPROVED and "level" not in d else x      # written before levels existed
                for x in _signed(i, d, "decision")]
        if level(d) not in (1, 2, 3):
            out.append(Issue("error", "decision-level", i, "`level` must be 1 (a person must decide), 2 (a person sees it) or 3 (only written down)"))
        elif level(d) == 3 and not d.get("why"):
            out.append(Issue("error", "decision-level", i, "say in `why` why it matters little which way this goes; otherwise a person should see it"))
        elif level(d) == 1 and d.get("status") == SHOWN:
            out.append(Issue("error", "decision-level", i, f"silence does not settle this; ask, then record `{APPROVED}` or `{LEFT}`"))
    told, asked = {r for d in p.decisions() for r in d.get("affects") or []}, requests(p)
    out += [Issue("warn", "derived-undecided", i, "`derived` says that something was added to the request, but no decision in `decisions.yaml` lists this requirement in `affects`")
            for i, r in p.reqs.items() if r.get("derived") and i not in told and asked & set(r.get("src") or [])]
    return out


# -- goals --------------------------------------------------------------------
def check_goals(p: Project) -> list[Issue]:
    out, seen, asked = [], set(), requests(p)
    props = {q["id"] for q in p.properties}
    for g in p.goals():
        i = str(g.get("id", "?"))
        if i in seen:
            out.append(Issue("error", "goal-dup", i, "declared twice"))
        seen.add(i)
        if not g.get("text"):
            out.append(Issue("error", "goal-field", i, "missing `text`"))
        out += _signed(i, g, "goal")
        src = _src(g)
        if not src or set(src) - asked:
            out.append(Issue("error", "goal-ref", i, f"`src` must name the requests that serve this goal, got {src}"))
        for q in g.get("proved_by") or []:
            if q not in props:
                out.append(Issue("error", "goal-ref", i, f"`proved_by` names `{q}`, which is not a property"))
        if not g.get("proved_by") and not g.get("noproof"):
            out.append(Issue("error", "goal-unproved", i, "name the properties that prove it in `proved_by`, or say in `noproof` how else it is checked"))
    served = {s for g in p.goals() for s in _src(g)}
    for r in sorted(asked - served - p.light()):
        if not re.search(r"-A\d+$", r):                     # an answer belongs to the request it answers
            out.append(Issue("error", "goal-missing", r, "ask what this request should achieve or prevent, then record it in goals.yaml"))
    return out


# -- the conditions of a formula ------------------------------------------------
def _parts(e: E):
    """The operands through which a truth value passes, or None for a condition that has none."""
    if e.op in ("and", "or", "not") or (e.op == "ite" and e.ty.kind == "bool"):
        return e.args
    if e.op == "eq" and e.args[0].ty.kind == "bool" and any(a.op not in ("var", "const") for a in e.args):
        return e.args
    return None


def atoms(e: E) -> list[E]:
    parts = _parts(e)
    if parts is None:
        return [] if e.op == "const" else [e]
    return list(dict.fromkeys(a for x in parts for a in atoms(x)))


def deep_atoms(e: E) -> list[E]:
    """Also the conditions inside a value, such as `n > 5` in `x == (1 if n > 5 else 0)`."""
    if e.ty.kind == "bool" and _parts(e) is None and not any(isinstance(a, E) and _conditional(a) for a in e.args):
        return [] if e.op == "const" else [e]
    return list(dict.fromkeys(a for x in e.args if isinstance(x, E) for a in deep_atoms(x)))


def _conditional(e: E) -> bool:
    return e.op in ("ite", "count") or any(isinstance(a, E) and _conditional(a) for a in e.args)


def swap(e: E, atom: E) -> E:
    """The formula with one condition negated."""
    if e is atom:
        return neg(e)
    return e if _parts(e) is None else E(e.op, tuple(swap(a, atom) for a in e.args), e.ty)


def settles(e: E, own) -> bool:
    """Does the obligation name the value of its outputs, instead of only limiting them?"""
    if e.op == "var" or (e.op == "not" and e.args[0].op == "var"):
        return True
    if e.op == "eq":
        a, b = e.args
        return (a.op == "var" and own(a) and not own(b)) or (b.op == "var" and own(b) and not own(a))
    if e.op == "and":
        return all(settles(a, own) for a in e.args)
    if e.op == "or":
        rest = [a for a in e.args if own(a)]
        return len(rest) == 1 and settles(rest[0], own)
    if e.op == "ite" and e.ty.kind == "bool":
        return not own(e.args[0]) and all(settles(a, own) for a in e.args[1:])
    return False


# -- situations -----------------------------------------------------------------
@dataclass
class Case:
    """Something about a contract that a person should see once."""
    kind: str                       # do: what happens | forbidden, allowed: values beyond and at a limit
    e: E                            # when it is present
    env: Z3Env = field(repr=False)
    why: list = field(default_factory=list)         # (requirement, condition shown, how it matters)
    clauses: list = field(default_factory=list)
    names: set = field(default_factory=set)

    def add(self, c: Clause, atom, how: str, reqs=()):
        self.clauses.append(c)
        self.names |= c.guard.vars() | getattr(c, "code", c.then).vars()
        self.why += [(r, atom, how) for r in reqs or [c.req]]
        return self

    @property
    def z(self):
        return self.env(self.e)

    @property
    def reqs(self):
        return list(dict.fromkeys(r for r, _, _ in self.why))

    def notes(self, look) -> list[str]:
        """Why the example is worth asking about, given the values chosen for it."""
        out = []
        for req, a, how in self.why:
            if how == "idle":
                out.append(f"no requirement applies to `{self.clauses[0].id.split(':')[1]}`")
                continue
            says = {"on": "{} applies because {} is {}", "off": "{} does not apply, only because {} is {}", "in": "{} applies; inside its obligation {} is {}",
                    "limit": "{}: the limit {} is {}"}.get(how, "{} applies")
            out.append(says.format(req, f"`{show(a)}`", str(evaluate(a, look)).lower()) if a is not None else f"{req} {'applies' if how != 'limit' else 'forbids this'}")
        return out


@dataclass
class Situation:
    given: dict
    expect: object                  # {signal: value} | forbidden | allowed
    cases: list
    by: dict = field(default_factory=dict)          # why each value follows
    open: list = field(default_factory=list)        # outputs that nothing determines here
    notes: list = field(default_factory=list)


class Board:
    """Knows which situations the contracts allow and what they lead to."""

    def __init__(self, m: Model, proved=(), start=()):
        self.m, self.p = m, m.p
        p, asked = self.p, requests(self.p) - self.p.light()
        self.recorded = p.situations()
        self.reqs = [r for r in p.reqs.values() if r.clauses and set(_src(r.raw)) & asked]
        self.facts: dict[str, tuple] = {}
        self.bad: dict[str, str] = {}
        self._sure: dict[str, bool] = {}
        self._pins: dict = {}
        self._free: tuple = ("", None)              # the solver without one contract, for the last one asked about
        for i, x in self.recorded.items():
            try:
                self.facts[i] = self._read(x)
            except (ExprError, AttributeError, TypeError) as err:
                self.bad[i] = str(err)
        seed = set().union(set(), *[_names(c.guard) | _names(c.then) for r in self.reqs for c in r.clauses],
                           *[_names(e) for given, expect in self.facts.values() for e in given + (expect or [])])
        self.cone = m.cone(seed, [c for c in p.clauses if c.kind != "may"])
        self.env = Z3Env()
        self.rules = {c.id: self.env(_imp(c)) for c in self.cone}
        self.before = self._before([q["e"] for q in p.properties if q["id"] in proved], set(start))
        for r in self.reqs:
            for c in r.clauses:
                self.env(c.guard), self.env(c.then)
        self.known = {i: ([self.env(e) for e in g], x if x is None else [self.env(e) for e in x]) for i, (g, x) in self.facts.items()}
        self.domain = self.env.domain()
        self.s = self._with()
        self.keys = list(self.env.consts)
        self.samples: dict[str, tuple] = {}         # one example of each recorded situation, as the values of `keys`

    def _before(self, proved: list[E], start: set) -> list:
        """What is known about the previous step: it kept the contracts, or it is what was stored before the first step."""
        p = self.p
        plain = lambda e: not any(pre for _, pre in e.vars()) and not all(p.is_constant(n) for n, _ in e.vars())
        shift = lambda es: [self.env(shift_pre(e, p.is_constant, self.m._shifted)) for e in es if plain(e)]
        later = shift([_imp(c) for c in self.cone if c.strength == "must"] + [e for e in proved if self.m.reacts(e)])
        first = shift([_imp(c) for c in self.cone if c.id in start])
        for n, pre in list(self.env.consts):
            sig = p.signals[n]
            if pre and sig.init is not None:
                first.append(self.env(E("eq", (E("var", (n, True), sig.ty), E("const", (sig.init,), sig.ty)), BOOL)))
        self._past = shift([e for e in proved if not self.m.reacts(e)]), later, first
        return self._past[0] + ([z3.Or(_all(later), _all(first))] if first else later)

    def _with(self, without: str = ""):
        return _solver(self.domain + self.before + [z for i, z in self.rules.items() if i != without])

    def _read(self, x: dict):
        """`given` and `expect` as formulas; a key is a signal, `pre(signal)` or a definition."""
        def one(k, v):
            e = self.p.parser.parse(k)
            if isinstance(v, bool) != (e.ty.kind == "bool"):
                raise ExprError(f"`{k}` is {e.ty.show()}, but the value is {v!r}" + (" (quote words such as 'Off')" if isinstance(v, bool) else ""))
            return (e if v else neg(e)) if isinstance(v, bool) else self.p.parser.parse_bool(f"{k} == {v!r}")
        want = x.get("expect")
        if (want not in WORDS) if isinstance(want, str) else not want and not x.get("open"):
            raise ExprError(f"`expect` needs the values of outputs, or one of {', '.join(WORDS)}")
        return [one(k, v) for k, v in (x.get("given") or {}).items()], None if isinstance(want, str) else [one(k, v) for k, v in (want or {}).items()]

    # -- what has to be shown ---------------------------------------------------
    @staticmethod
    def _edge(a: E) -> E | None:
        """As close to changing its truth value as whole numbers allow."""
        if a.op not in ("lt", "le", "eq") or a.args[0].ty.kind != "int":
            return None
        x, y = a.args
        near = {d: E("eq", (x, E(op, (y, _int(1)), y.ty)), BOOL) for d, op in ((1, "add"), (-1, "sub"))}
        at = E("eq", (x, y), BOOL)
        if a.op == "eq":
            return E("or", (at, near[1], near[-1]), BOOL)
        return E("ite", (a, near[-1], at) if a.op == "lt" else (a, at, near[1]), BOOL)

    def _wanted(self, c: Clause):
        """(kind, formulas, condition whose limit matters, how it matters) of everything worth showing about a contract.

        The first formula that can hold counts: a condition that fails is best shown where the outcome differs, too.
        """
        g, then = c.guard, getattr(c, "code", c.then)
        own = lambda e: any(not pre and self.p.signals[n].owner == c.party for n, pre in e.vars())
        kind = "allowed" if c.kind == "may" else "do"
        when = atoms(g)
        # Only where the outputs always have one definite value; the choice must not depend on what a solver happens to pick.
        clear = c.kind == "contract" and all(self._definite(n) for n, pre in then.vars() if not pre and self.p.signals[n].owner == c.party)
        for a in when:
            other = swap(g, a)
            yield kind, [_and(g, _not(other), *([then] if kind == "allowed" else []))], a, "on"
            if kind == "do":
                off = _and(_not(g), other)
                yield kind, [_and(off, _not(then)), off] if clear else [off], a, "off"
        if not when and c.kind != "contract":
            yield kind, [_and(g, then)], None, "always"
        if c.kind != "contract":
            return
        inside = [a for a in deep_atoms(then) if not own(a)]
        for a in inside:
            yield kind, [_and(g, a)], a, "in"
            yield kind, [_and(g, _not(a))], a, "in"
        if settles(then, own):
            if not when and not inside:
                yield kind, [g], None, "always"
            return
        limits: list[E | None] = [a for a in atoms(then) if own(a)]
        for limit in limits or [None]:
            if limit is not None and limit.op in ("lt", "le"):
                yield "allowed", [_and(g, then)], limit, "limit"
            yield "forbidden", [_and(g, _not(then))], limit, "limit"

    def _definite(self, n: str) -> bool:
        """Does every situation give this output one value? Told from the form of the contracts that speak about it."""
        if n not in self._sure:
            own = lambda e: any(not pre and self.p.signals[x].owner == self.p.signals[n].owner for x, pre in e.vars())
            self._sure[n] = self.p.signals[n].cover in ("total", "hold", "default") and all(
                c.kind == "contract" and settles(c.then, own) for c in self.cone if c.kind != "frame" and (n, False) in c.then.vars())
        return self._sure[n]

    def wanted(self, jobs=1) -> tuple[list[Case], list[str]]:
        """Every case that can occur, at its limit where possible; and the contracts for which no answer was found."""
        got: dict = {}
        unknown = []
        self._asks = []
        for r in self.reqs:
            for c in r.clauses:
                for kind, es, a, how in self._wanted(c):
                    edge = self._edge(a) if a is not None else None
                    self._asks.append((c, kind, [x for e in es for x in ([_and(e, edge)] if edge is not None else []) + [e]], a, how))
        self._seen = self._bits(list(self.samples.values()))
        with Crew(self, jobs, len(self._asks)) as crew:
            for (c, kind, es, a, how), (n, lost) in zip(self._asks, crew.map("_first", range(len(self._asks)), 64)):
                if lost:
                    unknown.append(c.id)
                if n is not None:
                    k = (kind, es[n], c.id if kind == "forbidden" else "")
                    if k not in got:
                        got[k] = Case(kind, es[n], self.env)
                    got[k].add(c, a, how)
        for c in self.cone:                                 # what happens to an output when nobody speaks about it
            if c.kind == "frame":
                n = c.id.split(":")[1]
                reqs = [r.id for r in self.reqs if any((n, False) in getattr(x, "code", x.then).vars() for x in r.clauses)]
                if reqs and self.s.check(self.env(c.guard)) == z3.sat:
                    got["idle", n] = Case("do", c.guard, self.env).add(c, None, "idle", reqs)
        order = {"safety": 0, "security": 0}
        return sorted(got.values(), key=lambda x: min(order.get(self.p.reqs[r].get("type"), 1) for r in x.reqs)), list(dict.fromkeys(unknown))

    def _first(self, i: int) -> tuple[int | None, bool]:
        """Which formula of a question is the first that can hold, and was any left undecided?"""
        c, kind, es, _, _ = self._asks[i]
        lost = False
        for n, e in enumerate(es):
            if kind != "forbidden" and self._seen(e):       # an example is at hand
                return n, lost
            if kind != "forbidden":
                s = self.s
            elif self._free[0] == c.id:
                s = self._free[1]
            else:
                _, s = self._free = c.id, self._with(c.id)
            v = s.check(self.env(e))
            if v == z3.sat:
                return n, lost
            lost |= v == z3.unknown
        return None, lost

    def _bits(self, examples: list[tuple]):
        """For a formula, the examples in which it is true: bit n stands for the n-th one."""
        full, memo = (1 << len(examples)) - 1, {}
        cols = dict(zip(self.keys, zip(*examples)))

        def bits(e: E) -> int:
            if e not in memo:
                memo[e] = go(e)
            return memo[e]

        def go(e: E) -> int:
            if e.op == "const":
                return full if e.args[0] else 0
            if e.op == "not":
                return full & ~bits(e.args[0])
            if e.op == "and":
                r = full
                for a in e.args:
                    r &= bits(a)
                    if not r:
                        break
                return r
            if e.op == "or":
                r = 0
                for a in e.args:
                    r |= bits(a)
                return r
            if e.op == "ite":
                a = bits(e.args[0])
                return a & bits(e.args[1]) | full & ~a & bits(e.args[2])
            if e.op == "eq" and e.args[0].ty.kind == "bool":
                return full & ~(bits(e.args[0]) ^ bits(e.args[1]))
            ks, says = list(e.vars()), {}               # a condition: worked out once for each combination of values
            rows = list(zip(*[cols[k] for k in ks]))
            for row in set(rows):
                at = dict(zip(ks, row))
                says[row] = "1" if evaluate(e, lambda n, pre: at[n, pre]) else "0"
            return int("".join([says[row] for row in reversed(rows)]), 2)
        return bits if examples else lambda e: 0

    # -- choosing examples --------------------------------------------------------
    def choose(self, cases: list[Case], jobs=1) -> list[Situation]:
        """Few examples that together show every case."""
        self._cases = cases
        with Crew(self, jobs, len(cases)) as crew:
            found = [(g, crew.ask("_example", g)) for g in self._groups(cases)]      # worked out while the next groups are looked for
            return [Situation(given, expect, [cases[n] for n in g], *more) for g, answer in found for given, expect, *more in [answer()]]

    def _groups(self, cases):
        """Cases that one example can show together."""
        rest, inputs = list(range(len(cases))), [{x for x in c.names if x[1] or not self._output(c, x[0])} for c in cases]
        while rest:
            first, *rest = rest
            group = [first]
            if cases[first].kind == "do":
                group += self._along(first, [n for n in rest if cases[n].kind == "do" and inputs[n] & inputs[first]])
                gone = set(group)
                rest = [n for n in rest if n not in gone]
            yield group

    def _along(self, first: int, rest: list[int]) -> list[int]:
        """The cases that one example can show together with the first: each one that still fits, in this order."""
        s, out, at, size = self.s, [], 0, 32
        s.push()
        s.add(self._cases[first].z)
        s.check()
        true = self._true(s.model())
        while at < len(rest):
            k, block = 0, rest[at:at + size]
            if not true(rest[at]):
                k, true = self._fits(s, block, true)
            if k is None:
                at, size = at + len(block), min(2 * size, 512)
                continue
            out.append(rest[at + k])
            s.add(self._cases[out[-1]].z)
            at, size = at + k + 1, 32
        s.pop()
        return out

    def _fits(self, s, block: list[int], true) -> tuple:
        """The first of these cases that can hold, with an example of it. Asked together, because most of them cannot."""
        found: tuple = None, true
        while block:
            r = s.check(z3.Or(*[self._cases[n].z for n in block]))
            if r == z3.unsat:
                break
            shows = self._true(s.model()) if r == z3.sat else lambda n: False
            k = next((k for k, n in enumerate(block) if shows(n)), None)
            if k is None:                               # no usable answer: one question for each case
                k = next((k for k, n in enumerate(block) if s.check(self._cases[n].z) == z3.sat), None)
                return found if k is None else (k, self._true(s.model()))
            found, block = (k, shows), block[:k]        # is there an earlier one?
        return found

    def _values(self, model) -> dict:
        named = self.env.values(model)
        return {k: named[k] if k in named else self.env.value(model, k) for k in self.env.consts}

    def _true(self, model):
        """Which cases does this one example show?"""
        vals = self._values(model)
        bits = self._bits([tuple(vals[k] for k in self.keys)])
        return lambda n: bits(self._cases[n].e)

    def _example(self, group: list[int]) -> tuple:
        shown = [self._cases[n] for n in group]
        s = self._with(shown[0].clauses[0].id) if shown[0].kind == "forbidden" else self.s
        s.push()
        s.add(*[c.z for c in shown])
        s.check()
        model = s.model()
        names = set().union(*[c.names for c in shown])
        for soft in self._plain(names | {(n, True) for n, _ in names if (n, True) in self.env.consts}):
            if not z3.is_true(model.eval(soft, model_completion=True)):
                if s.check(soft) != z3.sat:
                    continue
                model = s.model()
            s.add(soft)
        s.pop()
        x = self._describe(shown, self._values(model))
        return x.given, x.expect, x.by, x.open, x.notes

    def _output(self, case: Case, name: str) -> bool:
        """Is this signal a result in the example? Of settings, only those that the obligation speaks about."""
        fixed = self.p.is_constant(name)
        return any(self.p.signals[name].owner == c.party and (not fixed or name in _names(c.then)) for c in case.clauses)

    def _plain(self, names):
        """Wishes that make an example easy to read: ordinary values, and a previous state that differs from the start."""
        for n, pre in sorted(names, key=lambda x: (not self.p.is_constant(x[0]), x[1], x[0])):
            sig, x = self.p.signals[n], self.env.consts[n, pre][0]
            if pre and sig.init is not None and sig.ty.kind != "int":
                yield x != (z3.BoolVal(sig.init) if sig.ty.kind == "bool" else sig.ty.values.index(str(sig.init)))
            elif sig.ty.kind == "int":
                lo, hi = sig.ty.lo, sig.ty.hi
                yield x == ((lo + hi) // 2 if hi - lo <= 1000 else lo + 100)
            elif sig.ty.kind == "bool":
                yield z3.Not(x)

    def _is(self, k, v):
        c, ty = self.env.consts[k]
        return c == (z3.BoolVal(v) if ty.kind == "bool" else ty.values.index(v) if ty.kind == "enum" else v)

    def _pin(self, k, v) -> tuple:
        """A switch for "this signal has this value"."""
        if (k, v) not in self._pins:
            b = z3.Bool(f"__is:{_label(k)}={v}")
            self._pins[k, v] = b, z3.Implies(b, self._is(k, v))
        return self._pins[k, v]

    def _describe(self, shown: list[Case], vals: dict) -> Situation:
        kind, names = shown[0].kind, set().union(*[c.names for c in shown])
        order = {n: i for i, n in enumerate(self.p.signals)}
        tidy = lambda ks: {_label(k): vals[k] for k in sorted(ks, key=lambda k: (k[1], order[k[0]]))}
        look = lambda n, pre: vals[n, pre]
        notes = list(dict.fromkeys(x for c in shown for x in c.notes(look)))
        s, on = self.s if kind == "do" else self._bare(), {k: self._pin(k, v)[0] for k, v in vals.items()}
        s.push()
        s.add(*[self._pin(k, v)[1] for k, v in vals.items()])
        if kind != "do":
            given = self._needed(s, [z3.Not(shown[0].z)], [k for k in vals if k in names], on) or names
            s.pop()
            return Situation(tidy(given), kind, shown, notes=notes)
        outs = {(n, False) for c in shown for n, pre in c.names if not pre and self._output(c, n)}
        fixed = [k for k in vals if k not in outs]
        s.push()
        s.add(*[on[x] for x in fixed])
        forced = {k for k in outs if s.check(z3.Not(self._is(k, vals[k]))) == z3.unsat}
        s.pop()
        told = {k for c in shown for k in c.e.vars()}
        fixed += [k for k in outs - forced if k in told]    # the case itself depends on a value that is up to the implementation
        goal = z3.Or(*[z3.Not(self._is(k, vals[k])) for k in sorted(forced)], *[z3.Not(c.z) for c in shown])
        seen = [k for k in fixed if k[1] or self.p.signals[k[0]].owner not in {c.party for c in shown[0].clauses}]
        given = self._needed(s, [goal], fixed, on, vals) or fixed
        if any(k not in seen for k in given):           # "the fan is off" is a riddle where "it is 60 degrees" would do
            plain = self._needed(s, [goal], seen, on, vals)
            given = plain if plain and len(plain) <= len(given) + 3 else given
        s.pop()
        by = {}
        for k in sorted(forced, key=lambda k: order[k[0]]):
            reqs = [c.req for c in self.cone if c.kind in ("contract", "raise") and k in getattr(c, "code", c.then).vars() and evaluate(c.guard, look)
                    and evaluate(getattr(c, "code", c.then), look)]
            by[k[0]] = ", ".join(dict.fromkeys(reqs)) or {"hold": "keeps its previous value", "default": "its default"}.get(self.p.signals[k[0]].cover, "")
        return Situation(tidy(given), tidy(forced), shown, by, sorted(n for n, _ in outs - forced if (n, False) not in told), notes)

    def _needed(self, s, goal, fixed, on, vals=None) -> list | None:
        """The facts that matter: without any one of them the answer would no longer follow. None: it does not follow at all.

        With `vals`, first the rules that it follows from are picked out, so that the many questions after that are small.
        """
        if vals is not None:
            pins = [self._pin(k, vals[k])[1] for k in fixed]
            rules, core = self._premises(goal + pins, [on[k] for k in fixed])
            if rules is None:
                return None
            fixed = [k for k in fixed if on[k].get_id() in core]
            s = _solver(rules + goal + [self._pin(k, vals[k])[1] for k in fixed])
        if s.check(*goal, *[on[k] for k in fixed]) != z3.unsat:
            return None
        core = {b.get_id() for b in s.unsat_core()}
        keep = [k for k in fixed if on[k].get_id() in core]
        for k in sorted(keep, key=lambda k: (not k[1], self.p.is_constant(k[0]), k[0])):     # rather forget the past than the present
            less = [x for x in keep if x != k]
            if s.check(*goal, *[on[x] for x in less]) == z3.unsat:
                keep = less
        return keep

    # -- what was answered ----------------------------------------------------------
    def judge(self, i: str) -> dict:
        """Do the contracts still lead to what was recorded?"""
        out, sample = self._judge(i)
        if sample:
            self.samples[i] = sample
        return out

    def _judge(self, i: str) -> tuple[dict, tuple | None]:
        if i in self.bad:
            return {"id": i, "verdict": "invalid", "error": self.bad[i]}, None
        (given, want), said, s = self.known[i], self.recorded[i]["expect"], self.s
        s.push()
        s.add(*given)
        r, claim = s.check(), given
        sample = None
        if r == z3.sat:
            model = s.model()
            sample = tuple(self.env.value(model, k) for k in self.keys)
        if said == "allowed":
            out: dict = {"verdict": {"sat": "proved", "unsat": "broken"}.get(str(r), "unknown"), "actual": "forbidden"}
        elif said == "forbidden":
            out = {"verdict": {"unsat": "proved", "sat": "broken"}.get(str(r), "unknown"), "actual": "allowed"}
        elif r == z3.unsat:
            out = {"verdict": "impossible"}
        else:
            claim = [*given, z3.Not(_all(want))]
            s.add(claim[-1])
            r = s.check()
            out = {"verdict": {"unsat": "proved", "sat": "broken"}.get(str(r), "unknown")}
            if r == z3.sat:
                model = s.model()
                vals = {k: self.env.value(model, k) for k in self.env.consts}
                outs = {k for e in self.facts[i][1] for k in e.vars()}
                same = {k for e in self.facts[i][0] for k in e.vars()}
                on = {k: z3.Bool(f"__is:{_label(k)}") for k in vals}
                q = self._with()
                q.add(*given, *[z3.Implies(b, self._is(k, vals[k])) for k, b in on.items()])
                why = self._needed(q, [z3.Or(*[z3.Not(self._is(k, vals[k])) for k in sorted(outs)])], [k for k in vals if k not in outs | same], on)
                out["actual"] = {_label(k): vals[k] for k in sorted(outs)}
                out["open"] = why is None               # nothing determines it: this is only one of the possible values
                out["when"] = {_label(k): vals[k] for k in sorted(why or [])}
        if out["verdict"] == "proved":
            out.pop("actual", None)
            out["cvc5"] = second.check(s.to_smt2()) if said == "allowed" else self._again(s, claim)
            if out["cvc5"] == ("unsat" if said == "allowed" else "sat"):
                out["verdict"] = "solver-disagreement"
        s.pop()
        return {"id": i, **out}, sample

    def _again(self, s, claim: list) -> str:
        """Asks the second solver what Z3 refuted, without the premises that the refutation did not use.

        What is impossible under fewer premises is impossible under all of them.
        """
        used, _ = self._premises(claim)
        if used is not None:
            v = second.check(_solver(used + claim).to_smt2())
            if v != "unknown":
                return v
        return second.check(s.to_smt2())

    def _premises(self, claim: list, marks=()) -> tuple[list | None, set]:
        """The rules that exclude this claim, and which of the assumptions `marks` it takes. None: they do not exclude it."""
        if not hasattr(self, "_t"):
            always, later, first = self._past
            t, n = _solver([]), iter(range(1 << 30))
            mark = lambda zs: [(z3.Bool(f"__use{next(n)}"), z) for z in zs]
            fixed = mark(self.domain + list(self.rules.values()) + always + ([] if first else later))
            later, first = mark(later if first else []), mark(first)
            for b, z in fixed:
                t.assert_and_track(z, b)
            if first:                                   # one of two pasts: only inside each can premises be left out
                on = {b.get_id(): z3.Bool(f"__on{b}") for b, _ in later + first}
                t.add(z3.Or(*[_all([z3.Implies(on[b.get_id()], z) for b, z in xs]) for xs in (later, first)]))
                for b, _ in later + first:
                    t.assert_and_track(on[b.get_id()], b)
            self._t = t, fixed, later, first
        t, fixed, later, first = self._t
        t.push()
        t.add(*claim)
        r = t.check(*marks)
        core = {b.get_id() for b in t.unsat_core()} if r == z3.unsat else set()
        t.pop()
        if r != z3.unsat:
            return None, core
        used = lambda xs: [z for b, z in xs if b.get_id() in core]
        return used(fixed) + ([z3.Or(_all(used(later)), _all(used(first)))] if first else []), core

    def unseen(self, cases: list[Case], ids, jobs=1) -> list[Case]:
        """The cases that no recorded situation shows. A situation shows a case that holds in every example of it."""
        ids = list(ids)
        self._cases, left = cases, dict.fromkeys(range(len(cases)))
        have = [i for i in ids if i in self.samples]
        bits, at = self._bits([self.samples[i] for i in have]), {i: n for n, i in enumerate(have)}
        kinds = {i: x if isinstance(x := self.recorded[i]["expect"], str) else "do" for i in ids}
        true = [bits(c.e) for c in cases]
        with Crew(self, jobs, len(ids)) as crew:
            step = 8 * crew.jobs
            for k in range(0, len(ids), step):
                ask = [(i, [n for n in left if cases[n].kind == kinds[i] and (i not in at or true[n] >> at[i] & 1)]) for i in ids[k:k + step]]
                for got in crew.map("_shown", [x for x in ask if x[1]], 1):
                    for n in got:
                        left.pop(n, None)
        return [cases[n] for n in left]

    def _shown(self, job) -> list[int]:
        i, maybe = job
        s = self.s if self.recorded[i]["expect"] not in WORDS else self._bare()
        s.push()
        s.add(*self.known[i][0])
        shown = {id(c) for c in self._always(s, [self._cases[n] for n in maybe])}
        s.pop()
        return [n for n in maybe if id(self._cases[n]) in shown]

    @staticmethod
    def _always(s, cases: list[Case]) -> list[Case]:
        """The cases that hold in every model of `s`. Asked together, because one model rules out most of them at once."""
        while cases:
            r = s.check(z3.Not(_all([c.z for c in cases])))
            if r == z3.unsat:
                return cases
            model = s.model() if r == z3.sat else None
            rest = [c for c in cases if model is not None and not z3.is_false(model.eval(c.z, model_completion=True))]
            if model is None or len(rest) == len(cases):        # no usable answer: one question for each case
                return [c for c in cases if s.check(z3.Not(c.z)) == z3.unsat]
            cases = rest
        return []

    def _bare(self):
        if not hasattr(self, "_b"):
            self._b = _solver(self.domain)
        return self._b


_BOARD = None


def _work(job):
    return getattr(_BOARD, job[0])(job[1])


class Crew:
    """Asks a board many questions at once. Every answer stands on its own, so the order of asking does not matter."""

    def __init__(self, b: Board, jobs: int | None, size: int):
        self.b, self.jobs = b, workers(jobs) if size > 32 else 1
        self.pool: Pool | None = None

    def __enter__(self):
        global _BOARD
        if self.jobs > 1:
            _BOARD = self.b
            self.pool = mp.get_context("fork").Pool(self.jobs)
        return self

    def __exit__(self, *_):
        global _BOARD
        _BOARD = None
        if self.pool:
            self.pool.terminate()

    def ask(self, name: str, item):
        """A question to answer in the background; the answer comes from the function that is returned."""
        if not self.pool:
            return lambda: getattr(self.b, name)(item)
        return self.pool.apply_async(_work, ((name, item),)).get

    def map(self, name: str, items, chunk: int) -> list:
        if not self.pool:
            return [getattr(self.b, name)(x) for x in items]
        return self.pool.map(_work, [(name, x) for x in items], chunk)


def assess(m: Model, res: dict, cases=True, jobs=None) -> dict:
    """Judges every recorded situation and finds what no person has been shown yet."""
    proved = {x["id"] for x in res["properties"] if x["verdict"] == "proved"}
    start = res["start"]["contracts"] if res["start"]["verdict"] == "proved" else ()
    if not requests(m.p) and not m.p.situations():
        return {"recorded": [], "cases": 0, "missing": [], "unknown": [], "board": None}
    b = Board(m, proved, start)
    with Crew(b, jobs, len(b.recorded)) as crew:
        told = []
        for x, sample in crew.map("_judge", list(b.recorded), 16):
            told.append(x)
            if sample:
                b.samples[x["id"]] = sample
    wanted, unknown = b.wanted(jobs) if cases else ([], [])
    good = [x["id"] for x in told if x["verdict"] == "proved"]
    return {"recorded": told, "cases": len(wanted), "missing": b.unseen(wanted, good, jobs), "unknown": unknown, "board": b}


def issues(p: Project, a: dict, missing=True) -> list[Issue]:
    out = []
    say = lambda v: v if isinstance(v, str) else _fmt(v)
    for x in a["recorded"]:
        i, rec = x["id"], p.situations()[x["id"]]
        out += _signed(i, rec, "situation")
        if x["verdict"] == "broken":
            when = f" when {_fmt(x['when'])}" if x.get("when") else ""
            kept = rec.get("status") == KEPT
            out.append(Issue("error", "situation-broken", i, f"the {'outcome kept' if kept else 'answer'} on record is {say(rec['expect'])}, but the contracts "
                             + (f"also allow {say(x['actual'])}; nothing decides it" if x.get("open") else f"lead to {say(x['actual'])}{when}")
                             + ("; if that is intended, run `specc situations --keep`, which lists what changed" if kept else "")))
        elif x["verdict"] == "impossible":
            out.append(Issue("error", "situation-impossible", i, "the contracts never let this situation occur"))
        elif x["verdict"] != "proved":
            out.append(Issue("error", f"situation-{x['verdict']}", i, x.get("error", "no proof")))
        elif x["cvc5"] == "unknown":
            out.append(Issue("warn", "single-solver", i, "cvc5 answered unknown"))
    if missing:
        n: dict = {}
        for c in a["missing"]:
            for r in c.reqs:
                n[r] = n.get(r, 0) + 1
        for r, k in n.items():
            out.append(Issue("error", "situation-missing", r, f"{k} case(s) are not on record; run `specc situations`, show a person those that matter and store the rest with `--keep`"))
        for c in a["unknown"]:
            out.append(Issue("error", "situation-unknown", c, "could not decide whether every case can occur"))
    return out


def repeated(p: Project, res: dict) -> dict[str, list[str]]:
    """Goals whose every proof only says again what one requirement says, with these requirements."""
    same = {x.get("id"): x.get("repeats", []) for x in res["properties"]}
    return {g["id"]: list(dict.fromkeys(r for q in g["proved_by"] for r in same.get(q, []))) for g in p.goals()
            if g.get("id") and g.get("proved_by") and all(same.get(q) for q in g["proved_by"])}


def pending(p: Project) -> dict[str, int]:
    """What still waits for a person."""
    rows = {"해석 결정": [d for d in p.decisions() if level(d) != 3], "목적": p.goals(), "상황": p.situations().values()}
    return {k: n for k, v in rows.items() if (n := sum(x.get("status", OPEN) == OPEN for x in v))}


def unseen(p: Project) -> dict[str, int]:
    """What was settled without any person seeing it. It does not wait, and it is not agreed to either."""
    rows = {"해석 결정": sum(level(d) == 3 and d.get("status") == OPEN for d in p.decisions()),
            "상황": sum(x.get("status") == KEPT for x in p.situations().values())}
    return {k: n for k, n in rows.items() if n}
