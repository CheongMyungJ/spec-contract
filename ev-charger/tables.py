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
table("의도 불일치 건수와 순열 검정", ["집계 기준", "B", "B 평균", "C", "C 평균", "p값 (C가 더 적음)", "p값 (B가 더 적음)"], [
    line("**전체 의도 불일치 (핵심 지표)**", lambda a, k, i: 1),
    line("24시간 만료 테스트의 문제 제외", lambda a, k, i: not (i == ["I7-8"] and a in FAIR)),
    line("안전과 관련된 것", lambda a, k, i: any(I[x].get("harm") == "safety" for x in i)),
    line("기존 동작이 깨진 것 (회귀)", lambda a, k, i: all(I[x]["stage"] < k for x in i)),
    line("1~5번 요청", lambda a, k, i: k <= 5), line("6~10번 요청", lambda a, k, i: k > 5)])
table("요청별 의도 불일치 건수 (4회 합계)", ["방식"] + [str(k) for k in range(1, 11)] + ["합계"], [[s] + [sum(a in r and q == k for a, q, i in G) for k in range(1, 11)] + [sum(a in r for a, q, i in G)] for s, r in (("B", B), ("C", C))])

# 1b. the ten planted conflicts: raised before the code was written, and the behaviours that depend on them in the first code
PLANT = [d["id"] for d in load(K / "decisions.json") if d.get("conflict")]; frm = lambda i: (lambda f: [f] if isinstance(f, str) else f or [])(I[i].get("from"))
PI = {i for i in I if set(frm(i)) & set(PLANT)}; team = load(H / "judge-found" / "names.json"); found = Counter(r["team"] for r in load(H / "judge-found" / "found.json") if r["raised"] == "yes")
ok = lambda a: f"{len(PI) - len({i for g in grade[a].values() for i in g['broken'] if i in PI})}/{len(PI)}"
table("요구사항 충돌", ["", "A1", *ALL], [[f"구현 전에 PO에게 알린 충돌 ({len(PLANT)}개 중)", "질문 불가", *(f"{found[team[a]]}/{len(PLANT)}" for a in ALL)], [f"첫 구현에서 통과한 관련 기대 동작 ({len(PI)}개 중)", ok("A1"), *(ok(a) for a in ALL)]])

# 2. what kind of intents
new = {a: [i for x, k, i in dev if x == a and I[i]["stage"] == k] for a in ALL}
src = lambda i: (lambda f: care.get(f if isinstance(f, str) else (f or [None])[0], "-"))(I[i].get("from"))
rows = []
for name, f, vals in (("요청문", lambda i: I[i]["kind"], (("stated", "명시됨"), ("implied", "문맥에서 추론 가능"), ("unstated", "적혀 있지 않음"))),
                      ("실패 시 영향", lambda i: I[i].get("harm", "normal"), (("safety", "안전 문제나 기기 손상"), ("normal", "사용자 불편이나 항의"), ("minor", "경미함"))),
                      ("PO 중요도", src, (("must", "반드시 지켜야 함"), ("mind", "다르면 지적할 사항")))):
    for v, t in vals:
        n = sum(f(i) == v for i in I); b, c = (sum(f(i) == v for a in s for i in new[a]) / 4 for s in (B, C))
        rows.append([f"{name}: {t}", n, f"{b:.2f} ({b / n:.0%})", f"{c:.2f} ({c / n:.0%})"])
table("실패한 기대 동작의 분류 (실행 1회 평균)", ["분류", "전체 개수", "B 실패", "C 실패"], rows)

OPT = {d["id"]: {o["key"]: o["weight"] for o in d["options"]} for d in load(K / "decisions.json")}; PICK = load(K / "picks.json")
drawn = lambda i: (lambda f: "no" if not f else "top" if OPT[f][PICK[f]] == max(OPT[f].values()) else "other")(I[i].get("from")); rows = []
for v, t in (("no", "추첨하지 않음 (대부분 요청문에 명시되거나 추론 가능)"), ("top", "추첨: 가장 흔한 답이 뽑힘"), ("other", "추첨: 덜 흔한 답이 뽑힘")):
    n = sum(drawn(i) == v for i in I); b, c = (sum(drawn(i) == v for a in s for i in new[a]) / 4 for s in (B, C))
    rows.append([t, n, f"{b:.2f} ({b / n:.0%})", f"{c:.2f} ({c / n:.0%})"])
table("정답을 정한 방법과 실패 (실행 1회 평균)", ["정답을 정한 방법", "전체 개수", "B 실패", "C 실패"], rows)

