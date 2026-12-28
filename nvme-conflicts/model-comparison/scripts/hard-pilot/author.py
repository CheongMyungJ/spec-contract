"""usage: author.py KIND"""
import json, random, shutil, sys
from pathlib import Path
import sess
H = Path(__file__).parent; DOC = H.parent / "exp5/runs/B1/w/requirements"; T = sys.argv[1]; W = H / "author" / T
if not W.exists():
    shutil.copytree(DOC, W / "requirements"); f = sorted(p.name for p in DOC.glob("*.md") if p.name != "README.md"); random.Random(71).shuffle(f)
    (W / "seeds.txt").write_text("\n".join(f["ABCD".index(T)::4]) + "\n")
p = (H / "author.txt").read_text().replace("{KIND}", json.loads((H / "kinds.json").read_text())[T]).replace("{T}", T)
r = sess.run(H / "author" / f"rec-{T}", W, p, effort="high", tools="Bash Read Write Edit Grep Glob", timeout=7200, tries=2)
print(T, {k: r.get(k) for k in ("cost", "wall", "models", "failed")}, r.get("message", "")[-200:], flush=True)
