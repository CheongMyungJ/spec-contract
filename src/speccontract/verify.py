"""Proof obligations over the whole contract model.

Parties act in a fixed order inside a step (for example config, host, controller).
For a party, the obligations are *realizable* when

    for every input (earlier parties, constants, previous step)
    there is an output satisfying every active contract.

That is stronger than plain satisfiability, which a set of conditional contracts
passes trivially. Contracts that share outputs form a component; components are
independent and are proved separately, which also gives incremental checking.
"""
from __future__ import annotations

import functools
import gzip
import hashlib
import json
import multiprocessing as mp
import os
import time
from collections import defaultdict, deque
from dataclasses import dataclass
from pathlib import Path
from typing import Any

import z3

from . import __version__
from . import second
from .expr import BOOL, FALSE, TRUE, E, Ty, ExprError, Z3Env, compiled, conj, neg, shift_pre, show
from .model import Clause, Issue, Project

ENGINE = f"specc-{__version__}/18"
TIMEOUT_MS = 30_000
MAX_CONFLICTS = 25
HINTS = "hints.json.gz"
PAST = "~reachable"


# -- second solver ----------------------------------------------------------
def _solver(asserts, timeout=TIMEOUT_MS):
    s = z3.Solver()
    s.set("timeout", timeout)
    s.add(*asserts)
    return s


def _needed(s) -> str:
    """The refuted question of `s` for a second solver, without the premises that the refutation did not use.

    What is impossible under fewer premises is impossible under all of them.
    """
    xs, smt = list(s.assertions()), s.to_smt2()
    if len(smt) < 200_000:
        return smt
    on = [z3.Bool(f"__use{i}") for i in range(len(xs))]
    q = _solver([z3.Implies(b, x) for b, x in zip(on, xs)])
    if q.check(*on) != z3.unsat:
        return smt
    core = {str(b) for b in q.unsat_core()}
    return _solver([x for b, x in zip(on, xs) if str(b) in core]).to_smt2()


# -- components -------------------------------------------------------------
class Component:
    def __init__(self, party: str, outs: list[str], clauses: list[Clause]):
        self.party, self.outs, self.clauses = party, sorted(outs), clauses

    @property
    def name(self):
        return f"{self.party}:{self.outs[0]}" + (f"+{len(self.outs) - 1}" if len(self.outs) > 1 else "")


def _names(e: E):
    return {n for n, _ in e.vars()}


@functools.cache
def _of(c: Clause) -> frozenset:
    """The signals of a clause."""
    return frozenset(_names(c.guard) | _names(c.then))


class Model:
    def __init__(self, p: Project):
        self.p = p
        self.first = set(p.constants)
        self._assume: dict[str, list] = {}
        # What earlier proofs found. Suggestions only: every proof is checked whatever they say.
        self.recorded: dict[str, set] = {}          # by output: the assumptions used
        self.joined: dict[str, list] = {}           # by output: which had to be settled together
        self.terms: dict[str, list] = {}            # by group: its witness
        self.allowing: dict = {}                    # by party: a solver that knows all its obligations
        self.uses: dict[str, list] = {}             # by property: the contracts that its proof used
        self.groups: dict[str, list] = {}           # earlier proofs of groups: question -> (facts used, identity)
        self._shifted: dict = {}
        self._config: dict = {}
        self.env = Z3Env()
        self.free = Free(p, self.env)
        self.by_party: dict[str, list[Clause]] = defaultdict(list)
        for c in p.clauses:
            if c.kind != "may":
                self.by_party[c.party].append(c)
        self.config = [c for o in p.order if o in self.first for c in self.by_party[o]]
        self.axioms = [c for c in p.clauses if c.kind == "axiom" and c.party not in self.first]
        self.rules: dict[str, list[Clause]] = defaultdict(list)
        self.components = [k for o in p.order for k in self._components(o)]

    def remember(self, res: dict):
        for n in res.get("outputs", ()):
            self.recorded.setdefault(n, set()).update(res.get("assumes", ()))
            self.joined[n] = res.get("joined", ())
        for g, used, h in res.get("groups", ()):
            self.groups.setdefault(g, []).append((used, h))
        self.terms.update(res.get("terms", {}))

    def own(self, e: E, party: str):
        return {n for n, pre in e.vars() if not pre and self.p.signals[n].owner == party}

    def reacts(self, e: E) -> bool:
        """Does it speak about what the surroundings do now?"""
        return any(not pre and not self.p.is_constant(n) and self.p.signals[n].owner != self.p.order[-1] for n, pre in e.vars())

    def _acts(self, names):
        """Signals settled before the others: free actions, and the status that arbitrates between errors."""
        return {n for n in names if self.p.signals[n].action or n == self.p.arbiter}

    def _components(self, party):
        """Groups clauses that share outputs.

        An action (which command is issued, which register is written) is not an output that may be chosen to escape an
        obligation: the other outputs must exist for every legal action. Clauses about actions alone define "legal" and
        form a component of their own. The arbitrated status is treated alike: whichever permitted status is reported,
        the remaining outputs must still be possible.
        """
        parent: dict[str, str] = {}

        def find(x):
            while parent.setdefault(x, x) != x:
                parent[x] = parent[parent[x]]
                x = parent[x]
            return x
        cs = self.by_party[party]
        root = {}
        for c in cs:
            own = {self.p.arbiter} if c.kind == "raise" else self.own(c.guard, party) | self.own(c.then, party)
            acts = self._acts(own)
            vs = sorted(own - acts or acts)
            if own == acts:
                self.rules[party].append(c)
            for v in vs[1:]:
                parent[find(v)] = find(vs[0])
            root[id(c)] = vs[0]
            find(vs[0])
        groups, outs = defaultdict(list), defaultdict(list)
        for c in cs:
            groups[find(root[id(c)])].append(c)
        for v in list(parent):
            outs[find(v)].append(v)
        return [Component(party, outs[k], g) for k, g in sorted(groups.items())]

    def cone(self, seed: set, pool: list[Clause], rounds=50) -> list[Clause]:
        """Clauses of `pool` that can influence the seed variables."""
        seen, rest = set(seed), list(pool)
        picked: list[Clause] = []
        for _ in range(rounds):
            hit: list[Clause] = []
            left: list[Clause] = []
            for c in rest:
                (left if _of(c).isdisjoint(seen) else hit).append(c)
            if not hit:
                break
            picked, rest = picked + hit, left
            seen.update(*map(_of, hit))
        return picked

    def constants_for(self, k: Component, every=False) -> list[Clause]:
        """Clauses about constants that the component depends on. Always assumed; proved satisfiable on their own.

        Those that say nothing about the component are left out, unless `every` is asked for: assumptions may speak
        about more signals than the component does.
        """
        if k.party in self.first:
            return []
        if k.name not in self._config:
            rank, same = self.p.order.index(k.party), defaultdict(list)
            pool = self.config + [c for c in self.axioms if self.p.order.index(c.party) < rank]
            for x in (x for x in self.components if x.party == k.party):
                cs = self.cone(self._seed(x), pool)
                same[frozenset(map(id, cs))].append((x.name, cs, self._seed(x).union(*map(_of, self.legal_for(x)))))
            for xs in same.values():                # what none of them speaks about is left out once for all
                few = self.free.reduce(set().union(*[seed for _, _, seed in xs]), xs[0][1])
                for name, cs, seed in xs:
                    self._config[name] = cs, self.cone(seed, self.free.reduce(seed, few))
        return self._config[k.name][0 if every else 1]

    def legal_for(self, k: Component) -> list[Clause]:
        """Rules that say which actions of this party are legal."""
        if k.party in self.first or self._acts(k.outs):
            return []
        return self.cone(self._acts({n for c in k.clauses for n in self.own(c.guard, k.party) | self.own(c.then, k.party)}),
                         [c for c in self.rules[k.party] if c.strength == "must"], rounds=2)

    @staticmethod
    def _seed(k):
        return set().union(*map(_of, k.clauses))

    def assumptions(self, k: Component) -> list[tuple[str, E]]:
        """Obligations of the parties that act earlier, and what already held one step before."""
        if k.name in self._assume:
            return self._assume[k.name]
        seed, p, extra = self._seed(k), self.p, []
        for o in p.order:
            if o in self.first:
                continue
            earlier = p.order.index(o) < p.order.index(k.party)
            for c in self.cone(seed, self.by_party[o], rounds=2):
                e = _imp(c)
                if c.strength != "must" or (c.kind == "axiom" and earlier):
                    continue
                if earlier and c.kind != "frame":
                    extra.append((c.id, e))
                if not any(pre for _, pre in e.vars()):
                    extra.append((f"{c.id}@pre", shift_pre(e, p.is_constant, self._shifted)))
        self._assume[k.name] = extra
        return extra

    def _behind(self, k: Component, limit: int) -> list[Clause]:
        """Obligations of other components that determine the earlier values which `k` speaks about, directly or through others."""
        pool = [c for o in self.p.order if o not in self.first for c in self.by_party[o] if c.kind != "axiom" and c.strength == "must"]
        names = {n for c in k.clauses for n, pre in c.guard.vars() | c.then.vars() if pre}
        got: dict[str, Clause] = {}
        while True:
            new = {c.id: c for c in pool if c.id not in got and c not in k.clauses and self.own(getattr(c, "code", c.then), c.party) & names}
            if not new or len(got) + len(new) > limit:
                return list(got.values())
            got |= new
            names |= set().union(*[_names(c.guard) | _names(c.then) for c in new.values()])

    def reachable(self, k: Component) -> "Past | None":
        """What is true of every state that can occur before a step, as far as simple facts about one value go.

        A contradiction that needs another state cannot occur. Each candidate (`this value never exceeds its start`, `this mode is
        never entered`) holds at the declared start. Those that one step under the contracts can break are dropped until
        the rest keeps itself true.
        """
        others = self._behind(k, 60)
        rules = [*k.clauses, *others]
        wanted = {n for c in rules for n, pre in c.guard.vars() | c.then.vars() if pre}
        outs = {n for c in rules for n in self.own(c.guard, c.party) | self.own(getattr(c, "code", c.then), c.party)}
        facts = [e for n in sorted(wanted & outs) if self.p.signals[n].init is not None for e in _simple(n, self.p.signals[n], rules)]
        if not facts or len(facts) > 400:
            return None
        env = Z3Env()
        step = [env(_imp(c)) for c in rules]
        now = {e: env(e) for e in facts}
        was = {e: env(shift_pre(e, self.p.is_constant, self._shifted)) for e in facts}
        end = time.time() + 20
        s = _solver(env.domain() + step, 5_000)
        while facts:
            s.push()
            s.add(*[was[e] for e in facts], z3.Not(z3.And([now[e] for e in facts])))
            r = str(s.check())
            model: Any = s.model() if r == "sat" else None
            smt = s.to_smt2() if r == "unsat" else None
            s.pop()
            if r == "unsat":
                return Past(PAST, conj([shift_pre(e, self.p.is_constant, self._shifted) for e in facts]), None, [c.id for c in others], Proof([], smt))
            if r != "sat" or time.time() > end:
                return None
            facts = [e for e in facts if z3.is_true(model.eval(now[e], model_completion=True))]
        return None

    def key(self, k: Component, used=None, past=False) -> str:
        """Identity of a proof. Of the assumptions only those that it `used` matter: a change of the others leaves it valid."""
        full = used is not None
        cfg, extra = self.constants_for(k, full) + self.legal_for(k), [a for a in self.assumptions(k) if a[0] in used] if full else []
        if past and (f := self.reachable(k)):
            extra.append((f.id, f.e))
        h = hashlib.sha256(ENGINE.encode())
        names: set[str] = set()
        for c in sorted(k.clauses + cfg, key=lambda c: c.id):
            names |= _of(c)
            h.update(_line(c))
        for i, e in sorted(extra, key=lambda t: t[0]):
            names |= _names(e)
            h.update(f"{i}|{show(e)}\n".encode())
        for n in sorted(names):
            s = self.p.signals[n]
            h.update(f"{n}|{s.ty}|{s.owner}|{s.cover}|{s.init}\n".encode())
        return h.hexdigest()[:24]