# 3. why
why = {a: [{(x["request"], x["id"]): x for x in load(H / "judge-why" / f"{a}-{j}.json")} for j in (1, 2)] for a in ALL}
W = {"doc": "① **공유하지 않은 결정:** 문서에 정해 두고 PO에게 알리지 않음", "shown": "② **PO가 지적하지 않음:** 질문하거나 보여 주었지만 PO가 바로잡지 않음", "missed": "③ **분석 누락:** 메시지에도 문서에도 없음", "told": "④ **잘못 반영:** PO가 맞게 알려 주었지만 다르게 문서화하거나 구현함", "test": "⑤ **테스트 문제:** 규칙은 맞지만 테스트 방식 때문에 실패함"}
kind = lambda a, k, i: (lambda w: w[0] if w[0] == w[1] else "split")([j[(k, i)]["why"] for j in why[a]])
cnt = {s: Counter(kind(*d) for d in dev if d[0][0] == s) for s in "BC"}
table("실패 원인", ["원인", "B", "C"], [[t, cnt["B"][w], cnt["C"][w]] for w, t in W.items()] + [["? 평가자 의견 불일치", cnt["B"]["split"], cnt["C"]["split"]], ["합계", sum(cnt["B"].values()), sum(cnt["C"].values())]])

big = {w: "의도와 다르게 정함 (대부분 요청문에 적혀 있지 않은 부분)" for w in ("doc", "shown", "missed")} | {"told": "요청자가 맞게 알려 주었지만 문서나 코드에 다르게 반영함", "test": "규칙은 맞지만 테스트 방식 때문에 실패함"}   # the judges' split votes are all between doc, shown and missed
part = {s: Counter((lambda g: g.pop() if len(g) == 1 else "?")({big[j[(k, i)]["why"]] for j in why[a]}) for a, k, i in dev if a[0] == s) for s in "BC"}; assert not part["B"]["?"] + part["C"]["?"]
table("의도 불일치의 내용", ["기대와 다르게 동작한 이유", "B (4회)", "C (4회)", "합계"], [[t, part["B"][t], part["C"][t], part["B"][t] + part["C"][t]] for t in dict.fromkeys(big.values())] + [["합계", len([d for d in dev if d[0][0] == "B"]), len([d for d in dev if d[0][0] == "C"]), len(dev)]])

# 4. burden, time, cost
S = {}
for a in LOG:
    L = LOG[a]; q = [x for x in L if x["phase"] == "qa"]; said = {x["label"]: len(x["result"]) for x in L if x["phase"] == "refine"}
    p = {x: (sum(y["wall"] for y in L if y["phase"] == x) / 60, sum(y["cost"] for y in L if y["phase"] == x)) for x in ("refine", "answer", "dev", "fix")}
    S[a] = {"질문·확인 요청 (개)": sum(x["asked"] for x in q), "PO가 읽은 글자 수": sum(said[f"{x['stage']}-refine-{int(x['label'].split('-')[-1]) - 1}"] for x in q if x["asked"]), "PO가 답한 글자 수": sum(len(x["answer"]) for x in q),
            "분석 시간 (분)": p["refine"][0], "구현 시간 (분)": p["dev"][0], "버그 수정 시간 (분)": p["fix"][0], "전체 시간 (분)": sum(v[0] for v in p.values()),
            "분석 비용 (달러)": p["refine"][1], "구현 비용 (달러)": p["dev"][1], "버그 수정 비용 (달러)": p["fix"][1], "전체 비용 (달러)": sum(v[1] for v in p.values())}
fmt = lambda v: f"{v:,.0f}"
table("PO의 부담, 시간, 비용", ["", *B, "B 평균", *C, "C 평균", "C ÷ B"], [[m, *(fmt(S[a][m]) for a in B), fmt(mean([S[a][m] for a in B])), *(fmt(S[a][m]) for a in C), fmt(mean([S[a][m] for a in C])), f"{mean([S[a][m] for a in C]) / mean([S[a][m] for a in B]):.1f}배"] for m in S["B3"]])
per = lambda a, k, f: sum(x.get(f) or 0 for x in LOG[a] if x["stage"] == k)
table("요청별 처리 시간 (분)", ["", *map(str, range(1, 11))], [["B 평균"] + [fmt(mean([per(a, k, "wall") / 60 for a in B])) for k in range(1, 11)], ["C1 (다른 C와 겹치지 않은 실행)"] + [fmt(per("C1", k, "wall") / 60) for k in range(1, 11)], ["C 평균"] + [fmt(mean([per(a, k, "wall") / 60 for a in C])) for k in range(1, 11)]])
table("요청별 비용 (달러)", ["", *map(str, range(1, 11))], [[s + " 평균"] + [f"{mean([per(a, k, 'cost') for a in r]):.1f}" for k in range(1, 11)] for s, r in (("B", B), ("C", C))])

