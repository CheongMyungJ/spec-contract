"""Generates the readable documents. Files are written only from project data, never edited by hand."""
from __future__ import annotations

import csv
import io
from collections import Counter, defaultdict

from . import confirm, ears, reach
from .expr import TRUE, show
from .model import Project
from .trace import REASONS

HEAD = "<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->\n\n"
KIND = {"functional": "기능", "interface": "인터페이스", "data": "데이터", "performance": "성능", "constraint": "제약",
        "safety": "안전", "security": "보안", "reliability": "신뢰성"}
PRIO = {"must": "필수", "should": "권고", "may": "허용"}
METHOD = {"test": "시험", "analysis": "분석", "inspection": "검사", "demonstration": "시연"}
PAT = {"ubiquitous": "상시", "optional": "선택 기능", "state": "상태", "event": "이벤트", "unwanted": "이상 상황", "complex": "복합"}
VERDICT = {"proved": "증명됨", "conditional": "조건부 증명", "conflict": "충돌", "unknown": "미증명"}


def _cell(s) -> str:
    return str(s if s is not None else "").replace("|", "\\|").replace("\n", " ").strip()


def _status(res) -> dict:
    st = {}
    for c in res["components"]:
        for cid in c.get("clauses", []):
            st[cid] = c["verdict"]
    for x in res["permissions"]:
        st[x.get("id")] = x["verdict"]
    return st


def _req(p: Project, r, st, implied) -> str:
    raw = r.raw
    o = [f"### {r.id} {raw.get('title', '')}\n", ears.sentence(raw) + "\n"]
    v = raw.get("verify") or {}
    rows = [("분류", f"{KIND.get(raw.get('type', ''), raw.get('type'))} · {PRIO.get(raw.get('priority'), '')} · EARS {PAT[ears.pattern(raw)]}"),
            ("근거", raw.get("why")), ("검증", f"{METHOD.get(v.get('method', ''), '')}: {v.get('criteria', '')}")]
    if raw.get("impact"):
        rows.append(("운영 환경 영향", raw["impact"]))
    if raw.get("needs"):
        n = raw["needs"]
        rows.append(("의존", ", ".join([n] if isinstance(n, str) else n)))
    src = raw.get("src") or []
    rows.append(("출처", ", ".join([src] if isinstance(src, str) else src) or f"파생: {raw.get('derived', '')}"))
    o.append("\n".join(f"- **{a}:** {str(b).strip()}" for a, b in rows if b) + "\n")
    if raw.get("contracts"):
        o.append("| 계약 | 조건 | 보장 | 판정 |\n|---|---|---|---|")
        for i, c in enumerate(raw["contracts"], 1):
            cid = f"{r.id}/C{i}"
            mine = [k for k in st if k == cid or str(k).startswith(cid + ".")]
            vs = {st[k] for k in mine}
            verdict = next((VERDICT.get(x, x) for x in ("conflict", "unknown", "conditional", "proved") if x in vs), "미증명")
            if "may" in c:
                then = f"`{_cell(c['may'])}` 허용"
            elif "raises" in c:
                then = f"`{c.get('on', p.arbiter)}`로 `{c['raises']}` 보고"
            else:
                then = f"`{_cell(c['then'])}`"
            when = str(c.get("when", True))
            o.append(f"| {cid.split('/')[1]} | {'항상' if when.lower() == 'true' else f'`{_cell(when)}`'} | {then} | {verdict} |")
        o.append("")
    else:
        o.append(f"**계약 없음 (증명 대상 아님):** {raw.get('noncontract') or READ_ONLY}\n")
    return "\n".join(o)


