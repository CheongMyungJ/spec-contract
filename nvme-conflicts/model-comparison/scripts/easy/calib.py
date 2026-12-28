"""The 기준 모델 claims checked again, mixed with as many claims of the other models. usage: calib.py prepare | run J | show"""
import random, shutil, sys
from collections import Counter
import grading as G
C, J = G.levels(); P = G.G / "calib.json"
if sys.argv[1] == "prepare":
    A = [{"who": "reference", "id": v["id"], "judge": j, "what": y["what"], "with": y["with"]} for c, v in C.items() if v["who"] == "reference" for j in (1, 2) for y in J[j][c]["claims"] if not y["is_key"]]
    B = G.load(G.G / "claims.json"); R = random.Random(41); L = A + [{**{k: x[k] for k in ("who", "id", "judge", "what", "with")}, "old": x["n"]} for x in R.sample(B, len(A))]; R.shuffle(L); L.sort(key=lambda x: x["id"])
    for n, x in enumerate(L, 1): x["n"] = n; x["request"] = G.T[x["id"]]["request"]
    G.dump(P, L); print(len(A), len(L))
    for j in (1, 2):
        W = G.G / f"calib{j}"; shutil.copytree(G.t.DOC, W / "requirements"); G.dump(W / "claims.json", [{k: x[k] for k in ("n", "request", "what", "with")} for x in L])
if sys.argv[1] == "run": G.session(f"calib{sys.argv[2]}", G.G / f"calib{sys.argv[2]}", (G.t.E4 / "claims.txt").read_text())
if sys.argv[1] == "show":
    L = G.load(P); V = [{x["n"]: x for x in G.load(G.G / f"calib{j}/out.json")} for j in (1, 2)]; O = [{x["n"]: x for s in range(3) for x in G.load(G.G / f"claims{j}-{s}/out.json")} for j in (1, 2)]
    v = lambda V, n: V[0][n]["verdict"] if V[0][n]["verdict"] == V[1][n]["verdict"] else "split"
    for w in G.WHO: print(w, Counter(v(V, x["n"]) for x in L if x["who"] == w))
    print("others, first check -> this check", Counter((v(O, x["old"]), v(V, x["n"])) for x in L if "old" in x))
    old = {x["n"]: x for x in G.load(G.t.Q / "grade/claims.json")}; OV = [{x["n"]: x for x in G.load(G.t.Q / f"grade/claims{j}/out.json")} for j in (1, 2)]; print("기준 모델 in exp5, lines", Counter(v(OV, n) for n in old))
    for x in L:
        if x["who"] == "reference": print(x["id"], x["judge"], v(V, x["n"]), x["what"][:140])
