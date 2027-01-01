"""Loads a spec project: dictionary, specs, source inventory, exclusions."""
from __future__ import annotations

import hashlib
import json
import re
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Optional

import yaml

from .expr import BOOL, FALSE, TRUE, E, ExprError, Parser, Ty, cases, conj, conjuncts, disj, neg
from .words import Issue



class Loader(getattr(yaml, "CSafeLoader", yaml.SafeLoader)):      # type: ignore[misc]  # the quick one is not always there
    """Keeps the keys that a mapping holds twice: YAML would silently drop the first one."""

    def __init__(self, stream):
        super().__init__(stream)
        self.repeated: list[tuple[str, int]] = []

    def construct_mapping(self, node, deep=False):
        seen = set()
        for k, _ in node.value if isinstance(node, yaml.MappingNode) else ():
            if isinstance(k, yaml.ScalarNode) and k.value != "<<":
                if k.value in seen:
                    self.repeated.append((k.value, k.start_mark.line + 1))
                seen.add(k.value)
        return super().construct_mapping(node, deep)

CLAUSES = ("where", "while", "when", "if")
TYPES = {"functional", "interface", "data", "performance", "constraint", "safety", "security", "reliability"}
PRIORITIES = {"must", "should", "may"}
METHODS = {"test", "analysis", "inspection", "demonstration"}
STATUSES = {"draft", "active", "superseded"}


@dataclass
class Signal:
    name: str
    ty: Ty
    owner: str
    desc: str
    cover: str = ""                 # total | hold | default | free
    default: Optional[E] = None
    why: str = ""
    ref: str = ""
    init: Any = None
    distinct_from: tuple = ()
    action: bool = False            # chosen freely by its owner: obligations are proved for every legal choice


@dataclass(eq=False)
class Clause:
    """One conjunct of one contract: in every step, guard => then."""
    id: str
    req: str
    party: str
    guard: E
    then: E
    kind: str                       # contract | raise | frame | may | axiom
    strength: str = "must"
    counts: bool = True             # counts towards completeness of the outputs it constrains


@dataclass
class Requirement:
    id: str
    spec: str
    raw: dict
    clauses: list = field(default_factory=list)

    def get(self, k, default=None):
        v = self.raw.get(k, default)
        return default if v is None else v

    @property
    def text(self) -> str:
        from .ears import sentence
        return sentence(self.raw)

    @property
    def digest(self) -> str:
        """Wording plus contracts. `Project.digest` adds the meaning of the names in them."""
        keep = {k: self.raw.get(k) for k in (*CLAUSES, "actor", "shall", "contracts", "noncontract", "priority")}
        return hashlib.sha256(json.dumps(keep, sort_keys=True, ensure_ascii=False).encode()).hexdigest()[:16]


@dataclass
class Spec:
    id: str
    title: str
    status: str
    path: Path
    raw: dict
    reqs: list = field(default_factory=list)


FIELDS = {k: set(v.split()) for k, v in {
    "signal": "t owner desc ref cover why unit init distinct_from action", "def": "expr desc ref", "axiom": "id expr desc ref",
    "type": "values desc ref", "spec": "spec title status purpose requirements properties supersedes",
    "requirement": "id title type priority src derived where while when if actor shall why verify contracts noncontract needs status rationale",
    "contract": "when then raises may on invariant", "verify": "method criteria", "property": "id text expr why",
    "decision": "id topic question choice status affects settles by date level why note", "source": "section page note", "exclusion": "reason of note",
    "request": "text date by light", "goal": "id text src proved_by noproof status by date note",
    "situation": "text given expect open status by date note"}.items()}


def _tuple(v) -> tuple:
    return () if v is None else (v,) if isinstance(v, str) else tuple(v)