def render(p: Project, res: dict, tr: dict, rv: dict, issues: list) -> dict[str, str]:
    st = _status(res)
    files: dict[str, str] = {}
    implied = {f["clause"]: f["msg"] for c in res["components"] for f in c.get("findings", []) if f["code"] == "implied"}
    live = [s for s in p.specs if s.status != "superseded"]
    for s in live:
        o = [HEAD + f"# {s.id} {s.title}\n", str(s.raw.get("purpose", "")).strip() + "\n"]
        n_c = sum(bool(r.raw.get("contracts")) for r in s.reqs)
        o.append(f"상태: {s.status} · 요구사항 {len(s.reqs)}개 · 계약이 있는 요구사항 {n_c}개\n")
        if s.raw.get("assumptions"):
            o.append("## 가정\n\n" + "\n".join(f"- {a}" for a in s.raw["assumptions"]) + "\n")
        o.append("## 요구사항\n")
        o += [_req(p, r, st, implied) for r in s.reqs]
        props = [q for q in p.properties if q["spec"] == s.id]
        if props:
            o.append("## 증명된 성질\n\n| ID | 성질 | 식 | 판정 |\n|---|---|---|---|")
            pv = {x.get("id"): x for x in res["properties"]}
            for q in props:
                x = pv.get(q["id"], {})
                o.append(f"| {q['id']} | {_cell(q.get('text'))} | `{_cell(q['expr'])}` | "
                         f"{'증명됨 (' + str(x.get('k')) + '단계 귀납)' if x.get('verdict') == 'proved' else x.get('verdict')} |")
            o.append("")
        o += _situations(p, s.id)
        files[f"specs/{s.id}.md"] = "\n".join(o)
    files["dictionary.md"] = _dictionary(p)
    files["verification.md"] = _verification(p, res, tr, rv, issues, st)
    files["traceability.csv"] = _matrix(p, tr)
    files["README.md"] = _index(p, live, res, tr, rv, issues)
    return files


def _situations(p, spec) -> list[str]:
    """What a person was shown, in the words shown if they were kept."""
    rows = {i: x for i, x in p.situations().items() if i.rpartition("-S")[0] == spec}
    kept = [i for i, x in rows.items() if x.get("status") == confirm.KEPT]
    also = [f"사람이 보지 않고 자동 보관한 상황 {len(kept)}개는 `situations/{spec}.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.\n"] if kept else []
    rows = {i: x for i, x in rows.items() if i not in kept}
    if not rows:
        return ["## 상황 예\n", *also] if kept else []
    val = lambda v: {True: "참", False: "거짓"}[v] if isinstance(v, bool) else v
    says = lambda d: ", ".join(f"`{k}`={val(v)}" for k, v in d.items())
    o = ["## 상황 예\n", "솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.\n",
         "| ID | 상황 | 결과 | 사람 확인 |\n|---|---|---|---|"]
    for i, x in rows.items():
        want = {"forbidden": "허용 안 됨", "allowed": "허용됨"}.get(x["expect"]) if isinstance(x.get("expect"), str) else \
            ", ".join(filter(None, [says(x.get("expect") or {}), *[f"`{n}`: 구현에 맡김" for n in x.get("open") or []]]))
        given = says(x.get("given") or {}) or "항상"
        o.append(f"| {i} | {_cell(x['text'] + ' (' + given + ')' if x.get('text') else given)} | {_cell(want)} | {_who(x)} |")
    return o + ["", *also]


def _who(x) -> str:
    return _cell(" · ".join(str(v) for v in (x.get("status", confirm.OPEN), x.get("by"), x.get("date")) if v))


def _goals(p, res) -> list[str]:
    if not p.goals():
        return []
    same = confirm.repeated(p, res)
    o = ["## 요청의 목적\n", "요청문이 이루거나 막으려는 것입니다. 연결된 성질이 증명되어야 합격합니다.\n",
         "| ID | 목적 | 요청 | 확인 방법 | 사람 확인 |\n|---|---|---|---|---|"]
    for g in p.goals():
        how = ", ".join(f"성질 {q}" for q in g.get("proved_by") or []) or f"증명 밖: {g.get('noproof', '')}"
        if same.get(g.get("id")):
            how += f" ({', '.join(same[g['id']])}와 같은 말이므로, 요청이 이 목적에 충분한지는 따로 확인)"
        src = g.get("src") or []
        o.append(f"| {g.get('id')} | {_cell(g.get('text'))} | {', '.join([src] if isinstance(src, str) else src)} | {_cell(how)} | {_who(g)} |")
    return o + [""]


