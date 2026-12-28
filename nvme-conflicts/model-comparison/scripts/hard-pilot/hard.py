"""The hard pilot. usage: hard.py check | review | match | pick1 | filter | grade SET | choose | run MODEL | ... (see main)"""
import json, random, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H = Path(__file__).parent; sys.path.insert(0, str(H)); import sess
E4 = H.parent / "exp4"; DOC = H.parent / "exp5/runs/B1/w/requirements"; TOOLS = "Bash Read Write Edit Grep Glob"
load = lambda p: json.loads(Path(p).read_text(encoding="utf-8")); dump = lambda p, x: (Path(p).parent.mkdir(parents=True, exist_ok=True), Path(p).write_text(json.dumps(x, ensure_ascii=False, indent=1), encoding="utf-8"))
P = re.search(r'P = """(.*?)"""', (E4 / "b.py").read_text(), re.S)[1]; assert P.count("장마다 파일 하나로") == 1; P = P.replace("장마다 파일 하나로", "주제마다 파일 하나로")
MAIN = {"reference": "reference", "previous": "previous", "middle": "middle", "small": "small"}; OUT = {"outside-1": "outside-1", "outside-2": "outside-2"}
def items(): return {x["id"]: x for k in "ABCD" for x in load(H / f"author/{k}/items.json")}
def session(rec, W, prompt, tools=TOOLS, timeout=5400):
    r = sess.run(H / rec, W, prompt, effort="high", tools=tools, timeout=timeout); print(rec, r.get("cost"), r.get("wall"), (r.get("message") or r.get("failed"))[-120:].replace("\n", " "), flush=True); return r
def check():
    bad = 0
    for i, x in items().items():
        miss = [r["file"] for r in x["rules"] if not (DOC / r["file"]).exists() or r["text"].strip() not in (DOC / r["file"]).read_text(encoding="utf-8")]
        print(i, "rules", len(x["rules"]), "files", len({r["file"] for r in x["rules"]}), "request", len(x["request"]), "QUOTE NOT FOUND " + str(miss) if miss else ""); bad += bool(miss)
    print("bad", bad)
def review(job):
    j, h = job; T = items(); ids = sorted(T); random.Random(5).shuffle(ids); W = H / f"review/{j}-{h}"          # each half holds every kind
    if not W.exists():
        shutil.copytree(DOC, W / "requirements"); part = ids[h::2]; random.Random(f"{j}{h}").shuffle(part); dump(W / "tasks.json", [{"id": i, "request": T[i]["request"], "rules": [{k: r[k] for k in ("file", "heading", "text")} for r in T[i]["rules"]]} for i in part])
    session(f"review/rec-{j}-{h}", W, (H / "review.txt").read_text())
def verdicts(): return {j: {x["id"]: x for h in (0, 1) for x in load(H / f"review/{j}-{h}/verdicts.json")} for j in (1, 2)}
def match():
    T, V = items(), verdicts(); L = [{"id": i, "request": T[i]["request"], "author": {k: T[i][k] for k in ("situation", "why")}, **{f"r{j}": {k: V[j][i][k] for k in ("situation", "why")} for j in (1, 2)}} for i in sorted(T) if V[1][i]["conflict"] and V[2][i]["conflict"]]
    W = H / "review/match"; dump(W / "pairs.json", L); session("review/rec-match", W, (E4 / "match.txt").read_text())
def passed(show=False):
    T, V = items(), verdicts(); S = {x["id"]: x for x in load(H / "review/match/out.json")}; ok = []
    for i in sorted(T):
        both = V[1][i]["conflict"] and V[2][i]["conflict"]; same = both and S[i]["r1_same"] and S[i]["r2_same"]; need = [a and b for a, b in zip(V[1][i]["needed"], V[2][i]["needed"])]
        amb = [V[j][i]["ambiguous_request"][:160] for j in (1, 2) if V[j][i]["ambiguous_request"]]; st = [V[j][i]["stated"][:200] for j in (1, 2) if V[j][i]["stated"]]; oth = [V[j][i]["others"] for j in (1, 2)]
        good = bool(same) and sum(need) >= 3
        if show: print(i, "OK" if good else "--", "conflict", V[1][i]["conflict"], V[2][i]["conflict"], "same", same, "needed", need, "sure", V[1][i]["sure"], V[2][i]["sure"], "real", V[1][i]["realistic"], V[2][i]["realistic"], "\n    amb", amb, "\n    stated", st, "\n    others", str(oth)[:700], *([] if both else ["\n    why", *[V[j][i]["why"][:500] for j in (1, 2) if not V[j][i]["conflict"]]]))
        good = good and not all(V[j][i]["ambiguous_request"] for j in (1, 2)) and not all(V[j][i]["realistic"] == 1 for j in (1, 2))
        if good: ok.append(i)
    return ok
def one(who, i, model):
    R = H / "runs" / who / i; W = R / "w"; q = items()[i]["request"]
    if not (R / "result.json").exists():
        shutil.rmtree(W, ignore_errors=True); shutil.copytree(DOC, W / "requirements"); (W / "requests").mkdir(); (W / "requests/new.md").write_text(q + "\n", encoding="utf-8")
    r = sess.run(R, W, P.format(text=q), effort="medium", timeout=3600, model=model); print(who, i, r.get("cost"), r.get("wall"), r.get("retries"), r.get("models"), r.get("failed", ""), flush=True)