class Project:
    def __init__(self, root):
        self.root = Path(root)
        self.issues: list[Issue] = []
        self._read: dict[str, Any] = {}
        self.cfg = self._yaml(self.root / "project.yaml") or {}
        self.order: list[str] = list(self.cfg.get("order", ["config", "input", "output"]))
        self.constants = set(self.cfg.get("constant_owners", self.order[:1]))
        self.actors = {k: list(_tuple(v)) for k, v in (self.cfg.get("actors") or {}).items()}
        self.units = set(self.cfg.get("units") or [])
        self.arbiter = self.cfg.get("arbiter")
        self.success = self.cfg.get("arbiter_success")          # the code that reports "no error"
        self.types: dict[str, dict] = {}
        self.signals: dict[str, Signal] = {}
        self.defs: dict[str, dict] = {}
        self.glossary: dict[str, str] = {}
        self.axioms: list[dict] = []
        self.specs: list[Spec] = []
        self.reqs: dict[str, Requirement] = {}
        self.clauses: list[Clause] = []
        self.properties: list[dict] = []
        self._load_dictionary()
        self.parser = Parser(self._lookup, self.is_constant, self.units)
        self._check_dictionary()
        self._load_specs()
        self.check_decisions()
        for g in self.goals():
            self.fields("goal", g.get("id", "?"), g)
        for kind, rel in (("source", "sources/extra"), ("exclusion", "sources/exclusions"), ("situation", "situations")):
            for i, x in self._merged(rel).items():
                self.fields(kind, i, x)
                if kind == "situation" and not re.fullmatch(r".+-S\d+", str(i)):
                    self.err("situation-id", i, "must be <spec id>-S<number>")
        self._axioms()
        self._raise_groups()
        self._frames()

    # -- helpers ----------------------------------------------------------
    def err(self, code, where, msg, level="error"):
        self.issues.append(Issue(level, code, str(where), msg))

    def fields(self, kind: str, where, d):
        """A field nobody reads is a typing mistake, most often text cut at a comma of a `{...}` line that lacks quotes."""
        for k in d if isinstance(d, dict) else ():
            if k not in FIELDS[kind]:
                self.err("field-unknown", where, f"unknown {kind} field `{str(k)[:60]}`; quote the text before it if a comma cut it")

    def uses(self, rid: str) -> tuple[list[str], list[str]]:
        """Definitions (also the nested ones) and signals that the contracts of a requirement, or a property, rely on."""
        used, names = set(), set()
        if rid in self.reqs:
            r = self.reqs[rid]
            todo = [str(c.get(k, "")) for c in r.raw.get("contracts") or [] for k in ("when", "then", "raises", "may")]
            for c in r.clauses:
                names |= {n for n, _ in c.guard.vars() | getattr(c, "code", c.then).vars()}
        else:
            q = self.property(rid)
            todo, names = [str(q["expr"])], {n for n, _ in q["e"].vars()}
        while todo:
            for n in set(re.findall(r"[A-Za-z_][\w.]*", todo.pop())):
                if n in self.defs and n not in used:
                    used.add(n)
                    todo.append(str(self.defs[n]["expr"]))
        return [n for n in self.defs if n in used], sorted(names)

    def property(self, i: str) -> dict:
        return next(q for q in self.properties if q["id"] == i)

    def aims(self) -> dict[str, list[dict]]:
        """The properties that stand for a goal, with these goals. A property that says something else would prove nothing."""
        known = {q["id"] for q in self.properties}
        out: dict[str, list[dict]] = {}
        for g in self.goals():
            for q in _tuple(g.get("proved_by")):
                if q in known:
                    out.setdefault(q, []).append(g)
        return out

    def meanings(self, names) -> dict[str, dict]:
        """What the values of the named types of these signals stand for."""
        used = {self.signals[n].ty.name for n in names if self.signals[n].ty.kind == "enum" and self.signals[n].ty.name}
        return {t: dict(self.types[t]["values"]) for t in sorted(used)}

    def digest(self, rid: str) -> str:
        """Identity of what a reviewer signs off: the requirement, or the property of a goal, and the meaning of every name in it."""
        defs, names = self.uses(rid)
        if rid in self.reqs:
            says = [self.reqs[rid].digest, self.reqs[rid].get("derived")]
        else:
            q = self.property(rid)
            says = [str(q["expr"]), [q.get("text"), *[g.get("text") for g in self.aims().get(rid, [])]]]
        keep = [*says, [(n, str(self.defs[n]["expr"])) for n in defs],
                [(n, self.signals[n].ty.show(), self.signals[n].owner, self.signals[n].desc) for n in names]]
        if values := {t: vs for t, vs in self.meanings(names).items() if any(vs.values())}:
            keep.append(values)
        return hashlib.sha256(json.dumps(keep, ensure_ascii=False).encode()).hexdigest()[:16]

    def _yaml(self, path: Path):
        try:
            loader = Loader(path.read_text(encoding="utf-8"))
            try:
                data = loader.get_single_data()
            finally:
                loader.dispose()
            for k, line in loader.repeated:
                self.err("yaml-repeated", f"{path.name}:{line}", f"`{k}` is written twice in the same entry, and only the last one counts")
            return data
        except FileNotFoundError:
            self.err("file-missing", path.name, "file not found")
        except yaml.YAMLError as x:
            self.err("yaml", path.name, str(x).replace("\n", " "))
        return None

    def is_constant(self, name: str) -> bool:
        s = self.signals.get(name)
        return s is not None and s.owner in self.constants

    def _lookup(self, name: str):
        if name in self.signals:
            return "signal", self.signals[name].ty
        if name in self.defs:
            return "def", self.defs[name]["expr"]
        return None

    # -- dictionary -------------------------------------------------------
    def _type(self, name, t, unit) -> Ty:
        if t == "bool":
            return BOOL
        if isinstance(t, list):
            return Ty("enum", values=tuple(map(str, t)))
        if t in self.types:
            return Ty("enum", values=tuple(self.types[t]["values"]), name=t)
        m = re.fullmatch(r"\s*(-?\w+)\s*\.\.\s*(-?\w+)\s*", str(t))
        if m:
            lo, hi = int(m[1], 0), int(m[2], 0)
            if lo <= hi:
                if unit and unit not in self.units:
                    self.err("unit-unknown", name, f"unit `{unit}` is not declared in project.yaml")
                return Ty("int", lo, hi, unit=unit)
        self.err("signal-type", name, f"unknown type `{t}`")
        return BOOL

    def _load_dictionary(self):
        files = sorted((self.root / "dictionary").glob("*.yaml"))
        docs = [(f, self._yaml(f) or {}) for f in files]
        for f, d in docs:
            for n, t in (d.get("types") or {}).items():
                if n in self.types:
                    self.err("type-dup", n, f"declared again in {f.name}")
                vals = t.get("values") or {}
                self.fields("type", n, t)
                self.types[n] = {**t, "values": vals if isinstance(vals, dict) else {str(v): "" for v in vals}}
            for n, x in (d.get("defs") or {}).items():
                if n in self.defs:
                    self.err("def-dup", n, f"declared again in {f.name}")
                self.defs[n] = x if isinstance(x, dict) else {"expr": x, "desc": ""}
                self.fields("def", n, x)
            for x in d.get("axioms") or []:
                self.fields("axiom", x.get("id", "?"), x)
                if any(y["id"] == x.get("id") for y in self.axioms):
                    self.err("axiom-dup", x["id"], f"declared again in {f.name}")
                else:
                    self.axioms.append(x)
            for n, x in (d.get("glossary") or {}).items():
                if n in self.glossary and self.glossary[n] != x:
                    self.err("glossary-dup", n, f"two different definitions ({f.name})")
                self.glossary[n] = x
        for f, d in docs:
            for n, s in (d.get("signals") or {}).items():
                if n in self.signals or n in self.defs:
                    self.err("signal-dup", n, f"declared again in {f.name}")
                    continue
                self.fields("signal", n, s)
                self.signals[n] = Signal(
                    n, self._type(n, s.get("t", "bool"), s.get("unit")), s.get("owner", ""), s.get("desc", ""),
                    s.get("cover", ""), None, s.get("why", ""), s.get("ref", ""), s.get("init"),
                    _tuple(s.get("distinct_from")), bool(s.get("action")))

    def _init(self, s: Signal):
        """The first step starts from `init`. A value that the signal cannot have makes every proof about that step worthless."""
        v, ty = s.init, s.ty
        if ty.kind == "enum" and v not in ty.values and str(v) in ty.values:
            s.init = str(v)
        elif not (isinstance(v, bool) if ty.kind == "bool" else v in ty.values if ty.kind == "enum" else type(v) is int and ty.lo <= v <= ty.hi):
            self.err("signal-init", s.name, f"`init: {v}` is not a value of {'true / false' if ty.kind == 'bool' else ty.show()}")
            s.init = None

    def _check_dictionary(self):
        for n, s in self.signals.items():
            if s.init is not None:
                self._init(s)
            if s.owner not in self.order:
                self.err("signal-owner", n, f"owner `{s.owner}` is not one of {self.order}")
            if s.action and s.owner == self.order[-1]:
                self.err("signal-action", n, "an output of the developed party cannot be a free action")
            if not s.desc:
                self.err("signal-desc", n, "no description")
            if s.owner == self.order[-1]:
                m = re.fullmatch(r"default\s*=\s*(.+)", str(s.cover))
                if m:
                    try:
                        lit = m[1] if s.ty.kind != "enum" else repr(m[1].strip("'\""))
                        s.default = self.parser.parse(f"{n} == {lit}")
                        s.cover = "default"
                    except ExprError as x:
                        self.err("signal-default", n, str(x))
                elif s.cover not in ("total", "hold", "free"):
                    self.err("signal-cover", n, "an output needs `cover`: total | hold | default=<value> | free")
                if s.cover == "free" and not s.why:
                    self.err("signal-cover", n, "`cover: free` needs `why`")
        for n, d in self.defs.items():
            try:
                self.parser.parse(n)
            except ExprError as x:
                self.err("def-expr", n, str(x))
            if not d.get("desc"):
                self.err("def-desc", n, "no description")

    # -- specs ------------------------------------------------------------
    def _load_specs(self):
        for f in sorted((self.root / "specs").glob("**/*.yaml")):
            d = self._yaml(f)
            if not d:
                continue
            self.fields("spec", f.name, d)
            sp = Spec(d.get("spec", f.stem), d.get("title", ""), d.get("status", "draft"), f, d)
            if any(o.id == sp.id for o in self.specs):
                self.err("spec-dup", sp.id, f"declared again in {f.name}")
            if sp.status not in STATUSES:
                self.err("spec-status", sp.id, f"status `{sp.status}` is not one of {sorted(STATUSES)}")
            self.specs.append(sp)
        gone = {t for s in self.specs if s.status == "active" for t in _tuple(s.raw.get("supersedes"))}
        for s in self.specs:
            if s.id in gone and s.status == "active":
                self.err("spec-superseded", s.id, "superseded by an active spec but still marked active")
        for g in gone - {s.id for s in self.specs}:
            self.err("spec-supersedes", g, "superseded spec does not exist")
        for sp in self.specs:
            for raw in sp.raw.get("requirements") or []:
                r = Requirement(str(raw.get("id", "?")), sp.id, raw)
                if r.id in self.reqs:
                    self.err("req-dup", r.id, "requirement id used twice")
                self.fields("requirement", r.id, raw)
                self.fields("verify", r.id, raw.get("verify"))
                for i, c in enumerate(raw.get("contracts") or [], 1):
                    self.fields("contract", f"{r.id}/C{i}", c)
                sp.reqs.append(r)
                if sp.status == "superseded":
                    continue
                self.reqs[r.id] = r
                self._contracts(r)
            if sp.status != "superseded":
                for p in sp.raw.get("properties") or []:
                    self.fields("property", p.get("id", sp.id), p)
                    try:
                        self.properties.append({**p, "spec": sp.id, "e": self.parser.parse_bool(p["expr"])})
                    except (ExprError, KeyError) as x:
                        self.err("property", p.get("id", sp.id), str(x))

    def party_of(self, e: E) -> Optional[str]:
        now = {self.signals[n].owner for n, pre in e.vars() if not pre}
        return max(now, key=self.order.index) if now else None

    def _contracts(self, r: Requirement):
        owners = self.actors.get(r.get("actor", ""), [])
        for i, c in enumerate(r.get("contracts", []), 1):
            cid = f"{r.id}/C{i}"
            try:
                guard = self.parser.parse_bool(c.get("when", True))
                forms = [k for k in ("then", "raises", "may") if k in c]
                if len(forms) != 1:
                    raise ExprError("a contract needs exactly one of then / raises / may")
                kind = {"then": "contract", "raises": "raise", "may": "may"}[forms[0]]
                if kind == "raise":
                    sig = c.get("on", self.arbiter)
                    if sig not in self.signals:
                        raise ExprError("`raises` needs `on` or a project-wide `arbiter` status signal")
                    parts = [self.parser.parse_bool(f"{sig} == {c['raises']!r}")]
                else:
                    e = self.parser.parse_bool(c[forms[0]])
                    parts = conjuncts(e) if kind == "contract" else [e]
            except ExprError as x:
                self.err("contract-expr", cid, str(x))
                continue
            for j, then in enumerate(parts, 1):
                party = self.party_of(then)
                if party is None or (owners and party not in owners):
                    # "May do G only when T": the obligation restricts the actor's own action in the condition.
                    mine = {self.signals[n].owner for n, pre in guard.vars() if not pre} & set(owners)
                    party = max(mine, key=self.order.index) if mine else party
                sid = cid if len(parts) == 1 else f"{cid}.{j}"
                if party is None:
                    self.err("contract-no-output", sid, "the obligation does not constrain any current value")
                    continue
                if party in self.constants and (past := sorted(n for n, pre in guard.vars() | then.vars() if pre and not self.is_constant(n))):
                    self.err("contract-no-output", sid, f"the obligation constrains no current value: a fixed setting cannot react to what happened before ({', '.join(past)})")
                    continue
                if owners and party not in owners:
                    self.err("contract-owner", sid,
                             f"obliges `{party}` signals, but the actor `{r.get('actor')}` controls {owners}")
                late = sorted(n for n, pre in guard.vars() | then.vars()
                              if not pre and self.order.index(self.signals[n].owner) > self.order.index(party))
                if late:
                    self.err("contract-causality", sid,
                             f"`{party}` cannot react in the same step to later signals {late}; use pre()")
                r.clauses.append(Clause(sid, r.id, party, guard, then, kind, r.get("priority", "must"),
                                        not c.get("invariant", False)))
        self.clauses += r.clauses

    def _axioms(self):
        """Definitions of the step structure. They may not speak about the developed party's current outputs."""
        for x in self.axioms:
            try:
                e = self.parser.parse_bool(x["expr"])
            except (ExprError, KeyError) as err:
                self.err("axiom-expr", x.get("id", "?"), str(err))
                continue
            party = self.party_of(e)
            if party is None or party == self.order[-1]:
                self.err("axiom-owner", x["id"], "an axiom may constrain only what the environment and earlier parties do")
            elif not x.get("desc"):
                self.err("axiom-desc", x["id"], "no description")
            else:
                parts = list(cases(e))
                for j, (guard, then) in enumerate(parts, 1):
                    self.clauses.append(Clause(x["id"] if len(parts) == 1 else f"{x['id']}.{j}", "",
                                               self.party_of(conj([guard, then])) or party, guard, then, "axiom", "must", False))

    def _raise_groups(self):
        """`raises` means: when several error conditions hold, any one of their codes may be reported.

        A permission `may: status == 'X'` adds X to the codes that may be reported while its condition holds.

        The success code is no error: it yields to every error that applies, and never excuses one.
        """
        groups: dict = {}
        for c in self.clauses:
            if c.kind == "raise":
                key = next(n for n, pre in c.then.vars() if not pre)
                groups.setdefault(key, []).append(c)
        for sig, cs in groups.items():
            ok = self.parser.parse_bool(f"{sig} == {self.success!r}") if sig == self.arbiter and self.success else None
            by_code: dict[E, list[E]] = {}
            for c in cs:
                by_code.setdefault(c.then, []).append(c.guard)
            for c in self.clauses:                          # a permitted code is an error that may be reported, too
                if c.kind == "may" and c.then.op == "eq" and (sig, False) in c.then.vars() and len(c.then.vars()) == 1:
                    by_code.setdefault(c.then, []).append(c.guard)
            errors = disj([conj([disj(gs), code]) for code, gs in by_code.items() if code != ok])
            for c in cs:
                c.code, c.then = c.then, disj([errors, ok]) if c.then == ok else errors

    def _frames(self):
        """Adds the declared behaviour of outputs in steps where no contract speaks about them."""
        writers: dict[str, list[E]] = {}
        for c in self.clauses:
            if c.counts and c.kind in ("contract", "raise"):
                for n, pre in c.then.vars():
                    if not pre and self.signals[n].owner == c.party:
                        writers.setdefault(n, []).append(c.guard)
        self.writers = writers
        for n, s in self.signals.items():
            if s.owner != self.order[-1] or s.cover not in ("hold", "default"):
                continue
            idle = neg(disj(dict.fromkeys(writers.get(n, []))))
            if idle == FALSE:
                continue
            v = E("var", (n, False), s.ty)
            then = s.default if s.cover == "default" else E("eq", (v, E("var", (n, True), s.ty)), BOOL)
            if then is not None:
                self.clauses.append(Clause(f"~{s.cover}:{n}", "", s.owner, idle, then, "frame"))

    # -- sources ----------------------------------------------------------
    def inventory(self) -> dict:
        """Source statements: extracted from a document (inventory.json) or typed by people (requests.yaml)."""
        if "inventory" in self._read:
            return self._read["inventory"]
        p = self.root / "sources" / "inventory.json"
        inv = json.loads(p.read_text(encoding="utf-8")) if p.exists() else {"statements": []}
        for i, x in self.requests().items():
            self.fields("request", i, x)
            inv["statements"].append({"id": i, "section": "request", "page": x.get("date", ""), "kw": "request",
                                      "lead": x.get("text", "")})
        # Sentences that fix behaviour without using a normative keyword.
        for i, x in self._merged("sources/extra").items():
            inv["statements"].append({"id": i, "section": str(x.get("section")), "page": x.get("page"), "kw": "description",
                                      "lead": x.get("note", "")})
        self._read["inventory"] = inv
        return inv

    def requests(self) -> dict:
        """What people wrote, as it is in the file: requests and the answers to our questions."""
        return self._merged("sources/requests")

    def light(self) -> set[str]:
        """Requests, with their answers, that were settled by reading and asking: no goal, audit or situations are demanded for them."""
        if "light" not in self._read:                       # asked once for every requirement
            rows = self.requests()
            self._read["light"] = {i for i in rows if (rows.get(str(i).split("-A")[0]) or {}).get("light") is True}
        return self._read["light"]

    def lightly(self, req: "Requirement") -> bool:
        """Does the requirement come from such requests only?"""
        src = _tuple(req.raw.get("src"))
        return bool(src) and set(src) <= self.light()

    def _merged(self, rel: str) -> dict:
        """One file (`rel.yaml`) or several (`rel/*.yaml`) with the same mapping format."""
        if rel in self._read:
            return self._read[rel]
        out = self._read[rel] = {}
        files = [self.root / f"{rel}.yaml"] + sorted((self.root / rel).glob("*.yaml"))
        for f in files:
            for k, x in ((self._yaml(f) or {}) if f.exists() else {}).items():
                if k in out:
                    self.err("entry-dup", k, f"declared again in {f.relative_to(self.root)}")
                out[k] = x
        return out

    def exclusions(self) -> dict:
        return self._merged("sources/exclusions")

    def check_decisions(self):
        seen = set()
        for d in self.decisions():
            i = d.get("id", "?")
            if i in seen:
                self.err("decision-dup", i, "declared twice")
            seen.add(i)
            self.fields("decision", i, d)
            for k in ("topic", "question", "choice", "status"):
                if not d.get(k):
                    self.err("decision-field", i, f"missing `{k}`")
            for r in d.get("affects") or []:
                if r not in self.reqs:
                    self.err("decision-ref", i, f"unknown requirement {r}")

    def decisions(self) -> list:
        return self._listed("decisions")

    def goals(self) -> list:
        """What the requests are meant to achieve or prevent, in the words a person agreed to."""
        return self._listed("goals")

    def situations(self) -> dict:
        """Concrete examples with the outcome a person was shown, or corrected."""
        return self._merged("situations")

    def _listed(self, name: str) -> list:
        """The list `name:` of `name.yaml` and of every file in the folder `name/`."""
        if f"list:{name}" not in self._read:
            files = [self.root / f"{name}.yaml"] + sorted((self.root / name).glob("*.yaml"))
            self._read[f"list:{name}"] = [x for f in files if f.exists() for x in (self._yaml(f) or {}).get(name) or []]
        return self._read[f"list:{name}"]
