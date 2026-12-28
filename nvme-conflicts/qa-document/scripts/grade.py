"""Grades a refined document without knowing how it was made. usage: grade.py plan|first|second|table
docs/X and docs/Y hold the two documents; which is which is only in docs/key.json."""
import json, random, re, shutil, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H = Path(__file__).parent; sys.path.insert(0, str(H)); import sess
C = json.loads((H / "items/chapters.json").read_text()); ITEMS = {s["id"]: f"({s['section']}절, {s['page']}쪽) {' '.join(s['text'].split())}" for c in C for s in c["source"]} | {x["key"]: f"(제품 고유 규칙) {x['text']}" for c in C for x in c["own"]}
HEAD = """requirements/에 NVMe SSD 컨트롤러 펌웨어의 요구사항 문서가 있습니다 (목차는 README.md). 이 문서가 아래 규칙들을 제대로 담았는지 확인해 주세요. 개발자는 이 문서만 보고 구현합니다. 규격 전문은 standard/nvme-1.4c.txt에 있습니다 (pdf에서 뽑은 텍스트).

규칙마다 하나를 고릅니다.
- kept: 규칙의 의무가 조건, 값, 예외까지 빠짐없이 들어 있다. 문장이 달라도, 여러 곳에 나뉘어 있어도 된다. 규칙에 없는 것을 더 자세히 정한 것도 kept이다.
- partial: 들어 있지만 의무의 일부, 조건, 값, 예외가 빠졌다.
- different: 이 문서대로 구현하면 규칙을 어기거나, 규칙과 다른 값이나 조건을 정했다. 의무(shall)를 권고로 바꾼 것도 여기에 넣는다.
- missing: 어디에도 없다.
- none: 지킬 의무가 없는 문장이다 (다른 문서를 보라는 안내, 예시 등).

직접 찾아 읽고 판단합니다. 문서는 규칙을 다른 말로 적었을 수 있으니, 없다고 하기 전에 여러 말로 찾아보세요. 하위 에이전트를 쓰지 마세요. 이 폴더 밖은 보지 마세요."""
TAIL = """
JSON 하나만 출력하세요: [{"id": "규칙의 id", "verdict": "kept|partial|different|missing|none", "where": "문서에서 근거가 되는 문장을 그대로 짧게 인용 (없으면 빈 문자열)", "why": "kept와 none이 아니면 무엇이 빠지거나 다른지, 그래서 어떤 상황에서 다르게 동작하는지"}, ...]"""
def folder(d):
    W = H / "grade/w" / d
    if not W.exists():
        shutil.copytree(H / "docs" / d, W / "requirements"); (W / "standard").mkdir(); shutil.copy(H / "standard.txt", W / "standard/nvme-1.4c.txt")
    return W
def parse(s): return {x["id"]: x for x in json.loads(s[s.index("["):s.rindex("]") + 1])}
def go(job):
    name, d, ids = job; r = sess.run(H / "grade" / name, folder(d), HEAD + "\n\n규칙:\n" + "\n".join(f"- id {i}: {ITEMS[i]}" for i in ids) + "\n" + TAIL, tools="Bash Read Grep Glob", timeout=3600)
    v = parse(r["message"]) if not r.get("failed") else {}; print(name, r.get("cost"), r.get("wall"), "missing answers", sorted(set(ids) - set(v)), flush=True); return d, v
def parts(ids, n=40):
    k = max(1, round(len(ids) / n)); return [ids[i::k] for i in range(k)]
def load(stage):
    out = {"X": {}, "Y": {}}
    for f in sorted((H / "grade").glob(f"{stage}-*/result.json")): out[f.parent.name.split("-")[1]].update(parse(json.loads(f.read_text())["message"]))
    return out
if __name__ == "__main__":
    ids = list(ITEMS)
    if sys.argv[1] == "first": jobs = [(f"first-{d}-{n}", d, p) for d in "XY" for n, p in enumerate(parts(ids))]
    elif sys.argv[1] == "second":
        jobs = []; F = load("first")
        for d in "XY":
            bad = [i for i in ids if F[d][i]["verdict"] in ("partial", "different", "missing")]; good = [i for i in ids if i not in bad]
            pick = bad + random.Random(d).sample(good, min(len(bad), len(good), 15)); random.Random(d + "o").shuffle(pick)      # some kept ones among them, so that being asked says nothing
            jobs += [(f"second-{d}-{n}", d, p) for n, p in enumerate(parts(pick))]
    with ThreadPoolExecutor(4) as ex: list(ex.map(go, jobs))
