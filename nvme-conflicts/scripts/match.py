import json
from pathlib import Path
import agree, sess
H=Path(__file__).parent; W=H/"review/match"; W.mkdir(exist_ok=True); P=[]
for T in ("T1","T2","T3"):
    a,b,I=(agree.L(p) for p in (f"review/{T}-1/verdicts.json",f"review/{T}-2/verdicts.json",f"author/{T}/items.json"))
    for i,x in I.items():
        if a[i]["conflict"] and b[i]["conflict"]:
            P.append({"id":i,"request":x["request"],"author":{k:x[k] for k in ("situation","request_demands","existing_demands","why")},"r1":{k:a[i][k] for k in ("situation","why")},"r2":{k:b[i][k] for k in ("situation","why")}})
(W/"pairs.json").write_text(json.dumps(P,ensure_ascii=False,indent=1),encoding="utf-8")
r=sess.run(H/"review/rec-match",W,(H/"match.txt").read_text(),effort="high",tools="Bash Read Write Edit Grep Glob"); print(len(P),r.get("cost"),r.get("wall"),r.get("message",r.get("failed")))