# 5. difficulty check
P = causes(H / "judge-cause-check"); table("사전 실행", ["", *CHECK], [["실패한 기대 동작", *(sum(len(g["broken"]) for g in grade[a].values()) for a in CHECK)], ["의도 불일치 건수", *(sum(x == a for x, k, i in P) for a in CHECK)], *([m, *(fmt(S[a][m]) for a in CHECK)] for m in ("질문·확인 요청 (개)", "전체 시간 (분)", "전체 비용 (달러)"))])

# 6. raw: which run departed from which intent
MARK = {"doc": "①", "shown": "②", "missed": "③", "told": "④", "test": "⑤", "split": "?"}; ids = sorted({(int(i[1:].split("-")[0]), int(i.split("-")[1]), i) for a, k, i in dev})
rows = []
for *_, i in ids:
    cell = {a: " ".join(MARK[kind(a, k, i)] + (f"({k})" if k != I[i]["stage"] else "") for x, k, j in dev if x == a and j == i) for a in ALL}
    rows.append([i, I[i]["text"], *(cell[a] for a in ALL), sum(bool(cell[a]) for a in ALL)])
table("실행별로 실패한 기대 동작", ["ID", "기대 동작", *ALL, "합계"], rows)

save("deviations.csv", ["실행", "요청", "ID", "기대 동작", "실패 시 영향", "버그 리포트", "실제 동작", "원인 (평가자 1)", "원인 (평가자 2)", "설명", "근거"], [
    [a, k, i, I[i]["text"], I[i].get("harm", "normal"), " / ".join(T[t]["report"] for t in grade[a][k]["failed"] if T[t]["intents"][0] == i), " / ".join(b["msg"] for t, b in grade[a][k]["failed"].items() if T[t]["intents"][0] == i),
     *(j[(k, i)]["why"] for j in why[a]), why[a][0][(k, i)]["note"], why[a][0][(k, i)]["quote"]] for a, k, i in dev])
save("requests.csv", ["실행", "요청", "분석(분)", "구현(분)", "버그 수정(분)", "전체(분)", "비용(달러)", "질문·확인 요청", "답변 횟수", "테스트", "실패한 테스트", "실패한 기대 동작", "버그 수정 후 남은 실패", "최종 검증"], [
    [a, k, *(round(sum(x["wall"] for x in LOG[a] if x["stage"] == k and x["phase"] == p) / 60, 1) for p in ("refine", "dev", "fix")), round(per(a, k, "wall") / 60, 1), round(per(a, k, "cost"), 2), per(a, k, "asked"),
     sum(x["phase"] == "qa" and x["asked"] > 0 for x in LOG[a] if x["stage"] == k), g["ran"], g["failed_n"], " ".join(g["broken"]), [x for x in LOG[a] if x["stage"] == k and x["phase"] == "grade"][-1]["failed_n"],
     " ".join(sum((x["gate"] for x in LOG[a] if x["stage"] == k and x["phase"] == "gate"), []))] for a in LOG for k, g in sorted(grade[a].items())])
save("talks.csv", ["실행", "요청", "단계", "작성자", "메시지"], [[a, x["stage"], x["label"], "분석 세션" if x["phase"] == "refine" else "PO", x["result"] if x["phase"] == "refine" else x["answer"]] for a in LOG for x in LOG[a] if x["phase"] == "refine" or x["phase"] == "qa" and x["answer"]])
save("intents.csv", ["ID", "요청", "기대 동작", "요청문", "실패 시 영향", "PO 중요도"], [[i, x["stage"], x["text"], x["kind"], x.get("harm", "normal"), src(i)] for i, x in I.items()])

table("실행별·요청별 기록", ["실행", "요청", "시간(분)", "비용(달러)", "질문·확인 요청", "실패/전체 테스트", "실패한 기대 동작"], [
    [a, k, fmt(per(a, k, "wall") / 60), f"{per(a, k, 'cost'):.1f}", per(a, k, "asked"), f"{g['failed_n']}/{g['ran']}", ", ".join(g["broken"]) or "없음"] for a in LOG for k, g in sorted(grade[a].items())])
cs = Counter(a for a, k, i in G + P)
save("runs.csv", ["실행", "의도 불일치", *S["B3"]], [[a, cs[a], *(round(v, 2) for v in S[a].values())] for a in LOG])
