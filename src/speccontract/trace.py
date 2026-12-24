"""Bidirectional traceability between source statements and requirements."""
from __future__ import annotations

import hashlib
import json
from collections import defaultdict

from .model import Issue, Project

# Why a normative-looking source statement may legitimately have no requirement.
REASONS = {
    "definition": "용어나 표기 규칙의 정의이며 동작 의무가 아님",
    "informative": "설명 또는 예시이며 의무를 추가하지 않음",
    "duplicate": "다른 문장이 같은 의무를 이미 규정함 (`of`에 해당 문장)",
    "heading": "추출 과정에서 섞인 제목, 표 머리글, 문장 조각",
    "out-of-scope": "프로젝트 범위 밖 (`note`에 근거)",
    "other-document": "의무의 내용이 다른 규격에 있음 (`note`에 규격 이름)",
}


def analyse(p: Project) -> tuple[dict, list[Issue]]:
    out: list[Issue] = []
    inv = {s["id"]: s for s in p.inventory().get("statements", [])}
    exc = p.exclusions()
    fwd = defaultdict(list)
    for rid, r in p.reqs.items():
        src = r.get("src", [])
        src = [src] if isinstance(src, str) else src
        if not src and not r.get("derived"):
            out.append(Issue("error", "trace-orphan", rid, "no `src`; if it was added on purpose, explain in `derived`"))
        for s in src:
            if s not in inv:
                out.append(Issue("error", "trace-unknown", rid, f"source `{s}` is not in the inventory"))
            fwd[s].append(rid)
    for s, x in exc.items():
        if s not in inv:
            out.append(Issue("error", "trace-unknown", s, "excluded statement is not in the inventory"))
        if x.get("reason") not in REASONS:
            out.append(Issue("error", "exclusion-reason", s, f"reason must be one of {sorted(REASONS)}"))
        if x.get("reason") == "duplicate":
            of = x.get("of")
            if of not in inv or (of not in fwd and exc.get(of, {}).get("reason") in (None, "duplicate")):
                out.append(Issue("error", "exclusion-duplicate", s, f"`of: {of}` is not a covered statement"))
        elif x.get("reason") in ("out-of-scope", "other-document") and not x.get("note"):
            out.append(Issue("error", "exclusion-note", s, "needs a `note`"))
        if s in fwd:
            out.append(Issue("error", "exclusion-conflict", s, f"excluded but also covered by {fwd[s]}"))
    missing = [s for s in inv if s not in fwd and s not in exc]
    for s in missing:
        x = inv[s]
        out.append(Issue("error", "trace-missing", s, f"§{x.get('section', '?')} p.{x.get('page', '?')} "
                         f"[{x.get('kw', '')}] “{x.get('lead', '')}…” has no requirement and no exclusion"))
    by_reason = defaultdict(int)
    for x in exc.values():
        by_reason[x.get("reason")] += 1
    return {"statements": len(inv), "covered": len([s for s in inv if s in fwd]), "excluded": len([s for s in exc if s in inv]),
            "missing": len(missing), "reasons": dict(by_reason), "forward": dict(fwd)}, out


def reviews(p: Project) -> tuple[dict, list[Issue]]:
    """Review records are bound to a digest of the wording, the contracts and the meaning of their names: edits invalidate them."""
    rec = {}
    d = p.root / "reviews"
    for f in sorted(d.glob("*.yaml")) if d.exists() else []:
        for rid, v in (p._yaml(f) or {}).items():
            rec[rid] = v
    out, ok, stale = [], 0, 0
    for rid in [*p.reqs, *p.aims()]:
        v = rec.get(rid)
        if not v:
            out.append(Issue("error", "review-missing", rid, "no back-translation review recorded"))
        elif v.get("digest") != p.digest(rid):
            stale += 1
            out.append(Issue("error", "review-stale", rid, "changed after it was reviewed"))
        elif v.get("verdict") != "match":
            out.append(Issue("error", "review-open", rid, f"review found: {v.get('note', '')}"))
        else:
            ok += rid in p.reqs
    return {"reviewed": ok, "stale": stale, "total": len(p.reqs)}, out


def audit_digest(p: Project, s: dict, exc: dict, fwd: dict) -> str:
    """Identity of what a source auditor signs off: the statement, its exclusion and every requirement citing it."""
    keep = [s.get("sha256") or s.get("lead"), exc.get(s["id"]), sorted((r, p.digest(r)) for r in fwd.get(s["id"], []))]
    return hashlib.sha256(json.dumps(keep, sort_keys=True, ensure_ascii=False, default=str).encode()).hexdigest()[:16]


def audits(p: Project, fwd: dict) -> tuple[dict, list[Issue]]:
    """A statement often holds several duties. An auditor lists them and names the requirements carrying each one."""
    rec: dict = {}
    d = p.root / "audits"
    for f in sorted(d.glob("*.yaml")) if d.exists() else []:
        rec.update(p._yaml(f) or {})
    exc, out, ok = p.exclusions(), [], 0
    inv = p.inventory().get("statements", [])
    for s in inv:
        sid, v = s["id"], rec.get(s["id"])
        cites = fwd.get(sid, [])
        if not cites and sid not in exc:
            continue                                        # already reported as trace-missing
        if not v:
            out.append(Issue("error", "audit-missing", sid, "nobody checked that every duty of this statement was carried over"))
            continue
        if v.get("digest") != audit_digest(p, s, exc, fwd):
            out.append(Issue("error", "audit-stale", sid, "the requirements citing it changed after the audit"))
            continue
        duties, before = v.get("duties") or [], len(out)
        if v.get("verdict") != "complete":
            out.append(Issue("error", "audit-open", sid, f"audit found: {v.get('note', '')}"))
        for x in duties:
            by = x.get("by") or []
            if not by or set(by) - set(cites):
                out.append(Issue("error", "audit-gap", sid, f"“{x.get('duty', '')}” is not carried by a requirement citing this statement ({', '.join(by) or 'none'})"))
        idle = sorted({r for r in cites if not p.reqs[r].get("derived")} - {r for x in duties for r in x.get("by") or []})
        if idle:
            out.append(Issue("error", "audit-link", sid, f"cited without carrying any of its duties: {', '.join(idle)}"))
        ok += len(out) == before
    return {"audited": ok, "auditable": len(inv)}, out
