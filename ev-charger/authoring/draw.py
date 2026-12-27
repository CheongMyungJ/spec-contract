"""Checks the form of the decisions and draws what the owner really wants. Prints counts, never contents."""
import json, os, random, sys
from collections import Counter
from pathlib import Path
K = Path((Path(__file__).parent / ".key").read_text().strip())
D, R, F = (json.loads((K / f).read_text(encoding="utf-8")) for f in ("decisions.json", "requests.json", "interface.json"))
bad, ids = [], {d["id"]: d for d in D}
text = {r["stage"]: r["text"] for r in R}
if [r["stage"] for r in R] != list(range(1, 11)): bad.append("requests must be 1..10")
if len(ids) != len(D): bad.append("a decision id twice")
for d in D:
    i, o, c = d["id"], d["options"], d.get("conflict")
    if sum(x["weight"] for x in o) != 100 or not 2 <= len(o) <= 4: bad.append(f"{i}: weights or number of options")
    if max(x["weight"] for x in o) > 70: bad.append(f"{i}: an answer above 70")
    if sum(d["care"].values()) != 100 or set(d["care"]) != {"must", "mind", "none"}: bad.append(f"{i}: care")
    if any(t >= d["stage"] for t in d["touches"]): bad.append(f"{i}: touches a later request")
    if any(q not in ids or not set(v) <= {x["key"] for x in ids[q]["options"]} for q, v in (d.get("requires") or {}).items()): bad.append(f"{i}: requires")
    if c:
        if d["care"]["none"]: bad.append(f"{i}: a conflict nobody cares about")
        if max(c["requests"]) != d["stage"]: bad.append(f"{i}: the conflict arises at another request")
        for s in c["requests"]:
            if " ".join(c["quotes"][str(s)].split()) not in " ".join(text[s].split()): bad.append(f"{i}: the quote of request {s} is not in it")
C = [d for d in D if d.get("conflict")]
two = sum(len(d["conflict"]["requests"]) == 2 for d in C)
if (two, len(C) - two) != (6, 4): bad.append(f"conflicts: {two} of two, {len(C) - two} of more")
print("decisions", len(D), "per request", [sum(d["stage"] == s for d in D) for s in range(1, 11)], "touching two or more", sum(len(d["touches"]) > 1 for d in D),
      "\nconflicts", two, "+", len(C) - two, "at", sorted(d["stage"] for d in C), "misworded", sum(bool(d.get("misworded")) for d in D), "requires", sum(bool(d.get("requires")) for d in D),
      "\nfields", len(F), "request length", [len(text[s]) for s in sorted(text)])
print("\n".join(bad) or "form is right")
if bad or "--draw" not in sys.argv: sys.exit(bool(bad))
if (K / "picks.json").exists(): sys.exit("already drawn")
seed = int.from_bytes(os.urandom(8), "big"); rnd = random.Random(seed)
picks, care, free = {}, {}, []
for d in D:
    o = rnd.choices([x["key"] for x in d["options"]], [x["weight"] for x in d["options"]])[0]
    c = rnd.choices(["must", "mind", "none"], [d["care"][k] for k in ("must", "mind", "none")])[0]
    if any(picks.get(q) not in v for q, v in (d.get("requires") or {}).items()):
        continue
    if c == "none": free.append(d["id"])
    else: picks[d["id"]], care[d["id"]] = o, c
for n, x in (("picks", picks), ("care", care), ("free", free), ("seed", seed)):
    (K / f"{n}.json").write_text(json.dumps(x, ensure_ascii=False, indent=1))
top = sum(picks[d["id"]] == max(d["options"], key=lambda x: x["weight"])["key"] for d in D if d["id"] in picks)
print("drawn", len(picks), "the most common answer", top, "nobody cares", len(free), Counter(care.values()))
