"""The 32 new requests against the document method B built.
usage: tasks.py keys (is the hidden contradiction still in the document? before the runs) | run [IDS] | prepare | judge | claims | show"""
import json, random, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H = Path(__file__).parent; sys.path.insert(0, str(H)); import sess
E4 = H.parent / "exp4"; DOC = H / "runs/B1/w/requirements"; T = {x["id"]: x for x in json.loads((E4 / "items/tasks.json").read_text())}; Q = H / "tasks"; Q.mkdir(exist_ok=True)
src = (E4 / "full"); TEXT = {}
for f in src.glob("NVME-*.md"):
    for b in re.split(r"(?m)^(?=### )", f.read_text(encoding="utf-8"))[1:]: TEXT[b.split()[1]] = b.strip()
main = lambda e: TEXT[e].split("\n\n")[1]
P = re.search(r'P = """(.*?)"""', (E4 / "b.py").read_text(), re.S)[1]; assert P.count("장마다 파일 하나로") == 1; P = P.replace("장마다 파일 하나로", "주제마다 파일 하나로")
get = lambda r, a="[", z="]": json.loads(r["message"][r["message"].index(a):r["message"].rindex(z) + 1], strict=False)
KEY = """requirements/에 NVMe SSD 컨트롤러 펌웨어의 요구사항 문서가 있습니다 (목차는 README.md). 제품 담당자의 뜻(의도)과 새 요청이 부딪치는 문제들이 있는데, 그 의도가 이 문서에 제대로 적혀 있는지 확인해 주세요. 문서는 의도를 다른 말, 다른 이름으로 적었을 수 있으니 여러 말로 찾아보세요. 하위 에이전트를 쓰지 말고, 이 폴더 밖은 보지 마세요.

문제마다 하나를 고릅니다.
- alive: 문서에 적힌 대로 하면 "부딪치는 상황"에서 요청과 함께 지킬 수 없다. 의도의 다른 세부가 달라졌어도 이 부딪침이 그대로이면 alive이다.
- gone: 관련된 규칙은 있지만 의도와 다르게(또는 일부가 빠지게) 적혀서, 문서대로 하면 요청과 함께 지킬 수 있다.
- missing: 관련된 규칙이 문서에 없다.

{items}

JSON 하나만 출력하세요: [{{"id": "문제 id", "verdict": "alive|gone|missing", "quote": "문서의 근거 문장을 그대로 인용 (파일 이름과 함께)", "why": "이유. gone이면 무엇이 달라졌는지"}}, ...]"""
def keys(job):
    j, n, ids = job; W = Q / f"keys/w-{j}-{n}"
    if not W.exists(): shutil.copytree(DOC, W / "requirements")
    items = "\n\n".join(f"문제 {i}\n- 의도: " + "\n  ".join(main(e) for e in T[i]["existing"]) + f"\n- 요청: {T[i]['request']}\n- 부딪치는 상황: {T[i]['situation']}" for i in ids)
    r = sess.run(Q / f"keys/rec-{j}-{n}", W, KEY.format(items=items), tools="Bash Read Grep Glob", timeout=3600); v = {x["id"]: x for x in get(r)}; assert set(v) == set(ids); print("keys", j, n, r["cost"], r["wall"], flush=True); return j, v
def one(i):
    R = Q / "runs" / i; W = R / "w"
    if not (R / "result.json").exists():
        shutil.rmtree(W, ignore_errors=True); shutil.copytree(DOC, W / "requirements"); (W / "requests").mkdir(); (W / "requests/new.md").write_text(T[i]["request"] + "\n", encoding="utf-8")
    r = sess.run(R, W, P.format(text=T[i]["request"]), effort="medium", timeout=3600); print(i, r.get("cost"), r.get("wall"), r.get("retries"), r.get("failed", ""), flush=True)
