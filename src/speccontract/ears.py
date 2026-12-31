"""EARS sentence assembly and wording checks (Korean and English)."""
from __future__ import annotations

import re

from .model import CLAUSES, METHODS, PRIORITIES, TYPES, Issue

LABEL = {"where": "Where", "while": "While", "when": "When", "if": "If"}

# Endings each EARS clause must have so the keyword and the Korean sentence agree.
ENDING = {
    "where": r"(경우|포함하면|지원하면|구성이면)$",
    "while": r"(동안|상태에서|한)$",
    "when": r"(때|하면|되면|으면|오면|나면|이면|지면|리면|치면|키면|기면|쓰면|내면|면)$",
    "if": r"(면|경우)$",
}
MODAL = {
    "must": r"(해야 한다|하여야 한다|않아야 한다|어야 한다|아야 한다|여야 한다|워야 한다|져야 한다|려야 한다|둬야 한다|야 한다)$",
    "should": r"(것이 권고된다|것을 권고한다|않는 것이 권고된다)$",
    "may": r"(수 있다|수 있어야 한다|않을 수 있다)$",
}
EN_MODAL = {"must": r"\bshall\b", "should": r"\bshould\b", "may": r"\bmay\b"}

VAGUE = ["적절한", "적절히", "적절하게", "충분한", "충분히", "빠르게", "신속히", "신속하게", "가능한 한", "최대한",
         "필요시", "필요에 따라", "필요하면", "사용하기 쉬운", "사용자 친화", "최적의", "효율적", "일반적으로", "대체로",
         "정상적으로", "올바르게", "제대로", "원활", "유연", "및/또는", "기타", "약간", "거의", "즉시", "등을", "등의", "등이",
         "as appropriate", "if necessary", "as soon as possible", "user-friendly", "adequate", "sufficient",
         "and/or", "etc.", "fast", "easy", "efficiently", "normally", "properly", "timely"]
PLACEHOLDER = re.compile(r"\b(TBD|TBC|TODO|FIXME|XXX)\b|\?\?")
PRONOUN = re.compile(r"(^|\s)(이것|그것|이를|그를|이는|그는|이들|전자|후자)(\s|은|는|이|가|을|를|$)")
TICK = re.compile(r"`([^`]+)`")


def pattern(raw: dict) -> str:
    have = [c for c in CLAUSES if raw.get(c)]
    if not have:
        return "ubiquitous"
    if len(have) > 1:
        return "complex"
    return {"where": "optional", "while": "state", "when": "event", "if": "unwanted"}[have[0]]


def sentence(raw: dict) -> str:
    parts = [f"**{LABEL[c]}** {str(raw[c]).strip()}," for c in CLAUSES if raw.get(c)]
    actor = str(raw.get("actor", "")).strip()
    if re.search(r"[a-zA-Z]$", actor):
        subj = f"the {actor}"
        return " ".join(parts + [subj, str(raw.get("shall", "")).strip()])
    return " ".join(parts + [actor + josa(actor), str(raw.get("shall", "")).strip()])


def josa(word: str) -> str:
    m = re.search(r"[가-힣]", word[::-1])
    return "은" if m and (ord(m[0]) - 0xAC00) % 28 else "는"


def _exprs(req):
    for c in req.get("contracts", []):
        yield from (str(c[k]) for k in ("when", "then", "raises", "may") if k in c)


