"""specc command line."""
from __future__ import annotations

import argparse
import json
import os
import random
import re
import sys
from collections import Counter
from difflib import SequenceMatcher, unified_diff
from pathlib import Path

from . import compare, confirm, ears, light, reach, render, trace, verify
from .expr import ExprError, show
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
    asked = not getattr(a, "no_review", False)
    st = res["situations"] = situations(p, res, cases=asked, jobs=a.jobs)
    iss += confirm.issues(p, st) + confirm.check_decisions(p)
    if asked:
        iss += ri + ai + confirm.check_goals(p)
    iss += reached(p, res)
    return res, iss, tr, {**rv, **au}


def reached(p: Project, res: dict) -> list:
    """What the check for contradictions did not cover, kept in `res["reach"]` for the output and the documents."""
    log = reach.Conflicts(p)
    log.update(res)
    weak = log.weakened()
    res["reach"] = {"unchecked": reach.unchecked(p), "weakened": weak, "log": log}
    return reach.issues(weak)


def note_reach(p: Project, res: dict):
    r = res["reach"]
    for x in reach.summary(r["unchecked"], r["weakened"]):
        print(x)
    if ids := reach.read_only(p):
        print(f"compared by reading only, not proved: {len(ids)} requirement(s) of light requests, {', '.join(ids[:20])}{' ...' if len(ids) > 20 else ''}")


