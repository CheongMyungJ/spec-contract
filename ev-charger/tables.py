"""Prints every table of REPORT.md and writes the detailed ones to data/*.csv. usage: python3 tables.py   (Python 3 only)"""
import csv, itertools, json
from collections import Counter
from pathlib import Path
H = Path(__file__).resolve().parent; K = H / "key"
B, C = ["B3", "B4", "B5", "B6"], ["C1", "C2", "C3", "C4"]; ALL = B + C; CHECK = ["A1", "B1", "B2"]
load = lambda p: json.loads(p.read_text(encoding="utf-8"))
I = {i["id"]: i for i in load(K / "intent.json")}; T = {t["id"]: t for t in load(K / "tests.json")}
care = load(K / "care.json"); LOG = {a: [json.loads(l) for l in (H / "runs" / a / "log.jsonl").open(encoding="utf-8")] for a in CHECK + ALL}
mean = lambda x: sum(x) / len(x); (H / "data").mkdir(exist_ok=True)


def causes(d):
    names = {v: k for k, v in load(d / "names.json").items()}
    return [(names[r["team"]], r["request"], g["intents"]) for r in load(d / "final.json" if (d / "final.json").exists() else d / "agreed.json") for g in r["groups"]]


def table(title, head, rows):
    print(f"\n### {title}\n\n| " + " | ".join(head) + " |\n|" + "---|" * len(head)); [print("| " + " | ".join(str(c) for c in r) + " |") for r in rows]


def save(name, head, rows):
    with (H / "data" / name).open("w", newline="", encoding="utf-8-sig") as f:
        w = csv.writer(f); w.writerow(head); w.writerows(rows)


def perm(n):
    v = [n[a] for a in ALL]; d = mean(v[:4]) - mean(v[4:])
    ds = [mean([v[i] for i in range(8) if i not in s]) - mean([v[i] for i in s]) for s in itertools.combinations(range(8), 4)]
    return d, sum(x >= d - 1e-9 for x in ds) / len(ds), sum(x <= d + 1e-9 for x in ds) / len(ds)


def line(name, f):
    n = Counter(a for a, k, i in G if f(a, k, i)); d, pc, pb = perm({a: n[a] for a in ALL})
    return [name, ", ".join(str(n[a]) for a in B), f"{mean([n[a] for a in B]):.2f}", ", ".join(str(n[a]) for a in C), f"{mean([n[a] for a in C]):.2f}", f"{pc:.0%}", f"{pb:.0%}"]


G = causes(H / "judge-cause"); FAIR = ("B3", "C1", "C3", "C4")
grade = {a: {x["stage"]: x for x in LOG[a] if x["label"].endswith("-grade-0")} for a in LOG}
dev = [(a, k, i) for a in ALL for k, g in sorted(grade[a].items()) for i in g["broken"]]

# 1. main measure
table("주 지표와 순열 검정", ["세는 법", "B", "B 평균", "C", "C 평균", "C가 이만큼 적을 확률", "B가 이만큼 적을 확률"], [
    line("**원인 단위 (주 지표)**", lambda a, k, i: 1),
    line("24시간 시험의 흠을 뺀 것", lambda a, k, i: not (i == ["I7-8"] and a in FAIR)),
    line("안전과 관계있는 것", lambda a, k, i: any(I[x].get("harm") == "safety" for x in i)),
    line("앞 요청을 깨뜨린 것", lambda a, k, i: all(I[x]["stage"] < k for x in i)),
    line("1~5번 요청", lambda a, k, i: k <= 5), line("6~10번 요청", lambda a, k, i: k > 5)])
table("요청별 원인 수 (4번 합계)", ["세트"] + [str(k) for k in range(1, 11)] + ["합계"], [[s] + [sum(a in r and q == k for a, q, i in G) for k in range(1, 11)] + [sum(a in r for a, q, i in G)] for s, r in (("B", B), ("C", C))])

