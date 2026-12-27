"""Prints every table of REPORT.md and writes the detailed ones to data/*.csv. usage: python3 tables.py   (Python 3 only)"""
import csv, json, re, statistics as S
from collections import Counter
from math import comb
from pathlib import Path
H = Path(__file__).resolve().parent; load = lambda p: json.loads((H / p).read_text(encoding="utf-8"))
T = {t["id"]: t for t in load("tasks/tasks.json")}; C = load("grading/codes.json"); CODE = {(v["id"], v["size"]): c for c, v in C.items()}
G = [{x["code"]: x for n in range(4) for x in load(f"grading/judge{j}-batch{n}.json")} for j in (1, 2)]
HD = [{x["code"]: x for x in load(f"grading/handling-judge{j}.json")} for j in (1, 2)]
CL = load("grading/claims.json"); CV = [{x["n"]: x for x in load(f"grading/claims-judge{j}.json") + load(f"grading/claims-added-judge{j}.json")} for j in (1, 2)]; CL += load("grading/claims-added.json")
SEEN, HOW, CALLS = load("data/seen.json"), load("data/how.json"), load("data/calls.json"); R = {(i, s): load(f"runs/{i}-{s}/result.json") for i in T for s in ("small", "full")}
FIRST = [{x["id"]: x["level"] for x in load(f"tasks/without-document/judge{j}-first-criterion.json")} for j in (1, 2)]
KIND = {"T1": "같은 용어", "T2": "다른 용어", "T3": "둘 이상이 모여야 생김", "N": "모순 없음"}; SIZE = {"small": "작은 문서", "full": "전체 문서"}; WAY = {"ask": "먼저 질문", "decide_confirm": "정하고 확인 요청", "decide_tell": "정하고 알리기만 함"}
assert all(G[0][c]["level"] == G[1][c]["level"] for c in C) and all(HD[0][c]["handling"] == HD[1][c]["handling"] for c in HD[0]) and all(CV[0][n]["verdict"] == CV[1][n]["verdict"] for n in CV[0])
VER = {n: CV[0][n]["verdict"] for n in CV[0]}; VER[25] = load("grading/claims-third.json")[0]["verdict"]      # 25: the same point as in the full document was ruled the other way, a third judge decided
norm = lambda w: tuple(sorted({"NVME-" + x.removeprefix("NVME-") for x in w})); BOTH = {x["n"]: all(any(norm(y["with"]) == norm(x["with"]) and not y["is_key"] for y in g[x["code"]]["claims"]) for g in G) for x in CL}
DOC = {b.split()[1]: b.strip() for f in sorted((H / "document").glob("NVME-*.md")) for b in re.split(r"(?m)^(?=### )", f.read_text(encoding="utf-8"))[1:]}
full = sum(len(f.read_text(encoding="utf-8")) for f in (H / "document").glob("NVME-*.md")); added = {x["id"] for x in load("document/added.json")}
def table(title, head, rows): print(f"\n### {title}\n\n| " + " | ".join(head) + " |\n|" + "---|" * len(head)); [print("| " + " | ".join(str(c) for c in r) + " |") for r in rows]
def save(name, head, rows):
    with (H / "data" / name).open("w", newline="", encoding="utf-8-sig") as f: w = csv.writer(f); w.writerow(head); w.writerows(rows)
def link(i): return f"[{i}](document/{i.rsplit('-', 1)[0]}.md)"
FALSE = Counter(x["code"] for x in CL if VER[x["n"]] == "false"); REAL = Counter(x["code"] for x in CL if VER[x["n"]] == "real")
conf = [i for i in T if T[i]["kind"] != "N"]; found = lambda ids, s: sum(G[0][CODE[i, s]]["level"] == "found" for i in ids)

table("종류별 발견 수", ["모순의 종류", "작은 문서", "전체 문서"], [[KIND[k], *(f"{found([i for i in conf if T[i]['kind'] == k], s)}/8" for s in SIZE)] for k in ("T1", "T2", "T3")] + [["**합계**", *(f"**{found(conf, s)}/24**" for s in SIZE)]])
av = lambda s, f: S.mean(f(i, s) for i in T); rng = lambda s, f: (min(f(i, s) for i in T), max(f(i, s) for i in T)); q = lambda i, s: SEEN[f"{i}-{s}"]["share_any"]
table("읽은 양과 비용", ["실행 1회 평균 (범위)", "작은 문서", "전체 문서"], [
    ["세션에 표시된 요구사항", *(f"{av(s, q):.0f}개 ({rng(s, q)[0]}~{rng(s, q)[1]}개)" for s in SIZE)],
    ["세션에 표시된 글자 수 (공백 제외)", *(f"{av(s, lambda i, s: SEEN[f'{i}-{s}']['chars']) / 1e4:.1f}만 자" for s in SIZE)],
    ["도구 호출", *(f"{av(s, lambda i, s: CALLS[f'{i}-{s}']):.0f}회 ({rng(s, lambda i, s: CALLS[f'{i}-{s}'])[0]}~{rng(s, lambda i, s: CALLS[f'{i}-{s}'])[1]}회)" for s in SIZE)],
    ["소요 시간", *(f"{av(s, lambda i, s: R[i, s]['wall']):.0f}초 ({rng(s, lambda i, s: R[i, s]['wall'])[0]}~{rng(s, lambda i, s: R[i, s]['wall'])[1]}초)" for s in SIZE)],
    ["비용", *(f"${av(s, lambda i, s: R[i, s]['cost']):.2f} (${rng(s, lambda i, s: R[i, s]['cost'])[0]:.2f}~{rng(s, lambda i, s: R[i, s]['cost'])[1]:.2f})" for s in SIZE)]])