class Free:
    """Finds rules about the configuration and the surroundings that say nothing about a given set of signals.

    A signal that nothing else mentions can be set last. If some value of it satisfies all rules that mention it, whatever
    the other signals are, these rules exclude nothing, and leaving them out changes no verdict. That gives smaller
    questions, and a new setting does not touch proofs that have nothing to do with it.
    """

    def __init__(self, p: Project, env: Z3Env):
        self.p, self.env = p, env
        self.known: dict = {}
        self.vars: dict[int, list] = {}
        self.saved: dict[str, bool] = {}            # answers of earlier runs

    def of(self, c: Clause) -> list:
        if id(c) not in self.vars:
            self.vars[id(c)] = sorted(_imp(c).vars())
        return self.vars[id(c)]

    def reduce(self, seed: set, cs: list[Clause]) -> list[Clause]:
        of: dict = defaultdict(dict)
        for c in cs:
            for v in self.of(c):
                of[v][id(c)] = c
        left = {id(c) for c in cs}
        todo = deque(sorted((v for v in of if v[0] not in seed), key=lambda v: (len(of[v]), v)))
        waits = set(todo)
        while todo:
            v = todo.popleft()
            waits.discard(v)
            mine = list(of[v].values())
            if mine and len(mine) <= 30 and self.excludes_nothing(v, mine):
                for c in mine:
                    left.discard(id(c))
                    for x in self.of(c):
                        of[x].pop(id(c), None)
                        if x != v and x[0] not in seed and x not in waits:
                            todo.append(x)
                            waits.add(x)
        return [c for c in cs if id(c) in left]

    def excludes_nothing(self, v, cs: list[Clause]) -> bool:
        """Is there a value of `v` for these rules, whatever the other signals are?"""
        key = v, frozenset(map(id, cs))
        if key not in self.known:
            names = sorted({x for c in cs for x in self.of(c)})
            text = hashlib.sha256(f"{ENGINE}|{v}|{sorted(map(_line, cs))}|{[(n, pre, self.p.signals[n].ty) for n, pre in names]}".encode()).hexdigest()[:24]
            if text in self.saved:
                self.known[key] = self.saved[text]
                return self.known[key]
            env, ty = self.env, self.p.signals[v[0]].ty
            body = z3.And(*[env(_imp(c)) for c in cs])
            x = env.consts[v][0]
            inside = (lambda t: [t >= ty.lo, t <= ty.hi]) if ty.kind == "int" else lambda t: []
            fits = [z3.And(z3.substitute(body, (x, t)), *inside(t)) for t in self._values(v, ty, cs)]
            s = z3.Solver()
            s.set("rlimit", 1_000_000)              # not a time limit: the same rules must be left out on every machine
            s.add(*env.domain({x for c in cs for x in self.of(c)}), z3.Not(z3.Or(*fits)))
            self.known[key] = self.saved[text] = s.check() == z3.unsat
        return self.known[key]

    def _values(self, v, ty, cs):
        if ty.kind == "bool":
            return [z3.BoolVal(False), z3.BoolVal(True)]
        if ty.kind == "enum" or ty.hi - ty.lo < 8:
            return [z3.IntVal(i) for i in (range(len(ty.values)) if ty.kind == "enum" else range(ty.lo, ty.hi + 1))]
        out, seen = [z3.IntVal(ty.lo), z3.IntVal(ty.hi)], set()

        def walk(e):
            if e in seen or not isinstance(e, E):
                return
            seen.add(e)
            if e.op in ("eq", "le", "lt"):
                for a, b in (e.args, e.args[::-1]):
                    if a.op == "var" and tuple(a.args) == v and v not in b.vars() and (t := self.env(b)).sort() == z3.IntSort():
                        out.extend([t, t + 1, t - 1])
            for a in e.args:
                walk(a)
        for c in cs:
            walk(_imp(c))
        return out


class View(Z3Env):
    """An environment of its own signals whose formulas are translated once for all components."""

    def __init__(self, whole: Z3Env):
        super().__init__()
        self.whole = whole

    def var(self, name, is_pre, ty):
        self.consts.setdefault((name, is_pre), (self.whole.var(name, is_pre, ty), ty))
        return self.consts[name, is_pre][0]

    def _go(self, e):
        z = self.whole(e)
        for v in sorted(e.vars()):
            self.consts.setdefault(v, self.whole.consts[v])
        return z


@functools.cache
def _line(c: Clause) -> bytes:
    """`then` of a raise is derived from the whole group; its own code identifies it."""
    return f"{c.id}|{c.strength}|{c.kind}|{show(c.guard)}|{show(getattr(c, 'code', c.then))}\n".encode()


@functools.cache
def _imp(c: Clause) -> E:
    return E("or", (E("not", (c.guard,), BOOL), c.then), BOOL) if c.guard != TRUE else c.then


def _simple(n: str, s, rules: list[Clause]) -> list[E]:
    """Statements about one value that are true at its start."""
    x, const = E("var", (n, False), s.ty), lambda v: E("const", (v,), s.ty)
    if s.ty.kind != "int":
        values = (False, True) if s.ty.kind == "bool" else s.ty.values
        return [neg(E("eq", (x, const(v)), BOOL)) for v in values if v != s.init] if len(values) <= 40 else []
    near, todo = {s.init}, [e for c in rules if n in _names(c.guard) | _names(c.then) for e in (c.guard, c.then)]
    while todo:
        e = todo.pop()
        if e.op == "const" and type(e.args[0]) is int:
            near |= {e.args[0] - 1, e.args[0], e.args[0] + 1}
        todo += [a for a in e.args if isinstance(a, E)]
    close = sorted((v for v in near if s.ty.lo <= v <= s.ty.hi), key=lambda v: abs(v - s.init))[:24]
    return [E("le", (x, const(v)) if v >= s.init else (const(v), x), BOOL) for v in close] + [E("le", (const(s.init), x), BOOL)]


def _label(k):
    return f"pre({k[0]})" if k[1] else k[0]


@dataclass(eq=False)
class Fact:
    """Something a proof may assume, with the names it speaks about."""
    id: str
    e: E
    z: object

    @property
    def names(self):
        return self.e.vars()

    @property
    def text(self):
        return f"{self.id}|{show(self.e)}"


@dataclass(eq=False)
class Past(Fact):
    """What holds in every state that can come before a step; `others`: the contracts from outside the component that it rests on."""
    others: list
    proof: Proof


@dataclass
class Proof:
    """A refuted question: which facts the refutation used, and what the second solver says about it."""
    used: list
    smt: str | None                 # None: an earlier run asked the second solver, and it agreed
    answer: str = ""

    def second(self) -> str:
        if not self.answer:
            self.answer = "unsat" if self.smt is None else second.check(self.smt)
        return self.answer


class Pure(Z3Env):
    """Names every subexpression that depends only on inputs, and defines the names outside the quantifier.

    What remains under the quantifier is a simple formula over the outputs, which both solvers decide quickly.
    """

    def __init__(self, base: Z3Env, outs: set):
        super().__init__()
        self.base, self.outs, self.consts = base, outs, base.consts
        self.defs: list = []

    def _go(self, e: E):
        if e.op in ("var", "const") or e.vars() & self.outs:
            return super()._go(e)
        z = self.base(e)
        c = (z3.Bool if e.ty.kind == "bool" else z3.Int)(f"in!{len(self.defs)}")
        self.defs.append(c == z)
        return c


def _solved(a: E, b: E):
    """Values of one variable of `a` that make `a == b` true, where `a` is a variable or a sum around it."""
    def new(op, x, y):
        return E(op, (x, y), Ty("int", -(1 << 200), 1 << 200))
    if a.op == "var":
        yield tuple(a.args), b
    elif a.op == "cast":
        yield from _solved(a.args[0], b)
    elif a.op == "mod" and a.args[0].op != "var":
        for x, y in _solved(a.args[0], b):
            yield x, new("mod", y, a.args[1])
    elif a.op in ("add", "sub"):
        yield from _solved(a.args[0], new("sub" if a.op == "add" else "add", b, a.args[1]))
        yield from _solved(a.args[1], new("sub", b, a.args[0]) if a.op == "add" else new("sub", a.args[0], b))


def _all(zs):
    return zs[0] if len(zs) == 1 else z3.And(*zs) if zs else z3.BoolVal(True)       # `(and)` alone is not SMT-LIB


