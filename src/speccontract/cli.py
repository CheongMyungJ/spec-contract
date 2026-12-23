"""specc command line."""
from __future__ import annotations

import argparse
import json
import os
import re
import sys
from collections import Counter
from difflib import SequenceMatcher, unified_diff
from pathlib import Path

from . import ears, render, trace, verify
from .expr import show
from .model import Project


def similar(p: Project) -> list[tuple[str, str, float]]:
    """Names that may denote the same thing. The solver cannot notice that, a person must."""
    norm = lambda n: n.lower().replace("_", "").replace(".", "")

    def siblings(a, b):
        """`Cap.Log_Error` and `Cap.Log_Health`: members of one family, named apart on purpose."""
        x, y = re.split(r"[._]", a), re.split(r"[._]", b)
        return len(x) == len(y) > 2 and x[0] == y[0] and sum(i != j for i, j in zip(x, y)) == 1 and p.signals[a].desc != p.signals[b].desc
    def ratio(m, floor):
        """The similarity, or 0 when it cannot exceed `floor`; the two quick bounds spare most comparisons."""
        return m.ratio() if m.real_quick_ratio() > floor and m.quick_ratio() > floor else 0

    names, out = sorted(p.signals), []
    short = {n: norm(n) for n in names}
    for j, b in enumerate(names):
        sb = p.signals[b]
        name, desc = SequenceMatcher(None, "", short[b]), SequenceMatcher(None, "", sb.desc)
        for a in names[:j]:
            sa = p.signals[a]
            if b in sa.distinct_from or a in sb.distinct_from or siblings(a, b):
                continue
            if sa.ty.kind != sb.ty.kind or (sa.owner in p.constants) != (sb.owner in p.constants):
                continue
            name.set_seq1(short[a])
            desc.set_seq1(sa.desc)
            r, same_desc = ratio(name, .9), ratio(desc, .75)
            if short[a] == short[b] or (r > .9 and same_desc > .75) or same_desc > .95:
                out.append((a, b, round(max(r, same_desc), 2)))
    return sorted(out)


def gate(p: Project, a) -> tuple[dict, list, dict, dict]:
    res = verify.verify(p, jobs=a.jobs, fresh=a.fresh)
    tr, ti = trace.analyse(p)
    rv, ri = trace.reviews(p)
    au, ai = trace.audits(p, tr["forward"])
    iss = list(p.issues) + ears.lint(p) + verify.structural(p) + verify.issues(res) + ti
    from .model import Issue
    iss += [Issue("error", "signal-similar", f"{x} / {y}", "may be the same signal; merge or set `distinct_from`")
            for x, y, _ in similar(p)]
    if not getattr(a, "no_review", False):
        iss += ri + ai
    return res, iss, tr, {**rv, **au}


