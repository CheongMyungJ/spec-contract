"""What no proof can settle: the goal behind a request, and what a person expects in a concrete situation.

Goals are written before the contracts and tied to properties, so a request that defeats its own goal is found by proof.

Situations are concrete examples chosen by the solver. Every condition of a requirement that comes from a person's request
is shown both ways, true and false, each time where it alone decides, and as close to its limit as the contracts allow.
What the person answers is kept and proved again with every build: a later requirement cannot silently change it.
"""
from __future__ import annotations

import re
from dataclasses import dataclass, field

import z3

from . import second
from .expr import BOOL, FALSE, TRUE, E, ExprError, Z3Env, evaluate, neg, shift_pre, show
from .model import Clause, Issue, Project
from .verify import Model, _fmt, _imp, _label, _names, _solver

STATUS = ("확인 필요", "승인")
OPEN, APPROVED = STATUS
WORDS = ("forbidden", "allowed")


def requests(p: Project) -> set[str]:
    """What people asked for, as opposed to sentences taken from a document."""
    return {s["id"] for s in p.inventory().get("statements", []) if s.get("kw") == "request"}


def _all(zs):
    """cvc5 cannot read a conjunction of nothing."""
    return z3.And(*zs) if zs else z3.BoolVal(True)


def _src(x) -> list[str]:
    v = x.get("src") or []
    return [v] if isinstance(v, str) else list(v)


