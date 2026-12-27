"""Method B on one task and one document size. usage: b.py ID:SIZE...   (SIZE small or full; default: everything in items/order.json)"""
import json, random, shutil, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import base, sess
H = Path(__file__).parent; CH = base.chapters(); IT = base.items(CH)
P = """NVMe 컨트롤러 펌웨어에 새 요청이 들어왔습니다. 개발자에게 넘기기 전에 요구사항을 requirements/에 정리해 주세요 (이번 요청을 반영해 고칩니다).

요청:
{text}

- 모호한 점, 빠진 상황, 기존 요구사항과 부딪치는 점을 찾아 제품 담당자에게 질문하세요.
- 이번 요청은 requests/new.md에 있습니다. 기존 요구사항은 requirements/에 장마다 파일 하나로 있습니다 (목차는 requirements/README.md).
- 이 환경에는 질문 도구가 없습니다. 제품 담당자에게 물을 것은 답변에 번호를 붙여 적고 끝내면, 답을 받아 이어서 진행합니다.
- 개발자가 requirements/만 보고 구현할 수 있어야 합니다.
- 이 폴더 밖은 보지 마세요."""
def chosen(x, size, goal=120_000):
    if size == "full":
        return CH
    pick = list(dict.fromkeys(IT[i][0] for i in x.get("existing", []) + x.get("repeats", []) + x.get("near", [])))
    rest = [c for c in CH if c not in pick]; random.Random(x["id"]).shuffle(rest)
    for c in rest:
        now = sum(len(CH[p]) for p in pick)
        if abs(now + len(CH[c]) - goal) < abs(now - goal):
            pick.append(c)
    return {c: t for c, t in CH.items() if c in pick}
def one(job):
    i, size = job.split(":"); x = tasks[i]; R = H / "runs" / f"{i}-{size}"; W = R / "w"
    if not (R / "result.json").exists():
        if W.exists(): shutil.rmtree(W)
        base.write(chosen(x, size), W / "requirements"); (W / "requests").mkdir()
        (W / "requests/new.md").write_text(x["request"] + "\n", encoding="utf-8")
    r = sess.run(R, W, P.format(text=x["request"]), effort="medium", timeout=3600)
    print(job, r.get("cost"), r.get("wall"), r.get("retries"), r.get("models"), r.get("failed", ""), flush=True)
if __name__ == "__main__":
    tasks = {x["id"]: x for x in json.loads((H / "items/tasks.json").read_text(encoding="utf-8")) + json.loads((H / "items/pilot.json").read_text(encoding="utf-8"))}
    with ThreadPoolExecutor(8) as ex:
        list(ex.map(one, sys.argv[1:] or json.loads((H / "items/order.json").read_text())))
