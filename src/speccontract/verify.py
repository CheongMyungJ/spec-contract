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
from .expr import BOOL, FALSE, TRUE, E, ExprError, Z3Env, conj, evaluate, neg, shift_pre, show
from .model import Clause, Issue, Project

ENGINE = f"specc-{__version__}/15"
TIMEOUT_MS = 30_000
MAX_CONFLICTS = 25


# -- second solver ----------------------------------------------------------
def _solver(asserts, timeout=TIMEOUT_MS):
    s = z3.Solver()
    s.set("timeout", timeout)
    s.add(*asserts)
    return s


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
            h.update(f"{n}|{s.ty}|{s.owner}|{s.cover}\n".encode())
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


class Witness:
    """Proves "for every input there is an output" without a quantifier.

    It collects witnesses: outputs written as terms over the inputs ("keep the previous value", "use the lower limit").
    When no input defeats all collected witnesses, the claim is proved, whatever the way they were found.
    When an input admits no output at all, it is a counterexample.
    """
    ROUNDS, SECONDS = 400, 40.0

    def __init__(self, env: Z3Env, k: Component, signals: dict, dom_out: list, zc: dict):
        self.env, self.outs = env, [(n, False) for n in k.outs]
        self.body = z3.And(*dom_out, *[z3.Implies(g, t) for g, t in zc.values()])
        self.cs = [env.consts[o][0] for o in self.outs]
        self.pool = {o: self._pool(o, k, signals) for o in self.outs}
        self._share(k)
        self.found: list = self._compose(k)     # shared by all queries about this component

    def _pool(self, o, k, signals):
        name, sig = o[0], signals[o[0]]
        ty, terms, mine = sig.ty, [], {x[0] for x in self.outs}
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
                    if a.op == "var" and tuple(a.args) == o and not any(not pre and n in mine for n, pre in b.vars()):
                        terms.insert(1, self.env(b))
            for a in e.args:
                if isinstance(a, E):
                    walk(a)
        for c in k.clauses:
            walk(c.guard)
            walk(c.then)
        return terms

    def _share(self, k):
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
        for c in k.clauses:
            walk(c.guard)
            walk(c.then)
        for _ in range(3):                                  # enough for chains such as a <= b <= c == d
            for x, y in pairs:
                for a, b in ((x, y), (y, x)):
                    have = {t.get_id() for t in self.pool[a]}
                    self.pool[a] += [t for t in self.pool[b] if t.get_id() not in have and t.sort() == self.pool[a][0].sort()]

    def _compose(self, k) -> list:
        """A first witness read off the clauses: "when g then o == t" suggests the term `If(g, t, ...)` for o.

        Many independent outputs would otherwise need one witness for each combination of their guards.
        It is only a suggestion. Like any witness it counts only after the solver has checked it.
        """
        exact, bound, fields = ({o: [] for o in self.outs} for _ in range(3))

        def field(e):
            """`x // 256 % 16` is a bit field of x: its place in x."""
            if e.op == "var":
                return tuple(e.args), 1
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
                    if a.op == "var" and tuple(a.args) in exact and tuple(a.args) not in b.vars():
                        (exact if e.op == "eq" else bound)[tuple(a.args)].append((g, b))
                    elif e.op == "eq" and a.op in ("div", "mod") and field(a)[0] in exact and field(a)[0] not in b.vars():
                        fields[field(a)[0]].append((g, b, field(a)[1]))
        for c in k.clauses:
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
        return [[term[o] for o in self.outs]]

    def _fails(self, w):
        return z3.Not(z3.substitute(self.body, *zip(self.cs, w)))

    def _slim(self, asserts, s):
        """The same proof with only the witnesses it needs, so that the second solver gets a small question."""
        if len(self.found) < 10:
            return s
        q, marks = _solver(asserts), [z3.Bool(f"__witness{i}") for i in range(len(self.found))]
        q.add(*[z3.Implies(b, self._fails(w)) for b, w in zip(marks, self.found)])
        if q.check(*marks) != z3.unsat:
            return s
        need = {str(b) for b in q.unsat_core()}
        q = _solver(list(asserts) + [self._fails(w) for b, w in zip(marks, self.found) if str(b) in need])
        return q if q.check() == z3.unsat else s

    def decide(self, asserts, ins, marks=()):
        """unsat: proved. sat: `solver.model()` holds an input without any output. unknown: gave up."""
        s, end = _solver(list(asserts) + [self._fails(w) for w in self.found], 3_000), time.time() + self.SECONDS
        for _ in range(self.ROUNDS):
            r = str(s.check(*marks))
            if r == "unsat" and not marks:
                return r, self._slim(asserts, s)
            if r != "sat" or time.time() > end:
                return ("unknown" if r == "sat" else r), s
            model = s.model()
            f = _solver([self.body] + [self.env.consts[x][0] == model.eval(self.env.consts[x][0], model_completion=True)
                                       for x in ins], 2_000)
            r = str(f.check())
            if r != "sat":
                return ("sat" if r == "unsat" else "unknown"), s
            pick = []
            for o, c in zip(self.outs, self.cs):
                for t in self.pool[o]:
                    f.push()
                    f.add(c == t)
                    if f.check() == z3.sat:
                        pick.append(t)
                        break
                    f.pop()
                else:
                    f.check()
                    v = f.model().eval(c, model_completion=True)
                    f.add(c == v)
                    pick.append(v)
            self.found.append(pick)
            s.add(self._fails(pick))
        return "unknown", s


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

    witness = Witness(env, k, p.signals, dom_out, zc)

    def decide(asserts, marks=()):
        """Is there an input, allowed by `asserts`, for which no output satisfies the clauses?"""
        r, s = witness.decide(asserts, [x for x in env.consts if x not in outs], marks)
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
        marks, given = {}, []
        for i, (cid, z) in enumerate(zextra):
            b = z3.Bool(f"__assume{i}")
            marks[str(b)] = cid
            given.append(z3.Implies(b, z))
        r2, s2 = decide(base + given, [z3.Bool(n) for n in marks])
        everything = [z for _, z in zextra]
        if r2 == "unsat":
            verdict = "conditional"
            res["full_key"] = m.key(k, True)
            used_extra = sorted(marks[str(b)] for b in s2.unsat_core())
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
                    first_smt = s0.to_smt2()
                else:
                    r, s, everything = r0, s0, now + first
            elif _solver(base + pick).check() != z3.sat:
                r = "unknown"
                res["error"] = "the assumptions of this proof contradict each other"
        elif r2 == "sat":
            r, s = decide(base + everything)
    if r == "unsat":
        res["solvers"]["z3"] = "unsat"
        smt = s.to_smt2()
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
def prove_property(m: Model, prop: dict, kmax=4) -> dict:
    p, e = m.p, prop["e"]
    pool = [c for c in p.clauses if c.kind != "may" and c.strength == "must"]
    cone = m.cone(_names(e), pool)
    has_pre = any(pre for _, pre in e.vars())
    out = {"id": prop["id"], "spec": prop["spec"], "contracts": len(cone), "solvers": {}}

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

    lo = 1 if has_pre else 0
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
            return out
        if r == "sat":
            out["induction_gap"] = _trace(p, envs, s.model(), e)
    out["verdict"] = "not-inductive"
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