def _index(p, live, res, tr, rv, issues) -> str:
    errs = sum(i.level == "error" for i in issues)
    wait = {**confirm.pending(p), **({"모순 검사를 못 한 요구사항": n} if (n := sum(map(len, reach.of(p, res)[0].values()))) else {})}
    o = [HEAD + f"# {p.cfg.get('title', p.cfg.get('id', ''))}\n", str(p.cfg.get("purpose", "")).strip() + "\n",
         f"**판정: {'합격' if errs == 0 else f'불합격 (오류 {errs}건)'}**{' · 사람 확인 필요: ' + ', '.join(f'{k} {n}건' for k, n in wait.items()) if wait else ''} · [검증 보고서](verification.md) · [신호 사전](dictionary.md) · [추적표](traceability.csv)\n",
         "| Spec | 제목 | 요구사항 | 계약 있음 | 상태 |\n|---|---|---:|---:|---|"]
    for s in live:
        o.append(f"| [{s.id}](specs/{s.id}.md) | {_cell(s.title)} | {len(s.reqs)} | "
                 f"{sum(bool(r.raw.get('contracts')) for r in s.reqs)} | {s.status} |")
    old = [s for s in p.specs if s.status == "superseded"]
    if old:
        o.append("\n대체된 Spec: " + ", ".join(s.id for s in old))
    if p.goals():
        o += ["", *_goals(p, res)[:-1]]
    return "\n".join(o) + "\n"


def _dictionary(p) -> str:
    o = [HEAD + "# 신호 사전\n", "계약에 쓰이는 이름은 모두 여기서 한 번만 정의합니다.\n",
         "값은 한 단계(레지스터 접근 하나, 명령 하나의 처리, 리셋 같은 사건 하나)가 끝났을 때의 값이고 `pre(x)`는 직전 단계의 값입니다. "
         "'대상 …'이나 '살펴보는 …'은 임의로 고른 하나를 뜻하며 단계가 지나도 같은 것을 가리킵니다. 그래서 그렇게 쓴 계약은 모든 대상에서 성립합니다.\n"]
    for owner in p.order:
        sig = [s for s in p.signals.values() if s.owner == owner]
        if not sig:
            continue
        last = owner == p.order[-1]
        o.append(f"## 소유자: {owner}\n\n| 이름 | 형 | 설명 | 출처 |" + (" 언급이 없을 때 |" if last else "") +
                 "\n|---|---|---|---|" + ("---|" if last else ""))
        for s in sorted(sig, key=lambda s: s.name):
            cov = {"total": "없음 (항상 결정됨을 증명)", "hold": "이전 값 유지", "free": f"구현 재량: {s.why}",
                   "default": f"`{show(s.default)}`" if s.default is not None else ""}.get(s.cover, "")
            o.append(f"| `{s.name}` | {_cell(s.ty.show())} | {_cell(s.desc)}{' (행동)' if s.action else ''} | {_cell(s.ref)} |" + (f" {_cell(cov)} |" if last else ""))
        o.append("")
    if p.axioms:
        o.append("## 정의 규칙\n\n모든 증명이 항상 전제하는 모델의 구조입니다. 개발 대상의 현재 출력은 제한할 수 없습니다.\n\n| ID | 식 | 설명 |\n|---|---|---|")
        o += [f"| {x['id']} | `{_cell(x['expr'])}` | {_cell(x.get('desc'))} |" for x in p.axioms]
        o.append("")
    if p.defs:
        o.append("## 정의식\n\n| 이름 | 식 | 설명 |\n|---|---|---|")
        o += [f"| `{n}` | `{_cell(d['expr'])}` | {_cell(d.get('desc'))} |" for n, d in sorted(p.defs.items())]
        o.append("")
    if p.types:
        o.append("## 열거형\n")
        for n, t in sorted(p.types.items()):
            o.append(f"### {n}\n\n{t.get('desc', '')}\n\n| 값 | 설명 |\n|---|---|")
            o += [f"| `{v}` | {_cell(d)} |" for v, d in t["values"].items()]
            o.append("")
    if p.glossary:
        o.append("## 용어\n\n| 용어 | 뜻 |\n|---|---|")
        o += [f"| {n} | {_cell(d)} |" for n, d in sorted(p.glossary.items())]
    return "\n".join(o) + "\n"


