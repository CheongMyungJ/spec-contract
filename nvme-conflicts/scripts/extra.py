import json, shutil, sys
from pathlib import Path
import base, sess
H=Path(__file__).parent; X=H/"extra"; what,j=sys.argv[1:]; W=X/f"{what}{j}"
if not W.exists():
    if what=="handling":
        (W/"runs").mkdir(parents=True); C=json.loads((H/"grade/codes.json").read_text()); T={x["id"]:x for x in json.loads((H/"items/tasks.json").read_text())}; IT=base.items(base.chapters())
        for c,v in C.items():
            if T[v["id"]]["kind"]!="N": shutil.copy(H/f"grade/1-{v['batch']}/runs/{c}.md",W/"runs")
        (W/"key.json").write_text(json.dumps([{**{k:t[k] for k in ("id","request","situation","why")},"existing_text":[IT[e][1] for e in t["existing"]]} for t in T.values() if t["kind"]!="N"],ensure_ascii=False,indent=1))
    else:
        base.write({f.stem:f.read_text() for f in sorted((H/"product/check3/requirements").glob("NVME-*.md"))},W/"requirements")
        (W/"claims.json").write_text(json.dumps([{k:x.get(k) for k in ("id","with","situation","why")} for x in json.loads((H/"product/check3/bad.json").read_text())],ensure_ascii=False,indent=1))
r=sess.run(X/f"rec-{what}{j}",W,(X/f"{what}.txt").read_text(),effort="high",tools="Bash Read Write Edit Grep Glob"); print(what,j,r.get("cost"),r.get("wall"),r.get("message",r.get("failed"))[-250:])