def report(iss, limit=40, quiet_info=True):
    order = {"error": 0, "warn": 1, "info": 2}
    shown = sorted((i for i in iss if not (quiet_info and i.level == "info")), key=lambda i: (order[i.level], i.code))
    for i in shown[:limit]:
        print(i)
    if len(shown) > limit:
        print(f"... {len(shown) - limit} more")
        for (lv, code), n in Counter((i.level, i.code) for i in shown).most_common():
            print(f"  {lv:5} {code}: {n}")


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="specc", description=__doc__)
    ap.add_argument("-C", "--project", default=".", help="project folder (contains project.yaml)")
    ap.add_argument("--jobs", type=int)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name, h in (("lint", "wording, attributes, types and units"), ("check", "prove the contracts"),
                    ("trace", "source statement coverage"), ("gate", "everything; exit 1 unless clean"),
                    ("build", "gate plus document generation")):
        s = sub.add_parser(name, help=h)
        s.add_argument("--fresh", action="store_true", help="prove everything again; of earlier results only the lists of assumptions are tried first")
        s.add_argument("--dump-smt", metavar="DIR", help="write each decisive query as SMT-LIB (use with --fresh)")
        s.add_argument("--no-review", action="store_true", help="do not require review records")
        s.add_argument("--limit", type=int, default=40)
        s.add_argument("--info", action="store_true")
        s.add_argument("--verify-docs", action="store_true", help="fail if committed documents are out of date")
    s = sub.add_parser("explain", help="show a requirement, its contracts and everything sharing their outputs")
    s.add_argument("id")
    sub.add_parser("similar", help="signals that may be the same thing")
    s = sub.add_parser("digest", help="print id, digest for review records")
    s.add_argument("ids", nargs="*")
    s = sub.add_parser("pack", help="contracts without their sentences, for a blind back-translation review")
    s.add_argument("ids", nargs="*")
    s = sub.add_parser("record", help="store review results and bind them to the current content")
    s.add_argument("file", help="YAML: {REQ-ID: {verdict: match|mismatch, back: text, note: text}}")
    s.add_argument("--by", required=True, help="who reviewed")
    s = sub.add_parser("audit-pack", help="source statements next to the requirements citing them, for a source audit")
    s.add_argument("ids", nargs="*", help="statement ids or section prefixes such as S3.1.5; default: all")
    s.add_argument("--open", action="store_true", help="only statements without a valid audit")
    s = sub.add_parser("audit-record", help="store audit results and bind them to the current content")
    s.add_argument("file", help="YAML: {STATEMENT-ID: {verdict: complete|incomplete, duties: [{duty: text, by: [REQ-ID]}], note: text}}")
    s.add_argument("--by", required=True, help="who audited")
    s = sub.add_parser("extract", help="list every normative sentence of a specification PDF")
    s.add_argument("pdf")
    s.add_argument("--first", type=int, default=1)
    s.add_argument("--last", type=int, required=True)
    s.add_argument("--header", default="$^", help="regular expression matching the running page header")
    s = sub.add_parser("statement", help="print source statements (needs private/)")
    s.add_argument("ids", nargs="+", help="ids or section prefixes such as S3.1.5")
    s = sub.add_parser("init", help="create an empty project")
    a = ap.parse_args(argv)
    root = Path(a.project)
    if getattr(a, "dump_smt", None):
        os.environ["SPECC_DUMP"] = a.dump_smt
    if a.cmd == "init":
        return init(root)
    if a.cmd == "extract":
        from . import extract
        print(extract.run(root, Path(a.pdf), a.first, a.last, a.header))
        return 0
    if a.cmd == "statement":
        for s in json.loads((root / "private" / "statements.json").read_text(encoding="utf-8")):
            if any(s["id"] == i or s["section"] == i.lstrip("S") or s["section"].startswith(i.lstrip("S") + ".") for i in a.ids):
                print(f"{s['id']} p.{s['page']} [{s['kw']}] {s['text']}")
        return 0
    p = Project(root)
    if a.cmd == "similar":
        for x in similar(p):
            print(*x)
        return 0
    if a.cmd == "digest":
        for i in a.ids or p.reqs:
            print(i, p.digest(i))
        return 0
    if a.cmd == "pack":
        print(pack(p, a.ids))
        return 0
    if a.cmd == "record":
        return record(p, Path(a.file), a.by)
    if a.cmd == "audit-pack":
        print(audit_pack(p, a.ids, a.open))
        return 0
    if a.cmd == "audit-record":
        return audit_record(p, Path(a.file), a.by)
    if a.cmd == "explain":
        return explain(p, a.id)
    if a.cmd == "lint":
        iss = list(p.issues) + ears.lint(p) + verify.structural(p)
        report(iss, a.limit, not a.info)
        return int(any(i.level == "error" for i in iss))
    if a.cmd == "trace":
        tr, iss = trace.analyse(p)
        report(iss, a.limit)
        print({k: v for k, v in tr.items() if k != "forward"})
        return int(bool(iss))
    if a.cmd == "check":
        res = verify.verify(p, jobs=a.jobs, fresh=a.fresh)
        iss = list(p.issues) + verify.structural(p) + verify.issues(res)
        report(iss, a.limit, not a.info)
        verify.save(p, res)
        print(f"{len(res['components'])} components, {res['reused']} reused, {res['seconds']}s")
        return int(any(i.level == "error" for i in iss))
    res, iss, tr, rv = gate(p, a)
    report(iss, a.limit, not a.info)
    m = render.metrics(p, res, tr, rv, iss)
    print(json.dumps(m, ensure_ascii=False))
    docs = render.render(p, res, tr, rv, iss)
    if a.cmd == "build":
        verify.save(p, res)
        out = root / "docs"
        (out / "specs").mkdir(parents=True, exist_ok=True)
        for f in (out / "specs").glob("*.md"):
            if f"specs/{f.name}" not in docs:
                f.unlink()
        for name, text in docs.items():
            (out / name).write_text(text, encoding="utf-8")
    elif a.verify_docs:
        stale = [n for n, t in docs.items() if not (root / "docs" / n).exists()
                 or (root / "docs" / n).read_text(encoding="utf-8") != t]
        if stale:
            print("documents are out of date, run `specc build`:", ", ".join(stale))
            for n in stale[:3]:
                f = root / "docs" / n
                have = f.read_text(encoding="utf-8").splitlines() if f.exists() else []
                diff = [x for x in unified_diff(have, docs[n].splitlines(), "committed", "now", lineterm="", n=0) if x[:2] not in ("--", "++")]
                print(f"  {n}:", *[x[:300] for x in diff[:12]], sep="\n    ")
            return 1
    ok = m["errors"] == 0
    print("PASS" if ok else f"FAIL ({m['errors']} errors)")
    return int(not ok)


