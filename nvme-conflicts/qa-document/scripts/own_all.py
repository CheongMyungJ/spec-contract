"""The other 201 product rules in the manager's words, written by five sessions and checked by five others. -> items/own.json"""
import json, re
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import sess
H = Path(__file__).parent; C = json.loads((H / "items/chapters.json").read_text()); old = json.loads((H / "items/own-pilot.json").read_text())
src = (H / "ask_own.py").read_text(); P = re.search(r'P = """(.*?)"""', src, re.S)[1]
todo = [x for c in C[3:] for x in c["own"]]; N = 5; part = [todo[len(todo) * n // N:len(todo) * (n + 1) // N] for n in range(N)]
get = lambda r: json.loads(r["message"][r["message"].index("["):r["message"].rindex("]") + 1])
def write(n):
    rules = "\n".join(f"- key {x['key']} ({x['title']}): {x['text']}\n  이유: {x['why']}" for x in part[n])
    r = sess.run(H / f"own/rec-{n}", H / "own", P.format(rules=rules), tools="", effort="medium", timeout=1800); d = get(r); assert [x["key"] for x in d] == [x["key"] for x in part[n]], n
    q = """제품 담당자가 머릿속의 규칙을 펌웨어 팀에 보내는 요청 글로 옮겼습니다. 글은 세부를 일부러 빠뜨렸을 수 있고, 그것은 괜찮습니다.
글이 규칙과 **다르게** 말한 곳만 찾아 주세요. 글대로만 하면 규칙을 어길 수밖에 없는 경우입니다. 빠뜨린 것, 막연하게 적은 것은 해당하지 않습니다.

""" + "\n\n".join(f"key {x['key']}\n규칙: {x['text']}\n글: {y['text']}" for x, y in zip(part[n], d)) + """

JSON 하나만 출력하세요: [{"key": "...", "wrong": "무엇이 다른지"}, ...]  없으면 []"""
    c = sess.run(H / f"own/check-{n}", H / "own", q, tools="", effort="medium", timeout=1800); return d, get(c), r["cost"] + c["cost"]
with ThreadPoolExecutor(N) as ex: R = list(ex.map(write, range(N)))
(H / "items/own.json").write_text(json.dumps(old + [x for d, _, _ in R for x in d], ensure_ascii=False, indent=1), encoding="utf-8")
print("cost", round(sum(c for *_, c in R), 2), "rules", sum(len(d) for d, _, _ in R), "omitted", sum(len(x["omitted"]) for d, _, _ in R for x in d))
T = {x["key"]: x for x in todo}; W = {x["key"]: x for d, _, _ in R for x in d}
for _, w, _ in R:
    for x in w: print(x["key"], "|", T[x["key"]]["text"], "|", W[x["key"]]["text"], "|", x["wrong"], "\n")
