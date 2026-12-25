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

import hashlib
import json
import multiprocessing as mp
import os
import time
from collections import defaultdict
from pathlib import Path

import z3

from . import __version__
from . import second
from .expr import BOOL, FALSE, TRUE, E, Ty, ExprError, Z3Env, conj, evaluate, neg, shift_pre, show
from .model import Clause, Issue, Project

ENGINE = f"specc-{__version__}/17"
TIMEOUT_MS = 30_000
MAX_CONFLICTS = 25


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


class Model:
    def __init__(self, p: Project):
        self.p = p
        self.first = set(p.constants)
        self._assume: dict[str, list] = {}
        self.recorded: dict[str, list] = {}         # assumptions that an earlier proof of the same component used
        self._shifted: dict = {}
        self.by_party = defaultdict(list)
        for c in p.clauses:
            if c.kind != "may":
                self.by_party[c.party].append(c)
        self.config = [c for o in p.order if o in self.first for c in self.by_party[o]]
        self.axioms = [c for c in p.clauses if c.kind == "axiom" and c.party not in self.first]
        self.rules = defaultdict(list)
        self.components = [k for o in p.order for k in self._components(o)]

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
        seen, picked, rest = set(seed), [], list(pool)
        for _ in range(rounds):
            hit = [c for c in rest if (_names(c.guard) | _names(c.then)) & seen]
            if not hit:
                break
            picked += hit
            ids = {id(c) for c in hit}
            rest = [c for c in rest if id(c) not in ids]
            for c in hit:
                seen |= _names(c.guard) | _names(c.then)
        return picked

    def constants_for(self, k: Component) -> list[Clause]:
        """Clauses about constants that the component depends on. Always assumed; proved satisfiable on their own."""
        if k.party in self.first:
            return []
        rank = self.p.order.index(k.party)
        return self.cone(self._seed(k), self.config + [c for c in self.axioms if self.p.order.index(c.party) < rank])

    def legal_for(self, k: Component) -> list[Clause]:
        """Rules that say which actions of this party are legal."""
        if k.party in self.first or self._acts(k.outs):
            return []
        return self.cone(self._acts({n for c in k.clauses for n in self.own(c.guard, k.party) | self.own(c.then, k.party)}),
                         [c for c in self.rules[k.party] if c.strength == "must"], rounds=2)

    @staticmethod
    def _seed(k):
        return set().union(*[_names(c.guard) | _names(c.then) for c in k.clauses])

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

    def key(self, k: Component, full=False) -> str:
        """Identity of a proof. The assumptions matter only to proofs that used them (`full`)."""
        cfg, extra = self.constants_for(k) + self.legal_for(k), self.assumptions(k) if full else []
        h = hashlib.sha256(ENGINE.encode())
        names = set()
        for c in sorted(k.clauses + cfg, key=lambda c: c.id):
            names |= _names(c.guard) | _names(c.then)
            # `then` of a raise is derived from the whole group; its own code identifies it.
            h.update(f"{c.id}|{c.strength}|{c.kind}|{show(c.guard)}|{show(getattr(c, 'code', c.then))}\n".encode())
        for i, e in sorted(extra, key=lambda t: t[0]):
            names |= _names(e)
            h.update(f"{i}|{show(e)}\n".encode())
        for n in sorted(names):
            s = self.p.signals[n]
            h.update(f"{n}|{s.ty}|{s.owner}|{s.cover}|{s.init}\n".encode())
        return h.hexdigest()[:24]


def _imp(c: Clause) -> E:
    return E("or", (E("not", (c.guard,), BOOL), c.then), BOOL) if c.guard != TRUE else c.then


def _label(k):
    return f"pre({k[0]})" if k[1] else k[0]


