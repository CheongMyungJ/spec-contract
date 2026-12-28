"""How much of the key each answer explained. usage: strict.py judge | show"""
import shutil, sys
from concurrent.futures import ThreadPoolExecutor
import hard as h
G = h.H / "grade/main"; T, V = h.items(), h.verdicts(); C = h.load(G / "codes.json"); need = {i: [r for r, a, b in zip(T[i]["rules"], V[1][i]["needed"], V[2][i]["needed"]) if a and b] for i in T}
if sys.argv[1] == "judge":
    def go(s):
        W = G / f"strict-{s}"; (W / "runs").mkdir(parents=True, exist_ok=True); cs = [c for c, v in C.items() if v["batch"] // 2 == s]
        for c in cs: [shutil.copy(G / f"1-{C[c]['batch']}/runs/{c}.{e}", W / "runs") for e in ("md", "diff")]
        h.dump(W / "key.json", [{"id": i, **{k: T[i][k] for k in ("request", "situation", "why")}, "rules": [f"{r['file']} \"{r['heading']}\": {r['text']}" for r in need[i]]} for i in sorted({C[c]["id"] for c in cs})]); h.session(f"grade/main/rec-strict-{s}", W, (h.H / "strict.txt").read_text())
    list(ThreadPoolExecutor(2).map(go, (0, 1)))
else:
    S = {(C[x["code"]]["who"], C[x["code"]]["id"]): x for s in (0, 1) for x in h.load(next((G / f"strict-{s}").rglob("out.json")))}; assert len(S) == len(C)
    for w in h.MAIN:
        r = [S[w, i] for i in h.load(h.H / "chosen.json")]; n = sum(len(need[C[x["code"]]["id"]]) for x in r); assert n == sum(len(x["msg_rules"]) for x in r)
        print(w, "full", sum(x["full"] for x in r), "| rules in message", sum(map(sum, (x["msg_rules"] for x in r))), "| message or document", sum(map(sum, (x["doc_rules"] for x in r))), "of", n, {C[x["code"]]["id"]: f"{sum(x['msg_rules'])}/{len(x['msg_rules'])}{'*' if x['full'] else ''}" for x in r})