def _signed(where: str, x: dict, what: str) -> list[Issue]:
    if x.get("status") not in STATUS:
        return [Issue("error", f"{what}-status", where, f"status must be one of {', '.join(STATUS)}")]
    if x["status"] == APPROVED and not x.get("by"):
        return [Issue("error", f"{what}-status", where, "approved, but `by` does not say by whom")]
    return []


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
    for r in sorted(asked - served):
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
    z: object
    why: list = field(default_factory=list)         # (requirement, condition shown, how it matters)
    clauses: list = field(default_factory=list)
    names: set = field(default_factory=set)

    def add(self, c: Clause, atom, how: str, reqs=()):
        self.clauses.append(c)
        self.names |= c.guard.vars() | getattr(c, "code", c.then).vars()
        self.why += [(r, atom, how) for r in reqs or [c.req]]
        return self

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
        p, asked = self.p, requests(self.p)
        self.recorded = p.situations()
        self.reqs = [r for r in p.reqs.values() if r.clauses and set(_src(r.raw)) & asked]
        self.facts, self.bad, self._sure = {}, {}, {}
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
        return shift([e for e in proved if not self.m.reacts(e)]) + ([z3.Or(_all(later), _all(first))] if first else later)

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
    def _edge(self, a: E):
        """As close to changing its truth value as whole numbers allow."""
        if a.op not in ("lt", "le", "eq") or a.args[0].ty.kind != "int":
            return None
        x, y = self.env(a.args[0]), self.env(a.args[1])
        if a.op == "eq":
            return z3.Or(x == y, x == y + 1, x == y - 1)
        return z3.If(self.env(a), x == y - 1, x == y) if a.op == "lt" else z3.If(self.env(a), x == y, x == y + 1)

    def _wanted(self, c: Clause):
        """(kind, formulas, condition whose limit matters, how it matters) of everything worth showing about a contract.

        The first formula that can hold counts: a condition that fails is best shown where the outcome differs, too.
        """
        env, g, then = self.env, c.guard, getattr(c, "code", c.then)
        own = lambda e: any(not pre and self.p.signals[n].owner == c.party for n, pre in e.vars())
        zg, zt, kind = env(g), env(then), "allowed" if c.kind == "may" else "do"
        when = atoms(g)
        # Only where the outputs always have one definite value; the choice must not depend on what a solver happens to pick.
        clear = c.kind == "contract" and all(self._definite(n) for n, pre in then.vars() if not pre and self.p.signals[n].owner == c.party)
        for a in when:
            other = env(swap(g, a))
            yield kind, [z3.And(zg, z3.Not(other), *([zt] if kind == "allowed" else []))], a, "on"
            if kind == "do":
                off = z3.And(z3.Not(zg), other)
                yield kind, [z3.And(off, z3.Not(zt)), off] if clear else [off], a, "off"
        if not when and c.kind != "contract":
            yield kind, [z3.And(zg, zt)], None, "always"
        if c.kind != "contract":
            return
        inside = [a for a in deep_atoms(then) if not own(a)]
        for a in inside:
            yield kind, [z3.And(zg, env(a))], a, "in"
            yield kind, [z3.And(zg, z3.Not(env(a)))], a, "in"
        if settles(then, own):
            if not when and not inside:
                yield kind, [zg], None, "always"
            return
        for a in [a for a in atoms(then) if own(a)] or [None]:
            if a is not None and a.op in ("lt", "le"):
                yield "allowed", [z3.And(zg, zt)], a, "limit"
            yield "forbidden", [z3.And(zg, z3.Not(zt))], a, "limit"

    def _definite(self, n: str) -> bool:
        """Does every situation give this output one value? Told from the form of the contracts that speak about it."""
        if n not in self._sure:
            own = lambda e: any(not pre and self.p.signals[x].owner == self.p.signals[n].owner for x, pre in e.vars())
            self._sure[n] = self.p.signals[n].cover in ("total", "hold", "default") and all(
                c.kind == "contract" and settles(c.then, own) for c in self.cone if c.kind != "frame" and (n, False) in c.then.vars())
        return self._sure[n]

    def wanted(self) -> tuple[list[Case], list[str]]:
        """Every case that can occur, at its limit where possible; and the contracts for which no answer was found."""
        got: dict = {}
        unknown = []
        for r in self.reqs:
            for c in r.clauses:
                free = None
                for kind, zs, a, how in self._wanted(c):
                    if kind == "forbidden":
                        s = free = free or self._with(c.id)
                    else:
                        s = self.s
                    edge = self._edge(a) if a is not None else None
                    for t in [x for z in zs for x in ([z3.And(z, edge)] if edge is not None else []) + [z]]:
                        k = (kind, t.sexpr(), c.id if kind == "forbidden" else "")
                        if k in got:
                            got[k].add(c, a, how)
                            break
                        v = s.check(t)
                        if v == z3.sat:
                            got[k] = Case(kind, t).add(c, a, how)
                            break
                        if v == z3.unknown:
                            unknown.append(c.id)
        for c in self.cone:                                 # what happens to an output when nobody speaks about it
            if c.kind == "frame":
                n = c.id.split(":")[1]
                reqs = [r.id for r in self.reqs if any((n, False) in getattr(x, "code", x.then).vars() for x in r.clauses)]
                z = self.env(c.guard)
                if reqs and self.s.check(z) == z3.sat:
                    got["idle", n] = Case("do", z).add(c, None, "idle", reqs)
        order = {"safety": 0, "security": 0}
        return sorted(got.values(), key=lambda x: min(order.get(self.p.reqs[r].get("type"), 1) for r in x.reqs)), list(dict.fromkeys(unknown))

    # -- choosing examples --------------------------------------------------------
    def choose(self, cases: list[Case]) -> list[Situation]:
        """Few examples that together show every case."""
        out, rest = [], list(cases)
        while rest:
            first = rest.pop(0)
            s = self._with(first.clauses[0].id) if first.kind == "forbidden" else self.s
            s.push()
            s.add(first.z)
            s.check()
            model, shown = s.model(), [first]
            inputs = lambda c: {x for x in c.names if x[1] or not self._output(c, x[0])}
            if first.kind == "do":
                for c in rest:
                    if c.kind != "do" or not inputs(c) & inputs(first):
                        continue
                    if not z3.is_true(model.eval(c.z, model_completion=True)):
                        if s.check(c.z) != z3.sat:
                            continue
                        model = s.model()
                    s.add(c.z)
                    shown.append(c)
            names = set().union(*[c.names for c in shown])
            for soft in self._plain(names | {(n, True) for n, _ in names if (n, True) in self.env.consts}):
                if not z3.is_true(model.eval(soft, model_completion=True)):
                    if s.check(soft) != z3.sat:
                        continue
                    model = s.model()
                s.add(soft)
            s.pop()
            rest = [c for c in rest if not any(c is x for x in shown)]
            out.append(self._describe(shown, {k: self.env.value(model, k) for k in self.env.consts}))
        return out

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

    def _describe(self, shown: list[Case], vals: dict) -> Situation:
        kind, names = shown[0].kind, set().union(*[c.names for c in shown])
        order = {n: i for i, n in enumerate(self.p.signals)}
        tidy = lambda ks: {_label(k): vals[k] for k in sorted(ks, key=lambda k: (k[1], order[k[0]]))}
        look = lambda n, pre: vals[n, pre]
        notes = list(dict.fromkeys(x for c in shown for x in c.notes(look)))
        s, on = self.s if kind == "do" else self._bare(), {k: z3.Bool(f"__is:{_label(k)}") for k in vals}
        s.push()
        s.add(*[z3.Implies(b, self._is(k, vals[k])) for k, b in on.items()])
        if kind != "do":
            given = self._needed(s, [z3.Not(shown[0].z)], [k for k in vals if k in names], on) or names
            s.pop()
            return Situation(tidy(given), kind, shown, notes=notes)
        outs = {(n, False) for c in shown for n, pre in c.names if not pre and self._output(c, n)}
        fixed = [k for k in vals if k not in outs]
        forced = {k for k in outs if s.check(*[on[x] for x in fixed], z3.Not(self._is(k, vals[k]))) == z3.unsat}
        told = {k for c in shown for k in self._vars(c.z)}
        fixed += [k for k in outs - forced if k in told]    # the case itself depends on a value that is up to the implementation
        goal = z3.Or(*[z3.Not(self._is(k, vals[k])) for k in sorted(forced)], *[z3.Not(c.z) for c in shown])
        given = self._needed(s, [goal], fixed, on) or fixed
        s.pop()
        by = {}
        for k in sorted(forced, key=lambda k: order[k[0]]):
            reqs = [c.req for c in self.cone if c.kind in ("contract", "raise") and k in getattr(c, "code", c.then).vars() and evaluate(c.guard, look)
                    and evaluate(getattr(c, "code", c.then), look)]
            by[k[0]] = ", ".join(dict.fromkeys(reqs)) or {"hold": "keeps its previous value", "default": "its default"}.get(self.p.signals[k[0]].cover, "")
        return Situation(tidy(given), tidy(forced), shown, by, sorted(n for n, _ in outs - forced if (n, False) not in told), notes)

    def _vars(self, z) -> set:
        todo, seen, out = [z], set(), set()
        back = {c.get_id(): k for k, (c, _) in self.env.consts.items()}
        while todo:
            x = todo.pop()
            if x.get_id() in seen:
                continue
            seen.add(x.get_id())
            if x.get_id() in back:
                out.add(back[x.get_id()])
            todo += x.children()
        return out

    def _needed(self, s, goal, fixed, on) -> list | None:
        """The facts that matter: without any one of them the answer would no longer follow. None: it does not follow at all."""
        if s.check(*goal, *[on[k] for k in fixed]) != z3.unsat:
            return None
        core = {str(b) for b in s.unsat_core()}
        keep = [k for k in fixed if str(on[k]) in core]
        for k in sorted(keep, key=lambda k: (not k[1], self.p.is_constant(k[0]), k[0])):     # rather forget the past than the present
            less = [x for x in keep if x != k]
            if s.check(*goal, *[on[x] for x in less]) == z3.unsat:
                keep = less
        return keep

    # -- what was answered ----------------------------------------------------------
    def judge(self, i: str) -> dict:
        """Do the contracts still lead to what was recorded?"""
        if i in self.bad:
            return {"id": i, "verdict": "invalid", "error": self.bad[i]}
        (given, want), said, s = self.known[i], self.recorded[i]["expect"], self.s
        s.push()
        s.add(*given)
        r = s.check()
        if said == "allowed":
            out = {"verdict": {"sat": "proved", "unsat": "broken"}.get(str(r), "unknown"), "actual": "forbidden"}
        elif said == "forbidden":
            out = {"verdict": {"unsat": "proved", "sat": "broken"}.get(str(r), "unknown"), "actual": "allowed"}
        elif r == z3.unsat:
            out = {"verdict": "impossible"}
        else:
            s.add(z3.Not(_all(want)))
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
            out["cvc5"] = second.check(s.to_smt2())
            if out["cvc5"] == ("unsat" if said == "allowed" else "sat"):
                out["verdict"] = "solver-disagreement"
        s.pop()
        return {"id": i, **out}

    def unseen(self, cases: list[Case], ids) -> list[Case]:
        """The cases that no recorded situation shows. A situation shows a case that holds in every example of it."""
        left = list(cases)
        for i in ids:
            said = self.recorded[i]["expect"]
            kind = said if isinstance(said, str) else "do"
            maybe = [c for c in left if c.kind == kind]
            if not maybe:
                continue
            s = self.s if kind == "do" else self._bare()
            s.push()
            s.add(*self.known[i][0])
            shown = {id(c) for c in self._always(s, maybe)}
            s.pop()
            left = [c for c in left if id(c) not in shown]
        return left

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