# 2. what kind of intents
new = {a: [i for x, k, i in dev if x == a and I[i]["stage"] == k] for a in ALL}
src = lambda i: (lambda f: care.get(f if isinstance(f, str) else (f or [None])[0], "-"))(I[i].get("from"))
rows = []
for name, f, vals in (("요청문에", lambda i: I[i]["kind"], (("stated", "그대로 적힌 것"), ("implied", "읽으면 짐작되는 것"), ("unstated", "적히지 않은 것"))),
                      ("틀리면", lambda i: I[i].get("harm", "normal"), (("safety", "위험하거나 기기가 상함"), ("normal", "불편하거나 항의가 옴"), ("minor", "사소함"))),
                      ("담당자에게", src, (("must", "꼭 이렇게여야 함"), ("mind", "다르면 말함")))):
    for v, t in vals:
        n = sum(f(i) == v for i in I); b, c = (sum(f(i) == v for a in s for i in new[a]) / 4 for s in (B, C))
        rows.append([f"{name}: {t}", n, f"{b:.2f} ({b / n:.0%})", f"{c:.2f} ({c / n:.0%})"])
table("어떤 의도에서 어긋났나 (새 요청의 의도, 한 번 평균)", ["의도의 성격", "의도 수", "B", "C"], rows)

# 3. why
why = {a: [{(x["request"], x["id"]): x for x in load(H / "judge-why" / f"{a}-{j}.json")} for j in (1, 2)] for a in ALL}
W = {"doc": "문서에는 정해 두었지만 담당자에게 보여 주지 않음", "shown": "묻거나 보여 줬지만 담당자가 바로잡지 않음", "missed": "메시지에도 문서에도 없음", "told": "담당자가 맞게 알려 줬는데 다르게 만듦", "test": "규칙은 맞는데 시험 방식 때문에 떨어짐"}
kind = lambda a, k, i: (lambda w: w[0] if w[0] == w[1] else "split")([j[(k, i)]["why"] for j in why[a]])
cnt = {s: Counter(kind(*d) for d in dev if d[0][0] == s) for s in "BC"}
table("왜 어긋났나 (어긋난 의도)", ["까닭", "B", "C"], [[t, cnt["B"][w], cnt["C"][w]] for w, t in W.items()] + [["두 판정자의 의견이 다름", cnt["B"]["split"], cnt["C"]["split"]], ["합계", sum(cnt["B"].values()), sum(cnt["C"].values())]])

# 4. burden, time, cost
S = {}
for a in LOG:
    L = LOG[a]; q = [x for x in L if x["phase"] == "qa"]; said = {x["label"]: len(x["result"]) for x in L if x["phase"] == "refine"}
    p = {x: (sum(y["wall"] for y in L if y["phase"] == x) / 60, sum(y["cost"] for y in L if y["phase"] == x)) for x in ("refine", "answer", "dev", "fix")}
    S[a] = {"질문과 확인 요청 (개)": sum(x["asked"] for x in q), "담당자가 읽은 글자": sum(said[f"{x['stage']}-refine-{int(x['label'].split('-')[-1]) - 1}"] for x in q if x["asked"]), "담당자가 답한 글자": sum(len(x["answer"]) for x in q),
            "정제 시간 (분)": p["refine"][0], "개발 시간 (분)": p["dev"][0], "고침 시간 (분)": p["fix"][0], "전체 시간 (분)": sum(v[0] for v in p.values()),
            "정제 비용 (달러)": p["refine"][1], "개발 비용 (달러)": p["dev"][1], "고침 비용 (달러)": p["fix"][1], "전체 비용 (달러)": sum(v[1] for v in p.values())}
fmt = lambda v: f"{v:,.0f}"
table("사람의 부담, 시간, 비용", ["", *B, "B 평균", *C, "C 평균", "C ÷ B"], [[m, *(fmt(S[a][m]) for a in B), fmt(mean([S[a][m] for a in B])), *(fmt(S[a][m]) for a in C), fmt(mean([S[a][m] for a in C])), f"{mean([S[a][m] for a in C]) / mean([S[a][m] for a in B]):.1f}배"] for m in S["B3"]])
per = lambda a, k, f: sum(x.get(f) or 0 for x in LOG[a] if x["stage"] == k)
table("요청별 시간 (분)", ["", *map(str, range(1, 11))], [["B 평균"] + [fmt(mean([per(a, k, "wall") / 60 for a in B])) for k in range(1, 11)], ["C1 (다른 C와 겹치지 않음)"] + [fmt(per("C1", k, "wall") / 60) for k in range(1, 11)], ["C 평균"] + [fmt(mean([per(a, k, "wall") / 60 for a in C])) for k in range(1, 11)]])
table("요청별 비용 (달러)", ["", *map(str, range(1, 11))], [[s + " 평균"] + [f"{mean([per(a, k, 'cost') for a in r]):.1f}" for k in range(1, 11)] for s, r in (("B", B), ("C", C))])

