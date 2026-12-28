"""Everything besides the key. usage: extra.py claims (two checkers + the outside one, new problems) | pilot (the outside checker on the pilot's claims) | cluster"""
import random, shutil, sys
from concurrent.futures import ThreadPoolExecutor
import hard as h
G = h.H / "grade/main"; P = h.E7 / "grade/main"; T = h.items(); PROMPT = (h.E4 / "claims.txt").read_text()
def setup(W, L):
    if not W.exists(): shutil.copytree(h.DOC, W / "requirements"); h.dump(W / "claims.json", [{k: x[k] for k in ("n", "request", "what", "with")} for x in L])
def out(W): return {x["n"]: x["verdict"] for x in h.load(next(W.rglob("out.json")))}
def shares(L, n=2):
    ids = sorted({x["id"] for x in L}, key=lambda i: -sum(x["id"] == i for x in L)); s = [[] for _ in range(n)]; [min(s, key=lambda p: sum(x["id"] in p for x in L)).append(i) for i in ids]; return [[x for x in L if x["id"] in p] for p in s]
def rows():
    C, J = h.levels("main"); L = [{"who": v["who"], "id": v["id"], "request": T[v["id"]]["request"], "what": y["what"], "with": y["with"]} for c, v in C.items() for y in J[1][c]["claims"] if not y["is_key"]]
    random.Random(17).shuffle(L); L.sort(key=lambda x: x["id"]); [x.update(n=n) for n, x in enumerate(L, 1)]; return L
def verdicts():
    """every claim of the 24 problems: the two usual checkers together, and the outside checker"""
    A = []
    for L, usual, outside in ((h.load(P / "claims.json"), [[P / "claims1-0"], [P / "claims2-0"]], [h.H / "grade/outside-pilot"]), (h.load(G / "claims.json"), [[G / f"claims{j}-{s}" for s in (0, 1)] for j in (1, 2)], [G / f"claims3-{s}" for s in (0, 1)])):
        V = [{k: v for W in ws for k, v in out(W).items()} for ws in (*usual, outside)]
        A += [{**x, "usual": V[0][x["n"]] if V[0][x["n"]] == V[1][x["n"]] else "split", "outside": V[2][x["n"]]} for x in L]
    return A
if __name__ == "__main__":
    w = sys.argv[1]
    if w == "claims":
        L = rows(); h.dump(G / "claims.json", L); S = shares(L); print("claims", len(L), [len(s) for s in S]); jobs = [(j, s) for j in (1, 2, 3) for s in (0, 1)]; [setup(G / f"claims{j}-{s}", S[s]) for j, s in jobs]
        list(ThreadPoolExecutor(6).map(lambda a: h.session(f"grade/main/rec-claims{a[0]}-{a[1]}", G / f"claims{a[0]}-{a[1]}", PROMPT, model=h.OUTSIDE if a[0] == 3 else None), jobs))
    if w == "pilot": W = h.H / "grade/outside-pilot"; setup(W, h.load(P / "claims.json")); h.session("grade/rec-outside-pilot", W, PROMPT, model=h.OUTSIDE)
    if w == "cluster":
        L = [x for x in verdicts() if x["id"] not in h.PILOT]; W = G / "cluster"; h.dump(W / "real.json", {"key": [{"id": i, "situation": T[i]["situation"], "why": T[i]["why"]} for i in sorted({x["id"] for x in L})], "claims": [{k: x[k] for k in ("n", "id", "what", "with")} for x in L if x["usual"] == "real"]}); h.session("grade/main/rec-cluster", W, (h.H / "cluster.txt").read_text())
