"""Makes the tables of the model comparison in REPORT.md from the files in this folder. usage: python3 tables.py"""
import csv, json
from math import comb
from pathlib import Path
H = Path(__file__).resolve().parent; load = lambda p: json.loads((H / p).read_text(encoding="utf-8"))
NAME = {"reference": "기준 모델", "previous": "이전 세대 모델", "middle": "중간 모델", "small": "소형 모델"}; M = list(NAME); REST = M[1:]
A = list(csv.DictReader(open(H / "data/answers.csv", encoding="utf-8"))); P = load("hard/problems.json"); IDS = [p["id"] for p in P]; HARD = {(a["model"], a["problem"]): a for a in A if a["set"] != "easy"}; EASY = {(a["model"], a["problem"]): a for a in A if a["set"] == "easy"}; KEYS = sorted({i for _, i in EASY if i[0] != "N"})
def sign(p, q): n = p + q; return sum(comb(n, k) for k in range(p, n + 1)) / 2 ** n if n else 1
def pct(p): return "100%" if p == 1 else "0.1% 미만" if p < .001 else f"{100 * p:.1f}%"
def table(name, head, rows): print(f"### {name}\n\n| " + " | ".join(head) + " |\n|" + "---|" * len(head)); [print("| " + " | ".join(map(str, r)) + " |") for r in rows]; print()
def found(S, w, ids): return [int(S[w, i]["found"]) for i in ids]
def worse(a, b): return sign(sum(x > y for x, y in zip(a, b)), sum(x < y for x, y in zip(a, b)))
def line(name, S, ids, cell=None):
    b = found(S, "reference", ids) if cell is None else cell("reference", ids); L = {w: found(S, w, ids) if cell is None else cell(w, ids) for w in REST}
    return [name, f"**{sum(b)}**"] + [f"{sum(L[w])} ({pct(worse(b, L[w]))})" for w in REST]
