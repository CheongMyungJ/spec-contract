"""How far the check for contradictions reaches: which existing rules a request touches, and what the solver could not see.

The solver compares contracts only where they speak about the same outputs. A requirement that is only a sentence, or that
speaks about outputs of its own, passes whatever the existing rules say. That has to be said next to `PASS`.
"""
from __future__ import annotations

import difflib
import itertools
import json
import re
from collections import defaultdict

import z3

from .confirm import _src
from .expr import E, ExprError, Z3Env, show
from .model import Clause, Issue, Project
from .verify import Model, _fmt, _imp


# -- rules that matter in a situation -----------------------------------------
def _literals(e: E, out: dict):
    """Enumerated signals with the values that a formula compares them with."""
    if e.op == "eq":
        for x, y in (e.args, e.args[::-1]):
            if x.op == "var" and y.op == "const" and x.ty.kind == "enum":
                out.setdefault(x.args[0], set()).add(str(y.args[0]))
                return
    for a in e.args:
        if isinstance(a, E):
            _literals(a, out)


def situations(p: Project, text: str) -> list[str]:
    """An expression as it is. `SetFeatures` or `SetFeatures+AsyncEventCfg` name values: the signals that take them are looked up.
    A name that several signals take is answered for each of them."""
    words = [w.strip() for w in text.split("+")]
    if not all(re.fullmatch(r"[A-Za-z][\w.]*", w) for w in words) or any(w in p.signals or w in p.defs for w in words):
        return [text]
    has = defaultdict(list)
    for s in p.signals.values():
        if s.ty.kind == "enum" and s.owner != p.order[-1]:
            for v in s.ty.values:
                has[str(v)].append(s)
    out: list[list[str]] = []
    for w in words:
        if w not in has:
            near = [v for v in has if w.lower() in v.lower()][:5] or difflib.get_close_matches(w, has, 5, .5)
            raise ExprError(f"no input takes the value `{w}`" + (f"; did you mean {', '.join(near)}?" if near else ""))
        mine = [s for s in has[w] if s.action] or has[w]
        family = {s.name.split(".")[0] for x in words for s in has.get(x, []) if s.action}
        mine = [s for s in mine if s.name.split(".")[0] in family] or mine      # `SetFeatures+VWC`: the field of that command
        if len(mine) > 3:
            raise ExprError(f"`{w}` is a value of several signals, write one out: " + ", ".join(f"{s.name} == '{w}'" for s in mine[:6]))
        out.append([f"{s.name} == '{w}'" for s in mine])
    return [" and ".join(x) for x in itertools.product(*out)]


def when(p: Project, situation: str) -> dict:
    """The rules that can apply in a situation, those of them that refuse the command, and the rules that react to a refusal."""
    e = p.parser.parse_bool(situation)
    env, about = Z3Env(), {n for n, _ in e.vars()}
    s = z3.Solver()
    s.set("timeout", 2_000)
    todo = [(c, env(c.guard)) for c in p.clauses if c.kind in ("contract", "raise", "may")]
    s.add(env(e), *[env(_imp(c)) for c in p.clauses if c.kind == "axiom"])
    s.add(*env.domain())
    if s.check() == z3.unsat:
        raise ExprError("this situation can never occur")
    near = [c for c, _ in todo if {n for n, _ in c.guard.vars() | getattr(c, "code", c.then).vars()} & about]
    can = {id(c) for c, g in todo if c in near and s.check(g) != z3.unsat}
    refuse: dict[str, list[str]] = defaultdict(list)
    apply: list[str] = []
    codes: set[str] = set()
    for c in near:
        if id(c) not in can:
            continue
        lits: dict = {}
        _literals(getattr(c, "code", c.then), lits)
        if c.kind == "raise" and (code := next(iter(lits.get(p.arbiter, ())), None)) and code != p.success:
            codes.add(code)
            if c.req not in refuse[code]:
                refuse[code].append(c.req)
        elif c.req not in apply:
            apply.append(c.req)
    refused = {r for rs in refuse.values() for r in rs}
    react: dict[str, list[str]] = defaultdict(list)
    for c in p.clauses:
        lits = {}
        _literals(c.guard, lits)
        for code in codes & lits.get(p.arbiter, set()):
            if c.req and c.req not in refused and c.req not in react[code]:
                react[code].append(c.req)
    return {"refuse": dict(refuse), "apply": [r for r in apply if r not in refused], "react": {k: v for k, v in react.items() if v}}


def show_when(p: Project, found: dict, everything=True, told: set | None = None) -> str:
    """`told` holds the rules listed for an earlier situation: their titles are not printed twice."""
    out, told = [], set() if told is None else told

    def rows(ids):
        for i in ids:
            out.append(f"  {i} {p.reqs[i].get('title', '')}" if i not in told else f"  {i}")
            told.add(i)
    for code, ids in found["refuse"].items():
        out.append(f"can end with {code}:")
        rows(ids)
    for code, ids in found["react"].items():
        out.append(f"reacts to {code}:")
        rows(ids)
    if rest := [i for i in found["apply"] if i not in told]:
        if everything or not out:
            out.append("can apply:")
            rows(rest)
        else:
            out.append(f"{len(rest)} more rules can apply without refusing: `--all` lists them")
    return "\n".join(out) or "no existing rule speaks about these signals"


# -- what was not compared ----------------------------------------------------
def settled(p: Project) -> set[str]:
    return {x for d in p.decisions() for x in d.get("settles") or []}


