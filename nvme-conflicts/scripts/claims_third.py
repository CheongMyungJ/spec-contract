"""The same point about T2-05 (blocks whose tag switches the check off) was ruled false once and real once. A third judge decides, seeing both sides."""
import json
from pathlib import Path
import base, sess
H=Path(__file__).parent; W=H/"grade/claims-third"; C=json.loads((H/"grade/codes.json").read_text())
a=next(x for x in json.loads((H/"grade/claims.json").read_text()) if C[x["code"]]["id"]=="T2-05" and "FFFFh" in x["what"]); b=json.loads((H/"grade/claims-added.json").read_text())[0]
why=lambda d,n: [next(x["why"] for x in json.loads((H/f"grade/{d}{j}/out.json").read_text()) if x["n"]==n) for j in (1,2)]
L=[{"n":1,"request":a["request"],"what":b["what"],"with":sorted({*a["with"],*b["with"]}),"arguments_false":why("claims",a["n"]),"arguments_real":why("claims-added",25)}]
if not W.exists(): base.write(base.chapters(),W/"requirements"); (W/"claims.json").write_text(json.dumps(L,ensure_ascii=False,indent=1))
P=(H/"claims.txt").read_text()+"\n\n이번에는 주장이 하나이고, 앞선 판정이 갈렸습니다. arguments_false와 arguments_real에 양쪽의 이유가 있습니다. 어느 쪽도 맞다고 미리 정하지 말고, 요구사항 원문을 직접 확인해 판정하세요."
(H/"grade/claims-third.txt").write_text(P); r=sess.run(H/"grade/rec-claims-third",W,P,effort="high",tools="Bash Read Write Edit Grep Glob"); print(L[0]["arguments_false"]); print(r.get("cost"),r.get("wall"),(W/"out.json").read_text())
