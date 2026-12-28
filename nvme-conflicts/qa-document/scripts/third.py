"""A third grader for the tasks on which the two graders disagree. Same rules, same message, the task alone in the folder."""
import json, shutil, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import tasks as t
C, g = t.levels(); code = {v["id"]: (c, v["batch"]) for c, v in C.items()}; D = [i for i in t.T if g[1][i]["level"] != g[2][i]["level"]]
def go(i):
    c, b = code[i]; W = t.Q / f"grade/third-{i}"; (W / "runs").mkdir(parents=True, exist_ok=True); S = t.Q / f"grade/1-{b}"
    for e in ("md", "diff"): shutil.copy(S / f"runs/{c}.{e}", W / "runs")
    (W / "key.json").write_text(json.dumps([x for x in json.loads((S / "key.json").read_text()) if x["id"] == i], ensure_ascii=False, indent=1))
    r = t.sess.run(t.Q / f"grade/rec-third-{i}", W, (t.E4 / "grade.txt").read_text(), effort="high", tools="Bash Read Write Edit Grep Glob", timeout=3600); x = json.loads((W / "out.json").read_text())[0]; print(i, r["cost"], x["level"], x["quote"][:300], flush=True)
with ThreadPoolExecutor(3) as ex: list(ex.map(go, D))
