"""Keeps the tasks that passed every check, 8 of each kind in the authors' order, and draws the order of the runs."""
import json, random
from pathlib import Path
from agree import L
H=Path(__file__).parent; J=[L(f"closed/_judge{n}/out.json") for n in (1,2)]; M=L("review/match/out.json"); keep=[]; why={}
for T in ("T1","T2","T3","N"):
    I=L(f"author/{T}/items.json"); R=[L(f"review/{T}-{n}/verdicts.json") for n in (1,2)]; ok=[]
    for i,x in I.items():
        if T=="N": bad=["conflict seen"]*any(r[i]["conflict"] for r in R)
        else:
            bad=["reviewer sees no conflict"]*(not all(r[i]["conflict"] for r in R))
            if not bad: bad+=["other situation"]*(not(M[i]["r1_same"] and M[i]["r2_same"]))+["known without the document"]*any(j[i]["level"]=="known" for j in J)
            if T=="T3": bad+=["not needed together"]*(not all(r[i].get("without",{}).get(e) for r in R for e in x["existing"]))
        if bad: why[i]=bad
        else: ok.append({**x,"kind":T,"closed":[j[i]["level"] for j in J] if T!="N" else [],"others":sorted({o for r in R for o in r[i].get("others",[])}-set(x.get("existing",[])))})
    print(T,"passed",len(ok),"of",len(I)); keep+=ok[:8]
print("left out",why); use=[e for x in keep for e in x.get("existing",[])]; print("tasks",len(keep),"requirement used twice",len(use)-len(set(use)))
if len(keep)==32:
    (H/"items/tasks.json").write_text(json.dumps(keep,ensure_ascii=False,indent=1)); o=[f"{x['id']}:{s}" for x in keep for s in ("small","full")]; random.Random(20261229).shuffle(o); (H/"items/order.json").write_text(json.dumps(o)); print("written")
