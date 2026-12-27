"""Applies the decision rule. usage: verdict.py CAUSEDIR   (needs final.json, and the B and C runs in names.json)
Permutation test on the sums, one-sided in each direction as in the simulation of the plan (power2.py)."""
import itertools, json, sys
from pathlib import Path
H = Path(__file__).parent; d = Path(sys.argv[1]); names = {v: k for k, v in json.loads((d / "names.json").read_text()).items()}
intents = {i["id"]: i for i in json.loads((Path((H / ".key").read_text().strip()) / "intent.json").read_text())}
R = json.loads((d / "final.json").read_text()); arms = sorted(names.values())


def talk(a, k):                                        # did the team get at least one answer before it developed request k?
    return any(x["phase"] == "qa" and x["stage"] == k and x["asked"] for x in map(json.loads, (H / "runs" / a / "log.jsonl").read_text().splitlines()))


def test(f, title):
    n = {a: sum(f(g, a, r["request"]) for r in R if names[r["team"]] == a for g in r["groups"]) for a in arms}
    B, C = [n[a] for a in arms if a[0] == "B"], [n[a] for a in arms if a[0] == "C"]
    m = lambda x: sum(x) / len(x)
    al, dif = B + C, m(B) - m(C)
    sets = list(itertools.combinations(range(len(al)), len(C)))
    ds = [m([al[i] for i in range(len(al)) if i not in s]) - m([al[i] for i in s]) for s in sets]
    pc = sum(x >= dif - 1e-9 for x in ds) / len(ds); pb = sum(x <= dif + 1e-9 for x in ds) / len(ds)
    print(f"{title}: {n}  B {m(B):.2f}  C {m(C):.2f}  B-C {dif:+.2f}  p(C lower) {pc:.3f}  p(B lower) {pb:.3f}")
    return dif, pc, pb


dif, pc, pb = test(lambda g, a, k: 1, "causes")
print("VERDICT:", "C is better" if dif >= 2 and pc <= .1 else "B is better" if dif <= -2 and pb <= .1 else "not decided")
test(lambda g, a, k: talk(a, k), "causes without requests that ended without a question")
test(lambda g, a, k: any(intents[i].get("harm") == "safety" for i in g["intents"] if i in intents), "safety")
test(lambda g, a, k: all(intents[i]["stage"] < k for i in g["intents"] if i in intents), "earlier intents broken")
