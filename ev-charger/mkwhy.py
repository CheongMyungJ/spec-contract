"""Material for judging why each deviation happened. usage: mkwhy.py ARM...   -> why/ARM/"""
import json, shutil, sys
from pathlib import Path
H = Path(__file__).parent; K = Path((H / ".key").read_text().strip())
I = {i["id"]: i for i in json.loads((K / "intent.json").read_text())}; T = {t["id"]: t for t in json.loads((K / "tests.json").read_text())}
for a in sys.argv[1:]:
    o = H / "why" / a; shutil.rmtree(o, ignore_errors=True); o.mkdir(parents=True); L = [json.loads(l) for l in (H / "runs" / a / "log.jsonl").open()]
    items, talk = [], []
    for x in L:
        k = x["stage"]
        if x["phase"] == "refine": talk.append({"request": k, "팀의 메시지": x["result"]})
        if x["phase"] == "qa" and x["answer"]: talk.append({"request": k, "담당자의 답변": x["answer"]})
        if x["label"].endswith("-grade-0") and x["failed"]:
            by = {}
            for t, b in x["failed"].items():
                i = T[t]["intents"][0]; by.setdefault(i, {"request": k, "id": i, "의도": I[i]["text"], "떨어진 시험": []})["떨어진 시험"].append({"신고": T[t]["report"], "실제": b["msg"]})
            items += by.values(); S = H / "runs" / a / "snap"
            d = S / f"{k}-1-refined"
            fs = [d / "requirements.md"] if a[0] == "B" else sorted((d / "spec" / "docs").rglob("*.md")) + [d / "spec" / "decisions.yaml"]
            for f in fs:
                if f.exists(): shutil.copy(f, o / f"doc{k}-{f.name}")
            shutil.copy(S / f"{k}-2-graded" / "controller.c", o / f"code{k}-first.c")
            (o / f"code{k}-said.txt").write_text(next(y["result"] for y in L if y["label"] == f"{k}-dev"))
    last = max(i["request"] for i in items); talk = [t for t in talk if t["request"] <= last]
    (o / "items.json").write_text(json.dumps(items, ensure_ascii=False, indent=1)); (o / "talk.json").write_text(json.dumps(talk, ensure_ascii=False, indent=1))
    print(a, "items", len(items), "files", len(list(o.iterdir())))