def lint(project) -> list[Issue]:
    out: list[Issue] = []
    known = set(project.signals) | set(project.defs) | set(project.glossary) | set(project.types)
    known |= {v for t in project.types.values() for v in t["values"]}
    for s in project.signals.values():
        known |= set(s.ty.values)
    id_re = re.compile(project.cfg.get("id_pattern", r"[A-Z0-9]+(-[A-Z0-9]+)+"))
    titles: dict[str, str] = {}

    for rid, r in project.reqs.items():
        def add(code, msg, level="error"):
            out.append(Issue(level, code, rid, msg))
        raw = r.raw
        if not id_re.fullmatch(rid):
            add("req-id", "id does not match the project pattern")
        for k in ("title", "actor", "shall", "why", "type", "priority", "verify"):
            if not raw.get(k):
                add("swe1-attribute", f"missing `{k}`")
        if raw.get("type") and raw["type"] not in TYPES:
            add("swe1-attribute", f"type `{raw['type']}` is not one of {sorted(TYPES)}")
        prio = raw.get("priority")
        if prio and prio not in PRIORITIES:
            add("swe1-attribute", f"priority `{prio}` is not one of {sorted(PRIORITIES)}")
            prio = None
        v = raw.get("verify") or {}
        if isinstance(v, dict) and v:
            if v.get("method") not in METHODS:
                add("swe1-attribute", f"verify.method must be one of {sorted(METHODS)}")
            if not v.get("criteria"):
                add("swe1-attribute", "verify.criteria is missing")
        if raw.get("actor") and raw["actor"] not in project.actors:
            add("actor-unknown", f"actor `{raw['actor']}` is not declared in project.yaml")
        t = raw.get("title")
        if t:
            if t in titles:
                add("title-dup", f"same title as {titles[t]}")
            titles[t] = rid

        shall = str(raw.get("shall", "")).strip().rstrip(".")
        ko = bool(re.search(r"[가-힣]", shall))
        if shall and prio:
            rx = MODAL[prio] if ko else EN_MODAL[prio]
            if not re.search(rx, shall):
                add("ears-modal", f"the response does not use the modal verb of a `{prio}` requirement")
        n = len(re.findall(r"야 한다", shall)) if ko else len(re.findall(r"\bshall\b", shall))
        if n > 1:
            add("ears-atomic", f"{n} obligations in one requirement; split it")
        for c in CLAUSES:
            text = str(raw.get(c) or "").strip().rstrip(",")
            if text and ko and not re.search(ENDING[c], text):
                add("ears-clause", f"`{c}` clause does not end like an EARS {c} clause: …{text[-12:]}")
        body = " ".join(str(raw.get(k) or "") for k in (*CLAUSES, "shall"))
        plain = TICK.sub(" ", body)
        for w in VAGUE:
            hit = re.search(rf"\b{re.escape(w)}\b", plain, re.I) if w.isascii() else (w in plain)
            if hit:
                add("vague", f"not measurable: “{w}”")
        if PLACEHOLDER.search(body):
            add("placeholder", "contains a placeholder")
        if PRONOUN.search(plain):
            add("pronoun", f"ambiguous pronoun “{PRONOUN.search(plain)[2]}”")
        for name in TICK.findall(body):
            if name not in known:
                add("term-unknown", f"`{name}` is neither a signal nor a glossary term")

        cs = raw.get("contracts") or []
        if not cs and not raw.get("noncontract") and not project.lightly(r):
            add("contract-missing", "needs contracts, or `noncontract` with the reason it is verified otherwise")
        if cs and prio and any(isinstance(c, dict) and ("may" in c) != (prio == "may") for c in cs):
            add("contract-modal", "a permission needs `may` contracts, and an obligation must not have them")
        if cs and raw.get("noncontract"):
            add("contract-both", "has both contracts and `noncontract`")
        if cs:
            guarded = any(str(c.get("when", True)).strip().lower() != "true" for c in cs)
            conditional = any(raw.get(c) for c in CLAUSES)
            implied = any("implies(" in str(c.get("then", "")) or " if " in str(c.get("then", "")) for c in cs)
            if conditional and not guarded and not implied:
                add("text-contract", "the sentence has a condition but the contract has none")
            if guarded and not conditional:
                add("text-contract", "the contract has a condition the sentence does not mention")
        for d in _as_list(raw.get("needs")):
            if d not in project.reqs:
                add("needs-unknown", f"depends on unknown requirement {d}")
    return out


def _as_list(v):
    return [] if v is None else [v] if isinstance(v, str) else list(v)