class Witness:
    """Proves "for every input there is an output" without a quantifier.

    It writes the outputs as terms over the inputs ("keep the previous value", "use the lower limit") and mends these
    terms where an input defeats them. When no input is left that defeats them, the claim is proved, whatever the way
    they were found. When an input admits no output at all, it is a counterexample.
    """
    ROUNDS, SECONDS = 400, 300.0             # only a limit

    def __init__(self, env: Z3Env, outs: list, clauses: list[Clause], signals: dict, zc: dict):
        self.env, self.outs, self.clauses, self.signals, self.zc = env, outs, clauses, signals, zc
        self.start: dict = {}
        self.built = False
        self.active: list[Fact] = []             # facts that mattered so far
        self.proof: Proof | None = None

    def build(self):
        """The formulas. A group whose proof is known does not need them."""
        self.built = True
        env, outs, clauses, signals, zc = self.env, self.outs, self.clauses, self.signals, self.zc
        self.cs, self.open = [env.consts[o][0] for o in outs], list(outs)      # the outputs that need a witness
        self.parts = [(_all(d), {i}) for i, o in enumerate(outs) if (d := env.domain([o]))]
        used: set[tuple[str, bool]] = set()
        for c in clauses:                       # what must hold, and which outputs each part speaks about
            names = c.guard.vars() | c.then.vars()
            used |= names
            self.parts.append((z3.Implies(*zc[c.id]), {i for i, o in enumerate(outs) if o in names}))
        self.ins = {x: env.consts[x][0] for x in sorted(used - set(outs))}
        self.body = _all([z for z, _ in self.parts])
        self.pool = {o: self._pool(o, signals) for o in outs}
        self._share()
        self.best = self._compose()             # kept between all queries about this component
        if self.start.keys() >= set(outs):          # what smaller groups learnt
            self.best = [self.start[o] for o in outs]
        self._start = self.parts, self.cs, self.open, self.best
        self.guessed = self._expand(signals, True)

    def resume(self, found):
        """Starts from the witness of an earlier run, if it still speaks about the same names."""
        exact, names, text = found
        if exact and self.guessed:
            self.exact()
        if names != [n for n, _ in self.open]:
            return
        aims, ours = [f"__witness{i}" for i in range(len(self.cs))], {c.decl().name() for c, _ in self.env.consts.values()}
        try:
            read = list(z3.parse_smt2_string(text))
        except z3.Z3Exception:
            return
        rows = {x.arg(0).decl().name(): x.arg(1) for x in read}
        terms = [rows.get(a) for a in aims]
        if all(t is not None and t.sort() == c.sort() for t, c in zip(terms, self.cs)) and _symbols(read) <= ours | set(aims):
            self.best = terms

    def text(self) -> list:
        s = z3.Solver()
        s.add(*[z3.Const(f"__witness{i}", t.sort()) == t for i, t in enumerate(self.best)])
        return [not self.guessed, [n for n, _ in self.open], s.sexpr()]

    def exact(self):
        """The guessed values were not enough: back to a witness for the outputs with many values."""
        self.parts, self.cs, self.open, self.best = self._start
        self.guessed = self._expand(self.signals, False)

    def _expand(self, signals, guess, limit=15_000) -> bool:
        """Settles outputs by trying values, which needs no witness: "v1 fits, or v2 fits, ...".

        Outputs with few values are tried completely. For the others the terms that the contracts mention are a guess that
        can only fail to prove, never prove too much. This goes on while the formula stays small; a witness is kept for the rest. Returns whether anything was guessed.
        """
        guessed = False
        while True:
            found = []
            for i, c in enumerate(self.cs):
                ty = signals[self.open[i][0]].ty
                if ty.kind == "bool":
                    values = [z3.BoolVal(False), z3.BoolVal(True)]
                elif ty.kind == "enum" or ty.hi - ty.lo < 8:
                    values = [z3.IntVal(v) for v in (range(len(ty.values)) if ty.kind == "enum" else range(ty.lo, ty.hi + 1))]
                elif guess:
                    gone = [self.env.consts[o][0] for o in self.outs if o not in self.open or o == self.open[i]]
                    values = [t for t in {t.get_id(): t for t in self.pool[self.open[i]]}.values() if not _mentions(t, gone)]
                else:
                    continue
                found.append((ty.kind != "int" or ty.hi - ty.lo < 8, len(values) * _size([z for z, o in self.parts if i in o]), i, values))
            found = [x for x in found if x[1] <= limit or len(self.outs) == 1]
            if not found:
                return guessed
            all_of_them, _, i, values = min(found, key=lambda x: x[:3])         # guesses first: their terms speak about the others
            guessed |= not all_of_them
            at = {c.get_id(): j for j, c in enumerate(self.cs)}
            mine = [(z, o) for z, o in self.parts if i in o]
            every = _all([z for z, _ in mine])
            fits = z3.simplify(z3.Or(*[z3.substitute(every, (self.cs[i], v)) for v in values]))
            about = _consts([fits]) & at.keys() if len(at) > 1 else ()             # a guessed term may speak about other outputs
            keep = [j for j in range(len(self.cs)) if j != i]
            self.parts = [(z, {keep.index(j) for j in o}) for z, o in [(z, o) for z, o in self.parts if i not in o] + [(fits, {at[x] for x in about})]]
            self.cs, self.open, self.best = [self.cs[j] for j in keep], [self.open[j] for j in keep], [self.best[j] for j in keep]

    def _pool(self, o, signals):
        name, sig = o[0], signals[o[0]]
        ty, terms = sig.ty, []
        if ty.kind == "bool":
            terms = [z3.BoolVal(False), z3.BoolVal(True)]
        elif ty.kind == "enum":
            terms = [z3.IntVal(i) for i in range(len(ty.values))]
        else:
            terms = [z3.IntVal(ty.lo), z3.IntVal(ty.hi)]
        if (name, True) in self.env.consts:
            before = self.env.consts[(name, True)][0]
            terms.insert(0, before)
            if ty.kind == "int":                    # any other value, for "it changes"
                terms.append(z3.If(before == ty.hi, z3.IntVal(ty.lo), before + 1))
        seen = set()

        def walk(e):
            if e in seen or not isinstance(e, E) or o not in e.vars():
                return
            seen.add(e)
            if e.op in ("eq", "le", "lt"):
                for a, b in (e.args, e.args[::-1]):
                    for x, y in _solved(a, b) if e.op == "eq" else [(tuple(a.args), b)] if a.op == "var" else []:
                        if x == o and o not in y.vars():
                            terms.insert(1, self.env(y))
                            if e.op == "lt":
                                terms.insert(2, self.env(y) + (-1 if a is e.args[0] else 1))
            for a in e.args:
                if isinstance(a, E):
                    walk(a)
        for c in self.clauses:
            walk(c.guard)
            walk(c.then)
        return terms

    def _share(self):
        """Outputs compared with each other need the same candidates, or equal values would be tried one by one."""
        seen, pairs = set(), []

        def walk(e):
            if e in seen or not isinstance(e, E):
                return
            seen.add(e)
            if e.op in ("eq", "le", "lt") and all(a.op == "var" and tuple(a.args) in self.pool for a in e.args):
                pairs.append([tuple(a.args) for a in e.args])
            for a in e.args:
                if isinstance(a, E):
                    walk(a)
        for c in self.clauses:
            walk(c.guard)
            walk(c.then)
        for _ in range(3):                                  # enough for chains such as a <= b <= c == d
            for x, y in pairs:
                for a, b in ((x, y), (y, x)):
                    have = {t.get_id() for t in self.pool[a]}
                    self.pool[a] += [t for t in self.pool[b] if t.get_id() not in have and t.sort() == self.pool[a][0].sort()]

    def _compose(self) -> list:
        """A first witness read off the clauses: "when g then o == t" suggests the term `If(g, t, ...)` for o.

        Many independent outputs would otherwise need one witness for each combination of their guards.
        It is only a suggestion. Like any witness it counts only after the solver has checked it.
        """
        exact: dict[tuple, list] = {o: [] for o in self.outs}
        bound: dict[tuple, list] = {o: [] for o in self.outs}
        fields: dict[tuple, list] = {o: [] for o in self.outs}

        def field(e):
            """`x // 256 % 16` is a bit field of x: its place in x."""
            if e.op == "var":
                return tuple(e.args), 1
            if e.op == "cast":
                return field(e.args[0])
            if e.op in ("div", "mod") and e.args[1].op == "const":
                o, unit = field(e.args[0])
                return o, unit * (e.args[1].args[0] if e.op == "div" else 1)
            return None, 1

        def read(g, e, flip=False):
            if e.op == "var":
                if tuple(e.args) in exact:
                    exact[tuple(e.args)].append((g, FALSE if flip else TRUE))
            elif e.op == "not":
                read(g, e.args[0], not flip)
            elif e.op == "and" and not flip or e.op == "or" and flip:
                for a in e.args:
                    read(g, a, flip)
            elif e.op == "or":                             # an implication, or a choice of which the first will do
                own = [a for a in e.args if any(o in a.vars() for o in self.outs)]
                if own:
                    read(conj([g] + [neg(a) for a in e.args if a not in own]), own[0])
            elif e.op in ("eq", "le", "lt") and not flip:
                for a, b in (e.args, e.args[::-1]):
                    for x, y in _solved(a, b) if e.op == "eq" else [(tuple(a.args), b)] if a.op == "var" else []:
                        if x in exact and x not in y.vars():
                            (exact if e.op == "eq" else bound)[x].append((g, y))
                    while a.op == "cast":
                        a = a.args[0]
                    if e.op == "eq" and a.op in ("div", "mod") and field(a)[0] in exact and field(a)[0] not in b.vars():
                        fields[field(a)[0]].append((g, b, field(a)[1]))
        for c in self.clauses:
            read(c.guard, c.then)
        term: dict = {}
        left = list(self.outs)
        while left:
            def waits(o):
                return sum(1 for g, b, *_ in exact[o] + bound[o] + fields[o] if any(v in left for v in g.vars() | b.vars()))
            o = min(left, key=waits)
            left.remove(o)
            sub = [(self.env.consts[x][0], y) for x, y in term.items()]
            value = self.pool[o][0]

            def ready(rows):
                for g, b, *unit in rows:
                    if not any(v == o or v in left for v in g.vars() | b.vars()):
                        yield *(z3.substitute(self.env(x), *sub) if sub else self.env(x) for x in (g, b)), *unit
            parts = list(ready(fields[o]))
            if parts:
                value = z3.If(z3.Or(*[g for g, *_ in parts]), sum((z3.If(g, b * unit, 0) for g, b, unit in parts[1:]), z3.If(parts[0][0], parts[0][1] * parts[0][2], 0)), value)
            for g, b in reversed(list(ready(exact[o] + bound[o]))):
                if b.sort() == value.sort():
                    value = z3.If(g, b, value)
            term[o] = value
            self.pool[o].insert(0, value)
        return [term[o] for o in self.outs]

    def fails(self):
        return z3.Not(z3.substitute(_all([z for z, _ in self.parts]), *zip(self.cs, self.best)))

    def _repair(self, w, model, f):
        """`w` fails for the input in `model`; `f` knows what would do there. Mends only the outputs that must differ.

        The new values are used wherever all clauses about these outputs hold with them, so nothing that worked gets
        worse, and unrelated outputs are mended one after another, not in every combination.
        """
        wrong, picks = [], {}
        pool = {i: [z3.substitute(t, *zip(self.cs, w)) for t in self.pool[o]] for i, o in enumerate(self.open)}
        for i, (c, t) in enumerate(zip(self.cs, w)):
            f.push()
            f.add(c == model.eval(t, model_completion=True))
            if f.check() != z3.sat:
                f.pop()
                wrong.append(i)
        for i in wrong:                             # a value that some contract mentions, rather than any that would do
            for t in pool[i]:
                f.push()
                f.add(self.cs[i] == t)
                if f.check() == z3.sat:
                    break
                f.pop()
        f.check()
        there = f.model()
        for i in wrong:
            value = there.eval(self.cs[i], model_completion=True)
            before = self.env.consts.get((self.open[i][0], True), (None,))[0]
            # The value itself, the previous value, or a term: which of them is the rule and which a coincidence is unknown, so all are tried.
            picks[i] = {"value": value}
            for t in pool[i]:
                kind = "before" if before is not None and t.eq(before) else "term"
                if kind not in picks[i] and not (z3.is_int_value(t) or z3.is_true(t) or z3.is_false(t)) and model.eval(t, model_completion=True).eq(value):
                    picks[i][kind] = t
            if before is not None and model.eval(before, model_completion=True).eq(value):
                picks[i]["before"] = before
        new, left = list(w), set(wrong)
        while left:
            group, about = {left.pop()}, []
            grown = True
            while grown:
                about = [(z, o) for z, o in self.parts if o & group]
                more = set().union(*[o for _, o in about]) & left
                group, left, grown = group | more, left - more, bool(more)
            for kind in ("term", "before", "value"):
                pick = {i: picks[i].get(kind, picks[i]["value"]) for i in group}
                if kind != "value" and not any(kind in picks[i] for i in group):
                    continue
                then = [z3.substitute(z, *[(c, pick.get(i, t)) for i, (c, t) in enumerate(zip(self.cs, new))]) for z, _ in about]
                fits = _all(then)
                for i in group:
                    new[i] = z3.If(fits, pick[i], new[i])
        return new

    def blamed(self, model, chosen) -> set:
        """Which earlier choices, all among `chosen`, leave no way out for these inputs? None: the inputs alone do."""
        s = z3.Solver()
        on: dict[str, tuple] = {}
        s.set("core.minimize", True)
        s.set("timeout", 20_000)
        s.add(self.body)
        for x, c in self.ins.items():
            pin = c == model.eval(c, model_completion=True)
            if x in chosen:
                on[f"__pin{len(on)}"] = x
                s.assert_and_track(pin, f"__pin{len(on) - 1}")
            else:
                s.add(pin)
        if s.check() != z3.unsat:
            return set(on.values())
        return {on[str(b)] for b in s.unsat_core()}


