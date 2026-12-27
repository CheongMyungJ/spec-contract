import json, shutil, sys
from pathlib import Path
import base, sess
H = Path(__file__).parent; T = sys.argv[1]; A = H / "author"; W = A / T
if not W.exists():
    base.write(base.chapters(), W / "requirements"); shutil.copy(H / "rank.py", W)
    (W / "seeds.txt").write_text("\n".join(json.loads((A / "seeds.json").read_text())[T]) + "\n"); (W / "own.txt").write_text("\n".join(json.loads((A / "seeds.json").read_text())["own"]) + "\n")
p = (A / "common.txt").read_text() + ("" if T == "N" else (A / "mo.txt").read_text()) + (A / f"{T}.txt").read_text() + ("" if T == "N" else (A / "tail_mo.txt").read_text().replace("{T}", T))
r = sess.run(A / f"rec-{T}", W, p, effort="high", tools="Bash Read Write Edit Grep Glob", timeout=7200, tries=2)
print(T, {k: r.get(k) for k in ("cost", "wall", "models", "failed")}, r.get("message", "")[-300:], flush=True)
