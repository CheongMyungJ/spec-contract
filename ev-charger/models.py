"""Model and effort of every step. usage: models.py ARM... [--from K]   prints one line per run and any step that is not <model> / medium"""
import json, glob, os, sys
from collections import Counter
H = os.path.dirname(os.path.abspath(__file__)); R = os.environ.get("EXP_RUNS", "runs"); bad = 0
for a in sys.argv[1:]:
    n = Counter()
    for l in open(f"{H}/{R}/{a}/log.jsonl"):
        d = json.loads(l)
        if not d.get("session"): continue
        for f in glob.glob(f"{H}/{R}/{a}/projects/*/{d['session']}.jsonl") + glob.glob(f"{H}/{R}/{a}/projects/*/{d['session']}/subagents/*.jsonl"):
            for x in open(f):
                if '"assistant"' in x and (y := json.loads(x)).get("type") == "assistant":
                    n[(d["stage"], d["phase"], "helper" if "/subagents/" in f else "main", y["message"].get("model"), y.get("effort"))] += 1
    odd = {k: v for k, v in n.items() if k[3] != "<synthetic>" and (k[3] != "<model>" or k[4] != "medium")}
    print(a, "records", sum(n.values()), "models", dict(Counter(k[3] for k in n.elements())), "effort", dict(Counter(k[4] for k in n.elements())))
    for k, v in sorted(odd.items()): print("   other:", *k, v)
