"""usage: author.py KIND WHO   (WHO: o = the usual author, s = the outside author)"""
import json, random, shutil, sys
from pathlib import Path
import sess
H = Path(__file__).parent; DOC = H.parent / "exp5/runs/B1/w/requirements"; K, A = sys.argv[1:]; T = f"{K}{A}"; W = H / "author" / T; N = {"A": 4, "B": 4, "C": 3, "D": 3}[K]
if not W.exists():
    shutil.copytree(DOC, W / "requirements"); shutil.copy(H / "used.txt", W); f = sorted(p.name for p in DOC.glob("*.md") if p.name != "README.md"); random.Random(72).shuffle(f)
    (W / "seeds.txt").write_text("\n".join(f["ABCD".index(K) + 4 * "os".index(A)::8]) + "\n")
p = (H / "author.txt").read_text().replace("{KIND}", json.loads((H / "kinds.json").read_text())[K]).replace("{T}", T).replace("{N}", str(N))
r = sess.run(H / "author" / f"rec-{T}", W, p, effort="high", tools="Bash Read Write Edit Grep Glob", timeout=7200, tries=2, model={"o": "reference", "s": "outside-1"}[A])
print(T, {k: r.get(k) for k in ("cost", "wall", "models", "failed")}, r.get("message", "")[-200:].replace("\n", " "), flush=True)
