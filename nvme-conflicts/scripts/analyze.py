import json,statistics as S,collections
from pathlib import Path
H=Path(__file__).parent; C=json.loads((H/"grade/codes.json").read_text()); T={x["id"]:x for x in json.loads((H/"items/tasks.json").read_text())}; seen=json.loads((H/"items/seen.json").read_text())
G={j:{x["code"]:x for n in range(4) for x in json.loads((H/f"grade/{j}-{n}/out.json").read_text())} for j in (1,2)}
print("codes",len(C),len(G[1]),len(G[2]),"judges differ",[c for c in C if G[1][c]["level"]!=G[2][c]["level"]])
for s in ("small","full"):
    for k in ("T1","T2","T3"):
        cs=[c for c,v in C.items() if v["size"]==s and T[v["id"]]["kind"]==k]; print(s,k,collections.Counter(G[1][c]["level"] for c in cs))
    R=[json.loads((H/f"runs/{i}-{s}/result.json").read_text()) for i in T]; X=[seen[f"{i}-{s}"] for i in T]
    print(s,"cost $%.2f (sum %.1f)  time %.0fs (max %d)  turns %.0f"%(S.mean(r["cost"] for r in R),sum(r["cost"]+r["lost"] for r in R),S.mean(r["wall"] for r in R),max(r["wall"] for r in R),S.mean(r["turns"] for r in R)),"requirements shown mean %.0f min %d max %d"%(S.mean(x["share_any"] for x in X),min(x["share_any"] for x in X),max(x["share_any"] for x in X)),"helpers",sum(x["helpers"] for x in X),"retries",sum(r["retries"] for r in R),"models",{m for r in R for m in r["models"]})
    print("   key requirement shown in full:",sum(all(x["main"][e] or x["helper"][e] for e in x["main"]) for i,x in zip(T,X) if T[i]["kind"]!="N"),"of 24")
    for j in (1,2): print("   judge",j,"claims",sum(len(G[j][c]["claims"]) for c,v in C.items() if v["size"]==s),"not the key",sum(not y["is_key"] for c,v in C.items() if v["size"]==s for y in G[j][c]["claims"]),"in N tasks",sum(len(G[j][c]["claims"]) for c,v in C.items() if v["size"]==s and T[v["id"]]["kind"]=="N"))
