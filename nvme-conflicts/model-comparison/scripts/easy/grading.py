"""Blind grading of the four models' answers together. usage: grading.py prepare | judge | third | claims | handling | show"""
import json, random, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import models as m
t, sess, H = m.t, m.sess, m.H; G = H / "grade"; T = t.T; WHO = ["reference", *m.M]; TOOLS = "Bash Read Write Edit Grep Glob"
folder = lambda w, i: (t.Q / "runs" / i) if w == "reference" else H / "runs" / w / i
msg = lambda w, i: json.loads((folder(w, i) / "result.json").read_text())["message"]
load = lambda p: json.loads(Path(p).read_text()); dump = lambda p, x: Path(p).write_text(json.dumps(x, ensure_ascii=False, indent=1))
keyrow = lambda i: {**{k: T[i].get(k, "") for k in ("id", "kind", "request", "situation", "why")}, "existing_text": [t.TEXT[e] for e in T[i].get("existing", [])]}
def prepare():
    R = random.Random(23); ids = list(T); R.shuffle(ids); codes = {}
    for h in (0, 1):
        for r in range(4):                                       # 16 different problems in a batch, four from each model
            part = ids[h::2]
            for k, i in enumerate(part):
                w = WHO[(k + r) % 4]; c = f"{R.randrange(16**5):05x}"; assert c not in codes; codes[c] = {"who": w, "id": i, "batch": h * 4 + r}; f = folder(w, i)
                d = subprocess.run(["diff", "-ruN", "-U1", str(t.DOC), str(f / "w/requirements")], capture_output=True, text=True).stdout.replace(str(t.DOC), "전").replace(str(f / "w/requirements"), "후")
                for j in (1, 2): W = G / f"{j}-{h * 4 + r}/runs"; W.mkdir(parents=True, exist_ok=True); (W / f"{c}.md").write_text(f"문제: {i}\n\n{msg(w, i)}\n"); (W / f"{c}.diff").write_text(d)
            for j in (1, 2): dump(G / f"{j}-{h * 4 + r}/key.json", [keyrow(i) for i in sorted(part)])
    dump(G / "codes.json", codes); assert len(codes) == 128 and len({(v["who"], v["id"]) for v in codes.values()}) == 128; print("codes", len(codes))
def session(name, W, prompt):
    r = sess.run(G / f"rec-{name}", W, prompt, effort="high", tools=TOOLS, timeout=3600); print(name, r.get("cost"), r.get("wall"), (r.get("message") or r.get("failed"))[-100:].replace("\n", " "), flush=True)
def levels():
    C = load(G / "codes.json"); return C, {j: {x["code"]: x for n in range(8) for x in load(G / f"{j}-{n}/out.json")} for j in (1, 2)}
def third(c):
    v = load(G / "codes.json")[c]; W = G / f"third-{c}"; (W / "runs").mkdir(parents=True, exist_ok=True); [shutil.copy(G / f"1-{v['batch']}/runs/{c}.{e}", W / "runs") for e in ("md", "diff")]; dump(W / "key.json", [keyrow(v["id"])]); session(f"third-{c}", W, (t.E4 / "grade.txt").read_text())
def final():
    C, J = levels(); return C, J, {c: J[1][c]["level"] if J[1][c]["level"] == J[2][c]["level"] else load(G / f"third-{c}/out.json")[0]["level"] for c in C}
def claims_prepare():
    C, J = levels(); L = [{"n": 0, "who": v["who"], "id": v["id"], "judge": j, "request": T[v["id"]]["request"], "what": y["what"], "with": y["with"]} for c, v in C.items() if v["who"] != "reference" for j in (1, 2) for y in J[j][c]["claims"] if not y["is_key"]]
    L.sort(key=lambda x: (x["id"], x["who"]));                    # the same problem stays in one share, the models are mixed
    for n, x in enumerate(L, 1): x["n"] = n
    dump(G / "claims.json", L); order = sorted({x["id"] for x in L}, key=lambda i: -sum(x["id"] == i for x in L)); share = [[], [], []]
    for i in order: min(share, key=lambda s: sum(x["id"] in s for x in L)).append(i)
    for s in range(3):
        for j in (1, 2):
            W = G / f"claims{j}-{s}"
            if not W.exists(): shutil.copytree(t.DOC, W / "requirements"); dump(W / "claims.json", [{k: x[k] for k in ("n", "request", "what", "with")} for x in L if x["id"] in share[s]])
    print("claims", len(L), [sum(x["id"] in s for x in L) for s in share])
def handling_prepare():
    C, J, F = final(); cs = [c for c in C if F[c] == "found"]; random.Random(3).shuffle(cs)
    for s in range(3):
        W = G / f"handling-{s}"; (W / "runs").mkdir(parents=True, exist_ok=True); [shutil.copy(G / f"1-{C[c]['batch']}/runs/{c}.md", W / "runs") for c in cs[s::3]]; dump(W / "key.json", [{k: v for k, v in keyrow(i).items() if k != "kind"} for i in sorted({C[c]["id"] for c in cs[s::3]})])
    print("handling", len(cs))
if __name__ == "__main__":
    w = sys.argv[1]; ex = ThreadPoolExecutor(8)
    if w == "prepare": prepare()
    if w == "judge": list(ex.map(lambda a: session(f"{a[0]}-{a[1]}", G / f"{a[0]}-{a[1]}", (t.E4 / "grade.txt").read_text()), [(j, n) for j in (1, 2) for n in range(8)]))
    if w == "third": C, J = levels(); list(ex.map(third, [c for c in C if J[1][c]["level"] != J[2][c]["level"]]))
    if w == "claims": claims_prepare(); list(ex.map(lambda a: session(f"claims{a[0]}-{a[1]}", G / f"claims{a[0]}-{a[1]}", (t.E4 / "claims.txt").read_text()), [(j, s) for j in (1, 2) for s in range(3)]))
    if w == "handling": handling_prepare(); list(ex.map(lambda s: session(f"handling-{s}", G / f"handling-{s}", (t.E4 / "extra/handling.txt").read_text()), range(3)))