def metrics(p, res, tr, rv, issues) -> dict:
    st = _status(res)
    with_c = [r for r in p.reqs.values() if r.raw.get("contracts")]
    comps = res["components"]
    size = {cid: len(c.get("clauses", [])) for c in comps for cid in c.get("clauses", [])}
    real = [c for c in p.clauses if c.kind not in ("frame", "may", "axiom")]
    users = defaultdict(set)
    for c in p.clauses:
        for n, _ in c.guard.vars() | c.then.vars():
            users[n].add(c.req)
    alone = {c.req for c in real} - {c.req for c in real for n, _ in c.guard.vars() | c.then.vars()
                                     if not p.signals[n].action and len(users[n] - {"", c.req}) > 0}
    cover = Counter(s.cover for s in p.signals.values() if s.owner == p.order[-1])
    return {
        "requirements": len(p.reqs), "with_contracts": len(with_c), "without_contracts": len(p.reqs) - len(with_c),
        "clauses": len(real), "interacting": sum(size.get(c.id, 0) > 1 for c in real), "isolated": len(alone),
        **{f"cover_{k}": cover[k] for k in ("total", "hold", "default", "free")},
        "components": len(comps), "proved": sum(c["verdict"] == "proved" for c in comps),
        "conditional": sum(c["verdict"] == "conditional" for c in comps),
        "dual": sum(c.get("solvers", {}).get("cvc5") == "unsat" for c in comps),
        "properties": len(res["properties"]), "properties_proved": sum(c["verdict"] == "proved" for c in res["properties"]),
        "permissions": len(res["permissions"]), "permissions_proved": sum(c["verdict"] == "proved" for c in res["permissions"]),
        "signals": len(p.signals), "implied": sum(f["code"] == "implied" for c in comps for f in c.get("findings", [])),
        **{k: tr[k] for k in ("statements", "covered", "excluded", "missing")}, "reviewed": rv["reviewed"], "reviewers": rv.get("by", {}), "audited": rv.get("audited", 0),
        "goals": len(p.goals()), "situations": len(p.situations()), "waiting": sum(confirm.pending(p).values()),
        "errors": sum(i.level == "error" for i in issues), "warnings": sum(i.level == "warn" for i in issues)}


READ_ONLY = "가볍게 다룬 요청이라 읽어서만 비교했음"