def _consts(terms) -> set:
    """Identities of all terms inside these terms, the constants among them."""
    seen, todo = set(), list(terms)
    while todo:
        t = todo.pop()
        if t.get_id() not in seen:
            seen.add(t.get_id())
            todo += t.children()
    return seen


def _symbols(terms) -> set[str]:
    seen, out, todo = set(), set(), list(terms)
    while todo:
        t = todo.pop()
        if t.get_id() not in seen:
            seen.add(t.get_id())
            todo += t.children()
            if z3.is_const(t) and t.decl().kind() == z3.Z3_OP_UNINTERPRETED:
                out.add(t.decl().name())
    return out


def _size(terms) -> int:
    return len(_consts(terms))


def _mentions(term, consts):
    want, seen, todo = {c.get_id() for c in consts}, set(), [term]
    while todo:
        t = todo.pop()
        if t.get_id() in want:
            return True
        if t.get_id() not in seen:
            seen.add(t.get_id())
            todo += t.children()
    return False


class Steps:
    """Settles the outputs of a component one group after another, as an implementation would.

    A condition is settled before what it demands ("when the state changes then report"). Later groups see the earlier
    outputs as inputs that obey their own contracts. When an earlier choice leaves a later group without a way out, the
    two are settled together from then on; so in the worst case this is the undivided question.

    Each group has a proof of its own: "whatever the inputs and the earlier outputs are, as long as they obey these facts,
    there are values for this group". Taken one after another these proofs settle all outputs. A proof names the facts it
    used and stays valid as long as they do, so a changed contract costs only the groups that it touches.
    """

    def __init__(self, env: Z3Env, k: Component, signals: dict, zc: dict, known: dict | None = None, found: dict | None = None):
        self.env, self.k, self.signals, self.zc, self.known, self.found = env, k, signals, zc, known or {}, found or {}
        self.body = {c.id: Fact(c.id, _imp(c), z3.Implies(*zc[c.id])) for c in k.clauses}
        self.full = z3.Solver()
        self.on: dict[int, tuple] = {}
        self.ranged: set = set()
        self.joined: list = []
        self.full.set("timeout", 20_000)
        self.outs = [(n, False) for n in k.outs]
        self.done: dict[tuple, Witness] = {}
        self.last: list[Witness] = []
        self.needs: dict[tuple, set] = {o: set() for o in self.outs}
        for c in k.clauses:
            head, mine = c.guard.vars() & self.needs.keys(), c.then.vars() & self.needs.keys()
            todo = [c.then]
            while todo:
                e = todo.pop()
                if e.op == "and":
                    todo += e.args
                    continue
                vs = e.vars() & self.needs.keys()
                self._link(self._derived(e, vs) or vs, vs)
            self._link(mine or head, head)

    @staticmethod
    def _derived(e, vs):
        """The output that an equation computes: a bit field or a converted unit is computed from the plain value."""
        found = []
        for a, b in (e.args, e.args[::-1]) if e.op == "eq" else ():
            x = a
            while x.op in ("div", "mod", "cast"):
                x = x.args[0]
            if x.op == "var" and tuple(x.args) in vs and tuple(x.args) not in b.vars():
                found.append((x is a, tuple(x.args)))
        return [min(found, key=lambda f: f[0])[1]] if found else []

    def _link(self, later, earlier):
        for o in later:
            self.needs[o] |= set(earlier) - {o}

    def _join(self, later, earlier):
        """These must be settled together. Remembered, so that the next run does not have to find it out again."""
        self._link(later, earlier)
        self.joined.append([sorted(n for n, _ in later), sorted(n for n, _ in earlier)])

    def suggest(self, joined):
        """What earlier runs found. Several outputs name the same pair, which is taken once."""
        for later, earlier in {str(x): x for xs in joined for x in xs}.values():
            pair = [[(n, False) for n in ns if (n, False) in self.needs] for ns in (later, earlier)]
            if all(pair):
                self._join(*pair)

    def _groups(self):
        """Strongly connected groups, the ones that are needed first come first (Tarjan)."""
        num: dict[tuple, int] = {}
        low: dict[tuple, int] = {}
        stack: list[tuple] = []
        out: list[list[tuple]] = []

        def visit(o):
            num[o] = low[o] = len(num)
            stack.append(o)
            for n in sorted(self.needs[o]):
                if n not in num:
                    visit(n)
                    low[o] = min(low[o], low[n])
                elif n in stack:
                    low[o] = min(low[o], num[n])
            if low[o] == num[o]:
                i = stack.index(o)
                out.append(sorted(stack[i:]))
                del stack[i:]
        for o in self.outs:
            if o not in num:
                visit(o)
        return out

    def _steps(self):
        left, steps = list(self.k.clauses), []
        settled: set[tuple] = set()
        known: dict = {}
        for w in self.last:                         # what the groups learnt so far, as a start for a larger group
            known.update(zip(w.open, w.best) if w.built else ())
        order = [o for w in self.last if w.built for o in w.open]
        for g in self._groups():
            settled |= set(g)
            now = [c for c in left if (c.guard.vars() | c.then.vars()) & self.needs.keys() <= settled]
            left = [c for c in left if c not in now]
            key = (*g, *(c.id for c in now))
            if key not in self.done:
                w = self.done[key] = Witness(self.env, g, now, self.signals, self.zc)
                if len(g) > 1 and known.keys() >= set(g):
                    terms: dict = {}
                    later = [self.env.consts[o][0] for o in self.outs if o not in settled or o in g]
                    for o in sorted(g, key=order.index):
                        terms[o] = z3.substitute(known[o], *[(self.env.consts[x][0], y) for x, y in terms.items()])
                    if not any(_mentions(y, later) for y in terms.values()):    # or two choices could wait for each other
                        w.start = terms
            steps.append(self.done[key])
        assert not left, "a contract belongs to no group"
        self.last = steps
        return steps

    def decide(self, facts: list[Fact]):
        """unsat: proved. sat: with a model that holds an input without any output. unknown: gave up."""
        end, again = time.time() + Witness.SECONDS, True
        while again:
            again, have = False, {f.id: f for f in facts}
            for w in self._steps():
                r, model = ("unsat", None) if self._holds(w, have) else self._settle(w, have, end)
                if r == "sat":
                    earlier = w.blamed(model, self.needs.keys())
                    if not earlier:
                        return r, model
                    self._join(earlier, w.outs)
                    again = True
                    break
                if r == "unknown":
                    return r, None
                have.update((c.id, self.body[c.id]) for c in w.clauses)
        return "unsat", None

    def used(self) -> set[str]:
        """What the proofs of all groups assume."""
        proofs = [w.proof for w in self.last if w.proof]
        assert len(proofs) == len(self.last), "a group has no proof"
        return {f.id for x in proofs for f in x.used}

    def key(self, w: Witness, used=()) -> str:
        """Identity of a group's question, or with `used` of its proof."""
        facts = sorted([self.body[c.id].text for c in w.clauses]) + ["given"] + sorted(f.text for f in used)
        names = set(w.outs).union(*[self.body[c.id].names for c in w.clauses], *[f.names for f in used])
        ranges = [f"{n}|{pre}|{self.env.consts[n, pre][1]}" for n, pre in sorted(names)]
        return hashlib.sha256("\n".join([ENGINE, str(w.outs), *facts, *ranges]).encode()).hexdigest()[:24]

    def settled(self) -> list:
        """The proofs of all groups on which both solvers agree, to be found again by the next run."""
        try:
            return [[self.key(w), [f.id for f in w.proof.used], self.key(w, w.proof.used)] for w in self.done.values() if w.proof and w.proof.second() == "unsat"]
        except Exception:                           # the second solver does not run: nothing is worth keeping
            return []

    def terms(self) -> dict:
        """The witnesses that took some search, and the facts that each proof used."""
        name = lambda w: " ".join(n for n, _ in w.outs)
        return {**{name(w): w.text() for w in self.last if w.built and w.proof and w.open and len(w.outs) > 1},
                **{"facts:" + name(w): [f.id for f in w.active] for w in self.last if w.built and w.proof}}

    def _holds(self, w: Witness, have: dict) -> bool:
        if w.proof and all(have.get(f.id) is f for f in w.proof.used):
            return True
        for used, key in self.known.get(self.key(w), ()) if self.known else ():
            if all(i in have for i in used) and self.key(w, fs := [have[i] for i in used]) == key:
                w.proof = Proof(fs, None)
                return True
        return False

    def _settle(self, w: Witness, have: dict, end: float):
        """Asks with few facts and adds one only when a counterexample breaks it: most have nothing to do with the group."""
        if not w.built:
            w.build()
            if found := self.found.get(" ".join(n for n, _ in w.outs)):
                w.resume(found)
        keys = set(w.ins) | self._inside(w.best)
        active: list[Fact] = []
        s = _solver([], 2_000)

        def learn(fs):
            nonlocal keys
            new = keys.union(*[f.names for f in fs])
            s.add(*self.env.domain(new if not active else new - keys), *[f.z for f in fs])
            active.extend(fs)
            keys = new
        s.add(*self.env.domain(keys))
        old = {i for used, _ in self.known.get(self.key(w), ()) for i in used} if self.known else set()
        old = old or set(self.found.get("facts:" + " ".join(n for n, _ in w.outs), ()))
        learn([f for f in have.values() if f in w.active or f.id in old])
        for i in range(w.ROUNDS):
            s.push()
            s.add(w.fails())
            q, r = s, str(s.check())
            if r == "unknown":                      # a solver that starts afresh may simplify more
                q = _solver(list(s.assertions()), 30_000)
                r = str(q.check())
            model: Any = q.model() if r == "sat" else None
            s.pop()
            if r == "unsat":
                w.active = active
                w.proof = self._prove(w, keys, active)
                return r, None
            if r != "sat" or time.time() > end:
                break
            known = set(map(id, active))
            broken = [f for f in have.values() if id(f) not in known and f.names <= keys and z3.is_false(model.eval(f.z, model_completion=True))]
            if broken:
                learn(broken)
                continue
            f = _solver([w.body] + [c == model.eval(c, model_completion=True) for c in w.ins.values()], 5_000)
            r = str(f.check())
            if r == "unknown":
                break
            if r == "unsat" or i % 8 == 7:          # an input without an output, or a long search: can this input occur at all?
                can, more = self._extend(have, keys, model)
                if can == "unsat":
                    learn([x for x in more if id(x) not in known])
                    continue
                if r == "unsat":
                    w.active = active
                    return can, more
            if w.open:
                w.best = w._repair(w.best, model, f)
            if w.guessed and not z3.is_false(model.eval(w.fails(), model_completion=True)):
                w.exact()                           # this input needs a value that was not among the guesses
                extra = self._inside(w.best) - keys
                s.add(*self.env.domain(extra))
                keys |= extra
        w.active = active
        return "unknown", None

    def _inside(self, terms) -> set:
        """The signals in these terms."""
        inside = _consts(terms)
        return {k for k, (c, _) in self.env.consts.items() if c.get_id() in inside}

    def _extend(self, have: dict, keys: set, model):
        """sat: these values occur together with all facts, in a model of everything. unsat: the facts that exclude them."""
        for f in have.values():
            if id(f) not in self.on:
                self.on[id(f)] = z3.Bool(f"__fact{len(self.on)}"), f
                self.full.add(z3.Implies(self.on[id(f)][0], f.z))
        self.full.add(*self.env.domain(self.env.consts.keys() - self.ranged))
        self.ranged |= self.env.consts.keys()
        self.full.push()
        self.full.add(*[(c := self.env.consts[k][0]) == model.eval(c, model_completion=True) for k in sorted(keys)])
        r = str(self.full.check(*[self.on[id(f)][0] for f in have.values()]))
        out = self.full.model() if r == "sat" else None
        if r == "unsat":
            core = {b.get_id() for b in self.full.unsat_core()}
            out = [f for f in have.values() if self.on[id(f)][0].get_id() in core]
            r = r if out else "unknown"
        self.full.pop()
        return r, out

    def _prove(self, w: Witness, keys: set, active: list) -> Proof:
        """Leaves out the facts that the refutation did not need. What is impossible under fewer facts is impossible under all."""
        ranges, fails = self.env.domain(keys), w.fails()
        s = _solver(ranges + [fails])
        on = {f"__fact{i}": f for i, f in enumerate(active)}
        s.add(*[z3.Implies(z3.Bool(b), f.z) for b, f in on.items()])
        if s.check(*[z3.Bool(b) for b in on]) == z3.unsat:
            active = [on[b] for b in sorted((str(b) for b in s.unsat_core()), key=lambda b: int(b[6:]))]
        need = (set(w.ins) | self._inside(w.best)).union(*[f.names for f in active])
        return Proof(active, _solver(self.env.domain(need) + [f.z for f in active] + [fails]).to_smt2())