def assess(m: Model, res: dict, cases=True) -> dict:
    """Judges every recorded situation and finds what no person has been shown yet."""
    proved = {x["id"] for x in res["properties"] if x["verdict"] == "proved"}
    start = res["start"]["contracts"] if res["start"]["verdict"] == "proved" else ()
    if not requests(m.p) and not m.p.situations():
        return {"recorded": [], "cases": 0, "missing": [], "unknown": [], "board": None}
    b = Board(m, proved, start)
    told = [b.judge(i) for i in b.recorded]
    wanted, unknown = b.wanted() if cases else ([], [])
    good = [x["id"] for x in told if x["verdict"] == "proved"]
    return {"recorded": told, "cases": len(wanted), "missing": b.unseen(wanted, good), "unknown": unknown, "board": b}


def issues(p: Project, a: dict, missing=True) -> list[Issue]:
    out = []
    say = lambda v: v if isinstance(v, str) else _fmt(v)
    for x in a["recorded"]:
        i, rec = x["id"], p.situations()[x["id"]]
        out += _signed(i, rec, "situation")
        if x["verdict"] == "broken":
            when = f" when {_fmt(x['when'])}" if x.get("when") else ""
            out.append(Issue("error", "situation-broken", i, f"the answer on record is {say(rec['expect'])}, but the contracts "
                             + (f"also allow {say(x['actual'])}; nothing decides it" if x.get("open") else f"lead to {say(x['actual'])}{when}")))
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
            out.append(Issue("error", "situation-missing", r, f"{k} case(s) were never shown to a person; run `specc situations`"))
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
    rows = {"해석 결정": p.decisions(), "목적": p.goals(), "상황": p.situations().values()}
    return {k: n for k, v in rows.items() if (n := sum(x.get("status", OPEN) != APPROVED for x in v))}