def situations(p: Project, res: dict, cases=True, jobs=None) -> dict:
    """Judges recorded situations. New ones are worth showing only when the contracts do not contradict each other."""
    clean = all(c["verdict"] in ("proved", "conditional") for c in res["components"])
    return confirm.assess(verify.Model(p), res, cases and clean, jobs)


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
    s = sub.add_parser("explain", help="show requirements: sentence, contracts, what is proved together with them, and their signals")
    s.add_argument("id", nargs="+")
    s = sub.add_parser("read", help="requirements as sentences only, without contracts: for finding rules that a request contradicts")
    s.add_argument("ids", nargs="+", help="requirement ids, or spec ids for a whole chapter")
    s.add_argument("--derived", action="store_true", help="also what the author decided without a source")
    s.add_argument("--page", type=int, help="a long text comes in pages that fit one output")
    s.add_argument("--all", action="store_true", help="all pages at once, however long")
    s = sub.add_parser("index", help="every requirement as one line: id and title")
    s.add_argument("specs", nargs="*", help="only these Specs")
    s.add_argument("--page", type=int, help="a long list comes in pages that fit one output")
    s.add_argument("--all", action="store_true", help="all pages at once, however long")
    s = sub.add_parser("when", help="the existing rules that can apply in a situation, those that refuse the command, and what reacts to that")
    s.add_argument("situation", nargs="+", help="values of inputs such as `Write` or `SetFeatures+VWC`, or a condition such as \"cmd == 'Write' and Temp > 80\"")
    s.add_argument("--all", action="store_true", help="also the rules that apply without refusing or reacting")
    sub.add_parser("similar", help="signals that may be the same thing")
    s = sub.add_parser("digest", help="print id, digest for review records")
    s.add_argument("ids", nargs="*")
    s = sub.add_parser("pack", help="contracts, and the properties that prove goals, without their sentences, for a blind back-translation review")
    s.add_argument("ids", nargs="*")
    s = sub.add_parser("situations", help="concrete situations that a person has not confirmed yet, as YAML for `situation-record`")
    s.add_argument("ids", nargs="*", help="only cases of these requirements")
    s.add_argument("--all", action="store_true", help="also what recorded situations already show")
    s.add_argument("--keep", action="store_true", help="store the rest as seen by nobody, to tell later changes; lists what changed since the last time")
    s.add_argument("--waiting", action="store_true", help="with --keep: also those on record that still wait for an answer")
    s = sub.add_parser("ask", help="what a person should see now: choices to decide, choices already made, and a few of those only written down")
    s.add_argument("--spot", type=int, default=3, help="how many choices of level 3 to show (default 3)")
    s.add_argument("--limit", type=int, default=10, help="how many of each other kind to show (default 10)")
    s = sub.add_parser("situation-record", help="store situations together with the person's answers")
    s.add_argument("file", help="YAML as printed by `situations`; correct `expect` where the person expects something else")
    s.add_argument("--by", help="who answered; without it the situations stay open")
    s.add_argument("--date", help="when, as YYYY-MM-DD")
    s = sub.add_parser("record", help="store review results and bind them to the current content")
    s.add_argument("file", help="YAML: {REQ-ID: {verdict: match|mismatch, back: text, note: text}}")
    s.add_argument("--by", required=True, help="who reviewed")
    s = sub.add_parser("audit-pack", help="source statements next to the requirements citing them, for a source audit")
    s.add_argument("ids", nargs="*", help="statement ids or section prefixes such as S3.1.5; default: all")
    s.add_argument("--open", action="store_true", help="only statements without a valid audit")
    s = sub.add_parser("audit-record", help="store audit results and bind them to the current content")
    s.add_argument("file", help="YAML: {STATEMENT-ID: {verdict: complete|incomplete, duties: [{duty: text, by: [REQ-ID]}], added: [the same, for duties that no source says], note: text}}")
    s.add_argument("--by", required=True, help="who audited")
    s = sub.add_parser("extract", help="list every normative sentence of a specification PDF")
    s.add_argument("pdf")
    s.add_argument("--first", type=int, default=1)
    s.add_argument("--last", type=int, required=True)
    s.add_argument("--header", default="$^", help="regular expression matching the running page header")
    s = sub.add_parser("statement", help="print source statements (needs private/)")
    s.add_argument("ids", nargs="+", help="ids or section prefixes such as S3.1.5")
    s = sub.add_parser("compare", help="a requirement document without a Spec project, such as Markdown: does it say what the person was shown and answered?")
    s.add_argument("docs", nargs="+", help="the changed documents")
    s.add_argument("--before", nargs="+", default=[], help="copies from before the change; default: the last commit")
    s.add_argument("--request", nargs="+", default=[], help="files with the request")
    s.add_argument("--shown", nargs="+", default=[], help="files with our messages to the person, with the table of recommendations")
    s.add_argument("--reply", nargs="+", required=True, help="files with the person's answers")
    s = sub.add_parser("init", help="create an empty project")
    a = ap.parse_args(argv)
    root = Path(a.project)
    if getattr(a, "dump_smt", None):
        os.environ["SPECC_DUMP"] = a.dump_smt
    if a.cmd == "init":
        return init(root)
    if a.cmd == "compare":
        iss, changed = compare.run(a.docs, a.before, a.request, a.shown, a.reply)
        report(iss, 200)
        print(f"existing statements that changed: {len(changed) or 'none'}")
        for where, old, new in changed:
            print(f"  {where or 'document'}\n    - {old}\n    + {new}")
        print("numbers and ids were compared, not the meaning of the sentences")
        return int(any(i.level == "error" for i in iss))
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
        found = similar(p)
        for x in found:
            print(*x)
        if not found:
            print("no two names or descriptions look alike; that does not prove that none mean the same", file=sys.stderr)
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
    if a.cmd == "situations":
        if a.keep and a.all:
            ap.error("--keep stores only what is not recorded yet; leave out --all")
        if a.waiting and not a.keep:
            ap.error("--waiting needs --keep")
        return show_situations(p, a)
    if a.cmd == "ask":
        print(ask(p, a.spot, a.limit))
        return 0
    if a.cmd == "situation-record":
        return situation_record(p, Path(a.file), a.by, a.date)
    if a.cmd == "audit-pack":
        print(audit_pack(p, a.ids, a.open))
        return 0
    if a.cmd == "audit-record":
        return audit_record(p, Path(a.file), a.by)
    if a.cmd == "explain":
        return explain(p, a.id)
    if a.cmd == "read":
        return read(p, a.ids, a.derived, a.page, a.all)
    if a.cmd == "index":
        return index(p, a.specs, a.page, a.all)
    if a.cmd == "when":
        told, failed = set(), 0
        for text in a.situation:
            try:
                for e in (several := reach.situations(p, text)):
                    try:
                        answer = reach.show_when(p, reach.when(p, e), a.all, told)
                    except ExprError as x:
                        if len(several) == 1:
                            raise
                        answer = str(x)                 # one reading of an ambiguous name
                    print(f"# {e}\n{answer}\n")
            except ExprError as x:
                print(f"{text}: {x}\n")                 # the others are still answered
                failed = 1
        return failed
    if a.cmd == "lint":
        iss = list(p.issues) + ears.lint(p) + verify.structural(p) + confirm.check_decisions(p) + trace.wording(p) + light.check(p)
        report(iss, a.limit, not a.info)
        return int(any(i.level == "error" for i in iss))
    if a.cmd == "trace":
        tr, iss = trace.analyse(p)
        report(iss, a.limit)
        print({k: v for k, v in tr.items() if k != "forward"})
        return int(bool(iss))
    if a.cmd == "check":
        res = verify.verify(p, jobs=a.jobs, fresh=a.fresh)
        iss = list(p.issues) + verify.structural(p) + verify.issues(res) + confirm.issues(p, situations(p, res, cases=False, jobs=a.jobs)) + reached(p, res)
        report(iss, a.limit, not a.info)
        verify.save(p, res)
        res["reach"]["log"].save()
        note_goals(p, res)
        note_reach(p, res)
        print(f"{len(res['components'])} components, {res['reused']} reused, {res['seconds']}s")
        return int(any(i.level == "error" for i in iss))
    res, iss, tr, rv = gate(p, a)
    report(iss, a.limit, not a.info)
    m = render.metrics(p, res, tr, rv, iss)
    print(json.dumps(m, ensure_ascii=False))
    docs = render.render(p, res, tr, rv, iss)
    if a.cmd == "build":
        verify.save(p, res)
        res["reach"]["log"].save()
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
    ok, wait = m["errors"] == 0, confirm.pending(p)
    print("PASS" if ok else f"FAIL ({m['errors']} errors)")
    note_reach(p, res)
    note_goals(p, res)
    if wait:
        print("waiting for a person:", ", ".join(f"{k} {n}" for k, n in wait.items()))
    if unseen := confirm.unseen(p):
        print("settled without a person seeing it:", ", ".join(f"{k} {n}" for k, n in unseen.items()))
    return int(not ok)


