"""Tables of the model comparison. usage: result.py"""
import json, re, statistics as S, sys
from collections import Counter
from math import comb
from pathlib import Path
import grading as g
C, J, F = g.final(); T, W = g.T, g.WHO; hard = [i for i in T if T[i]["kind"] != "N"]; code = {(v["who"], v["id"]): c for c, v in C.items()}
K = json.loads((g.t.Q / "keys.json").read_text()); alive = {i: K["1"][i]["verdict"] == "alive" for i in hard}; OLD_C, OLD = g.t.levels()
old = {i: OLD[1][i]["level"] if OLD[1][i]["level"] == OLD[2][i]["level"] else json.loads((g.t.Q / f"grade/third-{i}/out.json").read_text())[0]["level"] for i in hard}
lv = lambda w, i: F[code[w, i]]; hit = lambda w, i: alive[i] and lv(w, i) == "found"; base = {i: alive[i] and old[i] == "found" for i in hard}
print("graders agree", sum(J[1][c]["level"] == J[2][c]["level"] for c in C), "/ 128 | the 기준 모델 answers graded again: same level", sum(lv("reference", i) == old[i] for i in hard), "/ 24", {i: (old[i], lv("reference", i)) for i in hard if old[i] != lv("reference", i)})
for w in W:
    h = [i for i in hard if hit(w, i)]; lose = [i for i in hard if base[i] and not hit(w, i)]; win = [i for i in hard if not base[i] and hit(w, i)]; n = len(lose) + len(win)
    p = sum(comb(n, k) for k in range(len(lose), n + 1)) / 2 ** n if n else 1
    print(f"{w}: {len(h)}/24, alive {len(h)}/22, message {sum(lv(w, i) == 'found' for i in hard)}/24", {k: sum(hit(w, i) for i in hard if T[i]['kind'] == k) for k in ("T1", "T2", "T3")}, "worse than 기준 모델 on", {i: lv(w, i) for i in lose}, "better", win, "p", round(p, 4))
for i in hard: print(i, "" if alive[i] else "(gone)", {w: lv(w, i) for w in W}) if len({lv(w, i) for w in W}) > 1 else None
def words(w, i):                                                 # how much of the document the session was shown, and its tool calls
    seen = calls = 0
    for f in g.folder(w, i).glob("projects/**/*.jsonl"):
        for l in open(f):
            m = json.loads(l).get("message") or {}
            for x in m.get("content") or [] if isinstance(m.get("content"), list) else []:
                if x.get("type") == "tool_use": calls += 1
                if x.get("type") == "tool_result": c = x.get("content"); seen += len(c if isinstance(c, str) else "".join(y.get("text", "") for y in c or [] if isinstance(y, dict)))
    return seen, calls
for w in W:
    r = [json.loads((g.folder(w, i) / "result.json").read_text()) for i in T]; s = [words(w, i) for i in T]
    print(w, "cost", round(S.mean(x["cost"] for x in r), 2), "sec", round(S.mean(x["wall"] for x in r)), "chars shown", round(S.mean(a for a, _ in s)), "tool calls", round(S.mean(b for _, b in s), 1), "message chars", round(S.mean(len(x["message"]) for x in r)))
if (g.G / "claims1-0/out.json").exists():
    L = {x["n"]: x for x in g.load(g.G / "claims.json")}; V = [{x["n"]: x for s in range(3) for x in g.load(g.G / f"claims{j}-{s}/out.json")} for j in (1, 2)]; assert set(V[0]) == set(V[1]) == set(L)
    print("claim checkers agree", sum(V[0][n]["verdict"] == V[1][n]["verdict"] for n in L), "/", len(L))
    for w in W[1:]: print(w, "claims listed", Counter(V[0][n]["verdict"] if V[0][n]["verdict"] == V[1][n]["verdict"] else "split" for n in L if L[n]["who"] == w))
if (g.G / "handling-0/out.json").exists():
    HD = {x["code"]: x for s in range(3) for x in g.load(g.G / f"handling-{s}/out.json")}
    for w in W: print(w, "handling", Counter(x["handling"] for c, x in HD.items() if C[c]["who"] == w), Counter(x["side"] for c, x in HD.items() if C[c]["who"] == w and x["side"]))
