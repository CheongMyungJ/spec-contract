"""Do the documents of a light request still say what the person answered?

A light request is settled by reading and asking. It has no proof, no blind review and no audit, so nobody would notice a
requirement that says something else than the answer. These checks compare numbers, names and records. They do not
understand a sentence: a wrong word without a number still passes.
"""
from __future__ import annotations

import re
from collections import defaultdict

from .ears import sentence
from .model import Issue, Project


def family(i: str) -> str:
    """The request that an answer belongs to."""
    return str(i).split("-A")[0]


def _wanted(text) -> str:
    """Without what was turned down: `12시간 전 말고 아침 8시`."""
    return re.sub(r"\d[\d,.]*\s*[가-힣A-Za-z%℃]{1,5}[^,.\d]{0,8}?(말고|아니라|아니고)", " ", str(text))


def _written(r) -> str:
    v = r.get("verify")
    return f"{r.get('title')} / {sentence(r.raw)} / {v.get('criteria') if isinstance(v, dict) else ''}"


def check(p: Project) -> list[Issue]:
    from .trace import sources, unheard
    marked, rows, out = p.light(), p.requests(), _names(p)
    if not marked:
        return out
    of, about = defaultdict(list), defaultdict(list)            # by request: its requirements, and what was decided about them
    for rid, r in p.reqs.items():
        for f in {family(s) for s in sources(r) if s in marked}:
            of[f].append(rid)
    loose, told = [], set()
    for d in p.decisions():
        ids = [i for i in d.get("affects") or [] if i in p.reqs]
        told |= set(ids)
        fams = {family(s) for i in ids for s in sources(p.reqs[i]) if s in marked}
        for f in fams:
            about[f].append(d)
        if not d.get("affects"):
            loose.append(str(d.get("choice")))
        if ids and all(p.lightly(p.reqs[i]) for i in ids):
            if lost := unheard(_wanted(d.get("choice")), " / ".join(_written(p.reqs[i]) for i in ids)):
                out.append(Issue("error", "decision-unwritten", str(d.get("id", "?")), f"{', '.join(lost)}: decided, but {', '.join(ids)} does not say so; correct one of them"))
    answered = {family(i) for i in rows if family(i) != i}
    for i in rows:
        f = family(i)
        if i not in marked:
            continue
        if i == f:
            for d in about[f]:
                if f not in answered and d.get("status") in ("승인", "맡김"):
                    out.append(Issue("error", "approval-unheard", str(d.get("id", "?")), f"recorded as `{d['status']}`, but no answer to {f} is on record; add it as `{f}-A1`, or leave the decision open"))
            continue
        text = " / ".join([_written(p.reqs[r]) for r in of[f]] + [str(d.get("choice")) for d in about[f]] + loose)
        if lost := unheard(_wanted((rows[i] or {}).get("text")), text):
            out.append(Issue("error", "answer-unwritten", i, f"{', '.join(lost)}: answered, but no requirement or decision of {f} says so; write it down, "
                             "or record a decision without `affects` that says why it needs no requirement"))
    for rid, r in p.reqs.items():
        if rid not in told and p.lightly(r) and family(sources(r)[0]) in answered:
            out.append(Issue("warn", "light-undecided", rid, "no decision lists this requirement in `affects`, so nobody can tell what the person saw and answered"))
    done = _refined(p)
    out += [Issue("error", "light-refined", f, f"marked `light`, but {done[f]} is on record: the mark would switch off checks that this request already had")
            for f in sorted(marked & set(done))]
    return out + _beside(p)


def _names(p: Project) -> list[Issue]:
    """A sentence that points to a requirement which does not exist."""
    heads = {i.rpartition("-")[0] for i in p.reqs} - {""}
    if not heads:
        return []
    rx = re.compile(r"(?<![A-Za-z0-9_-])((?:" + "|".join(map(re.escape, sorted(heads, key=len, reverse=True))) + r")-\d+)(?![A-Za-z0-9_-])")
    return [Issue("error", "ref-unknown", i, f"the sentence points to {x}, which does not exist")
            for i, r in p.reqs.items() for x in sorted(set(rx.findall(_written(r)))) if x not in p.reqs]


def _refined(p: Project) -> dict[str, str]:
    """Requests that were worked out in full."""
    out = {family(s): "its goal" for g in p.goals() for s in ([g["src"]] if isinstance(g.get("src"), str) else g.get("src") or [])}
    d = p.root / "audits"
    for f in sorted(d.glob("*.yaml")) if d.exists() else ():
        out |= {family(i): "its audit" for i in p._yaml(f) or {}}
    return out


def _beside(p: Project) -> list[Issue]:
    """Sentences about an output that existing contracts determine. Whether they agree is for a reader to say."""
    told, by = {x for d in p.decisions() for x in d.get("settles") or []}, defaultdict(set)
    for c in p.clauses:
        if c.req:
            for n, pre in getattr(c, "code", c.then).vars():
                if not pre and p.signals[n].owner == p.order[-1]:
                    by[n].add(c.req)
    out = []
    for rid, r in p.reqs.items():
        if rid in told or r.raw.get("contracts") or not p.lightly(r):
            continue
        for n in sorted(set(re.findall(r"`([^`]+)`", str(r.get("shall")))) & set(by)):
            ids = sorted(by[n])
            out.append(Issue("warn", "light-beside-proof", rid, f"says what `{n}` does, which contracts already determine ({', '.join(ids[:6])}{' ...' if len(ids) > 6 else ''}). "
                             "The solver did not compare them: read them together, then name this requirement in `settles` of the decision"))
    return out
