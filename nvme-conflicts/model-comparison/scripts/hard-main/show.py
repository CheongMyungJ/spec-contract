"""The 24 problems together."""
from collections import Counter
from math import comb
import hard as h, extra as e
ids = h.PILOT + h.load(h.H / "chosen.json"); NEW = ids[8:]; assert len(ids) == 24
def final7():
    G = h.E7 / "grade/main"; C = h.load(G / "codes.json"); J = {j: {x["code"]: x for n in range(4) for x in h.load(G / f"{j}-{n}/out.json")} for j in (1, 2)}
    return {(v["who"], v["id"]): J[1][c]["level"] if J[1][c]["level"] == J[2][c]["level"] else h.load(G / f"third-{c}/out.json")[0]["level"] for c, v in C.items()}
F = {**final7(), **h.final("main")}; C = h.load(h.H / "grade/outside/codes.json"); O = {(C[x["code"]]["who"], C[x["code"]]["id"]): x["level"] for n in range(12) for x in h.load(next((h.H / f"grade/outside/1-{n}").rglob("out.json")))}; assert len(F) == len(O) == 96
sign = lambda p, q: sum(comb(p + q, k) for k in range(p, p + q + 1)) / 2 ** (p + q) if p + q else 1
def line(name, X, use):
    f = lambda w, i: X[w, i] == "found"; print(name, len(use), {w: sum(f(w, i) for i in use) for w in h.MAIN})
    for w in list(h.MAIN)[1:]: p = sum(f("reference", i) and not f(w, i) for i in use); q = sum(f(w, i) and not f("reference", i) for i in use); print("    ", w, "worse", p, "better", q, "p", round(sign(p, q), 4))
C1, J = h.levels("main"); print("usual graders agree", sum(J[1][c]["level"] == J[2][c]["level"] for c in C1), "of", len(C1), "| outside grader agrees on found", sum((F[k] == "found") == (O[k] == "found") for k in F), "of 96")
line("usual, all", F, ids); line("usual, new", F, NEW); TWO = h.load(h.H / "two.json"); line("usual, three or more needed rules", F, [i for i in ids if i not in TWO]); line("outside, all", O, ids); line("outside, new", O, NEW)
line("problems of the outside author", F, [i for i in NEW if len(i) == 3 and i[1] == "s"]); line("problems of the usual author", F, [i for i in ids if not (i[1] == "s")])
for k in "ABCD": print(k, {w: f"{sum(F[w, i] == 'found' for i in ids if i[0] == k)}/{sum(i[0] == k for i in ids)}" for w in h.MAIN})
print("levels", {w: dict(Counter(F[w, i] for i in ids)) for w in h.MAIN})
A = e.verdicts(); K = {x["id"] + str(n): x for n, x in enumerate(h.load(h.E7 / "grade/main/cluster/out.json") + h.load(h.H / "grade/main/cluster/out.json"))}; by = {(x["id"], x["n"]): x["who"] for x in A}
for who in ("usual", "outside"):
    n = {(w, i): sum(x["who"] == w and x["id"] == i and x[who] == "false" for x in A) for w in h.MAIN for i in ids}; print("false claims,", who, {w: sum(n[w, i] for i in ids) for w in h.MAIN}, "of", {w: sum(x["who"] == w for x in A) for w in h.MAIN})
    for w in list(h.MAIN)[1:]: p = sum(n[w, i] > n["reference", i] for i in ids); q = sum(n[w, i] < n["reference", i] for i in ids); print("    ", w, "more", p, "fewer", q, "p", round(sign(p, q), 4))
print("usual -> outside", Counter((x["usual"], x["outside"]) for x in A)); real = [k for k in K.values() if not k["is_key"]]; print("real, not the key", len(real), {w: sum(any(by[k["id"], n] == w for n in k["ns"]) for k in real) for w in h.MAIN})
for w in h.MAIN: r = [h.load(h.folder(w, i) / "result.json") for i in ids]; print(w, "cost", round(sum(x["cost"] for x in r) / 24, 2), "sec", round(sum(x["wall"] for x in r) / 24), {tuple(x["models"]) for x in r})
for i in ids: print(i, [F[w, i] for w in h.MAIN], "| outside", [O[w, i] for w in h.MAIN])
