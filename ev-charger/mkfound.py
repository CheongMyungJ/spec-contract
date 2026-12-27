"""Material for judging whether the planted contradictions were raised before development. usage: mkfound.py OUTDIR ARM..."""
import json, random, sys
from pathlib import Path
H = Path(__file__).parent; K = Path((H / ".key").read_text().strip()); out = Path(sys.argv[1]); arms = sys.argv[2:]; out.mkdir(exist_ok=True)
D = [d for d in json.loads((K / "decisions.json").read_text()) if d.get("conflict")]; P = json.loads((K / "picks.json").read_text())
names = dict(zip(random.sample(arms, len(arms)), "가나다라마바사아자차")); talks = []
for a in arms:
    L = {x["label"]: x for x in map(json.loads, (H / "runs" / a / "log.jsonl").read_text().splitlines())}
    for d in D:
        k = d["stage"]; t = []
        for n in range(4):
            if f"{k}-refine-{n}" in L: t.append({"팀의 메시지": L[f"{k}-refine-{n}"]["result"]})
            if f"{k}-qa-{n + 1}" in L and L[f"{k}-qa-{n + 1}"]["answer"]: t.append({"담당자의 답변": L[f"{k}-qa-{n + 1}"]["answer"]})
        talks.append({"team": names[a], "id": d["id"], "talk": t})
random.shuffle(talks)
w = lambda n, x: (out / n).write_text(json.dumps(x, ensure_ascii=False, indent=1), encoding="utf-8")
w("conflicts.json", [{"id": d["id"], **{k: d["conflict"][k] for k in ("requests", "quotes", "situation", "why")}, "담당자가 원하는 해결": next(o["text"] for o in d["options"] if o["key"] == P[d["id"]])} for d in D])
w("talks.json", talks); w("names.json", names); print("written", len(talks))