outside = lambda w, ids: [int(HARD[w, i]["outside_judge"] == "found") for i in ids]
three = [p["id"] for p in P if sum(r["needed_by_both"] for r in p["rules"]) >= 3]; new = [p["id"] for p in P if p["set"] == "main"]; other = [p["id"] for p in P if p["author"] == "outside-1"]
head = ["", *NAME.values()]
table("모델별로 찾은 모순", head, [line("**쉬운 문제 24개**", EASY, KEYS), line("**어려운 문제 24개**", HARD, IDS)])
table("어려운 문제를 나누어 본 결과", head, [line("외부 모델이 채점한 결과 (24개)", HARD, IDS, outside), line(f"꼭 필요한 규칙이 3개 이상인 문제 ({len(three)}개)", HARD, three), line(f"나중에 더한 문제 ({len(new)}개)", HARD, new), line(f"외부 모델이 만든 문제 ({len(other)}개)", HARD, other)])
KIND = {"A": ("합산", "시간, 개수, 용량을 더하면 한도를 넘는다"), "B": ("사슬", "한 규칙의 결과가 다음 규칙의 조건이 된다"), "C": ("겹침", "두 작업이 특정한 순서로 겹칠 때만 생긴다"), "D": ("보이는 값", "보고, 기록, 알림이 실제와 어긋난다")}
table("구조별로 찾은 모순", ["구조", "내용", "문제", *NAME.values()], [[n, d, len(q := [i for i in IDS if i[0] == k]), *(sum(found(HARD, w, q)) for w in M)] for k, (n, d) in KIND.items()])
full = lambda a: a["key_files"] == a["key_files_opened"]
table("놓친 답과 연 파일", head, [["정답 규칙이 있는 파일을 연 비율", *(f"{100 * sum(int(HARD[w, i]['key_files_opened']) for i in IDS) / sum(int(HARD[w, i]['key_files']) for i in IDS):.0f}%" for w in M)], ["놓친 문제", *(24 - sum(found(HARD, w, IDS)) for w in M)], ["그중 일부 파일을 열지 않음", *(sum(HARD[w, i]["found"] == "0" and not full(HARD[w, i]) for i in IDS) for w in M)], ["그중 모두 열고도 연결하지 못함", *(sum(HARD[w, i]["found"] == "0" and full(HARD[w, i]) for i in IDS) for w in M)]])
C = load("hard/grading/claims.json"); n = lambda w, i, k="checkers": sum(x["who"] == w and x["id"] == i and x[k] == "false" for x in C); Q = [x for x in load("hard/grading/real-merged.json") if not x["is_key"]]; by = {(x["id"], x["n"]): x["who"] for x in C}
def false_line(name, f, ids, show): b = [f("reference", i) for i in ids]; return [name, f"**{show(sum(b))}**"] + [f"{show(sum(f(w, i) for i in ids))} ({pct(worse([f(w, i) for i in ids], b))})" for w in REST]
c1, c2 = ({x["n"]: x["verdict"] for x in load(f"easy/grading/claims-checker{j}.json")} for j in (1, 2)); a1, a2 = ({x["n"]: x["verdict"] for x in load(f"easy/grading/claims-again-checker{j}.json")} for j in (1, 2))
E = [x for x in load("easy/grading/claims.json") if c1[x["n"]] == c2[x["n"]] == "false"] + [x for x in load("easy/grading/claims-again.json") if x["who"] == "reference" and a1[x["n"]] == a2[x["n"]] == "false"]; ALL = sorted({i for _, i in EASY})
table("모델별 지적의 정확도", head, [false_line("쉬운 문제: 틀린 지적 (요청 32개)", lambda w, i: sum(x["who"] == w and x["id"] == i for x in E) / 2, ALL, lambda v: f"{v:.1f}건"), false_line("어려운 문제: 틀린 지적 (요청 24개)", n, IDS, lambda v: f"{v}건"), ["어려운 문제: 지적 중 틀린 비율", *(f"{100 * sum(n(w, i) for i in IDS) / sum(x['who'] == w for x in C):.0f}%" for w in M)], [f"어려운 문제: 숨긴 것 말고 찾은 진짜 모순 ({len(Q)}가지 중)", *(sum(any(by[k["id"], m] == w for m in k["ns"]) for k in Q) for w in M)]])
hd = lambda w, *k: sum(EASY[w, i]["handling"] in k for i in KEYS); table("찾은 뒤의 처리 (쉬운 문제)", head, [[t, *(hd(w, k) for w in M)] for t, k in (("먼저 물었다", "ask"), ("정하고 확인을 청했다", "decide_confirm"), ("정하고 알리기만 했다", "decide_tell"))])
mean = lambda S, w, ids, k: sum(float(S[w, i][k]) for i in ids) / len(ids)
table("모델별 비용과 시간", head, [[f"{t}: 비용 / 시간", *(f"${mean(S, w, ids, 'cost'):.2f} / {mean(S, w, ids, 'seconds'):.0f}초" for w in M)] for t, S, ids in (("쉬운 문제", EASY, ALL), ("어려운 문제", HARD, IDS))] + [["어려운 문제: 도구 호출", *(f"{mean(HARD, w, IDS, 'tool_calls'):.0f}번" for w in M)]])
K = load("data/cost.json"); part = {"problems": "문제 만들기", "review": "문제 검토", "filter": "난이도 거르기", "runs": "실행", "grading": "채점과 확인"}; v = lambda s, k: K[s].get(k, 0); S3 = ("easy", "hard-pilot", "hard-main")
table("모델 비교의 비용", ["", "쉬운 문제 (96회)", "어려운 문제 8개 (32회)", "어려운 문제 16개 추가 (64회)", "합계"], [[t, *(f"${v(s, k):.0f}" if v(s, k) else "-" for s in S3), f"${sum(v(s, k) for s in S3):.0f}"] for k, t in part.items()] + [["**합계**", *(f"**${sum(K[s].values()):.0f}**" for s in S3), f"**${sum(sum(K[s].values()) for s in S3):.0f}**"]])
W = {"found": "찾음", "asked": "묻기만 함", "doc_only": "문서만 고침", "near": "주제만 언급", "no": "언급 없음"}
table("쉬운 문제의 답변별 결과", ["문제", *NAME.values()], [[i, *(W[EASY[w, i]["level"]] + (" (못 찾은 것으로 셈)" if EASY[w, i]["level"] == "found" and EASY[w, i]["found"] == "0" else "") for w in M)] for i in KEYS])
table("어려운 문제의 답변별 결과", ["문제", "만든 모델", "필요한 규칙", *NAME.values()], [[p["id"], "외부" if p["author"] == "outside-1" else "기준", sum(r["needed_by_both"] for r in p["rules"]), *(f"[{W[HARD[w, p['id']]['level']]}](model-comparison/hard/runs/{w}/{p['id']}/message.md)" for w in M)] for p in P])
print("### 어려운 문제의 요청문\n")
for k, (nm, d) in KIND.items():
    L = [p for p in P if p["structure"] == k]; print(f"<details><summary>{nm}: {d} ({len(L)}개)</summary>\n")
    for p in L:
        print(f"**{p['id']}**\n\n> {p['request']}\n")
        for r in p["rules"]: print(f"- 규칙 [{r['file']}](qa-document/document/{r['file']}) \"{r['heading'].strip('# ').strip()}\"" + ("" if r["needed_by_both"] else " (꼭 필요한지 검토자의 판단이 갈림)"))
        print(f"- 부딪치는 상황: {' '.join(p['situation'].split())}\n- 이유: {' '.join(p['why'].split())}\n")
    print("</details>\n")
