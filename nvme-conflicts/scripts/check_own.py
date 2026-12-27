import shutil, sys
from pathlib import Path
import base, sess
H = Path(__file__).parent; tag = sys.argv[1]; W = H / "product" / f"check{tag}"
if not W.exists(): base.write(base.chapters(), W / "requirements"); shutil.copy(H / "product/own.json", W)
r = sess.run(H / "product" / f"rec-check{tag}", W, (H / "product/check.txt").read_text(), effort="high", tools="Bash Read Write Edit Grep Glob", timeout=7200, tries=2)
print(tag, {k: r.get(k) for k in ("cost", "wall", "failed")}, r.get("message", "")[-300:], flush=True)