def _refute(envs, fixed: list, facts: dict, start=()):
    """Is `fixed` impossible under `facts` (by name)? Returns the verdict, a model, and the proof with the names that it used.

    Begins with the facts named in `start` and adds those that a counterexample breaks: most have nothing to do with it.
    After a few rounds without an answer it takes all of them.
    """
    ranges: dict[int, list] = {}
    for v in envs:
        for key, (c, _) in v.consts.items():
            ranges.setdefault(c.get_id(), []).extend(v.domain([key]))
    active: dict = {}
    seen: set[int] = set()
    s = _solver([])

    def learn(zs):
        new = [i for i in _consts(zs) if i in ranges and i not in seen]
        seen.update(new)
        s.add(*zs, *[d for i in new for d in ranges[i]])

    def add(names):
        active.update((n, facts[n]) for n in names)
        learn([facts[n] for n in names])
    learn(fixed)
    add([n for n in start if n in facts])
    holds = lambda model, z: not z3.is_false(model.eval(z, model_completion=True))
    for _ in range(8):
        if (r := str(s.check())) != "sat":
            break
        model = s.model()
        near, broken = [], [n for n, z in facts.items() if n not in active and not holds(model, z)]
        near = [n for n in broken if not (_consts([facts[n]]) & ranges.keys()) - seen]
        if broken:
            add(near or broken)
        elif wide := [i for i, ds in ranges.items() if i not in seen and not all(holds(model, d) for d in ds)]:
            seen.update(wide)
            s.add(*[d for i in wide for d in ranges[i]])
        else:
            return r, model, None
    if r != "unsat":
        s = _solver(fixed + list(facts.values()) + [d for ds in ranges.values() for d in ds])
        if (r := str(s.check())) != "unsat":
            return r, s.model() if r == "sat" else None, None
        active = facts
    on = {f"__fact{i}": n for i, n in enumerate(active)}
    mine = lambda zs: [d for i in _consts(zs) if i in ranges for d in ranges[i]]
    s = _solver(fixed + mine(fixed + list(active.values())) + [z3.Implies(z3.Bool(b), facts[n]) for b, n in on.items()])
    used = list(active)
    if s.check(*[z3.Bool(b) for b in on]) == z3.unsat:
        used = sorted(on[str(b)] for b in s.unsat_core())
    zs = fixed + [facts[n] for n in used]
    return "unsat", None, Proof(used, _solver(zs + mine(zs)).to_smt2())


def _second(proofs) -> str:
    """The second solver's verdict about several refutations: `unsat` only when it agrees with them all."""
    return next((r for x in proofs if (r := x.second()) != "unsat"), "unsat")


# -- component proof --------------------------------------------------------
def prove_component(m: Model, k: Component) -> dict:
    """Proves `k` for every configuration that obeys the duties, and only if that fails for those that also follow the recommendations."""
    cfg = m.constants_for(k)
    advice = [c for c in m.constants_for(k, True) if c.strength != "must"]
    first = _prove(m, k, [c for c in cfg if c.strength == "must"], advice)
    if not advice or first["verdict"] in ("proved", "conditional"):
        return first
    res = _prove(m, k, cfg, follow=True)
    if res["verdict"] in ("proved", "conditional"):
        for c in first["conflicts"]:
            res["findings"].append({"level": "warn", "code": "needs-advice", "clause": " + ".join(c["clauses"]), "msg": "cannot all be met by "
                                    f"a configuration that ignores the recommendation {', '.join(c['ignores'])}, when {_fmt(c['witness'])}"})
        if not first["conflicts"]:
            res["findings"].append({"level": "warn", "code": "needs-advice", "clause": k.name,
                                    "msg": "not decided for configurations that ignore a recommendation"})
    res["seconds"] = round(res["seconds"] + first["seconds"], 2)
    return res