def unchecked(p: Project, m: Model | None = None) -> dict[str, list[str]]:
    """Requirements from a request that cannot contradict any existing rule as far as the solver can see.

    sentence: there is no contract. apart: none of its outputs is an output of a rule from elsewhere. A decision that names
    the requirement in `settles` says that a person or the author compared it by hand.
    """
    order = [x["id"] for x in p.inventory().get("statements", []) if x.get("kw") == "request"]
    asked, told = set(order), settled(p)
    origin = lambda r: frozenset(x.split("-A")[0] for x in _src(p.reqs[r].raw) if x in asked)
    mine = [i for i, r in p.reqs.items() if asked & set(_src(r.raw))]
    first = frozenset(order[:1]) if len(mine) == len(p.reqs) else None       # nothing existed before the first request
    m = m or Model(p)
    users = defaultdict(set)
    for c in p.clauses:
        if c.req and c.kind != "may":
            for n in m.own(getattr(c, "code", c.then), c.party) | m.own(c.guard, c.party):
                users[n].add(c.req)
    out: dict = {"sentence": [], "apart": []}
    for i in mine:
        if i in told:
            continue
        cs = p.reqs[i].clauses
        if not cs:
            if not p.lightly(p.reqs[i]):                        # those are reported together, see `read_only`
                out["sentence"].append(i)
        elif origin(i) != first and not any(origin(r) != origin(i) for c in cs for n in m.own(getattr(c, "code", c.then), c.party) | m.own(c.guard, c.party) for r in users[n] if r != i):
            out["apart"].append(i)
    return out


def read_only(p: Project) -> list[str]:
    """Requirements of light requests without a contract: compared with the existing rules by reading, never by the solver."""
    return [i for i, r in p.reqs.items() if not r.raw.get("contracts") and p.lightly(r)]


# -- contradictions that went away --------------------------------------------
class Conflicts:
    """Remembers every reported contradiction, and what was changed until it was gone.

    Making a contract weaker removes a contradiction without solving it. The person who asked has to hear about that.
    """

    def __init__(self, p: Project):
        self.p, self.path = p, p.root / "proof" / "conflicts.json"
        self.rows: list[dict] = json.loads(self.path.read_text(encoding="utf-8")) if self.path.exists() else []
        self.now = {c.id: c for c in p.clauses if c.req}

    @staticmethod
    def _text(c: Clause) -> list[str]:
        return [show(c.guard), show(getattr(c, "code", c.then))]

    def update(self, res: dict):
        """Adds what this run reported. Clauses of one requirement only are left out: they are a slip of its author."""
        known = {tuple(r["clauses"]) for r in self.rows}
        for k in res["components"]:
            for x in k.get("conflicts", []):
                ids = [i for i in x["clauses"] if i in self.now]
                if tuple(ids) in known or len({self.now[i].req for i in ids}) < 2:
                    continue
                known.add(tuple(ids))
                self.rows.append({"id": f"CF-{len(self.rows) + 1}", "clauses": ids, "when": _fmt(x["witness"]),
                                  "said": {i: self._text(self.now[i]) for i in ids}})
        self.open = {tuple(i for i in x["clauses"] if i in self.now) for k in res["components"] for x in k.get("conflicts", [])}

    def save(self):
        if self.rows or self.path.exists():
            self.path.parent.mkdir(exist_ok=True)
            self.path.write_text(json.dumps(self.rows, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")

    def _weaker(self, i: str, said: list[str]) -> bool:
        """Did this contract demand something in the past that it does not demand any more?"""
        c = self.now.get(i)
        if c is None:
            return True
        if self._text(c) == said:
            return False
        try:
            was, env = [self.p.parser.parse_bool(x) for x in said], Z3Env()
            old, new = z3.Implies(env(was[0]), env(was[1])), z3.Implies(env(c.guard), env(getattr(c, "code", c.then)))
        except ExprError:
            return True
        s = z3.Solver()
        s.set("timeout", 5_000)
        s.add(new, z3.Not(old), *env.domain())
        return s.check() != z3.unsat

    def weakened(self) -> list[dict]:
        """Contradictions that are gone because a contract demands less, and that no decision explains."""
        told = settled(self.p)
        out = []
        for r in self.rows:
            if r["id"] in told or tuple(r["clauses"]) in getattr(self, "open", ()):
                continue
            if less := [i for i in r["clauses"] if self._weaker(i, r["said"][i])]:
                out.append({**r, "weaker": less, "now": {i: self._text(self.now[i]) if i in self.now else None for i in less}})
        return out


def of(p: Project, res: dict) -> tuple[dict, list]:
    r = res.get("reach") or {"unchecked": unchecked(p), "weakened": Conflicts(p).weakened()}
    return r["unchecked"], r["weakened"]


def issues(weakened: list[dict]) -> list[Issue]:
    return [Issue("warn", "conflict-weakened", r["id"], f"{' + '.join(r['clauses'])} contradicted each other when {r['when']}; that is gone because {', '.join(r['weaker'])} "
                  "demands less now. Tell the person, and name it in `settles` of the decision") for r in weakened]


def summary(gaps: dict, weakened: list[dict]) -> list[str]:
    """Lines to print next to the verdict."""
    out = []
    if gaps["sentence"]:
        out.append(f"not compared with existing rules, only a sentence: {', '.join(gaps['sentence'])}")
    if gaps["apart"]:
        out.append(f"not compared with existing rules, shares no output with them: {', '.join(gaps['apart'])}")
    if weakened:
        out.append(f"contradictions that went away because a contract demands less: {', '.join(r['id'] for r in weakened)}")
    return out