def note_goals(p: Project, res: dict):
    for g, rs in confirm.repeated(p, res).items():
        print(f"goal {g} is proved only by what {', '.join(rs)} already says: ask whether that is all the person wants to achieve")


PAGE = 28_000       # bytes: an agent's shell cuts output off at 30,000, and what is cut off is not read


def pages(blocks: list[str]) -> list[list[str]]:
    """Fills one page after the other without splitting a block."""
    out, size = [[]], 0
    for b in blocks:
        if out[-1] and size + len(b.encode()) + 1 > PAGE:
            out.append([])
            size = 0
        out[-1].append(b)
        size += len(b.encode()) + 1
    return out


def show_pages(blocks: list[str], again: str, page: int | None, everything: bool) -> int:
    got = [blocks] if everything else pages(blocks)
    n = page or 1
    if not 1 <= n <= len(got):
        print(f"there is no page {n}, only {len(got)}")
        return 1
    if len(got) > 1:                                        # said first: the end of a long output is what gets lost
        print(f"page {n} of {len(got)}" + ("" if page else f": the rest is {again}--page 2`" + (f" to `--page {len(got)}`" if len(got) > 2 else "")))
    print("\n".join(got[n - 1]))
    return 0


def index(p: Project, specs: list[str], page: int | None, everything: bool) -> int:
    """One line for each requirement. The chapter is written once: `-007` below `## FAN-CTRL` is `FAN-CTRL-007`."""
    def chapter(x):
        heads = {r.id.rpartition("-")[0] for r in x.reqs}
        head = heads.pop() if len(heads) == 1 else ""
        name = f"## {x.id} {x.title}" + (f" (ids: {head}-…)" if head and head != x.id else "")
        return "\n".join([name, *[f"{r.id[len(head):]} {r.get('title', '')}" for r in x.reqs]])
    if unknown := set(specs) - {x.id for x in p.specs}:
        print("unknown spec", ", ".join(sorted(unknown)))
        return 1
    return show_pages([chapter(x) for x in p.specs if x.status != "superseded" and (not specs or x.id in specs)], "`specc index ", page, everything)