def _prove(m: Model, k: Component, cfg: list[Clause], advice=(), follow=False) -> dict:
    t0 = time.time()
    p = m.p
    env = View(m.env)
    outs = {(n, False) for n in k.outs}
    zc = {c.id: (env(c.guard), env(c.then)) for c in k.clauses}
    fact = lambda i, e: Fact(i, e, env(e))
    config, legal = [fact(c.id, _imp(c)) for c in cfg], [fact(c.id, _imp(c)) for c in m.legal_for(k)]
    for n in k.outs:
        env.var(n, False, p.signals[n].ty)
    dom_out = env.domain(outs)
    res = {"key": m.key(k), "name": k.name, "party": k.party, "outputs": k.outs,
           "clauses": [c.id for c in k.clauses], "conflicts": [], "assumes": [], "solvers": {}, "findings": []}
    domain = lambda: env.domain([x for x in env.consts if x not in outs])
    steps = Steps(env, k, p.signals, zc, m.groups, m.terms)
    whole: list[Proof] = []
    steps.suggest(m.joined.get(n, ()) for n in k.outs)

    def decide(facts):
        """Is there an input, allowed by `facts`, for which no output satisfies the clauses?"""
        whole.clear()
        r, model = steps.decide(facts)
        if r == "unknown":                          # the undivided question, with a quantifier
            pure = Pure(env, outs)
            body = z3.And(*dom_out, *[pure(_imp(c)) for c in k.clauses])
            out = [env.consts[o][0] for o in sorted(outs)]
            asserts = domain() + [f.z for f in facts]
            s = _solver(asserts + pure.defs + [z3.ForAll(out, z3.Not(body)) if out else z3.Not(body)], 30_000)
            r = str(s.check())
            model = s.model() if r == "sat" else None
            whole.extend([Proof([], _needed(s))] if r == "unsat" else [])
        return r, model

    def proofs():
        return list(whole) or [w.proof for w in steps.last]

    def assumed(facts):
        """Those of `facts` that the proof relies on. The undivided proof does not tell, so it counts as relying on all."""
        used = steps.used() if not whole else None
        return [f for f in facts if used is None or f.id in used]

    named = {f.id for f in config}
    every = lambda: [fact(c.id, _imp(c)) for c in m.constants_for(k, True) if c.id not in named and (follow or c.strength == "must")]
    # In this order: for every action, then for every legal one, then with the obligations of the other parties and what
    # already held one step earlier. A proof that needed assumptions before starts from those, so that it is quick and the
    # documents keep naming the same ones. They are only a suggestion: the proof must succeed with them.
    base, extra, taken, r = config, [], [], "sat"
    past: Past | None = None
    hint = {i for n in k.outs for i in m.recorded.get(n, ())}
    if hint:
        extra = [fact(i, e) for i, e in m.assumptions(k)]
        noted = [f for f in extra if f.id in hint]
        rest = every()
        r, model = decide(config + rest + legal + noted)
        if r == "unsat":
            base, taken = config + rest + legal, assumed(noted)
    if r != "unsat":
        r, model = decide(config)
        if legal:
            base = config + legal
            if r != "unsat":
                r, model = decide(base)
        if r == "sat":
            extra = extra or [fact(i, e) for i, e in m.assumptions(k)]
            if extra:
                base = base + (rest if hint else every())
                r, model = decide(base + extra)
                if r == "unsat":
                    taken = assumed(extra)
                elif r == "unknown":
                    res["error"] = "not decided under the assumptions"
        if r == "sat" and (past := m.reachable(k)):           # an input without an output: but can the state before it occur?
            past.z = env(past.e)
            r1, model1 = decide(base + extra + [past])
            if r1 == "unsat":
                r, taken, res["past"] = r1, [f for f in assumed(extra + [past]) if f is not past], True
            elif r1 == "sat":
                model, extra = model1, extra + [past]
    verdict, done = "proved", proofs() if r == "unsat" else []
    if r == "unsat" and (taken or past and res.get("past") and past.others):
        verdict = "conditional"
        # Assuming that rules held one step earlier is an induction, so the first step must hold on its own,
        # and an assumption that nothing can satisfy would prove anything.
        if any(f.id.endswith("@pre") for f in taken):
            first = [fact(f"init:{n}", E("eq", (E("var", (n, True), p.signals[n].ty), E("const", (p.signals[n].init,), p.signals[n].ty)), BOOL))
                     for n, pre in list(env.consts) if pre and p.signals[n].init is not None]
            now = [f for f in taken if not f.id.endswith("@pre")]
            r0, model0 = decide(base + now + first)
            if r0 == "unsat":
                done += proofs()
            elif (st := prove_start(m, held := [f.id[:-4] for f in taken if f.id.endswith("@pre")]))["verdict"] == "proved":
                res["start"] = held
                done += st["proofs"]
            else:
                r, model, extra = r0, model0, now + first
        elif _solver(domain() + [f.z for f in base + taken]).check() != z3.sat:
            r, res["error"] = "unknown", "the assumptions of this proof contradict each other"
    dom_in, zbase = domain(), [f.z for f in base]
    if r == "unsat":
        res["solvers"]["z3"] = "unsat"
        if past and res.get("past"):
            done.append(past.proof)
        if os.environ.get("SPECC_DUMP"):            # lets a third party re-run the decisive queries
            d = Path(os.environ["SPECC_DUMP"])
            d.mkdir(parents=True, exist_ok=True)
            for i, smt in enumerate(dict.fromkeys(x.smt for x in done if x.smt)):
                (d / f"{res['key']}-{i}.smt2").write_text(smt, encoding="utf-8")
        try:
            res["solvers"]["cvc5"] = _second(done)
        except Exception as x:                      # reported, never treated as agreement
            res["solvers"]["cvc5"] = f"error: {str(x)[:120]}"
        if res["solvers"]["cvc5"] == "sat":
            verdict = "solver-disagreement"
        res["assumes"] = sorted(f.id for f in taken)
        if past and res.get("past"):                # said for the reader; which of them the proof needed is not worked out
            res["assumes"] = sorted({*res["assumes"], *[f"{i}@pre" for i in past.others]})
        if verdict == "conditional":
            res["full_key"] = m.key(k, res["assumes"], res.get("past", False))
    elif r == "sat":
        verdict, again = "conflict", 0
        block: list = []
        while r == "sat" and len(res["conflicts"]) < MAX_CONFLICTS and again < 5:
            core, wit = _explain(k, env, zc, dom_out, model, [x for x in env.consts if x not in outs])
            found = {"clauses": core, "witness": wit}
            if any(x["clauses"] == core for x in res["conflicts"]):
                again += 1                          # the same contradiction for other inputs says nothing new
            else:
                res["conflicts"].append(found)
            if advice:
                off = Z3Env()
                off.consts = dict(env.consts)
                found["ignores"] = sorted({c.req for c in advice if z3.is_false(model.eval(off(_imp(c)), model_completion=True))})
            # Another one, for other inputs. What the conditions say about outputs cannot be asked for: outputs are not given.
            parts = [x for c in k.clauses if c.id in core for x in (c.guard.args if c.guard.op == "and" else [c.guard])]
            real = [x for x in parts if x != TRUE and not x.vars() & outs]
            if not real:
                break
            block.append(fact(f"other than {len(block)}", neg(conj(real))))
            r, model = decide(base + extra + block)
    else:
        verdict = "unknown"
    res["verdict"] = verdict
    res["groups"], res["joined"] = steps.settled(), steps.joined
    res["terms"] = steps.terms()
    m.remember(res)
    _clause_checks(m, k, env, zc, base, dom_in + dom_out, res)
    res["seconds"] = round(time.time() - t0, 2)
    return res


def prove_start(m: Model, ids) -> dict:
    """Is there a state to start from in which these contracts already hold?

    What a product stores when it is first used is chosen by its maker, as long as the declared initial values are kept.
    The surroundings are not chosen: a start is needed for every state of the parties that have no contracts.
    """
    t0, p, ids = time.time(), m.p, set(ids)
    given = m.first | {o for o in p.order if all(c.kind == "axiom" for c in m.by_party[o])}
    held = [c for o in p.order for c in m.by_party[o] if c.id in ids]
    names = set().union(set(), *[_names(c.guard) | _names(c.then) for c in held])
    fixed = [Clause(f"init:{n}", "", p.signals[n].owner, TRUE,
                    E("eq", (E("var", (n, False), p.signals[n].ty), E("const", (p.signals[n].init,), p.signals[n].ty)), BOOL), "axiom")
             for n in sorted(names) if p.signals[n].init is not None]
    todo = [c for c in held + fixed if c.party not in given]
    k = Component("start", [n for n in names if p.signals[n].owner not in given], todo)
    env, outs = Z3Env(), {(n, False) for n in k.outs}
    zc = {c.id: (env(c.guard), env(c.then)) for c in todo}
    known = [Fact(c.id, _imp(c), env(_imp(c))) for c in [c for c in held + fixed if c.party in given]
             + m.cone(names, [c for c in m.config if c.strength == "must"])]
    for n in k.outs:
        env.var(n, False, p.signals[n].ty)
    dom = env.domain([x for x in env.consts if x not in outs])
    r, steps = "unknown", Steps(env, k, p.signals, zc)
    if _solver(dom + [f.z for f in known]).check() == z3.sat:       # facts about the surroundings that exclude each other prove nothing
        r, model = steps.decide(known) if outs else ("unsat", None)
    res = {"verdict": {"unsat": "proved", "sat": "conflict"}.get(r, "unknown"), "contracts": sorted(ids),
           "proofs": [w.proof for w in steps.last] if r == "unsat" else []}
    if r == "sat":
        core, wit = _explain(k, env, zc, env.domain(outs), model, [x for x in env.consts if x not in outs])
        res["conflicts"] = [{"clauses": core, "witness": wit}]
    return {**res, "seconds": round(time.time() - t0, 2)}


def _explain(k, env, zc, dom_out, model, ins):
    fixed = {x: env.value(model, x) for x in ins}
    s = z3.Solver()
    s.set("core.minimize", True)
    s.add(*dom_out)
    for x, v in fixed.items():
        c, ty = env.consts[x]
        s.add(c == (z3.BoolVal(v) if ty.kind == "bool" else ty.values.index(v) if ty.kind == "enum" else v))
    for cid, (g, t) in zc.items():
        s.assert_and_track(z3.Implies(g, t), cid)
    s.check()
    core = sorted(str(c) for c in s.unsat_core())
    by_id = {c.id: c for c in k.clauses}
    rel = set().union(set(), *[by_id[c].guard.vars() | by_id[c].then.vars() for c in core if c in by_id])
    return core, {_label(x): v for x, v in sorted(fixed.items()) if x in rel}