def verify(p: Project, jobs=None, fresh=False, only=None) -> dict:
    global _M
    _M = m = Model(p)
    ledger = p.root / "proof" / "ledger.json"
    old = {}
    if ledger.exists() and not fresh:
        prev = json.loads(ledger.read_text(encoding="utf-8"))
        if prev.get("engine") == ENGINE:
            old = {c["key"]: c for c in prev.get("components", []) if c["verdict"] in ("proved", "conditional")}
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
    todo += [("m", i) for i in range(len(mays))] + [("p", i) for i in range(len(p.properties))]
    # Largest components first, so the last worker is not left with the longest job.
    todo.sort(key=lambda j: -len(m.components[j[1]].clauses) if j[0] == "c" else 0)
    perms, props = [None] * len(mays), [None] * len(p.properties)
    jobs = jobs or max(1, (os.cpu_count() or 2) - 1)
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
    return {"engine": ENGINE, "z3": z3.get_version_string(), "cvc5": _cvc5_version(), "components": comps,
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
    for c in res["permissions"]:
        if c["verdict"] != "proved":
            out.append(Issue("error", f"permission-{c['verdict']}", c.get("id", "?"),
                             "other obligations never allow this"))
    for c in res["properties"]:
        if c["verdict"] != "proved":
            out.append(Issue("error", f"property-{c['verdict']}", c.get("id", "?"),
                             json.dumps(c.get("trace") or c.get("induction_gap") or c.get("error", ""),
                                        ensure_ascii=False)[:600]))
        elif c["solvers"].get("cvc5") != "unsat":
            out.append(Issue("warn", "single-solver", c["id"], f"cvc5 answered {c['solvers'].get('cvc5')}"))
    return out


def save(p: Project, res: dict):
    d = p.root / "proof"
    d.mkdir(exist_ok=True)
    clean = {**res, "components": [{k: v for k, v in c.items() if k not in ("cached", "seconds")}
                                   for c in sorted(res["components"], key=lambda c: c.get("name", ""))]}
    clean.pop("seconds"), clean.pop("reused")
    (d / "ledger.json").write_text(json.dumps(clean, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