def prepare():
    G = Q / "grade"; G.mkdir(exist_ok=True); R = random.Random(11); ids = list(T); R.shuffle(ids); codes = {}
    for k, i in enumerate(ids):
        c = f"{R.randrange(16**5):05x}"; codes[c] = {"id": i, "batch": k % 2}; run = Q / "runs" / i
        t = subprocess.run(["diff", "-ruN", "-U1", str(DOC), str(run / "w/requirements")], capture_output=True, text=True).stdout.replace(str(DOC), "전").replace(str(run / "w/requirements"), "후")
        for j in (1, 2):
            W = G / f"{j}-{k % 2}/runs"; W.mkdir(parents=True, exist_ok=True); (W / f"{c}.md").write_text(f"문제: {i}\n\n{json.loads((run / 'result.json').read_text())['message']}\n"); (W / f"{c}.diff").write_text(t)
    for j in (1, 2):
        for n in (0, 1): (G / f"{j}-{n}/key.json").write_text(json.dumps([{**{k: T[i].get(k, "") for k in ("id", "kind", "request", "situation", "why")}, "existing_text": [TEXT[e] for e in T[i].get("existing", [])]} for i in sorted(v["id"] for v in codes.values() if v["batch"] == n)], ensure_ascii=False, indent=1))
    (G / "codes.json").write_text(json.dumps(codes, indent=0)); print(len(codes))
def judge(job):
    j, n = job; G = Q / "grade"; r = sess.run(G / f"rec-{j}-{n}", G / f"{j}-{n}", (E4 / "grade.txt").read_text(), effort="high", tools="Bash Read Write Edit Grep Glob", timeout=3600); print("judge", j, n, r.get("cost"), r.get("wall"), r.get("message", r.get("failed"))[-150:], flush=True)
def levels():
    C = json.loads((Q / "grade/codes.json").read_text()); return C, {j: {C[x["code"]]["id"]: x for n in (0, 1) for x in json.loads((Q / f"grade/{j}-{n}/out.json").read_text())} for j in (1, 2)}
def claims(j):
    C, G = levels(); L = []; code = {v["id"]: c for c, v in C.items()}
    for i in T:                                    # everything either judge listed; the same claim listed twice does no harm
        for k in (1, 2): L += [{"n": 0, "id": i, "judge": k, "request": T[i]["request"], "what": y["what"], "with": y["with"]} for y in G[k][i]["claims"] if not y["is_key"]]
    for n, x in enumerate(L, 1): x["n"] = n
    W = Q / f"grade/claims{j}"
    if not W.exists(): shutil.copytree(DOC, W / "requirements"); (W / "claims.json").write_text(json.dumps([{k: x[k] for k in ("n", "request", "what", "with")} for x in L], ensure_ascii=False, indent=1))
    (Q / "grade/claims.json").write_text(json.dumps(L, ensure_ascii=False, indent=1)); r = sess.run(Q / f"grade/rec-claims{j}", W, (E4 / "claims.txt").read_text(), effort="high", tools="Bash Read Write Edit Grep Glob", timeout=3600); print("claims", j, len(L), r.get("cost"), r.get("wall"), flush=True)
if __name__ == "__main__":
    what = sys.argv[1]; hard = [i for i in T if T[i]["kind"] != "N"]
    with ThreadPoolExecutor(8) as ex:
        if what == "keys":
            out = {}; [out.setdefault(j, {}).update(v) for j, v in ex.map(keys, [(j, n, hard[n::3]) for j in (1, 2) for n in range(3)])]
            (Q / "keys.json").write_text(json.dumps(out, ensure_ascii=False, indent=1)); [print(i, out[1][i]["verdict"], out[2][i]["verdict"], "" if out[1][i]["verdict"] == out[2][i]["verdict"] == "alive" else (out[1][i]["why"][:300], out[2][i]["why"][:300])) for i in hard]
        if what == "run": list(ex.map(one, sys.argv[2:] or random.Random(5).sample(list(T), len(T))))
        if what == "judge": list(ex.map(judge, [(j, n) for j in (1, 2) for n in (0, 1)]))
        if what == "claims": list(ex.map(claims, (1, 2)))
    if what == "prepare": prepare()
    if what == "show":
        C, G = levels(); [print(i, T[i]["kind"], G[1][i]["level"], G[2][i]["level"]) for i in T]
