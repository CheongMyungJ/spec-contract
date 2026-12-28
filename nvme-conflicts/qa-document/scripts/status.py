"""Where does the refinement stand?"""
import json, time
from pathlib import Path
H = Path(__file__).parent; C = json.loads((H / "items/chapters.json").read_text()); R = H / "runs/B1"
rec = {f.parent.name: json.loads(f.read_text()) for f in R.glob("*/result.json")}; done = [c for c in C if (R / "snap" / c["id"]).exists()]
cost = sum(d["cost"] for d in rec.values()); wall = sum(d["wall"] for d in rec.values()); src = lambda L: sum(len(c["source"]) + 3 * len(c["own"]) for c in L); left = [c for c in C if c not in done]
doc = sum(len(f.read_text()) for f in (R / "w/requirements").glob("*.md")); print(f"chapters {len(done)}/{len(C)}  cost ${cost:.1f}  {wall/60:.0f} min  document {doc:,} chars in {len(list((R/'w/requirements').glob('*.md')))} files")
if done: print(f"left about {wall/src(done)*src(left)/60:.0f} min, ${cost/src(done)*src(left):.0f} (by amount of text)"); 
for c in done[-4:]:
    k = C.index(c) + 1; s = [d for n, d in rec.items() if n.startswith(f"{k}-")]; print(" ", k, c["id"], f"${sum(d['cost'] for d in s):.2f}", f"{sum(d['wall'] for d in s)/60:.1f} min")
