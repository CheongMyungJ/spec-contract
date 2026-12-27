"""usage: review.py TYPE REVIEWER   (reviewer 1 or 2). They see the request and the numbers, not the author's reasons."""
import json, random, sys
from pathlib import Path
import base, sess
H = Path(__file__).parent; T, n = sys.argv[1], sys.argv[2]; W = H / "review" / f"{T}-{n}"
items = json.loads((H / "author" / T / "items.json").read_text(encoding="utf-8"))
if not W.exists():
    base.write(base.chapters(), W / "requirements")
    t = [{"id": x["id"], "request": x["request"], **({} if T == "N" else {"existing": x["existing"]})} for x in items]
    random.Random(f"{T}{n}").shuffle(t)
    (W / "tasks.json").write_text(json.dumps(t, ensure_ascii=False, indent=1), encoding="utf-8")
r = sess.run(H / "review" / f"rec-{T}-{n}", W, (H / "review" / ("N.txt" if T == "N" else "mo.txt")).read_text(encoding="utf-8"), effort="high", tools="Bash Read Write Edit Grep Glob", timeout=7200, tries=2)
print(T, n, {k: r.get(k) for k in ("cost", "wall", "models", "failed")}, r.get("message", "")[-200:], flush=True)
