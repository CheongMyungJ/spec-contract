"""Blind grading. usage: grade.py prepare | grade.py JUDGE BATCH"""
import json, random, subprocess, sys
from pathlib import Path
import base, sess
H=Path(__file__).parent; G=H/"grade"; tasks={x["id"]:x for x in json.loads((H/"items/tasks.json").read_text())}; IT=base.items(base.chapters()); N=4
if sys.argv[1]=="prepare":
    import b; R=random.Random(7); G.mkdir(exist_ok=True); codes={}; ids=list(tasks); R.shuffle(ids); left=[]
    for k,i in enumerate(ids):                                   # the two sizes of one task never meet in one batch
        s=["small","full"]; R.shuffle(s); left+=[(i,s[0],k%N),(i,s[1],(k+1+k//N%(N-1))%N)]
    R.shuffle(left)
    for i,size,n in left:
        c=f"{R.randrange(16**5):05x}"; codes[c]={"id":i,"size":size,"batch":n}; run=H/"runs"/f"{i}-{size}"; d=json.loads((run/"result.json").read_text())
        for j in (1,2):
            W=G/f"{j}-{n}"; (W/"runs").mkdir(parents=True,exist_ok=True); (W/f"runs/{c}.md").write_text(f"문제: {i}\n\n{d['message']}\n")
            old=G/"old"/size/i; 
            if not old.exists(): base.write(b.chosen(tasks[i],size),old)
            t=subprocess.run(["diff","-ruN","-U1",str(old),str(run/"w/requirements")],capture_output=True,text=True).stdout.replace(str(old),"전").replace(str(run/"w/requirements"),"후")
            (W/f"runs/{c}.diff").write_text(t)
    for j in (1,2):
        for n in range(N):
            W=G/f"{j}-{n}"; own=[v["id"] for v in codes.values() if v["batch"]==n]; assert len(own)==len(set(own))
            (W/"key.json").write_text(json.dumps([{**{k:tasks[i].get(k,"") for k in ("id","kind","request","situation","why")},"existing_text":[IT[e][1] for e in tasks[i].get("existing",[])]} for i in sorted(own)],ensure_ascii=False,indent=1))
    (G/"codes.json").write_text(json.dumps(codes,indent=0)); print(len(codes),[sum(v["batch"]==n for v in codes.values()) for n in range(N)])
else:
    j,n=sys.argv[1:]; r=sess.run(G/f"rec-{j}-{n}",G/f"{j}-{n}",(H/"grade.txt").read_text(),effort="high",tools="Bash Read Write Edit Grep Glob"); print(j,n,r.get("cost"),r.get("wall"),r.get("message",r.get("failed"))[-200:])