def read(p: Project, ids: list[str], derived=False, page=None, everything=False) -> int:
    """The sentences and the reasons. No contracts and no signals: this is for a reader, not for a proof."""
    chapters = {x.id: [r.id for r in x.reqs] for x in p.specs if x.status != "superseded"}
    if unknown := [i for i in ids if i not in p.reqs and i not in chapters]:
        print(f"unknown requirement or spec {', '.join(unknown)}")
        return 1
    want, blocks = list(dict.fromkeys(r for i in ids for r in chapters.get(i, [i]))), []
    for rid in want:
        r = p.reqs[rid]
        blocks.append("\n".join([f"{rid} {r.get('title', '')} [{r.get('priority')}]", f"  {ears.sentence(r.raw)}",
                                 *[f"  {name}: {r.get(k)}" for k, name in (("why", "근거"), *([("derived", "스스로 정한 것")] if derived else [])) if r.get(k)]]))
    return show_pages(blocks, "the same command with `", page, everything)


def explain(p: Project, ids: list[str]) -> int:
    """What the rules say, which others speak about the same outputs, and the meaning of every signal they use."""
    if unknown := [i for i in ids if i not in p.reqs]:
        print(f"unknown requirement {', '.join(unknown)}")
        return 1
    m = verify.Model(p)
    of = {c.id: k for k in m.components for c in k.clauses}
    for rid in ids:
        r = p.reqs[rid]
        print(f"{rid} {r.get('title', '')}\n  {ears.sentence(r.raw)}")
        if not r.clauses:
            print("  (only a sentence: the solver does not know this rule)")
        for i, c in enumerate(r.get("contracts") or [], 1):
            say = c.get("then", c.get("may") and f"may {c['may']}") or f"{c.get('on', p.arbiter)} == {c.get('raises')!r}"
            print(f"  {rid}/C{i}: {c.get('when', True)}  =>  {say}")
        for c in r.clauses:
            if (k := of.get(c.id)) and (near := [x.id for x in k.clauses if x.req != rid and not x.id.startswith("~")]):
                print(f"  {c.id} is proved together with {len(near)} other contracts: {', '.join(near[:8])}{' ...' if len(near) > 8 else ''}")
        print()
    words = pack(p, ids).split("\n\nDEFINITIONS\n", 1)[1].split("\n\nWHEN NO CONTRACT")[0]
    if len(values := words.split("\n\nVALUES\n")) == 2:     # a type with a hundred values would bury the rules
        kinds, _, sigs = values[1].partition("\n\nSIGNALS\n")
        small = [k for k in re.split(r"\n(?=  \S)", kinds) if k.count("\n") <= 12]
        words = values[0] + ("\n\nVALUES\n" + "\n".join(small) if small else "") + "\n\nSIGNALS\n" + sigs
    print("DEFINITIONS\n" + words)
    return 0