class Pure(Z3Env):
    """Names every subexpression that depends only on inputs, and defines the names outside the quantifier.

    What remains under the quantifier is a simple formula over the outputs, which both solvers decide quickly.
    """

    def __init__(self, base: Z3Env, outs: set):
        super().__init__()
        self.base, self.outs, self.defs, self.consts = base, outs, [], base.consts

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
    ROUNDS, SECONDS = 400, 300.0             # only a limit: the slowest question needs 75 s, on a slower machine more

    def __init__(self, env: Z3Env, outs: list, clauses: list[Clause], signals: dict, zc: dict):
        self.env, self.outs, self.clauses = env, outs, clauses
        self.cs = [env.consts[o][0] for o in outs]
        self.parts = [(_all(d), {i}) for i, o in enumerate(outs) if (d := env.domain([o]))]
        used = set()
        for c in clauses:                       # what must hold, and which outputs each part speaks about
            names = c.guard.vars() | c.then.vars()
            used |= names
            self.parts.append((z3.Implies(*zc[c.id]), {i for i, o in enumerate(outs) if o in names}))
        self.ins = {x: env.consts[x][0] for x in sorted(used - set(outs))}
        self.about = [set()] * (len(self.parts) - len(clauses)) + [c.guard.vars() | c.then.vars() for c in clauses]
        self.body = _all([z for z, _ in self.parts])
        self.pool = {o: self._pool(o, signals) for o in outs}
        self._share()
        self.best = self._compose()             # kept between all queries about this component
        self.whole = []
        if len(outs) == 1 and signals[outs[0][0]].ty.kind != "int":     # few values: simply ask whether one of them fits
            ty = signals[outs[0][0]].ty
            for v in [z3.BoolVal(False), z3.BoolVal(True)] if ty.kind == "bool" else [z3.IntVal(i) for i in range(len(ty.values))]:
                self.whole.append(z3.simplify(z3.substitute(self.body, (self.cs[0], v))))
                self.best = [z3.If(self.whole[-1], v, self.best[0])]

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
            terms.insert(0, self.env.consts[(name, True)][0])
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
        exact, bound, fields = ({o: [] for o in self.outs} for _ in range(3))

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
        term, left = {}, list(self.outs)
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
        if self.whole:
            return z3.Not(z3.Or(*self.whole))
        return z3.Not(z3.substitute(self.body, *zip(self.cs, self.best)))

    def _repair(self, w, model, f):
        """`w` fails for the input in `model`; `f` knows what would do there. Mends only the outputs that must differ.

        The new values are used wherever all clauses about these outputs hold with them, so nothing that worked gets
        worse, and unrelated outputs are mended one after another, not in every combination.
        """
        wrong, picks = [], {}
        pool = {i: [z3.substitute(t, *zip(self.cs, w)) for t in self.pool[o]] for i, o in enumerate(self.outs)}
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
            before = self.env.consts.get((self.outs[i][0], True), (None,))[0]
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

    def search(self, s, marks, end):
        """unsat: `best` works for every input that `s` allows. sat: `s` holds an input without any output."""
        for _ in range(self.ROUNDS):
            s.push()
            s.add(self.fails())
            q, r = s, str(s.check(*marks))
            if r == "unknown":                  # a solver that starts afresh may simplify more
                q = _solver(list(s.assertions()), 30_000)
                r = str(q.check(*marks))
            if r == "unsat":
                s.pop()
                return r, q
            if r != "sat" or time.time() > end:
                return "unknown", q
            model = q.model()
            f = _solver([self.body] + [c == model.eval(c, model_completion=True) for c in self.ins.values()], 5_000)
            r = str(f.check())
            if r != "sat":
                return "sat" if r == "unsat" else "unknown", q
            self.best = self._repair(self.best, model, f)
            s.pop()
        return "unknown", s

    def blamed(self, model):
        """The inputs that the parts contradicting each other speak about."""
        s = z3.Solver()
        s.set("core.minimize", True)
        s.add(*[c == model.eval(c, model_completion=True) for c in self.ins.values()])
        for i, (z, _) in enumerate(self.parts):
            s.assert_and_track(z, f"part{i}")
        s.check()
        return set().union(set(), *[self.about[int(str(b)[4:])] for b in s.unsat_core()]) - set(self.outs)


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
    """

    def __init__(self, env: Z3Env, k: Component, signals: dict, zc: dict):
        self.env, self.k, self.signals, self.zc = env, k, signals, zc
        self.outs, self.done, self.last = [(n, False) for n in k.outs], {}, []
        self.needs = {o: set() for o in self.outs}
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

    def _groups(self):
        """Strongly connected groups, the ones that are needed first come first (Tarjan)."""
        num, low, stack, out = {}, {}, [], []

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
        settled, known = set(), {}
        for w in self.last:                         # what the groups learnt so far, as a start for a larger group
            known.update(zip(w.outs, w.best))
        order = [o for w in self.last for o in w.outs]
        for g in self._groups():
            settled |= set(g)
            now = [c for c in left if (c.guard.vars() | c.then.vars()) & self.needs.keys() <= settled]
            left = [c for c in left if c not in now]
            key = (*g, *(c.id for c in now))
            if key not in self.done:
                w = self.done[key] = Witness(self.env, g, now, self.signals, self.zc)
                if len(g) > 1 and known.keys() >= set(g):
                    terms, later = {}, [self.env.consts[o][0] for o in self.outs if o not in settled or o in g]
                    for o in sorted(g, key=order.index):
                        terms[o] = z3.substitute(known[o], *[(self.env.consts[x][0], y) for x, y in terms.items()])
                    if not any(_mentions(y, later) for y in terms.values()):    # or two choices could wait for each other
                        w.best = [terms[o] for o in g]
            steps.append(self.done[key])
        assert not left, "a contract belongs to no group"
        self.last = steps
        return steps

    def decide(self, asserts, marks=()):
        """unsat: proved. sat: `solver.model()` holds an input without any output. unknown: gave up."""
        end, again = time.time() + Witness.SECONDS, True
        while again:
            again, s = False, _solver(asserts, 2_000)
            for w in (steps := self._steps()):
                r, q = w.search(s, marks, end)
                if r == "sat":
                    earlier = w.blamed(q.model()) & self.needs.keys()
                    if not earlier:
                        return r, q
                    self._link(earlier, w.outs)
                    again = True
                    break
                if r == "unknown":
                    return r, q
                s.add(w.body)
        later = []                                  # the argument needs values that depend on nothing chosen later
        for w in reversed(steps):
            later += w.cs
            if any(_mentions(y, later) for y in w.best):
                return "unknown", s
        fails = z3.BoolVal(False)                   # one question for all groups; the second solver gets the same one
        for w in reversed(steps):
            fails = z3.Or(w.fails(), z3.And(w.body, fails))
        s = _solver(list(asserts) + [fails])
        return str(s.check(*marks)), s


# -- component proof --------------------------------------------------------
def prove_component(m: Model, k: Component) -> dict:
    """Proves `k` for every configuration that obeys the duties, and only if that fails for those that also follow the recommendations."""
    cfg = m.constants_for(k)
    advice = [c for c in cfg if c.strength != "must"]
    first = _prove(m, k, [c for c in cfg if c.strength == "must"], advice)
    if not advice or first["verdict"] in ("proved", "conditional"):
        return first
    res = _prove(m, k, cfg)
    if res["verdict"] in ("proved", "conditional"):
        for c in first["conflicts"]:
            res["findings"].append({"level": "warn", "code": "needs-advice", "clause": " + ".join(c["clauses"]), "msg": "cannot all be met by "
                                    f"a configuration that ignores the recommendation {', '.join(c['ignores'])}, when {_fmt(c['witness'])}"})
        if not first["conflicts"]:
            res["findings"].append({"level": "warn", "code": "needs-advice", "clause": k.name,
                                    "msg": "not decided for configurations that ignore a recommendation"})
    res["seconds"] = round(res["seconds"] + first["seconds"], 2)
    return res


def _prove(m: Model, k: Component, cfg: list[Clause], advice=()) -> dict:
    t0 = time.time()
    p = m.p
    env = Z3Env()
    outs = {(n, False) for n in k.outs}
    zc = {c.id: (env(c.guard), env(c.then)) for c in k.clauses}
    zcfg, legal = [env(_imp(c)) for c in cfg], m.legal_for(k)
    for n in k.outs:
        env.var(n, False, p.signals[n].ty)
    ins = [x for x in env.consts if x not in outs]
    dom_in, dom_out = env.domain(ins), env.domain(outs)
    out_consts = [env.consts[o][0] for o in sorted(outs)]
    pure = Pure(env, outs)
    body = z3.And(*dom_out, *[pure(_imp(c)) for c in k.clauses])
    nobody = z3.ForAll(out_consts, z3.Not(body)) if out_consts else z3.Not(body)
    res = {"key": m.key(k), "name": k.name, "party": k.party, "outputs": k.outs,
           "clauses": [c.id for c in k.clauses], "conflicts": [], "assumes": [], "solvers": {}, "findings": []}

    def domain():
        return env.domain([x for x in env.consts if x not in outs])

    base = dom_in + zcfg
    used_extra: list[str] = []

    steps = Steps(env, k, p.signals, zc)

    def decide(asserts, marks=()):
        """Is there an input, allowed by `asserts`, for which no output satisfies the clauses?"""
        r, s = steps.decide(asserts, marks)
        if r == "unknown":
            s = _solver(asserts + pure.defs + [nobody], 30_000)
            r = str(s.check(*marks))
        return r, s

    verdict = "proved"
    r, s = decide(base)
    if legal:
        # First for every action; if that fails, for every legal one. The checks below always use the legal ones.
        zlegal = [env(_imp(c)) for c in legal]
        base = dom_in = domain()
        base = base + zcfg + zlegal
        if r != "unsat":
            r, s = decide(base)
            res["given"] = sorted(c.id for c in legal)
        zcfg = zcfg + zlegal
    zextra, everything, first_smt = [], [], None
    if r == "sat":
        zextra = [(i, env(e)) for i, e in m.assumptions(k)]
        base = dom_in = domain()
        base = base + zcfg
    if zextra:
        # Retry under the other parties' obligations and what already held one step earlier.
        # Add only what a counterexample breaks: most assumptions have nothing to do with the question.
        active, r2, s2 = [], r, s
        # Several sets may do, and which one a solver finds differs between machines. The recorded one comes first, so that
        # a proof from scratch confirms the assumptions that the documents name. It is only a suggestion: it must prove the claim.
        known = set(m.recorded.get(res["key"], ()))
        noted = [x for x in zextra if x[0] in known]
        if noted and {i for i, _ in noted} == known:
            r3, s3 = decide(base + [z for _, z in noted])
            if r3 == "unsat":
                active, r2, s2 = noted, r3, s3
        while r2 == "sat":
            model = s2.model()
            broken = [x for x in zextra if x not in active and not z3.is_true(model.eval(x[1], model_completion=True))]
            if not broken:
                break
            active += broken
            r2, s2 = decide(base + [z for _, z in active])
        if r2 == "unsat" and active is not noted:
            marks = {f"__assume{i}": x for i, x in enumerate(active)}
            rc, sc = decide(base + [z3.Implies(z3.Bool(b), z) for b, (_, z) in marks.items()], [z3.Bool(b) for b in marks])
            if rc == "unsat":                       # otherwise keep them all; that is only less informative
                active = [marks[str(b)] for b in sc.unsat_core()]
        everything = [z for _, z in zextra]
        if r2 == "unsat":
            verdict = "conditional"
            res["full_key"] = m.key(k, True)
            used_extra = sorted(cid for cid, _ in active)
            pick = [z for cid, z in zextra if cid in set(used_extra)]
            r, s = decide(base + pick)
            # Assuming that rules held one step earlier is an induction, so the first step must hold on its own,
            # and an assumption that nothing can satisfy would prove anything.
            if any(c.endswith("@pre") for c in used_extra):
                first = [env(E("eq", (E("var", (n, True), p.signals[n].ty), E("const", (p.signals[n].init,), p.signals[n].ty)), BOOL))
                         for n, pre in list(env.consts) if pre and p.signals[n].init is not None]
                now = [z for cid, z in zextra if cid in set(used_extra) and not cid.endswith("@pre")]
                r0, s0 = decide(base + now + first)
                if r0 == "unsat":
                    first_smt = _needed(s0)
                elif (st := prove_start(m, held := [c[:-4] for c in used_extra if c.endswith("@pre")]))["verdict"] == "proved":
                    res["start"], first_smt = held, st["smt"]
                else:
                    r, s, everything = r0, s0, now + first
            elif _solver(base + pick).check() != z3.sat:
                r = "unknown"
                res["error"] = "the assumptions of this proof contradict each other"
        elif r2 == "sat":
            r, s = decide(base + everything)
        else:                                       # the counterexample without assumptions says nothing
            r, res["error"] = "unknown", "not decided under the assumptions"
    if r == "unsat":
        res["solvers"]["z3"] = "unsat"
        smt = _needed(s)
        if os.environ.get("SPECC_DUMP"):            # lets a third party re-run the decisive query
            d = Path(os.environ["SPECC_DUMP"])
            d.mkdir(parents=True, exist_ok=True)
            (d / f"{res['key']}.smt2").write_text(smt, encoding="utf-8")
        try:
            res["solvers"]["cvc5"] = second.check(smt)
            if first_smt and res["solvers"]["cvc5"] == "unsat":
                res["solvers"]["cvc5"] = second.check(first_smt)
        except Exception as x:                      # reported, never treated as agreement
            res["solvers"]["cvc5"] = f"error: {str(x)[:120]}"
        if res["solvers"]["cvc5"] == "sat":
            verdict = "solver-disagreement"
        res["assumes"] = used_extra
        _replay(m, k, env, zc, dom_in + zcfg + [z for c, z in zextra if c in set(used_extra)] + dom_out, res)
    elif r == "sat":
        verdict = "conflict"
        block = []
        ctx = base + everything
        while r == "sat" and len(res["conflicts"]) < MAX_CONFLICTS:
            model = s.model()
            core, wit = _explain(k, env, zc, dom_out, model, [x for x in env.consts if x not in outs])
            res["conflicts"].append({"clauses": core, "witness": wit})
            if advice:
                off = Z3Env()
                off.consts = dict(env.consts)
                res["conflicts"][-1]["ignores"] = sorted({c.req for c in advice if z3.is_false(model.eval(off(_imp(c)), model_completion=True))})
            real = [zc[c][0] for c in core if c in zc]
            if not real:
                break
            block.append(z3.Not(z3.And(*real)))
            r, s = decide(ctx + block)
    else:
        verdict = "unknown"
    res["verdict"] = verdict
    _clause_checks(m, k, env, zc, base, dom_out, res)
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
    known = [env(_imp(c)) for c in [c for c in held + fixed if c.party in given]
             + m.cone(names, [c for c in m.config if c.strength == "must"])]
    for n in k.outs:
        env.var(n, False, p.signals[n].ty)
    dom = env.domain([x for x in env.consts if x not in outs])
    r, s = "unknown", _solver(dom + known)
    if s.check() == z3.sat:                         # facts about the surroundings that exclude each other prove nothing
        r, s = Steps(env, k, p.signals, zc).decide(dom + known) if outs else ("unsat", _solver([z3.BoolVal(False)]))
    res = {"verdict": {"unsat": "proved", "sat": "conflict"}.get(r, "unknown"), "contracts": sorted(ids), "smt": s.to_smt2()}
    if r == "sat":
        core, wit = _explain(k, env, zc, env.domain(outs), s.model(), [x for x in env.consts if x not in outs])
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


def _replay(m, k, env, zc, asserts, res, samples=3):
    """Checks solver-chosen behaviours with the independent concrete evaluator."""
    s = _solver(asserts + [z3.Implies(g, t) for g, t in zc.values()], 20_000)
    bad = 0
    for i in range(samples):
        c = k.clauses[(i * 7919) % len(k.clauses)]
        s.push()
        s.add(zc[c.id][0])
        if s.check() == z3.sat:
            model = s.model()
            look = lambda n, pre: env.value(model, (n, pre))
            bad += sum(not evaluate(_imp(x), look) for x in k.clauses)
        s.pop()
    res["replay"] = {"samples": samples, "mismatches": bad}
    if bad:
        res["findings"].append({"level": "error", "code": "translator-mismatch", "clause": k.name,
                                "msg": "a solver model violates a contract when evaluated directly"})


def _clause_checks(m, k, env, zc, base, dom_out, res):
    def add(level, code, clause, msg):
        res["findings"].append({"level": level, "code": code, "clause": clause, "msg": msg})
    ctx = base + dom_out
    s = _solver(ctx, 20_000)
    real = [c for c in k.clauses if c.kind not in ("frame", "axiom")]
    for c in real:
        g, t = zc[c.id]
        r = s.check(g)
        if r != z3.sat:
            add("error", "vacuous" if r == z3.unsat else "vacuity-unknown", c.id, "the condition can never hold")
            continue
        if c.kind == "raise":
            continue
        r = s.check(g, z3.Not(t))
        if r == z3.unsat:
            add("error", "tautology", c.id, "the obligation can never be violated, so it requires nothing")
    # A situation that the other contracts rule out is a hidden contradiction, even though a legal behaviour exists.
    if len(real) > 1 and res["verdict"] in ("proved", "conditional"):
        s = _solver(ctx + [z3.Implies(*x) for x in zc.values()], 20_000)
        dead = {x["clause"] for x in res["findings"]}
        for c in real:
            if c.id not in dead and s.check(zc[c.id][0]) == z3.unsat:
                add("error", "blocked", c.id, "the other contracts never let this condition occur")
    # Redundancy: is a contract already implied by the rest of its component?
    if len(real) > 1 and res["verdict"] in ("proved", "conditional"):
        s = _solver(ctx, 20_000)
        lits = {}
        for c in k.clauses:
            b = z3.Bool(f"__on:{c.id}")
            lits[c.id] = b
            s.add(z3.Implies(b, z3.Implies(*zc[c.id])))
        for c in real:
            if c.kind == "raise":
                continue
            g, t = zc[c.id]
            if s.check(g, z3.Not(t), *[b for i, b in lits.items() if i != c.id]) == z3.unsat:
                by = sorted(str(x)[5:].strip("|") for x in s.unsat_core() if str(x).strip("|").startswith("__on:"))
                add("info", "implied", c.id, "already follows from " + (", ".join(by) or "the domains"))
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
        names = names | _names(c.guard) | _names(c.then)
        h.update(f"{c.id}|{c.req}|{c.party}|{c.kind}|{show(c.guard)}|{show(c.then)}\n".encode())
    for n in sorted(names):
        s = p.signals[n]
        h.update(f"{n}|{s.ty}|{s.owner}|{s.init}\n".encode())
    return h.hexdigest()[:24]


def prove_property(m: Model, prop: dict, kmax=4) -> dict:
    p, e = m.p, prop["e"]
    cone = property_cone(m, prop)
    has_pre = any(pre for _, pre in e.vars())
    out = {"id": prop["id"], "spec": prop["spec"], "key": property_key(m, prop), "contracts": len(cone), "solvers": {}}

    def step(i):
        return lambda n, pre: n if p.is_constant(n) else f"{n}#{i - 1 if pre else i}"

    def unroll(k, first_free):
        envs = [Z3Env(rename=step(i)) for i in range(k + 1)]
        asserts = []
        for i in range(1, k + 1):
            asserts += [envs[i](_imp(c)) for c in cone]
        for c in cone:
            if c.party in m.first:
                asserts.append(envs[0](_imp(c)))
        if not first_free:
            for n, s in p.signals.items():
                if s.init is not None and any(n in _names(c.guard) | _names(c.then) for c in cone) or \
                        (s.init is not None and n in _names(e)):
                    v = E("const", (s.init,), s.ty)
                    asserts.append(envs[0](E("eq", (E("var", (n, False), s.ty), v), BOOL)))
        return envs, asserts

    def close(envs):
        return [d for v in envs for d in v.domain()]

    # Step 0 is what is stored before anything happens. A property about a reaction to inputs starts with the first step.
    lo = 1 if has_pre or m.reacts(e) else 0
    for k in range(1, kmax + 1):
        envs, a = unroll(k, False)
        bad = z3.Or(*[z3.Not(envs[i](e)) for i in range(lo, k + 1)])
        s = _solver(a + [bad] + close(envs))
        r = str(s.check())
        if r != "unsat":
            out["verdict"] = "violated" if r == "sat" else "unknown"
            if r == "sat":
                out["trace"] = _trace(p, envs, s.model(), e)
            return out
        base = s.to_smt2()
        envs, a = unroll(k, True)
        hyp = [envs[i](e) for i in range(lo, k)]
        goal = z3.Not(envs[k](e))
        s = _solver(a + hyp + [goal] + close(envs))
        r = str(s.check())
        if r == "unsat":
            out.update(verdict="proved", k=k)
            out["solvers"] = {"z3": "unsat"}
            rs = {second.check(base), second.check(s.to_smt2())}
            out["solvers"]["cvc5"] = "unsat" if rs == {"unsat"} else "/".join(sorted(rs))
            if "sat" in rs:
                out["verdict"] = "solver-disagreement"
            elif says_nothing(m, cone, e):
                out["verdict"] = "vacuous"
            elif prop["id"] in p.aims() and (same := repeats(m, cone, e)):
                out["repeats"] = same
            return out
        if r == "sat":
            out["induction_gap"] = _trace(p, envs, s.model(), e)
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
_M: Model | None = None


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


def verify(p: Project, jobs=None, fresh=False, only=None) -> dict:
    global _M
    _M = m = Model(p)
    ledger = p.root / "proof" / "ledger.json"
    old, known = {}, {}
    if ledger.exists():
        prev = json.loads(ledger.read_text(encoding="utf-8"))
        m.recorded = {c["key"]: c["assumes"] for c in prev.get("components", []) if c.get("assumes")}
        if prev.get("engine") == ENGINE and not fresh:
            old = {c["key"]: c for c in prev.get("components", []) if c["verdict"] in ("proved", "conditional")}
            known = {c["id"]: c for c in prev.get("properties", []) if c["verdict"] == "proved" and c.get("key")}
    comps: list = [None] * len(m.components)
    todo = []
    for i, k in enumerate(m.components):
        hit = old.get(m.key(k))
        if hit and (hit["verdict"] == "proved" or hit["full_key"] == m.key(k, True)):
            comps[i] = {**hit, "cached": True}
        else:
            todo.append(("c", i))
    n_reused = len(comps) - len(todo)
    mays = [c for c in p.clauses if c.kind == "may"]
    perms, props = [None] * len(mays), [None] * len(p.properties)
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
    smt = start.pop("smt")
    if start["verdict"] == "proved":
        start["cvc5"] = second.check(smt)
    return {"engine": ENGINE, "z3": z3.get_version_string(), "cvc5": _cvc5_version(), "components": comps, "start": start,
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
    clean = {**res, "components": [{k: v for k, v in c.items() if k not in ("cached", "seconds")}
                                   for c in sorted(res["components"], key=lambda c: c.get("name", ""))]}
    clean.pop("seconds"), clean.pop("reused")
    if (said := clean.pop("situations", {}).get("recorded")):
        clean["situations"] = said
    clean["start"] = {k: v for k, v in res["start"].items() if k != "seconds"}
    (d / "ledger.json").write_text(json.dumps(clean, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
