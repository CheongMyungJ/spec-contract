"""The 32 requests on the B document with other models. usage: models.py run MODEL [IDS] | state"""
import json, random, shutil, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H = Path(__file__).parent; sys.path.insert(0, str(H)); import sess                      # exp6/sess.py: the same runner, takes the model
sys.path.insert(1, str(H.parent / "exp5")); import tasks as t
assert t.sess is sess and t.DOC.is_dir() and len(t.T) == 32
M = {"previous": "previous", "middle": "middle", "small": "small"}
def one(m, i):
    R = H / "runs" / m / i; W = R / "w"
    if not (R / "result.json").exists():
        shutil.rmtree(W, ignore_errors=True); shutil.copytree(t.DOC, W / "requirements"); (W / "requests").mkdir(); (W / "requests/new.md").write_text(t.T[i]["request"] + "\n", encoding="utf-8")
    r = sess.run(R, W, t.P.format(text=t.T[i]["request"]), effort="medium", timeout=3600, model=M[m])
    print(m, i, r.get("cost"), r.get("wall"), r.get("retries"), r.get("models"), r.get("failed", ""), flush=True)
if __name__ == "__main__":
    if sys.argv[1] == "run":
        with ThreadPoolExecutor(6) as ex: list(ex.map(lambda i: one(sys.argv[2], i), sys.argv[3:] or random.Random(5).sample(list(t.T), len(t.T))))
    else:
        for m in M:
            r = [json.loads(f.read_text()) for f in (H / "runs" / m).glob("*/result.json")]; print(m, len(r), "cost", round(sum(x["cost"] + x["lost"] for x in r), 2), "sec", round(sum(x["wall"] for x in r) / max(1, len(r))), {tuple(x["models"]) for x in r})
