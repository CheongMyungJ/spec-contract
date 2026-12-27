import json, sys
from pathlib import Path
import base, sess
H = Path(__file__).parent; IT = base.items(base.chapters()); n = sys.argv[1]; W = H / "closed" / f"_judge{n}"
(W / "messages").mkdir(parents=True, exist_ok=True)
items = {x["id"]: x for f in (H / "author").glob("T*/items.json") for x in json.loads(f.read_text(encoding="utf-8"))}
ids = [i for i in sorted(items) if (H / "closed" / i / "result.json").exists()]
(W / "key.json").write_text(json.dumps([{**{k: items[i][k] for k in ("id", "request", "situation", "why")}, "existing_text": [IT[e][1] for e in items[i]["existing"]]} for i in ids], ensure_ascii=False, indent=1))
for i in ids: (W / f"messages/{i}.md").write_text(json.loads((H / "closed" / i / "result.json").read_text())["message"])
r = sess.run(H / "closed" / f"_rec{n}", W, (H / "judge_closed.txt").read_text(), effort="high", tools="Bash Read Write Edit Grep Glob", timeout=3600)
print(n, r.get("cost"), r.get("wall"), r.get("message", r.get("failed")))