class Examples:
    """Behaviours that show what a component allows, judged by the concrete evaluator and not by a solver.

    One behaviour shows many things at once, and it stays an example as long as it keeps the rules of today. So the
    examples of the last run answer most questions of the next one without a solver.
    """

    def __init__(self, m: Model, k: Component, env: Z3Env, base: list[Fact]):
        self.k, self.env, self.base, self.signals = k, env, base, m.p.signals
        self.met: set[str] = set()              # shown to occur
        self.fine: set[str] = set()             # to be violable on its own
        self.free: set[str] = set()             # to be violable
        self.rows: list[dict] = []
        self.wrong = 0
        self.judge = compiled([f.e for f in base] + [e for c in k.clauses for e in (c.guard, _imp(c))])
        self.extra: dict = {}                   # values for signals that the examples do not know yet
        tries = 8
        known, *rows = m.terms.get(self.name) or [[]]
        for row in rows:
            row = {(n[:-4], True) if n.endswith("@pre") else (n, False): v for n, v in row.items()}
            if self.show(row) is None and tries:
                tries -= 1
                try:
                    if self._complete(row, set(known)):
                        self.show(row)
                except (ValueError, z3.Z3Exception):            # a signal has another type now
                    pass

    @property
    def name(self):
        return "examples:" + " ".join(self.k.outs)

    def usual(self, n):
        ty = self.signals[n].ty
        return False if ty.kind == "bool" else ty.values[0] if ty.kind == "enum" else min(max(0, ty.lo), ty.hi)

    def add(self, model, all_hold=False):
        """An answer of the solver. If the evaluator disagrees with it, the translation is wrong."""
        broken = self.show({x: v for x, v in self.env.values(model).items() if v != self.usual(x[0])})
        self.wrong += broken is None or all_hold and bool(broken)

    def _complete(self, row, known) -> bool:
        """A new rule may need other than the usual values of the new signals that it speaks about."""
        new = {x for f in self.base for x in f.names if (f"{x[0]}@pre" if x[1] else x[0]) not in known}
        about = [f for f in self.base if f.names & new]
        if not new or not all(x in self.env.consts for f in about for x in f.names):
            return False
        pins = [self.env(E("eq", (E("var", x, self.signals[x[0]].ty), E("const", (row.get(x, self.usual(x[0])),), self.signals[x[0]].ty)), BOOL))
                for x in set().union(*[f.names for f in about]) - new if x[0] in self.signals]
        s = _solver([f.z for f in about] + pins + self.env.domain(new), 5_000)
        if s.check() != z3.sat:
            return False
        self.extra = {x: v for x, v in self.env.values(s.model()).items() if x in new}
        return True

    def stored(self) -> list:
        return [sorted(f"{n}@pre" if pre else n for n, pre in self.env.consts), *self.rows]

    def show(self, vals: dict):
        """Which contracts does this behaviour break? None: it breaks a rule that it has to obey."""
        if self.extra:
            vals = {**self.extra, **vals}
        try:
            values = self.judge(lambda n, pre: vals[n, pre] if (n, pre) in vals else self.usual(n))
        except (TypeError, ZeroDivisionError):                  # a signal has another type now
            return None
        at = len(self.base)
        if not all(values[:at]):
            return None
        applies = {c.id for c, x in zip(self.k.clauses, values[at::2]) if x}
        broken = [c.id for c, x in zip(self.k.clauses, values[at + 1::2]) if not x]
        new = (set() if broken else applies) - self.met, (set(broken) if len(broken) == 1 else set()) - self.fine, set(broken) - self.free
        self.met, self.fine, self.free = self.met | new[0], self.fine | new[1], self.free | new[2]
        if any(new):
            self.rows.append({f"{n}@pre" if pre else n: v for (n, pre), v in vals.items() if n in self.signals})
        return broken


def _clause_checks(m, k, env, zc, base, ranges, res):
    def add(level, code, clause, msg):
        res["findings"].append({"level": level, "code": code, "clause": clause, "msg": msg})
    ctx = [f.z for f in base] + ranges
    real = [c for c in k.clauses if c.kind not in ("frame", "axiom")]
    clean = res["verdict"] in ("proved", "conditional")
    shown, implied = Examples(m, k, env, base), {}
    s = None
    # Redundancy: is a contract already implied by the rest of its component? One that is not can be violated on its own.
    for c in real if len(real) > 1 and clean else ():
        if c.kind == "raise" or c.id in shown.fine:
            continue
        if s is None:
            s = _solver(ctx, 20_000)
            on = {x.id: z3.Bool(f"__on:{x.id}") for x in k.clauses}
            s.add(*[z3.Implies(b, z3.Implies(*zc[i])) for i, b in on.items()])
        r = s.check(zc[c.id][0], z3.Not(zc[c.id][1]), *[b for i, b in on.items() if i != c.id])
        if r == z3.sat:
            shown.add(s.model())
            shown.fine.add(c.id)
        elif r == z3.unsat:
            implied[c.id] = sorted(str(x)[5:].strip("|") for x in s.unsat_core() if str(x).strip("|").startswith("__on:"))
    # A situation that the other contracts rule out is a hidden contradiction, even though a legal behaviour exists.
    blocked, s = set(), None
    for c in real if clean else ():
        if c.id not in shown.met:
            s = s or _solver(ctx + [z3.Implies(*x) for x in zc.values()], 20_000)
            r = s.check(zc[c.id][0])
            if r == z3.sat:
                shown.add(s.model(), True)
                shown.met.add(c.id)
            elif r == z3.unsat and len(real) > 1:
                blocked.add(c.id)
    if clean:
        res["terms"][shown.name] = shown.stored()
        res["replay"] = {"samples": len(shown.rows), "mismatches": shown.wrong}
        if shown.wrong:
            add("error", "translator-mismatch", k.name, "a solver model violates a contract when evaluated directly")
    s, dead = None, set()
    for c in real:
        g, t = zc[c.id]
        if c.id in shown.fine | shown.free:
            continue
        s = s or _solver(ctx, 20_000)
        r = z3.sat if c.id in shown.met else s.check(g)
        if r != z3.sat:
            add("error", "vacuous" if r == z3.unsat else "vacuity-unknown", c.id, "the condition can never hold")
            dead.add(c.id)
        elif c.kind != "raise" and s.check(g, z3.Not(t)) == z3.unsat:
            add("error", "tautology", c.id, "the obligation can never be violated, so it requires nothing")
            dead.add(c.id)
    for c in real:
        if c.id in blocked - dead:
            add("error", "blocked", c.id, "the other contracts never let this condition occur")
    for i, by in implied.items():
        add("info", "implied", i, "already follows from " + (", ".join(by) or "the domains"))
    seen: dict = {}
    for c in real:
        sig = (show(c.guard), show(getattr(c, "code", c.then)))
        if sig in seen and seen[sig].req != c.req:
            add("error", "duplicate", c.id, f"identical to {seen[sig].id}; merge the requirements")
        seen.setdefault(sig, c)
    # Completeness: an output declared `total` must be determined in every legal situation.
    for n in k.outs:
        sig = m.p.signals[n]
        if sig.cover != "total":
            continue
        ws = m.p.writers.get(n, [])
        s = _solver(ctx + [z3.Implies(*x) for x in zc.values()] + [z3.Not(env(g)) for g in ws], 20_000)
        r = s.check()
        if r == z3.sat:
            model = s.model()
            names = set().union(set(), *[g.vars() for g in ws])
            wit = {_label(x): env.value(model, x) for x in sorted(names)}
            add("error", "incomplete", n, f"no requirement determines this output when {_fmt(wit)}")
        elif r != z3.unsat:
            add("error", "incomplete-unknown", n, "completeness could not be decided")


def _fmt(w: dict) -> str:
    return ", ".join(f"{a}={str(b).lower() if isinstance(b, bool) else b}" for a, b in w.items()) or "(always)"


# -- permissions ------------------------------------------------------------
def prove_permission(m: Model, c: Clause) -> dict:
    """A permission is honoured when no obligation of its party rules it out everywhere."""
    pool = [x for x in m.p.clauses if x.kind != "may" and x.party in (c.party, *m.first)]
    if c.party not in m.allowing:                   # one behaviour that obeys everything answers for most of them quickly
        env = Z3Env()
        zs = [env(z) for x in m.p.clauses if x.kind == "may" and x.party == c.party for z in (x.guard, x.then)] + [env(_imp(x)) for x in pool]
        m.allowing[c.party] = env, _solver(env.domain() + zs[-len(pool):] if pool else env.domain(), 5_000)
    env, s = m.allowing[c.party]
    if s.check(env(c.guard), env(c.then)) == z3.sat:
        return {"id": c.id, "verdict": "proved"}
    cone = m.cone(_names(c.guard) | _names(c.then), pool, rounds=3)
    env = Z3Env()
    zs = [env(c.guard), env(c.then)] + [env(_imp(x)) for x in cone]
    r = str(_solver(env.domain() + zs).check())
    return {"id": c.id, "verdict": {"sat": "proved", "unsat": "blocked"}.get(r, "unknown")}


# -- multi-step properties ----------------------------------------------------
def property_cone(m: Model, prop: dict) -> list[Clause]:
    return m.cone(_names(prop["e"]), [c for c in m.p.clauses if c.kind != "may" and c.strength == "must"])


def property_key(m: Model, prop: dict) -> str:
    """Identity of a property's proof: the property and everything in the contracts and signals that its proof reads."""
    p, cone = m.p, property_cone(m, prop)
    h = hashlib.sha256(f"{ENGINE}|{p.order[-1]}|{sorted(m.first)}|{prop['id'] in p.aims()}|{show(prop['e'])}\n".encode())
    names = _names(prop["e"])
    for c in sorted(cone, key=lambda c: c.id):
        names |= _of(c)
        h.update(f"{c.id}|{c.req}|{c.party}|{c.kind}|{show(c.guard)}|{show(c.then)}\n".encode())
    for n in sorted(names):
        s = p.signals[n]
        h.update(f"{n}|{s.ty}|{s.owner}|{s.init}\n".encode())
    return h.hexdigest()[:24]


def prove_property(m: Model, prop: dict, kmax=4) -> dict:
    p, e = m.p, prop["e"]
    cone = property_cone(m, prop)
    has_pre = any(pre for _, pre in e.vars())
    names, hint = _names(e).union(*[_names(c.guard) | _names(c.then) for c in cone]), m.uses.get(prop["id"], ())
    out = {"id": prop["id"], "spec": prop["spec"], "key": property_key(m, prop), "contracts": len(cone), "solvers": {}}

    def step(i):
        return lambda n, pre: n if p.is_constant(n) else f"{n}#{i - 1 if pre else i}"

    def unroll(k, first_free):
        envs = [Z3Env(rename=step(i)) for i in range(k + 1)]
        facts = {f"{c.id}#{i}": envs[i](_imp(c)) for i in range(1, k + 1) for c in cone}
        facts.update((f"{c.id}#0", envs[0](_imp(c))) for c in cone if c.party in m.first)
        if not first_free:
            for n in sorted(names):
                if (s := p.signals[n]).init is not None:
                    facts[f"init:{n}"] = envs[0](E("eq", (E("var", (n, False), s.ty), E("const", (s.init,), s.ty)), BOOL))
        return envs, facts

    # Step 0 is what is stored before anything happens. A property about a reaction to inputs starts with the first step.
    lo = 1 if has_pre or m.reacts(e) else 0
    for k in range(1, kmax + 1):
        envs, facts = unroll(k, False)
        r, model, base = _refute(envs, [z3.Or(*[z3.Not(envs[i](e)) for i in range(lo, k + 1)])], facts, hint)
        if r != "unsat":
            out["verdict"] = "violated" if r == "sat" else "unknown"
            if r == "sat":
                out["trace"] = _trace(p, envs, model, e)
            return out
        envs, facts = unroll(k, True)
        r, model, ind = _refute(envs, [envs[i](e) for i in range(lo, k)] + [z3.Not(envs[k](e))], facts, hint)
        if r == "unsat":
            out.update(verdict="proved", k=k, uses=sorted({*base.used, *ind.used}))
            out["solvers"] = {"z3": "unsat"}
            rs = {base.second(), ind.second()}
            out["solvers"]["cvc5"] = "unsat" if rs == {"unsat"} else "/".join(sorted(rs))
            if "sat" in rs:
                out["verdict"] = "solver-disagreement"
            elif says_nothing(m, cone, e):
                out["verdict"] = "vacuous"
            elif prop["id"] in p.aims() and (same := repeats(m, cone, e)):
                out["repeats"] = same
            return out
        if r == "sat":
            out["induction_gap"] = _trace(p, envs, model, e)
    out["verdict"] = "not-inductive"
    return out