def pack(p: Project, ids) -> str:
    """What a blind reviewer sees: formulas and the dictionary, never the requirement sentence."""
    out, used, names = [], set(), set()
    aims = p.aims()
    unknown = [i for i in ids if i not in p.reqs and i not in aims]
    if unknown:
        raise SystemExit("unknown requirements: " + ", ".join(unknown))
    for rid in ids or [*[i for i, r in p.reqs.items() if r.raw.get("contracts")], *aims]:
        defs, sigs = p.uses(rid)
        used, names = used | set(defs), names | set(sigs)
        if rid in aims:
            out.append(f"{rid} (property: true in every step)\n  {p.property(rid)['expr']}")
            continue
        r = p.reqs[rid]
        out.append(f"{rid} (actor: {r.get('actor')}, priority: {r.get('priority')})")
        for c in r.get("contracts", []):
            body = f"then {c['then']}" if "then" in c else f"may {c['may']}" if "may" in c else \
                f"report {c.get('on', p.arbiter)} = {c['raises']}"
            out.append(f"  when {c.get('when', True)}\n    {body}")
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
    new, aims = yaml.safe_load(file.read_text(encoding="utf-8")) or {}, p.aims()
    bad = [i for i in new if i not in p.reqs and i not in aims]
    if bad:
        print("unknown requirements:", ", ".join(bad))
        return 1
    bare = [i for i in new if i in p.reqs and not p.reqs[i].raw.get("contracts")]
    if bare:
        print("no contracts, so there is nothing to compare and nothing to record:", ", ".join(bare))
        return 1
    by_spec: dict[str, dict] = {}
    for rid, v in new.items():
        by_spec.setdefault(p.reqs[rid].spec if rid in p.reqs else p.property(rid)["spec"], {})[rid] = {
            "digest": p.digest(rid), "verdict": v.get("verdict", "mismatch"), "by": by,
            **{k: v[k] for k in ("back", "note") if v.get(k)}}
    (p.root / "reviews").mkdir(exist_ok=True)
    for sid, rows in by_spec.items():
        f = p.root / "reviews" / f"{sid}.yaml"
        old = yaml.safe_load(f.read_text(encoding="utf-8")) if f.exists() else {}
        merged = {k: v for k, v in {**(old or {}), **rows}.items() if k in aims or k in p.reqs and p.reqs[k].raw.get("contracts")}
        f.write_text(yaml.safe_dump(dict(sorted(merged.items())), allow_unicode=True, sort_keys=False, width=200), encoding="utf-8")
    print(f"recorded {len(new)} reviews")
    return 0


def show_situations(p: Project, a) -> int:
    """The questions for a person. Comments say why a situation is worth asking about; they are not stored."""
    res = verify.verify(p, jobs=a.jobs)
    st = situations(p, res, jobs=a.jobs)
    old = p.situations()
    free = {confirm.KEPT, *([confirm.OPEN] if a.waiting else [])} if a.keep else ()                     # what no person has answered
    lost = {x["id"]: x for x in st["recorded"] if x["verdict"] in ("broken", "impossible") and old[x["id"]].get("status") in free}
    broken = [i for i in confirm.issues(p, st, missing=False) if i.level == "error" and i.where not in lost]
    if any(c["verdict"] not in ("proved", "conditional") for c in res["components"]) or broken:
        report(verify.issues(res) + broken)
        print("fix these first: examples from contradicting contracts, or next to answers that no longer hold, would mislead", file=sys.stderr)
        return 1
    b = st["board"]
    cases = [] if b is None else b.wanted(a.jobs)[0] if a.all else st["missing"]
    if a.ids:
        cases = [c for c in cases if set(c.reqs) & set(a.ids)]
    chosen = b.choose(cases, a.jobs) if cases else []
    flow = lambda v: json.dumps(v, ensure_ascii=False) if not isinstance(v, dict) else "{" + ", ".join(f"{k}: {json.dumps(x, ensure_ascii=False)}" for k, x in v.items()) + "}"
    used, n, names = set(old), {}, []
    for x in chosen:
        spec = p.reqs[x.cases[0].reqs[0]].spec
        n[spec] = n.get(spec, 0) + 1
        while f"{spec}-S{n[spec]}" in used:
            n[spec] += 1
        names.append(f"{spec}-S{n[spec]}")
    if a.keep:
        for i, x in lost.items():
            print(f"{i}: {flow(old[i].get('given') or {})}\n  was: {flow(old[i]['expect'])}\n  now: "
                  + ("cannot occur any more" if x["verdict"] == "impossible" else flow(x["actual"]) + (" is possible too" if x.get("open") else "")))
        idle = {i: {**x, "status": confirm.KEPT} for i, x in old.items() if a.waiting and x.get("status") == confirm.OPEN}
        store_situations(p, {**idle, **{i: {"given": x.given, "expect": x.expect, **({"open": x.open} if x.open else {}), "status": confirm.KEPT} for i, x in zip(names, chosen)}}, lost)
        print(f"kept {len(chosen)} new situations" + (f" and {len(idle)} that waited for an answer" if a.waiting else "") + f"; no person has seen them. {len(lost)} recorded earlier had another outcome and were dropped", file=sys.stderr)
    for i, x in zip(names, chosen):
        print(f"{i}:")
        for note in x.notes:
            print("  #", note)
        print(f"  given: {flow(x.given)}\n  expect: {flow(x.expect)}" + (f"  # {', '.join(f'{k}: {v}' for k, v in x.by.items() if v)}" if x.by else ""))
        if x.open:
            print(f"  open: {json.dumps(x.open)}  # nothing determines these here")
    print(f"{len(chosen)} situations show {len(cases)} cases; {st['cases'] - len(st['missing'])} of {st['cases']} cases are already recorded", file=sys.stderr)
    return 0