# 5. difficulty check
P = causes(H / "judge-cause-check"); table("난이도 확인", ["", *CHECK], [["어긋난 의도", *(sum(len(g["broken"]) for g in grade[a].values()) for a in CHECK)], ["어긋난 원인", *(sum(x == a for x, k, i in P) for a in CHECK)], *([m, *(fmt(S[a][m]) for a in CHECK)] for m in ("질문과 확인 요청 (개)", "전체 시간 (분)", "전체 비용 (달러)"))])

# 6. raw: which run departed from which intent
MARK = {"doc": "문", "shown": "보", "missed": "못", "told": "들", "test": "시", "split": "?"}; ids = sorted({(int(i[1:].split("-")[0]), int(i.split("-")[1]), i) for a, k, i in dev})
rows = []
for *_, i in ids:
    cell = {a: " ".join(MARK[kind(a, k, i)] + (f"({k})" if k != I[i]["stage"] else "") for x, k, j in dev if x == a and j == i) for a in ALL}
    rows.append([i, I[i]["text"], *(cell[a] for a in ALL), sum(bool(cell[a]) for a in ALL)])
table("어긋난 의도와 실행", ["ID", "담당자의 뜻", *ALL, "실행 수"], rows)

save("deviations.csv", ["실행", "요청", "의도", "담당자의 뜻", "피해", "신고", "실제 동작", "까닭 1", "까닭 2", "설명", "근거"], [
    [a, k, i, I[i]["text"], I[i].get("harm", "normal"), " / ".join(T[t]["report"] for t in grade[a][k]["failed"] if T[t]["intents"][0] == i), " / ".join(b["msg"] for t, b in grade[a][k]["failed"].items() if T[t]["intents"][0] == i),
     *(j[(k, i)]["why"] for j in why[a]), why[a][0][(k, i)]["note"], why[a][0][(k, i)]["quote"]] for a, k, i in dev])
save("requests.csv", ["실행", "요청", "정제(분)", "개발(분)", "고침(분)", "전체(분)", "비용(달러)", "질문과 확인", "답변 횟수", "시험", "떨어진 시험", "어긋난 의도", "고친 뒤 남은 시험", "최종 검사"], [
    [a, k, *(round(sum(x["wall"] for x in LOG[a] if x["stage"] == k and x["phase"] == p) / 60, 1) for p in ("refine", "dev", "fix")), round(per(a, k, "wall") / 60, 1), round(per(a, k, "cost"), 2), per(a, k, "asked"),
     sum(x["phase"] == "qa" and x["asked"] > 0 for x in LOG[a] if x["stage"] == k), g["ran"], g["failed_n"], " ".join(g["broken"]), [x for x in LOG[a] if x["stage"] == k and x["phase"] == "grade"][-1]["failed_n"],
     " ".join(sum((x["gate"] for x in LOG[a] if x["stage"] == k and x["phase"] == "gate"), []))] for a in LOG for k, g in sorted(grade[a].items())])
save("talks.csv", ["실행", "요청", "차례", "누가", "글"], [[a, x["stage"], x["label"], "팀" if x["phase"] == "refine" else "담당자", x["result"] if x["phase"] == "refine" else x["answer"]] for a in LOG for x in LOG[a] if x["phase"] == "refine" or x["phase"] == "qa" and x["answer"]])
save("intents.csv", ["ID", "요청", "담당자의 뜻", "요청문에", "피해", "담당자의 마음"], [[i, x["stage"], x["text"], x["kind"], x.get("harm", "normal"), src(i)] for i, x in I.items()])

table("실행별, 요청별 기록", ["실행", "요청", "시간(분)", "비용(달러)", "질문과 확인", "떨어진 시험", "어긋난 의도"], [
    [a, k, fmt(per(a, k, "wall") / 60), f"{per(a, k, 'cost'):.1f}", per(a, k, "asked"), f"{g['failed_n']}/{g['ran']}", ", ".join(g["broken"]) or "없음"] for a in LOG for k, g in sorted(grade[a].items())])
cs = Counter(a for a, k, i in G + P)
save("runs.csv", ["실행", "어긋난 원인", *S["B3"]], [[a, cs[a], *(round(v, 2) for v in S[a].values())] for a in LOG])
