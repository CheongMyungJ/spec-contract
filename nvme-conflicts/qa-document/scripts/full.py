"""Quality of the whole document. usage: full.py first | second (lost or changed rules) | find | judge (contradictions inside it)"""
import json, random, shutil, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H = Path(__file__).parent; sys.path.insert(0, str(H)); import sess, grade as G, conflicts as K
DOC = H / "runs/B1/w/requirements"; F = H / "full"; F.mkdir(exist_ok=True); own = [x["key"] for c in G.C for x in c["own"]]; said = [s["id"] for c in G.C for s in c["source"]]
pick = own + random.Random(3).sample(said, 200); random.Random(4).shuffle(pick)
LOCK = __import__("threading").Lock()
def folder(name):
    with LOCK: return _folder(name)
def _folder(name):
    W = F / "w" / name
    if not W.exists(): shutil.copytree(DOC, W / "requirements"); (W / "standard").mkdir(); shutil.copy(H / "standard.txt", W / "standard/nvme-1.4c.txt")
    return W
def rules(job):
    name, ids = job; r = sess.run(F / name, folder("doc"), G.HEAD + "\n\n규칙:\n" + "\n".join(f"- id {i}: {G.ITEMS[i]}" for i in ids) + "\n" + G.TAIL, tools="Bash Read Grep Glob", timeout=3600)
    v = G.parse(r["message"]); print(name, r["cost"], r["wall"], "missing answers", sorted(set(ids) - set(v)), flush=True); return v
def groups(size=45_000):
    out = [[]]; n = 0
    for f in sorted(DOC.glob("*.md")):
        if f.name == "README.md": continue
        k = len(f.read_text())
        if n and n + k > size: out.append([]); n = 0
        out[-1].append(f.name); n += k
    return out
FIND = K.FIND.replace("이 문서 안의 요구사항끼리 서로 모순되는 곳을 모두 찾아 주세요.", "이 문서 안의 요구사항끼리 서로 모순되는 곳을 찾아 주세요. 당신이 맡은 파일은 {files}입니다. 맡은 파일은 처음부터 끝까지 읽고, 그 안의 요구사항마다 다른 파일에서 부딪칠 만한 요구사항을 찾아 대조합니다. 맡은 파일의 요구사항이 하나도 들지 않은 모순은 찾지 않아도 됩니다.").replace("문서를 처음부터 끝까지 모두 읽으세요. ", "")
assert "{files}" in FIND
def find(n):
    r = sess.run(F / f"find-{n}", folder("doc"), FIND.replace("{files}", ", ".join(groups()[n])), tools="Bash Read Grep Glob", timeout=3600); print("find", n, r["cost"], r["wall"], len(K.parse(r["message"])), flush=True)
def judge(n):
    c = K.parse(json.loads((F / f"find-{n}/result.json").read_text())["message"])
    if c: r = sess.run(F / f"judge-{n}", folder("doc"), K.JUDGE.format(claims="\n\n".join(f"{i}. 인용: {' // '.join(x['quotes'])}\n   상황: {x['situation']}\n   이유: {x['why']}" for i, x in enumerate(c, 1))), tools="Bash Read Grep Glob", timeout=3600); print("judge", n, r["cost"], r["wall"], [x["verdict"] for x in K.parse(r["message"])], flush=True)
if __name__ == "__main__":
    what = sys.argv[1]
    with ThreadPoolExecutor(8) as ex:
        if what == "first": list(ex.map(rules, [(f"first-{n}", p) for n, p in enumerate(G.parts(pick))]))
        if what == "second":
            v = {}; [v.update(G.parse(json.loads(f.read_text())["message"])) for f in F.glob("first-*/result.json")]; bad = [i for i in pick if v[i]["verdict"] in ("partial", "different", "missing")]
            q = bad + random.Random(6).sample([i for i in pick if i not in bad], min(20, len(bad))); random.Random(7).shuffle(q); list(ex.map(rules, [(f"second-{n}", p) for n, p in enumerate(G.parts(q))]))
        if what in ("find", "judge"): list(ex.map({"find": find, "judge": judge}[what], range(len(groups()))))