def says_nothing(m: Model, cone, e: E) -> bool:
    """Is the property true whatever the contracts say, or only because its condition never occurs?"""
    env = Z3Env()
    z = z3.Not(env(e))
    if _solver([z, *env.domain()]).check() == z3.unsat:
        return True
    when = [a.args[0] for a in e.args if a.op == "not"] if e.op == "or" else []
    if not when or len(when) == len(e.args):
        return False
    zs = [env(_imp(c)) for c in cone] + [env(a) for a in when]
    return _solver(zs + env.domain()).check() == z3.unsat


def repeats(m: Model, cone, e: E) -> list[str]:
    """Requirements that say as much as the property on their own. A goal put that way cannot show that the request misses it."""
    env, out = Z3Env(), []
    bad = env(neg(e))
    for c in cone:
        if c.req and c.req not in out and m.own(e, c.party) & m.own(c.then, c.party):
            z = env(_imp(c))
            if _solver([bad, z, *env.domain()]).check() == z3.unsat:
                out.append(c.req)
    return out


def _trace(p, envs, model, e):
    names = {n for n, _ in e.vars()}
    rows = []
    for i, env in enumerate(envs):
        rows.append({f"{n}": env.value(model, (n, False)) for n, pre in sorted(env.consts) if not pre and
                     (n in names or i == len(envs) - 1)})
    return rows


# -- whole project ------------------------------------------------------------
_M: Model                           # set by `verify`, before the workers are forked


def _work(job):
    kind, i = job
    try:
        if kind == "c":
            return kind, i, prove_component(_M, _M.components[i])
        if kind == "m":
            return kind, i, prove_permission(_M, [c for c in _M.p.clauses if c.kind == "may"][i])
        return kind, i, prove_property(_M, _M.p.properties[i])
    except Exception as x:
        return kind, i, {"verdict": "engine-error", "error": f"{type(x).__name__}: {x}"}


def structural(p: Project) -> list[Issue]:
    """Checks that need no solver."""
    out = []
    used = set()
    for c in p.clauses:
        if c.kind not in ("frame", "axiom"):
            used |= _names(c.guard) | _names(c.then)
        if c.kind == "raise":
            late = sorted(n for n, pre in c.guard.vars() if not pre and p.signals[n].owner == c.party and n != p.arbiter)
            if late:
                out.append(Issue("error", "raise-circular", c.id, f"an error condition cannot depend on what this party outputs in the same step: "
                                 f"{', '.join(late)}; use pre(), or a `defs` formula over the inputs"))
    for q in p.properties:
        used |= _names(q["e"])
    for n, s in p.signals.items():
        if n not in used:
            out.append(Issue("error", "signal-unused", n, "declared but no contract uses it"))
        elif s.owner == p.order[-1] and n not in p.writers and s.cover != "free":
            out.append(Issue("error", "output-unspecified", n, "used in conditions but nothing determines it"))
    return out


def workers(jobs=None) -> int:
    return jobs or max(1, (os.cpu_count() or 2) - 1)


def _hints(p: Project) -> dict:
    """What earlier runs found and only saves time."""
    try:
        return json.loads(gzip.decompress((p.root / "proof" / HINTS).read_bytes()))
    except (OSError, EOFError, ValueError):
        return {}


def verify(p: Project, jobs=None, fresh=False, only=None) -> dict:
    global _M
    _M = m = Model(p)
    ledger = p.root / "proof" / "ledger.json"
    old, known = {}, {}
    if ledger.exists():
        prev = json.loads(ledger.read_text(encoding="utf-8"))
        same = prev.get("engine") == ENGINE and not fresh
        terms = _hints(p) if same else {}
        for c in prev.get("components", []):
            m.remember({**c, "groups": c.get("groups", ()) if same else (), "terms": {}})
        m.free.saved = terms.pop("free", {})
        m.terms.update(terms)
        m.uses = {c["id"]: c.get("uses", ()) for c in prev.get("properties", [])}
        if same:
            old = {c["key"]: c for c in prev.get("components", []) if c["verdict"] in ("proved", "conditional")}
            known = {c["id"]: c for c in prev.get("properties", []) if c["verdict"] == "proved" and c.get("key")}
    comps: list = [None] * len(m.components)
    todo = []
    for i, k in enumerate(m.components):
        hit = old.get(m.key(k))
        if hit and (hit["verdict"] == "proved" or hit["full_key"] == m.key(k, hit["assumes"], hit.get("past", False))):
            comps[i] = {**hit, "cached": True}
        else:
            todo.append(("c", i))
    n_reused = len(comps) - len(todo)
    mays = [c for c in p.clauses if c.kind == "may"]
    perms: list = [None] * len(mays)
    props: list = [None] * len(p.properties)
    for i, q in enumerate(p.properties):
        hit = known.get(q["id"])
        if hit and hit["key"] == property_key(m, q):
            props[i] = {**hit, "spec": q["spec"]}
        else:
            todo.append(("p", i))
    todo += [("m", i) for i in range(len(mays))]
    # Largest components first, so the last worker is not left with the longest job.
    todo.sort(key=lambda j: -len(m.components[j[1]].clauses) if j[0] == "c" else 0)
    jobs = workers(jobs)
    t0 = time.time()

    def put(r):
        kind, i, v = r
        if v["verdict"] == "engine-error":
            v.setdefault("name", str(i))
        {"c": comps, "m": perms, "p": props}[kind][i] = v
    if len(todo) > 8 and jobs > 1:
        with mp.get_context("fork").Pool(jobs) as pool:
            for r in pool.imap_unordered(_work, todo, chunksize=1):
                put(r)
    else:
        for j in todo:
            put(_work(j))
    # Each proof found a start for the contracts it relies on. One start must do for all of them together.
    start = prove_start(m, set().union(set(), *[c.get("start", ()) for c in comps]))
    proofs = start.pop("proofs")
    if start["verdict"] == "proved":
        start["cvc5"] = _second(proofs)
    outs = {n for k in m.components for n in k.outs}
    terms = {g: t for c in [{"terms": m.terms}, *comps] for g, t in c.get("terms", {}).items() if set(g.rpartition(":")[2].split()) <= outs}
    return {"terms": {**terms, "free": m.free.saved}, "engine": ENGINE, "z3": z3.get_version_string(), "cvc5": _cvc5_version(), "components": comps, "start": start,
            "permissions": perms, "properties": props, "reused": n_reused, "seconds": round(time.time() - t0, 1)}


def _cvc5_version():
    try:
        import cvc5
        return cvc5.__version__
    except Exception:
        return "missing"


def issues(res: dict) -> list[Issue]:
    out = []
    for c in res["components"]:
        nm = c.get("name", "?")
        v = c["verdict"]
        if v == "conflict":
            for x in c["conflicts"]:
                out.append(Issue("error", "conflict", " + ".join(x["clauses"]),
                                 f"cannot all be met when {_fmt(x['witness'])}"))
        elif v in ("unknown", "engine-error", "solver-disagreement"):
            out.append(Issue("error", f"unproved-{v}", nm, c.get("error", "no proof")))
        elif c["solvers"].get("cvc5") != "unsat":
            out.append(Issue("warn", "single-solver", nm, f"cvc5 answered {c['solvers'].get('cvc5')}"))
        for f in c.get("findings", []):
            out.append(Issue(f["level"], f["code"], f["clause"], f["msg"]))
    st = res["start"]
    if st["verdict"] == "conflict":
        for x in st["conflicts"]:
            out.append(Issue("error", "start-conflict", " + ".join(x["clauses"]), f"no first state meets them all when {_fmt(x['witness'])}"))
    elif st["verdict"] != "proved" or st["cvc5"] == "sat":
        out.append(Issue("error", "unproved-start", "start", "no proof that a first state exists"))
    elif st["cvc5"] != "unsat":
        out.append(Issue("warn", "single-solver", "start", f"cvc5 answered {st['cvc5']}"))
    for c in res["permissions"]:
        if c["verdict"] != "proved":
            out.append(Issue("error", f"permission-{c['verdict']}", c.get("id", "?"),
                             "other obligations never allow this"))
    for c in res["properties"]:
        if c["verdict"] != "proved":
            out.append(Issue("error", f"property-{c['verdict']}", c.get("id", "?"), "it holds whatever the contracts say, or its condition never occurs"
                             if c["verdict"] == "vacuous" else json.dumps(c.get("trace") or c.get("induction_gap") or c.get("error", ""), ensure_ascii=False)[:600]))
        elif c["solvers"].get("cvc5") != "unsat":
            out.append(Issue("warn", "single-solver", c["id"], f"cvc5 answered {c['solvers'].get('cvc5')}"))
    return out


def save(p: Project, res: dict):
    d = p.root / "proof"
    d.mkdir(exist_ok=True)
    clean = {**res, "components": [{k: v for k, v in c.items() if k not in ("cached", "seconds", "terms")}
                                   for c in sorted(res["components"], key=lambda c: c.get("name", ""))]}
    clean.pop("seconds"), clean.pop("reused"), clean.pop("reach", None)
    if terms := clean.pop("terms", None):           # only saves time; may be deleted
        (d / ".gitignore").write_text(HINTS + "\n", encoding="utf-8")
        (d / HINTS).write_bytes(gzip.compress(json.dumps(terms, ensure_ascii=False).encode(), 3))
    if (said := clean.pop("situations", {}).get("recorded")):
        clean["situations"] = said
    clean["start"] = {k: v for k, v in res["start"].items() if k != "seconds"}
    (d / "ledger.json").write_text(json.dumps(clean, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
