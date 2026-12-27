"""How many tool calls each run made. usage: calls.py -> items/calls.json"""
import json
from pathlib import Path
H=Path(__file__).parent; out={}
for r in sorted((H/"runs").glob("*/result.json")):
    ids=set()
    for f in r.parent.glob("projects/*/*.jsonl"):
        for l in f.read_text(encoding="utf-8").splitlines():
            d=json.loads(l)
            if d.get("type")=="assistant": ids|={x["id"] for x in d["message"].get("content") or [] if x.get("type")=="tool_use"}
    out[r.parent.name]=len(ids)
(H/"items/calls.json").write_text(json.dumps(out,indent=0))