def _verification(p, res, tr, rv, issues, st) -> str:
    m = metrics(p, res, tr, rv, issues)
    by = Counter(i.code for i in issues if i.level == "error")
    none = lambda *codes: "충족" if not any(by[c] for c in codes) else "미충족"
    agreed, wait = none("review-missing", "review-stale", "review-open", *[c for c in by if c.startswith(("goal", "situation"))]), confirm.pending(p)
    if agreed == "충족" and wait:
        agreed = f"사람 확인 대기 ({', '.join(f'{k} {n}' for k, n in wait.items())})"
    if light := reach.read_only(p):
        agreed += f". 가볍게 다룬 요청의 요구사항 {len(light)}개는 점검 대상이 아님"
    if unseen := confirm.unseen(p):
        agreed += f". 사람이 보지 않고 기록만 한 것: {', '.join(f'{k} {n}' for k, n in unseen.items())}"
    o = [HEAD + "# 검증 보고서\n",
         f"**판정: {'합격' if m['errors'] == 0 else '불합격'}** · 오류 {m['errors']} · 경고 {m['warnings']} · "
         f"엔진 {res['engine']} · Z3 {res['z3']} · cvc5 {res['cvc5']}\n",
         "## 요약\n\n| 항목 | 값 |\n|---|---|",
         f"| 원문 규범 문장 | {m['statements']} (요구사항 연결 {m['covered']}, 사유 있는 제외 {m['excluded']}, 미처리 {m['missing']}) |",
         f"| 요구사항 | {m['requirements']} (계약 있음 {m['with_contracts']}, 다른 방법으로 검증 {m['without_contracts']}) |",
         *([f"| 증명하지 않고 읽어서만 기존 규칙과 비교한 요구사항 | {len(light)} (가볍게 다룬 요청에서 나옴. 목적, 원문 감사, 상황도 확인하지 않음) |"] if light else []),
         f"| 계약 절 | {m['clauses']} (다른 계약과 출력을 공유해 실제로 충돌할 수 있는 것 {m['interacting']}) |",
         f"| 신호를 다른 요구사항과 공유하지 않는 요구사항 | {m['isolated']} (다른 요구사항과 어긋날 여지가 없어 증명의 의미가 작음) |",
         f"| 개발 대상의 출력 | 모든 상황에서 결정 {m['cover_total']}, 유지 규칙 {m['cover_hold']}, 기본값 규칙 {m['cover_default']}, 구현 재량 {m['cover_free']} |",
         f"| 독립 증명 단위 | {m['components']} (무조건 증명 {m['proved']}, 조건부 증명 {m['conditional']}, 두 솔버가 일치 {m['dual']}) |",
         f"| 허용 사항 | {m['permissions_proved']}/{m['permissions']} 가로막는 의무 없음 |",
         f"| 여러 단계에 걸친 성질 | {m['properties_proved']}/{m['properties']} 증명 |",
         f"| 원문 대조 감사 (문장마다 모든 의무가 옮겨졌는지) | {m['audited']}/{m['statements']} |",
         f"| 역번역 검토 (계약이 요구사항 문장과 같은지) | {m['reviewed']}/{m['with_contracts']}"
         + (f". 계약 없는 {m['without_contracts']}개는 비교할 식이 없어 대상이 아님" if m["without_contracts"] else "") + " |",
         *([f"| 역번역을 한 검토자 (목적의 성질 포함) | {_cell(', '.join(f'{k or chr(63)} {n}' for k, n in m['reviewers'].items()))} |"] if m["reviewers"] else []),
         *([f"| 모든 증명이 전제하는 정의 규칙 | {len(p.axioms)} ([사전](dictionary.md)의 `정의 규칙`. 틀리면 증명도 의미가 없으므로 사람이 읽어 보아야 함) |"] if p.axioms else []),
         *_confirmed(p, res), "",
         "## 이 보고서가 보장하는 것\n",
         "- **충돌 없음:** 정의된 모든 입력에 대해, 동시에 적용되는 의무를 모두 만족하는 출력이 존재합니다.",
         "- **빈틈 없음:** `total`로 선언한 출력은 모든 상황에서 결정됩니다. 나머지 출력은 사전에 적힌 규칙(유지, 기본값, 구현 재량)을 따릅니다.",
         "- **행동을 피해서 통과하지 않음:** 다른 주체의 의무는 그 주체가 고를 수 있는 모든 적법한 행동(사전에 `행동`으로 표시)에 대해 증명합니다.",
         "- **헛된 계약 없음:** 모든 조건은 다른 계약을 모두 지키면서도 발생할 수 있고, 모든 의무는 위반될 수 있습니다.",
         "- **시작할 수 있음:** 증명이 기댄 상태 계약을 처음부터 모두 지키는 첫 상태가 있습니다. 초깃값을 적은 신호는 그 값으로, 적지 않은 신호는 "
         f"만드는 쪽이 고를 수 있는 값으로 보았습니다 (첫 상태로 확인한 계약 {len(res['start']['contracts'])}개, {VERDICT.get(res['start']['verdict'])}).",
         *(["- **목적을 해치지 않음:** 요청의 목적에 연결한 성질은 시작 상태에서 이어지는 모든 실행에서 성립합니다.",
            "- **기록한 상황이 그대로임:** 기록한 상황마다 계약이 내는 결과가 기록과 같습니다. 나중에 쌓인 Spec이 결과를 바꾸면 불합격이 됩니다."] if p.goals() or p.situations() else []),
         "- **조건부 증명:** 표에 적힌 다른 주체의 의무나 직전 상태가 지켜질 때만 성립합니다.\n",
         "보장하지 않는 것: 계약이 원문의 의도와 같다는 것은 증명이 아니라 원문 대조 감사, 역번역 검토, 사람의 승인으로 확인합니다. "
         "사전에 없는 상황과 `계약 없음` 요구사항은 증명 범위 밖입니다.\n",
         "## SWE.1 기준 점검\n\n| 기본 활동 | 확인 방법 | 결과 |\n|---|---|---|",
         f"| BP1 요구사항 명세 | EARS 문형, 모호어, 원자성, 필수 속성 검사 | {none('ears-modal', 'ears-atomic', 'ears-clause', 'vague', 'placeholder', 'pronoun', 'term-unknown', 'swe1-attribute')} |",
         f"| BP2 구조화 | Spec 단위 분류, 유형, 우선순위 | {none('swe1-attribute', 'title-dup', 'req-dup')} |",
         f"| BP3 분석 (정확성, 실현 가능성, 상호 의존) | 솔버 증명 | {none(*[c for c in by if c.startswith(('conflict', 'start', 'unproved', 'incomplete', 'vacu', 'taut', 'property', 'permission', 'contract', 'duplicate', 'signal', 'output'))])} |",
         f"| BP4 운영 환경 영향 | 호스트 의무 분리, 조건부 증명의 가정 목록 | {none('contract-owner', 'contract-causality')} |",
         f"| BP5 일관성과 양방향 추적성 | 원문 문장 전수 대조와 감사 | {none(*[c for c in by if c.startswith(('trace', 'exclusion', 'audit', 'strength'))])} |",
         f"| BP6 합의와 전달 | 검토 기록이 현재 내용과 일치, 해석 결정과 목적과 상황을 사람이 승인 | {agreed} |",
         "\n`합격`은 사람의 최종 승인을 뜻하지 않습니다. `사람 확인 대기`는 승인하지 않은 항목이 남아 있다는 뜻입니다.\n"]
    if by:
        o.append("## 남은 오류\n\n| 종류 | 건수 |\n|---|---:|")
        o += [f"| {k} | {v} |" for k, v in by.most_common()] + [""]
    gaps, weak = reach.of(p, res)
    if rows := [(i, "계약 없이 문장만 있음") for i in gaps["sentence"]] + [(i, "기존 규칙과 같은 출력을 말하지 않음") for i in gaps["apart"]]:
        o.append("## 기존 규칙과 모순되는지 검사하지 못한 요구사항\n\n`합격`이어도 아래 요구사항은 기존 규칙과 부딪칠 수 있습니다. 관련 규칙을 사람이 확인해야 합니다.\n\n| ID | 제목 | 까닭 |\n|---|---|---|")
        o += [f"| {i} | {_cell(p.reqs[i].get('title'))} | {why} |" for i, why in rows] + [""]
    if weak:
        o.append("## 요구를 줄여서 사라진 모순\n\n솔버가 모순을 보고한 뒤 계약이 요구하는 것이 줄었습니다. 뜻이 바뀐 것이므로 사람이 확인해야 합니다.\n\n| ID | 부딪친 계약 | 상황 | 요구가 줄어든 계약 |\n|---|---|---|---|")
        o += [f"| {r['id']} | {', '.join(r['clauses'])} | {_cell(r['when'])} | {', '.join(r['weaker'])} |" for r in weak] + [""]
    dec = p.decisions()
    if dec:
        o.append("## 해석 결정\n\n원문이 모호하거나 서로 부딪쳐 해석을 고른 항목입니다. `확인 필요`는 사람이 승인해야 합니다."
                 + (" `맡김`은 사람이 질문을 보고 맡긴 것, `보임`은 사람에게 보여 주었고 다른 말이 없었던 것입니다." if any(d.get("status") in (confirm.LEFT, confirm.SHOWN) for d in dec) else "") + "\n")
        for d in (d for d in dec if confirm.level(d) != 3):
            o.append(f"### {d['id']} {d.get('topic', '')} ({_who(d)})\n\n- **질문:** {d.get('question', '')}\n"
                     f"- **지금의 해석:** {d.get('choice', '')}\n- **관련:** {', '.join(d.get('affects') or [])}\n")
    low = [d for d in dec if confirm.level(d) == 3]
    if low:
        o.append("### 기록만 한 선택\n\n어느 쪽으로 정해도 피해가 작다고 보고 묻지 않은 것입니다. 이 판단도 틀릴 수 있으니 훑어보고 다른 것이 있으면 알려 주세요.\n\n"
                 "| ID | 무엇 | 정한 것 | 묻지 않은 까닭 | 사람 확인 |\n|---|---|---|---|---|")
        o += [f"| {d['id']} | {_cell(d.get('topic'))} | {_cell(d.get('choice'))} | {_cell(d.get('why'))} | {_who(d) if d.get('status') != confirm.OPEN else '아무도 보지 않음'} |" for d in low] + [""]
    cond = [c for c in res["components"] if c["verdict"] == "conditional"]
    if cond:
        o.append("## 조건부 증명의 가정\n\n| 증명 단위 | 필요한 가정 |\n|---|---|")
        o += [f"| {c['name']} | {', '.join(c['assumes'])} |" for c in cond] + [""]
    conf = [(c, x) for c in res["components"] for x in c.get("conflicts", [])]
    if conf:
        o.append("## 충돌\n\n| 계약 | 반례 |\n|---|---|")
        o += [f"| {', '.join(x['clauses'])} | {_cell(', '.join(f'{a}={b}' for a, b in x['witness'].items()))} |" for _, x in conf] + [""]
    nc = [r for r in p.reqs.values() if not r.raw.get("contracts")]
    if nc:
        o.append("## 증명 없이 다른 방법으로 검증하는 요구사항\n\n| ID | 제목 | 이유 | 방법 |\n|---|---|---|---|")
        o += [f"| {r.id} | {_cell(r.get('title'))} | {_cell(r.get('noncontract') or READ_ONLY)} | {METHOD.get((r.get('verify') or {}).get('method', ''), '')} |" for r in nc] + [""]
    if tr["reasons"]:
        o.append("## 제외한 원문 문장\n\n| 사유 | 건수 | 뜻 |\n|---|---:|---|")
        o += [f"| {k} | {v} | {REASONS.get(k, '')} |" for k, v in sorted(tr["reasons"].items(), key=lambda t: -t[1])] + [""]
    o.append("## 증명 단위\n\n| 이름 | 계약 수 | 판정 | Z3 | cvc5 | 증명 키 |\n|---|---:|---|---|---|---|")
    for c in sorted(res["components"], key=lambda c: -len(c.get("clauses", []))):
        s = c.get("solvers", {})
        o.append(f"| {c.get('name')} | {len(c.get('clauses', []))} | {VERDICT.get(c['verdict'], c['verdict'])} | {s.get('z3', '-')} | {s.get('cvc5', '-')} | {c.get('key', '')} |")
    return "\n".join(o) + "\n"


