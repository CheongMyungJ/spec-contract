"""Were the lost or changed product rules ever put before the owner? One judge session per half. usage: shown.py"""
import json, shutil, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H = Path(__file__).parent; sys.path.insert(0, str(H)); import sess, grade as G, full as F
L = lambda s: {k: v for f in F.F.glob(f"{s}-*/result.json") for k, v in G.parse(json.loads(f.read_text())["message"]).items()}
a, b = L("first"), L("second"); BAD = ("partial", "different", "missing"); ids = sorted(i for i in b if i in F.own and a[i]["verdict"] in BAD and b[i]["verdict"] in BAD)
ch = {x["key"]: k for k, c in enumerate(G.C, 1) for x in c["own"]}
W = F.F / "w/shown"
if not W.exists():
    shutil.copytree(F.DOC, W / "requirements"); shutil.copytree(H / "runs/B1/w/requests", W / "requests"); (W / "messages").mkdir()
    for f in sorted((H / "runs/B1").glob("*/result.json")): (W / "messages" / (f.parent.name.replace("refine", "team").replace("answer", "owner") + ".md")).write_text(json.loads(f.read_text())["message"], encoding="utf-8")
P = """어떤 팀이 제품 담당자의 요청(requests/<장>.md)을 받아 요구사항 문서(requirements/)로 정리했습니다. 요청 하나를 정리하면서 주고받은 메시지는 messages/에 있습니다 (<장>-team-<순서>.md는 팀, <장>-owner-<순서>.md는 담당자). 담당자는 묻거나 보여 준 것에만 답하고, 말하지 않은 세부가 있다는 것을 먼저 알려 주지 않았습니다.

아래 규칙들은 담당자의 뜻이 문서에 다르게(또는 일부가 빠져) 적힌 곳입니다. 규칙마다 어떻게 해서 그렇게 되었는지 골라 주세요. 장 번호의 요청과 메시지를 모두 읽고, 다른 장의 메시지도 낱말로 찾아보세요. 이 폴더 밖은 보지 마세요.
- silent: 다르게 정한 그 점을 팀이 메시지에서 묻지도 보여 주지도 않았다. 문서에만 적었다(또는 문서에도 빠뜨렸다).
- shown: 팀이 메시지에서 그 점을 묻거나 정한 내용을 보여 주었는데, 담당자가 바로잡지 않거나 "알아서"라고 답했다.
- answered: 담당자가 그 점을 옳게 말했는데 (요청에 있었거나 답변으로) 문서가 다르게 적었다.
- owner: 담당자의 답이 규칙과 달랐다.

{items}

JSON 하나만 출력하세요: [{{"id": "...", "how": "silent|shown|answered|owner", "quote": "근거가 되는 메시지나 문서 문장을 그대로 인용 (파일 이름과 함께)", "marked": "문서에서 그 점에 팀이 스스로 정했다는 표시([결정] 등)가 있으면 true, 없으면 false", "why": "한두 문장"}}, ...]"""
def go(n):
    q = ids[n::2]; r = sess.run(F.F / f"shown-{n}", W, P.format(items="\n".join(f"- id {i} ({ch[i]}장)\n  담당자의 뜻: {G.ITEMS[i]}\n  문서가 다른 점: {a[i]['why']}" for i in q)), tools="Bash Read Grep Glob", timeout=3600); print(n, r["cost"], r["wall"], flush=True); return json.loads(r["message"][r["message"].index("["):r["message"].rindex("]") + 1], strict=False)
if __name__ == "__main__":
    with ThreadPoolExecutor(2) as ex: out = [x for y in ex.map(go, range(2)) for x in y]
    assert {x["id"] for x in out} == set(ids)
    for x in sorted(out, key=lambda x: x["id"]): print(x["id"], x["how"], x["marked"], "|", x["quote"][:260].replace("\n", " "), "|", x["why"][:260])