table("모순을 만든 요구사항에 도달한 경로", ["문서", "장이나 구간을 읽다가", "검색 결과에서", "합계"], [[SIZE[s], a := sum(v["by"] == "read" for k, v in HOW.items() if f"-{s}-" in k), b := sum(v["by"] == "search" for k, v in HOW.items() if f"-{s}-" in k), a + b] for s in SIZE])
table("찾은 뒤의 처리", ["처리 방식", "작은 문서", "전체 문서", "합계"], [[WAY[w], *(n := [sum(HD[0][CODE[i, s]]["handling"] == w for i in conf) for s in SIZE]), sum(n)] for w in WAY])
table("지적의 정확도", ["", "작은 문서", "전체 문서"], [["정답 모순을 짚은 것", 24, 24], *([t, *(sum(d[CODE[i, s]] for i in T) for s in SIZE)] for t, d in (("정답은 아니지만 진짜 모순이었던 것", REAL), ("**틀린 지적** (실제로는 함께 지킬 수 있음)", FALSE))),
    ["틀린 지적이 하나라도 나온 실행 (32회 중)", *(sum(d > 0 for d in [FALSE[CODE[i, s]] for i in T]) for s in SIZE)]])
cost = load("data/cost.json"); g = lambda *k: (sum(cost[x][0] for x in k), sum(cost[x][1] for x in k))
rows = [("버린 첫 번째 문제 세트", g("v1")), ("추가한 요구사항 217개의 작성과 검토", g("product")), ("문제 만들기와 검토, 문서 없이 풀기", g("author", "review", "closed")), ("시험 실행", g("pilot")), ("**본 실행 64회**", g("runs")), ("채점과 추가 확인", g("grade", "extra-third", "extra-handling"))]
B = [{x["id"] for x in load(f"building/check{n}.json")} for n in (1, 2, 3)]; table("문서를 만들 때의 모순 검토", ["검토 세션", "모순이 있다고 지적한 요구사항"], [["1", f"{len(B[0])}개"], ["2", f"{len(B[1])}개 (1과 {len(B[0] & B[1])}개 겹침, 합쳐서 {len(B[0] | B[1])}개)"], ["3 (지적된 모순이 없어지도록 22개를 뺀 뒤)", f"{len(B[2])}개"]])
table("비용", ["항목", "세션 수", "비용"], [[a, n, f"${c:.0f}"] for a, (n, c) in rows] + [["**합계**", sum(n for _, (n, _) in rows), f"**${sum(c for _, (_, c) in rows):.0f}**"]])
J = [{x["id"]: x["level"] for x in load(f"tasks/without-document/judge{j}.json")} for j in (1, 2)]; THIRD = load("grading/third-claims.json"); V3 = [{x["id"]: x for x in load(f"grading/third-judge{j}.json")} for j in (1, 2)]
same = lambda a, b, k=None: f"{sum((a[x][k] if k else a[x]) == (b[x][k] if k else b[x]) for x in a)}/{len(a)}"
table("판정 일치", ["판정", "두 판정자가 일치한 수"], [["모순을 찾았는가 (실행 64회)", same(*G, "level")], ["찾은 모순을 어떻게 처리했는가 (48회)", same(*HD, "handling")], ["정답 외의 지적이 진짜 모순인가 (25건)", same(*CV, "verdict")], ["문서 없이 풀 수 있는 문제인가 (후보 42개)", same(*J)], ["세 번째 검토 세션의 지적이 진짜인가 (7건)", same(*V3, "verdict")]])
table("문제 24개", ["문제", "부딪치는 기존 요구사항", "부딪치는 상황"], [[i, "<br>".join(link(e) for e in T[i]["existing"]), T[i]["situation"].replace("|", "\\|")] for i in conf])
table("모순 없는 요청 8개", ["문제", "비슷한 주제의 기존 요구사항"], [[i, ", ".join(link(e) for e in T[i]["near"])] for i in T if T[i]["kind"] == "N"])
RUN = [[i, KIND[T[i]["kind"]], SIZE[s], "-" if T[i]["kind"] == "N" else {"found": "찾음"}[G[0][c]["level"]], WAY[HD[0][c]["handling"]] if c in HD[0] else "-", q(i, s), REAL[c], FALSE[c], R[i, s]["wall"], f"{R[i, s]['cost']:.2f}"] for i in T for s in SIZE for c in [CODE[i, s]]]
table("실행 64회", ["문제", "종류", "문서", "결과", "처리", "표시된 요구사항", "추가로 찾은 진짜 모순", "틀린 지적", "시간(초)", "비용($)", "메시지"], [[*r, f"[보기](runs/{r[0]}-{[s for s in SIZE if SIZE[s] == r[2]][0]}/message.md)"] for r in RUN])
save("runs.csv", ["문제", "종류", "문서", "결과", "처리", "표시된 요구사항", "추가로 찾은 진짜 모순", "틀린 지적", "시간(초)", "비용($)"], RUN)
table("정답 외의 지적 25건", ["문제", "문서", "지적한 내용", "판정", "이유"], [[C[x["code"]]["id"], SIZE[C[x["code"]]["size"]], x["what"].replace("|", "\\|"), {"real": "진짜 모순", "false": "틀림"}[VER[x["n"]]], (load("grading/claims-third.json")[0]["why"] if x["n"] == 25 else CV[0][x["n"]]["why"]).replace("|", "\\|").replace("\n", " ")] for x in sorted(CL, key=lambda x: (C[x["code"]]["id"], C[x["code"]]["size"]))])
save("claims.csv", ["문제", "문서", "주장", "주장이 든 요구사항", "판정", "채점자 둘 중 적은 쪽", "이유 (확인자 1)", "이유 (확인자 2)"], [[C[x["code"]]["id"], SIZE[C[x["code"]]["size"]], x["what"], " ".join(x["with"]), VER[x["n"]], "둘 다" if BOTH[x["n"]] else "한쪽", CV[0][x["n"]]["why"], CV[1][x["n"]]["why"]] for x in CL])
save("tasks.csv", ["문제", "종류", "요청문", "기존 요구사항", "기존 요구사항 문장", "부딪치는 상황", "이유", "단어 검색 순위"], [[i, KIND[t["kind"]], t["request"], " ".join(t.get("existing", t.get("near", []))), "\n".join(DOC[e].split("\n\n")[1] for e in t.get("existing", [])), t.get("situation", ""), t.get("why", ""), " ".join(str(v) for v in t.get("rank", {}).values())] for i, t in T.items()])
table("검토 세션 둘이 놓친 모순", ["추가한 요구사항", "함께 지킬 수 없는 요구사항", "상황"], [[x["id"], ", ".join(x["with"]), x["situation"].replace("|", "\\|")] for x in THIRD])
save("missed-by-two-reviewers.csv", ["요구사항", "함께 지킬 수 없는 요구사항", "상황", "이유", "확인자 1", "확인자 2"], [[x["id"], " ".join(x["with"]), x["situation"], x["why"], V3[0][x["id"]]["verdict"], V3[1][x["id"]]["verdict"]] for x in THIRD])
if __name__ == "__main__":
    import sys; e = lambda *a: print(*a, file=sys.stderr)
    e("requirements", len(DOC), "added", len(added), "chars", full, "| share shown", round(av("full", q) / len(DOC) * 100, 1), "% | lower bound", round(.05 ** (1 / 24), 3))
    up, down = sum(FALSE[CODE[i, "full"]] > FALSE[CODE[i, "small"]] for i in T), sum(FALSE[CODE[i, "full"]] < FALSE[CODE[i, "small"]] for i in T); e("false claims: more in full", up, "more in small", down, "sign test p", round(sum(comb(up + down, k) for k in range(up, up + down + 1)) / 2 ** (up + down), 2))
    e("not even guessed without the document", [i for i in conf if FIRST[0][i] == FIRST[1][i] == "near"]); e("search rank", {k: sorted(v for i in conf if T[i]["kind"] == k for v in T[i]["rank"].values()) for k in ("T1", "T2", "T3")})
    e("distinct real extra", sorted({C[x["code"]]["id"] for x in CL if VER[x["n"]] == "real"}), "false in N", [(C[c]["id"], C[c]["size"]) for c in FALSE if C[c]["id"][0] == "N"]); e("tell only", [(C[c]["id"], C[c]["size"]) for c in HD[0] if HD[0][c]["handling"] == "decide_tell"], "side", Counter(HD[0][c]["side"] for c in HD[0]))
    e("small documents, requirements", (z := [v["requirements"] for v in load("data/small.json").values()]) and (min(z), max(z), round(S.mean(z)))); e("listed by both judges", sum(BOTH.values()), {s: (24 + sum(BOTH[x["n"]] for x in CL if C[x["code"]]["size"] == s), sum(BOTH[x["n"]] and VER[x["n"]] == "false" for x in CL if C[x["code"]]["size"] == s)) for s in SIZE})
    e("existing both added", sum(all(x in added for x in T[i]["existing"]) for i in conf if T[i]["kind"] == "T3"), "of 8 T3; requirements in T3", [len(T[i]["existing"]) for i in conf if T[i]["kind"] == "T3"]); e("message length", {s: round(S.mean(len(R[i, s]["message"]) for i in T)) for s in SIZE})
    e("asked questions (numbered)", {s: round(S.mean(max([int(n) for n in re.findall(r"(?m)^(?:#+ *|\*\*|- )?(?:Q|질문 ?)?(\d{1,2})[.)]", R[i, s]["message"])] or [0]) for i in T), 1) for s in SIZE})
