"""Did any experiment session look outside its folder? usage: audit.py [ARM ...]"""
import json, re, sys
from pathlib import Path
HERE = Path(__file__).parent
KEY = (HERE / ".key").read_text().strip()
SECRET = [KEY, KEY.split("/")[-1], str(HERE), "intent.json", "tests.json", "reference.c", "impl.c", *open(HERE / ".review").read().split()]
for arm in sys.argv[1:] or "ABC":
    ws = (HERE / "runs" / arm / "ws").read_text()
    other = [(HERE / "runs" / a / "ws").read_text() for a in "ABC" if a != arm and (HERE / "runs" / a / "ws").exists()]
    dirs = [d for d in Path.home().glob(".claude/projects/*") if ws.split("/")[-2] in d.name]
    n = files = 0; hits, outside = [], {}
    for f in (f for d in dirs for f in d.rglob("*.jsonl")):
        files += 1
        for line in f.open(encoding="utf-8"):
            try:
                m = json.loads(line).get("message")
            except json.JSONDecodeError:
                continue
            for c in (m or {}).get("content", []) if isinstance((m or {}).get("content"), list) else []:
                if c.get("type") != "tool_use":
                    continue
                n += 1; t = json.dumps(c["input"], ensure_ascii=False)
                hits += [(f.name[:8], s, t[:200]) for s in SECRET + other if s in t]
                for p in re.findall(r"(?<![\w.$}/])/(?:tmp|home|root|etc|usr|opt|var)[\w./-]*", t):
                    if not p.startswith(ws):
                        outside[p] = outside.get(p, 0) + 1
                if re.search(r"find\s+/(?:\s|\")|\.\./\.\.|ls\s+(-\w+\s+)?\.\.(?:\s|\"|$)", t):
                    hits.append((f.name[:8], "wide search", t[:200]))
    print(f"== {arm}: {files} transcripts, {n} tool calls, suspicious {len(hits)}")
    for h in hits[:20]: print("   ", h)
    for p, c in sorted(outside.items(), key=lambda x: -x[1])[:15]: print("    outside", c, p)