def explain(p: Project, rid: str) -> int:
    r = p.reqs.get(rid)
    if not r:
        print(f"unknown requirement {rid}")
        return 1
    print(ears.sentence(r.raw), "\n")
    m = verify.Model(p)
    for c in r.clauses:
        print(f"{c.id}: {show(c.guard)}  =>  {show(getattr(c, 'code', c.then))}")
        for k in m.components:
            if any(x.id == c.id for x in k.clauses):
                near = [x.id for x in k.clauses if x.req != rid]
                print(f"   shares outputs {k.outs[:8]} with {len(near)} other clauses: {', '.join(near[:20])}")
    return 0


def pack(p: Project, ids) -> str:
    """What a blind reviewer sees: formulas and the dictionary, never the requirement sentence."""
    out, used, names = [], set(), set()
    unknown = [i for i in ids if i not in p.reqs]
    if unknown:
        raise SystemExit("unknown requirements: " + ", ".join(unknown))
    for rid in ids or [i for i, r in p.reqs.items() if r.raw.get("contracts")]:
        r = p.reqs[rid]
        out.append(f"{rid} (actor: {r.get('actor')}, priority: {r.get('priority')})")
        for c in r.get("contracts", []):
            body = f"then {c['then']}" if "then" in c else f"may {c['may']}" if "may" in c else \
                f"report {c.get('on', p.arbiter)} = {c['raises']}"
            out.append(f"  when {c.get('when', True)}\n    {body}")
        defs, sigs = p.uses(rid)
        used, names = used | set(defs), names | set(sigs)
    text = "\n".join(out)
    defs = [f"  {n} := {d['expr']}  -- {d.get('desc', '')}" for n, d in p.defs.items() if n in used]
    sigs = [f"  {n}: {p.signals[n].ty.show()} ({'fixed setting, never changes' if p.signals[n].owner == 'config' or p.signals[n].owner == 'cfg' else 'set by ' + p.signals[n].owner}) -- {p.signals[n].desc}" for n in sorted(names)]
    kinds = [f"  {t} ({p.types[t].get('desc', '')})\n" + "\n".join(f"    {v}: {d}" for v, d in vs.items()) for t, vs in p.meanings(names).items() if any(vs.values())]
    rule = {"hold": "keeps its previous value", "default": "takes its default", "free": "is up to the implementation"}
    idle = [f"  {n} {rule[p.signals[n].cover]}" + (f": {show(p.signals[n].default)}" if p.signals[n].default else "")
            for n in sorted(names) if p.signals[n].cover in rule]
    sigs += ["", "WHEN NO CONTRACT THAT APPLIES IN A STEP CONSTRAINS THE SIGNAL (declared separately, not a defect)"] + idle
    return "CONTRACTS\n" + text + "\n\nDEFINITIONS\n" + "\n".join(defs) + ("\n\nVALUES\n" + "\n".join(kinds) if kinds else "") + "\n\nSIGNALS\n" + "\n".join(sigs)


def record(p: Project, file: Path, by: str) -> int:
    import yaml
    new = yaml.safe_load(file.read_text(encoding="utf-8")) or {}
    bad = [i for i in new if i not in p.reqs]
    if bad:
        print("unknown requirements:", ", ".join(bad))
        return 1
    by_spec: dict[str, dict] = {}
    for rid, v in new.items():
        by_spec.setdefault(p.reqs[rid].spec, {})[rid] = {
            "digest": p.digest(rid), "verdict": v.get("verdict", "mismatch"), "by": by,
            **{k: v[k] for k in ("back", "note") if v.get(k)}}
    (p.root / "reviews").mkdir(exist_ok=True)
    for sid, rows in by_spec.items():
        f = p.root / "reviews" / f"{sid}.yaml"
        old = yaml.safe_load(f.read_text(encoding="utf-8")) if f.exists() else {}
        merged = {k: v for k, v in {**(old or {}), **rows}.items() if k in p.reqs}
        f.write_text(yaml.safe_dump(dict(sorted(merged.items())), allow_unicode=True, sort_keys=False, width=200), encoding="utf-8")
    print(f"recorded {len(new)} reviews")
    return 0