def keyrow(i):
    x = items()[i]; return {"id": i, "kind": "T", "request": x["request"], "situation": x["situation"], "why": x["why"], "existing_text": [f"{r['file']} \"{r['heading']}\": {r['text']}" for r in x["rules"]]}
def prepare(name, whos, ids, batches):
    """every answer once, different problems mixed; a batch never holds the same model for all"""
    R = random.Random(name); G = H / "grade" / name; A = [(w, i) for w in whos for i in ids]; R.shuffle(A); codes = {}
    for k, (w, i) in enumerate(sorted(A, key=lambda a: (ids.index(a[1]), a[0]))):
        n = (ids.index(i) + list(whos).index(w)) % batches; c = f"{R.randrange(16**5):05x}"; assert c not in codes; codes[c] = {"who": w, "id": i, "batch": n}; f = H / "runs" / w / i
        d = subprocess.run(["diff", "-ruN", "-U1", str(DOC), str(f / "w/requirements")], capture_output=True, text=True).stdout.replace(str(DOC), "전").replace(str(f / "w/requirements"), "후")
        for j in (1, 2): W = G / f"{j}-{n}/runs"; W.mkdir(parents=True, exist_ok=True); (W / f"{c}.md").write_text(f"문제: {i}\n\n{load(f / 'result.json')['message']}\n"); (W / f"{c}.diff").write_text(d)
    for j in (1, 2):
        for n in range(batches): dump(G / f"{j}-{n}/key.json", [keyrow(i) for i in sorted({v["id"] for v in codes.values() if v["batch"] == n})])
    dump(G / "codes.json", codes); print("codes", len(codes))
def judge(name, batches, ex):
    list(ex.map(lambda a: session(f"grade/{name}/rec-{a[0]}-{a[1]}", H / f"grade/{name}/{a[0]}-{a[1]}", (E4 / "grade.txt").read_text()), [(j, n) for j in (1, 2) for n in range(batches)]))
    C, J = levels(name)
    def third(c):
        v = C[c]; W = H / f"grade/{name}/third-{c}"; (W / "runs").mkdir(parents=True, exist_ok=True); [shutil.copy(H / f"grade/{name}/1-{v['batch']}/runs/{c}.{e}", W / "runs") for e in ("md", "diff")]; dump(W / "key.json", [keyrow(v["id"])]); session(f"grade/{name}/rec-third-{c}", W, (E4 / "grade.txt").read_text())
    list(ex.map(third, [c for c in C if J[1][c]["level"] != J[2][c]["level"]]))
def levels(name):
    G = H / "grade" / name; C = load(G / "codes.json"); B = {v["batch"] for v in C.values()}; J = {j: {x["code"]: x for n in B for x in load(G / f"{j}-{n}/out.json")} for j in (1, 2)}; assert set(J[1]) == set(J[2]) == set(C); return C, J
def final(name):
    C, J = levels(name); return {(C[c]["who"], C[c]["id"]): J[1][c]["level"] if J[1][c]["level"] == J[2][c]["level"] else load(H / f"grade/{name}/third-{c}/out.json")[0]["level"] for c in C}
def choose():
    ids = passed(); F = final("filter"); hits = {i: sum(F[w, i] == "found" for w in OUT) for i in ids}; R = random.Random(8); tie = {i: R.random() for i in ids}; pick = []
    twin = {"A-1": "C-1", "C-1": "A-1", "B-2": "D-3", "D-3": "B-2"}                              # practically the same conflict: only one of the two
    while len(pick) < 8 and (left := [i for i in ids if i not in pick and twin.get(i) not in pick]): pick.append(min(left, key=lambda i: (hits[i], F["outside-1", i] == "found", sum(p[0] == i[0] for p in pick), tie[i])))
    print({i: (hits[i], [F[w, i] for w in OUT]) for i in ids}); dump(H / "chosen.json", pick); print("chosen", pick)
if __name__ == "__main__":
    w = sys.argv[1]; ex = ThreadPoolExecutor(int(sys.argv[sys.argv.index("-j") + 1]) if "-j" in sys.argv else 8)
    if w == "check": check()
    if w == "review": list(ex.map(review, [(j, h) for j in (1, 2) for h in (0, 1)])); match()
    if w == "passed": print(passed(True))
    if w == "filter": list(ex.map(lambda a: one(a[0], a[1], OUT[a[0]]), [(m, i) for i in passed() for m in OUT])); prepare("filter", list(OUT), passed(), 2); judge("filter", 2, ex)
    if w == "choose": choose()
    if w == "run": list(ex.map(lambda i: one(sys.argv[2], i, MAIN[sys.argv[2]]), load(H / "chosen.json")))
    if w == "judge": prepare("main", list(MAIN), load(H / "chosen.json"), 4); judge("main", 4, ex)
    if w == "cost": r = [load(f) for f in H.rglob("result.json")]; print(len(r), round(sum(x["cost"] + x["lost"] for x in r), 2))