def ask(p: Project, spot: int, limit: int = 10) -> str:
    """The list for a person. Level 3 is not hidden: some of it is shown each time, so that a wrong level comes to light."""
    todo = [d for d in p.decisions() if d.get("status") == confirm.OPEN]
    by = {n: [d for d in todo if confirm.level(d) == n] for n in (1, 2, 3)}
    line = lambda d: f"- {d['id']} {d['topic']}: {d['choice']}"
    out = []

    def part(title, rows):
        if rows := list(rows):
            more = max(len(rows) - limit, 0)                        # what was added last is what the person asked for last
            out.extend([f"## {title} ({len(rows)})", *([f"- … 먼저 적은 {more}개 더 있음 (`--limit {len(rows)}`이면 모두 나옴)"] if more else []), *rows[more:], ""])
    log = reach.Conflicts(p)
    part("모순이 사라진 까닭: 계약이 요구하는 것이 줄었습니다", (f"- {r['id']} {' + '.join(r['clauses'])}\n  - 부딪치던 상황: {r['when']}\n" + "\n".join(
        f"  - {i}: `{' → '.join(r['said'][i])}` 였는데 지금은 " + (f"`{' → '.join(r['now'][i])}`" if r["now"][i] else "없음") for i in r["weaker"]) for r in log.weakened()))
    gaps = reach.unchecked(p)
    part("기존 규칙과 모순되는지 도구가 검사하지 못한 요구사항", [f"- {i} {p.reqs[i].get('title', '')} ({why})" for k, why in
         (("sentence", "계약 없이 문장만 있음"), ("apart", "기존 규칙과 같은 출력을 말하지 않음")) for i in gaps[k]])
    part("꼭 결정할 것", (f"- {d['id']} {d['topic']}\n  - 질문: {d['question']}\n  - 지금 정한 것: {d['choice']}" for d in by[1]))
    part("이렇게 정했습니다. 다르면 알려 주세요", map(line, by[2]))
    if by[3] and spot > 0:
        some = random.Random("|".join(d["id"] for d in by[3])).sample(by[3], min(spot, len(by[3])))
        out += [f"## 기록만 한 것 {len(by[3])}개 가운데 무작위 {len(some)}개", *map(line, sorted(some, key=by[3].index)), ""]
    part("목적이 맞나요?", (f"- {x['id']} {x['text']}" for x in p.goals() if x.get("status") == confirm.OPEN))
    told = sorted((bool(x.get("text")), n, i) for n, (i, x) in enumerate(p.situations().items()) if x.get("status") == confirm.OPEN)      # those put into words last
    part("이 결과가 맞나요?", (f"- {i} {x.get('text') or str(x.get('given')) + ' → ' + str(x.get('expect'))}" for _, _, i in told for x in [p.situations()[i]]))
    return "\n".join(out).rstrip() or "사람에게 물을 것이 없습니다."


