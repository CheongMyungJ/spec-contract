import json, sys
from pathlib import Path
import base, sess
H = Path(__file__).parent; n = int(sys.argv[1]); W = H / "product" / f"w{n}"; plan = json.loads((H / "product/plan.json").read_text())
if not W.exists(): base.write(base.chapters(), W / "requirements")
p = (H / "product/prompt.txt").read_text().replace("{chapters}", "\n".join(f"- {c}: {plan['want'][c]}개" for c in plan["groups"][n]))
r = sess.run(H / "product" / f"rec{n}", W, p, effort="high", tools="Bash Read Write Edit Grep Glob", timeout=7200, tries=2)
print(n, {k: r.get(k) for k in ("cost", "wall", "failed")}, r.get("message", "")[-300:], flush=True)