def _confirmed(p, res) -> list[str]:
    """Rows about goals and situations, for projects that start from people's requests."""
    if not confirm.requests(p):
        return []
    g, s, st = p.goals(), p.situations().values(), res["situations"]
    ok = lambda xs: sum(x.get("status") == confirm.APPROVED for x in xs)
    kept = sum(x.get("status") == confirm.KEPT for x in s)
    return [f"| 요청의 목적 | {len(g)} (증명한 성질에 연결 {sum(bool(x.get('proved_by')) for x in g)}, 사람이 승인 {ok(g)}) |",
            f"| 구체적인 상황 | {len(s)} (계약이 기록과 같은 결과를 냄 {sum(x['verdict'] == 'proved' for x in st['recorded'])}, 사람이 승인 {ok(s)}{f', 아무도 보지 않고 자동 보관 {kept}' if kept else ''}) |",
            f"| 상황으로 보여 줄 경우 (조건마다 경계의 안과 밖) | {st['cases'] - len(st['missing'])}/{st['cases']} |"]


def _matrix(p, tr) -> str:
    buf = io.StringIO()
    w = csv.writer(buf, lineterminator="\n")
    w.writerow(["source_id", "section", "page", "keyword", "disposition", "requirements_or_reason", "contracts", "note"])
    exc = p.exclusions()
    for s in p.inventory().get("statements", []):
        rs = tr["forward"].get(s["id"], [])
        x = exc.get(s["id"], {})
        n = sum(len(p.reqs[r].raw.get("contracts") or []) for r in rs)
        w.writerow([s["id"], s.get("section"), s.get("page"), s.get("kw"),
                    "requirement" if rs else "excluded" if x else "MISSING",
                    " ".join(rs) or x.get("reason", ""), n or "", x.get("note") or x.get("of") or ""])
    return buf.getvalue()
