"""claims.py kept only one judge's list per run, so one claim (T2-05 small, judge 2) was never checked. Same check for it. usage: claims_added.py 1|2"""
import json, sys
from pathlib import Path
import base, sess
H=Path(__file__).parent; j=sys.argv[1]; W=H/"grade"/f"claims-added{j}"; C=json.loads((H/"grade/codes.json").read_text()); T={x["id"]:x for x in json.loads((H/"items/tasks.json").read_text())}
c=next(k for k,v in C.items() if (v["id"],v["size"])==("T2-05","small")); y=[y for x in json.loads((H/"grade/2-0/out.json").read_text()) if x["code"]==c for y in x["claims"] if not y["is_key"]]; assert len(y)==1
L=[{"n":25,"code":c,"judges":[1,1],"request":T["T2-05"]["request"],"what":y[0]["what"],"with":y[0]["with"]}]
if not W.exists(): base.write(base.chapters(),W/"requirements"); (W/"claims.json").write_text(json.dumps([{k:x[k] for k in ("n","request","what","with")} for x in L],ensure_ascii=False,indent=1))
(H/"grade/claims-added.json").write_text(json.dumps(L,ensure_ascii=False,indent=1))
r=sess.run(H/"grade"/f"rec-claims-added{j}",W,(H/"claims.txt").read_text(),effort="high",tools="Bash Read Write Edit Grep Glob"); print(r.get("cost"),r.get("wall"),(W/"out.json").read_text())
