"""Everything the answers called a conflict besides the key. usage: extra.py claims | cluster | show"""
import random, shutil, sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import hard as h
G = h.H / "grade/main"; what = sys.argv[1]; T = h.items(); N = 1
def rows():
    C, J = h.levels("main"); L = [{"who": v["who"], "id": v["id"], "judge": j, "request": T[v["id"]]["request"], "what": y["what"], "with": y["with"]} for c, v in C.items() for j in (1,) for y in J[j][c]["claims"] if not y["is_key"]]
    random.Random(17).shuffle(L); L.sort(key=lambda x: x["id"]); [x.update(n=n) for n, x in enumerate(L, 1)]; return L
def verdict(L):
    V = [{x["n"]: x for s in range(N) for x in h.load(G / f"claims{j}-{s}/out.json")} for j in (1, 2)]; return {x["n"]: V[0][x["n"]]["verdict"] if V[0][x["n"]]["verdict"] == V[1][x["n"]]["verdict"] else "split" for x in L}
if what == "claims":
    L = rows(); h.dump(G / "claims.json", L); ids = sorted({x["id"] for x in L}, key=lambda i: -sum(x["id"] == i for x in L)); share = [[] for _ in range(N)]
    for i in ids: min(share, key=lambda s: sum(x["id"] in s for x in L)).append(i)
    for j in (1, 2):
        for s in range(N):
            W = G / f"claims{j}-{s}"
            if not W.exists(): shutil.copytree(h.DOC, W / "requirements"); h.dump(W / "claims.json", [{k: x[k] for k in ("n", "request", "what", "with")} for x in L if x["id"] in share[s]])
    print("claims", len(L)); list(ThreadPoolExecutor(4).map(lambda a: h.session(f"grade/main/rec-claims{a[0]}-{a[1]}", G / f"claims{a[0]}-{a[1]}", (h.E4 / "claims.txt").read_text()), [(j, s) for j in (1, 2) for s in range(N)]))
if what == "cluster":
    L = h.load(G / "claims.json"); V = verdict(L); W = G / "cluster"; h.dump(W / "real.json", {"key": [{"id": i, "situation": T[i]["situation"], "why": T[i]["why"]} for i in sorted({x["id"] for x in L})], "claims": [{k: x[k] for k in ("n", "id", "what", "with")} for x in L if V[x["n"]] == "real"]}); h.session("grade/main/rec-cluster", W, (h.H / "cluster.txt").read_text())
if what == "show":
    F = h.final("main"); L = h.load(G / "claims.json"); V = verdict(L); K = h.load(G / "cluster/out.json"); by = {x["n"]: x for x in L}; ids = h.load(h.H / "chosen.json")
    for w in h.MAIN:
        r = [h.load(h.H / f"runs/{w}/{i}/result.json") for i in ids]; print(w, "found", sum(F[w, i] == "found" for i in ids), {i: F[w, i] for i in ids}, "cost", round(sum(x["cost"] for x in r) / len(r), 2), "sec", round(sum(x["wall"] for x in r) / len(r)), r[0]["models"])
        print("    claims per judge", {v: sum(V[x["n"]] == v for x in L if x["who"] == w) for v in ("real", "change", "false", "split")}, "| distinct real, not the key", sum(any(by[n]["who"] == w for n in k["ns"]) for k in K if not k["is_key"]), "of", sum(not k["is_key"] for k in K))
    for k in K: print(k["id"], "KEY" if k["is_key"] else "   ", sorted({by[n]["who"] for n in k["ns"]}), k["what"][:200])