def audit_pack(p: Project, ids, only_open=False) -> str:
    """Source text next to the finished sentences. Contracts are left out: the blind review compares those."""
    from .trace import REASONS
    f = p.root / "private" / "statements.json"
    text = {s["id"]: s["text"] for s in json.loads(f.read_text(encoding="utf-8"))} if f.exists() else {}
    tr, _ = trace.analyse(p)
    exc = p.exclusions()
    todo = {i.where for i in trace.audits(p, tr["forward"])[1]} if only_open else None
    out, shown = [], {}
    for s in p.inventory().get("statements", []):
        sid, sec = s["id"], str(s.get("section"))
        if ids and not any(sid == i or sec == i.lstrip("S") or sec.startswith(i.lstrip("S") + ".") for i in ids):
            continue
        cites = tr["forward"].get(sid, [])
        if (todo is not None and sid not in todo) or not (cites or sid in exc):
            continue
        out.append(f"## {sid} p.{s.get('page')} [{s.get('kw')}]\n{text.get(sid) or s.get('lead')}")
        if sid in exc:
            x = exc[sid]
            out.append(f"  EXCLUDED {x.get('reason')} ({REASONS.get(x.get('reason'), '?')}) {x.get('of', '')} {x.get('note', '')}".rstrip())
        for rid in cites:
            r = p.reqs[rid]
            if rid in shown:
                out.append(f"  {rid}: shown under {shown[rid]}")
                continue
            shown[rid] = sid
            out.append(f"  {rid} [{r.get('priority')}] {ears.sentence(r.raw)}" + (f"\n    derived: {r.get('derived')}" if r.get("derived") else ""))
    named = {n for r in shown for n in re.findall(r"`([A-Za-z_][\w.]*)`", ears.sentence(p.reqs[r].raw) + str(p.reqs[r].get("derived") or ""))}
    known = [f"  {n}: {p.signals[n].desc if n in p.signals else p.defs[n].get('desc', '')}" for n in sorted(named) if n in p.signals or n in p.defs]
    return "\n".join(out + (["", "NAMES"] + known if known else []))


def audit_record(p: Project, file: Path, by: str) -> int:
    import yaml
    new = yaml.safe_load(file.read_text(encoding="utf-8")) or {}
    tr, _ = trace.analyse(p)
    exc, inv = p.exclusions(), {s["id"]: s for s in p.inventory().get("statements", [])}
    bad = [i for i in new if i not in inv]
    if bad:
        print("unknown statements:", ", ".join(bad))
        return 1
    files: dict[str, dict] = {}
    for sid, v in new.items():
        files.setdefault(str(inv[sid].get("section")).split(".")[0], {})[sid] = {
            "digest": trace.audit_digest(p, inv[sid], exc, tr["forward"]), "verdict": v.get("verdict", "incomplete"), "by": by,
            **{k: v[k] for k in ("duties", "note") if v.get(k)}}
    (p.root / "audits").mkdir(exist_ok=True)
    for name, rows in files.items():
        f = p.root / "audits" / f"{name}.yaml"
        old = yaml.safe_load(f.read_text(encoding="utf-8")) if f.exists() else {}
        merged = {k: v for k, v in {**(old or {}), **rows}.items() if k in inv}
        f.write_text(yaml.safe_dump(dict(sorted(merged.items())), allow_unicode=True, sort_keys=False, width=200), encoding="utf-8")
    print(f"recorded {len(new)} audits")
    return 0


def init(root: Path) -> int:
    if (root / "project.yaml").exists():
        print("project.yaml already exists")
        return 1
    for d in ("dictionary", "specs", "sources", "reviews", "audits"):
        (root / d).mkdir(parents=True, exist_ok=True)
    (root / "project.yaml").write_text(
        "id: MYPROJ\ntitle: 프로젝트 이름\n"
        "# 한 단계 안에서 값이 정해지는 순서. 뒤쪽 주체는 앞쪽 주체의 현재 값에 반응할 수 있다.\n"
        "order: [config, input, system]\nconstant_owners: [config]\n"
        "actors: {시스템: [config, system], 사용자: [input]}\nunits: [ms]\n", encoding="utf-8")
    (root / "dictionary" / "signals.yaml").write_text("signals: {}\n", encoding="utf-8")
    print(f"created {root}/project.yaml")
    return 0


if __name__ == "__main__":
    sys.exit(main())
