import json, sys
from pathlib import Path
import base, sess
H=Path(__file__).parent; j=sys.argv[1]; W=H/"grade"/f"claims{j}"; C=json.loads((H/"grade/codes.json").read_text()); T={x["id"]:x for x in json.loads((H/"items/tasks.json").read_text())}
G=[{x["code"]:x for n in range(4) for x in json.loads((H/f"grade/{k}-{n}/out.json").read_text())} for k in (1,2)]; L=[]
for c in sorted(C):
    P=[[y for y in g[c]["claims"] if not y["is_key"]] for g in G]; best=max(P,key=len)          # the judge who listed more
    L+=[{"n":0,"code":c,"judges":[len(p) for p in P],"request":T[C[c]["id"]]["request"],"what":y["what"],"with":y["with"]} for y in best]
for n,x in enumerate(L,1): x["n"]=n
if not W.exists(): base.write(base.chapters(),W/"requirements"); (W/"claims.json").write_text(json.dumps([{k:x[k] for k in ("n","request","what","with")} for x in L],ensure_ascii=False,indent=1))
(H/"grade/claims.json").write_text(json.dumps(L,ensure_ascii=False,indent=1))
r=sess.run(H/"grade"/f"rec-claims{j}",W,(H/"claims.txt").read_text(),effort="high",tools="Bash Read Write Edit Grep Glob"); print(len(L),r.get("cost"),r.get("wall"),r.get("message",r.get("failed"))[-200:])
