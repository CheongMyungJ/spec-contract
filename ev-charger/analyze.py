"""Summary of the pilot. usage: analyze.py [ARM ...]"""
import difflib, json, sys
from pathlib import Path
import grade as G
HERE = Path(__file__).parent
fields, intents, tests, requests = G.load((HERE / ".key").read_text().strip())
kind, born = {i["id"]: i["kind"] for i in intents}, {i["id"]: i["stage"] for i in intents}
touch = {i["id"]: len(i.get("touches") or []) for i in intents}          # how many earlier requests the intent is tangled with
KINDS = ("stated", "implied", "unstated")
harm = {i["id"]: i.get("harm", "normal") for i in intents}
care = json.loads((Path((HERE / ".key").read_text().strip()) / "care.json").read_text())
src = {i["id"]: i.get("from") for i in intents}


def churn(arm, k):
    d = sorted((HERE / "runs" / arm / "snap").glob(f"{k}-*-graded"), key=lambda p: int(p.name.split("-")[1]))
    r = lambda p: (p / "controller.c").read_text(encoding="utf-8").splitlines() if (p / "controller.c").exists() else []
    return sum(1 for a, b in zip(d, d[1:]) for l in difflib.unified_diff(r(a), r(b), lineterm="", n=0) if l[:1] in "+-" and l[:3] not in ("+++", "---"))


out = {}
for arm in sys.argv[1:] or sorted(p.name for p in (HERE / "runs").iterdir()):
    L = [json.loads(l) for l in (HERE / "runs" / arm / "log.jsonl").read_text().splitlines()]
    ends = [x["stage"] for x in L if x["phase"] == "end"]
    first = {x["stage"]: x for x in L if x["label"].endswith("-grade-0")}
    s = {"stages": len(ends), "checked": 0, "broken": 0, "tests": 0, "failed": 0, "regress": 0, "kinds": {k: [0, 0] for k in KINDS}, "new": [0, 0], "touches": {k: [0, 0] for k in ("0", "1", "2+")}, "asked_text": 0, "harm": {h: [0, 0] for h in ("safety", "normal", "minor")}, "care": {c: [0, 0] for c in ("must", "mind", "-")}, "new_ids": [], "old_ids": []}
    print(f"\n=== {arm}")
    for k, g in sorted(first.items()):
        seen, bad = set(g["shown"]), set(g["broken"])
        s["checked"] += len(seen); s["broken"] += len(bad); s["tests"] += g["ran"]; s["failed"] += g["failed_n"]; s["regress"] += len(g["old"])
        s["new"][0] += len([i for i in bad if born[i] == k]); s["new"][1] += len([i for i in seen if born[i] == k])
        for i in seen:
            if born[i] == k:
                s["kinds"][kind[i]][1] += 1; s["kinds"][kind[i]][0] += i in bad
                s["harm"][harm[i]][1] += 1; s["harm"][harm[i]][0] += i in bad
                c = care.get(src[i] if isinstance(src[i], str) else (src[i] or [None])[0], "-"); s["care"][c][1] += 1; s["care"][c][0] += i in bad
                w = s["touches"][("0", "1", "2+")[min(touch[i], 2)]]; w[1] += 1; w[0] += i in bad
        s["new_ids"] += [i for i in sorted(bad) if born[i] == k]; s["old_ids"] += [f"{i}@{k}" for i in g["old"]]
        fixes = [x for x in L if x["stage"] == k and x["phase"] == "fix"]
        last = [x for x in L if x["stage"] == k and x["phase"] == "grade"][-1]
        print(f"  {k}: tests failed {g['failed_n']}/{g['ran']}, intents broken {sorted(bad)} (old: {g['old']}), fixes {len(fixes)}, left {last['failed_n']}, churn {churn(arm, k)}")
    for p in ("refine", "dev", "fix", "answer"):
        X = [x for x in L if x["phase"] == p]
        s[p] = {"n": len(X), "wall": sum(x["wall"] for x in X), "cost": round(sum(x["cost"] for x in X), 2)}
    s["total_wall"] = sum(s[p]["wall"] for p in ("refine", "dev", "fix")); s["total_cost"] = round(sum(s[p]["cost"] for p in ("refine", "dev", "fix")), 2)
    qa = [x for x in L if x["phase"] == "qa"]
    s["asked"], s["answer_chars"], s["rounds"] = sum(x["asked"] for x in qa), sum(len(x["answer"]) for x in qa), sum(x["asked"] > 0 for x in qa)
    said = {x["label"]: len(x["result"]) for x in L if x["phase"] == "refine"}
    s["asked_text"] = sum(said[f"{x['stage']}-refine-{int(x['label'].split('-')[-1]) - 1}"] for x in qa if x["asked"])
    s["left"] = sum(x["left"] > 0 for x in L if x["phase"] == "end"); s["churn"] = sum(churn(arm, k) for k in first)
    s["retries"] = sum(x.get("retries", 0) for x in L)
    s["gate"] = [x["gate"] for x in L if x["phase"] == "gate"]
    out[arm] = s
    print(json.dumps(s, ensure_ascii=False))
(HERE / "summary.json").write_text(json.dumps(out, ensure_ascii=False, indent=1))
