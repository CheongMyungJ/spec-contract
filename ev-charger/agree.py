"""Compares the two judges, writes final.json where they agree and dispute.json for the third. usage: agree.py CAUSEDIR"""
import json, random, sys
from pathlib import Path
d = Path(sys.argv[1]); I = json.loads((d / "items.json").read_text()); J = [{(x["team"], x["request"]): x["groups"] for x in json.loads((d / f"judge{j}.json").read_text())} for j in (1, 2)]
part = lambda g: sorted(sorted(x["intents"]) for x in g); final, dispute, tot = [], [], [0, 0]
for i in I:
    k = (i["team"], i["request"]); want = sorted(x["id"] for x in i["deviations"])
    for n, j in enumerate(J):
        assert k in j, f"judge {n + 1} left out {k}"
        assert sorted(x for g in j[k] for x in g["intents"]) == want, f"judge {n + 1} {k}: {j[k]} != {want}"
        tot[n] += len(j[k])
    if part(J[0][k]) == part(J[1][k]): final.append({"team": k[0], "request": k[1], "groups": J[0][k]})
    else:
        o = [J[0][k], J[1][k]]; random.shuffle(o); dispute.append({"team": k[0], "request": k[1], "code": i["code"], "fix": i["fix"], "opinion 1": o[0], "opinion 2": o[1]})
(d / "agreed.json").write_text(json.dumps(final, ensure_ascii=False, indent=1)); (d / "dispute.json").write_text(json.dumps(dispute, ensure_ascii=False, indent=1))
print("items", len(I), "deviations", sum(len(i["deviations"]) for i in I), "groups", tot, "agreed items", len(final), "to the third judge", len(dispute))