def store_situations(p: Project, new: dict, drop=()):
    """Writes situations to the file of their Spec, and removes those in `drop`."""
    import yaml
    (p.root / "situations").mkdir(exist_ok=True)
    spec = lambda i: re.fullmatch(r"(.+)-S\d+", str(i))[1]
    for s in dict.fromkeys(spec(i) for i in [*new, *drop]):
        f = p.root / "situations" / f"{s}.yaml"
        rows = {**((yaml.safe_load(f.read_text(encoding="utf-8")) if f.exists() else {}) or {}), **{i: x for i, x in new.items() if spec(i) == s}}
        f.write_text(yaml.safe_dump({i: x for i, x in rows.items() if i not in drop}, allow_unicode=True, sort_keys=False, width=200, default_flow_style=None), encoding="utf-8")


def situation_record(p: Project, file: Path, by: str | None, date: str | None) -> int:
    import yaml
    new = yaml.safe_load(file.read_text(encoding="utf-8")) or {}
    specs = {s.id for s in p.specs}
    rows: dict[str, dict] = {}
    old = p.situations()
    for i, x in new.items():
        m = re.fullmatch(r"(.+)-S\d+", str(i))
        if not m or m[1] not in specs:
            print(f"`{i}` must be <spec id>-S<number>")
            return 1
        if not isinstance(x, dict) or not (x.get("expect") or x.get("open")):
            print(f"{i}: `expect` is missing")
            return 1
        row = {k: x[k] for k in ("text", "given", "expect", "open", "note") if x.get(k) or k == "expect"}
        rows[i] = {**row, "status": confirm.APPROVED if by else confirm.OPEN,
                                         **({"by": by} if by else {}), **({"date": date} if by and date else {})}
    for i in rows:
        was = old.get(i) or rows[i]
        if any(was.get(k) != rows[i].get(k) for k in ("given", "expect")):
            print(f"{i} replaces an answer ({was.get('status')}): {was.get('given')} -> {was.get('expect')}")
    store_situations(p, rows)
    print(f"recorded {len(new)} situations")
    return 0


def audit_pack(p: Project, ids, only_open=False) -> str:
    """Source text next to the finished sentences. Contracts are left out: the blind review compares those."""
    from .trace import REASONS
    f = p.root / "private" / "statements.json"
    text = {s["id"]: s["text"] for s in json.loads(f.read_text(encoding="utf-8"))} if f.exists() else {}
    tr, _ = trace.analyse(p)
    exc = p.exclusions()
    todo = {i.where for i in trace.audits(p, tr["forward"])[1]} if only_open else None
    out, shown, told, also = [], {}, set(), []
    for s in p.inventory().get("statements", []):
        sid, sec = s["id"], str(s.get("section"))
        if ids and not any(sid == i or sec == i.lstrip("S") or sec.startswith(i.lstrip("S") + ".") for i in ids):
            continue
        cites = tr["forward"].get(sid, [])
        if (todo is not None and sid not in todo) or not (cites or sid in exc):
            continue
        out.append(f"## {sid} p.{s.get('page')} [{s.get('kw')}]\n{text.get(sid) or s.get('lead')}")
        told.add(sid)
        if sid in exc:
            x = exc[sid]
            out.append(f"  EXCLUDED {x.get('reason')} ({REASONS.get(x.get('reason'), '?')}) {x.get('of', '')} {x.get('note', '')}".rstrip())
        for rid in cites:
            r = p.reqs[rid]
            if rid in shown:
                out.append(f"  {rid}: shown under {shown[rid]}")
                continue
            shown[rid] = sid
            more = [s for s in trace.sources(r) if s != sid]
            also += more
            out.append(f"  {rid} [{r.get('priority')}] {ears.sentence(r.raw)}" + (f"\n    also cites: {', '.join(more)}" if more else "") + (f"\n    derived: {r.get('derived')}" if r.get("derived") else ""))
    lead = {s["id"]: text.get(s["id"]) or s.get("lead") for s in p.inventory().get("statements", [])}
    rest = [f"  {s}: {lead[s]}" for s in dict.fromkeys(also) if s not in told and lead.get(s)]
    out += ["", "ALSO CITED (to judge what a requirement adds; no verdict needed)"] + rest if rest else []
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
            **{k: v[k] for k in ("duties", "added", "note") if v.get(k)}}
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
