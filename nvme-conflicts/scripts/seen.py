"""Was the requirement that matters shown to a session (or to a helper it started)? usage: seen.py -> items/seen.json"""
import json, re
from pathlib import Path
import base
H=Path(__file__).parent; IT=base.items(base.chapters()); tasks={x["id"]:x for x in json.loads((H/"items/tasks.json").read_text())}
flat=lambda t: re.sub(r"\s+","",t)
def shown(f):
    out=[]
    for l in f.read_text(encoding="utf-8").splitlines():
        d=json.loads(l); m=d.get("message") or {}
        if d.get("type")=="user" and isinstance(m.get("content"),list):
            for x in m["content"]:
                if x.get("type")=="tool_result": c=x.get("content"); out.append(c if isinstance(c,str) else "".join(y.get("text","") for y in c or [] if isinstance(y,dict)))
    return flat(re.sub(r"(?m)^\s*\d+(\t|→)","","\n".join(out)))
def scan(run,x):
    F=list(run.glob("projects/**/*.jsonl")); main=[f for f in F if "subagents" not in f.parts]; sub=[f for f in F if "subagents" in f.parts]
    a,b="".join(map(shown,main)),"".join(map(shown,sub)); key=lambda i: flat(IT[i][1].split("\n\n")[1])
    all_=[i for i in IT if key(i) in a]; allb=[i for i in IT if key(i) in b]
    return {"main":{i:key(i) in a for i in x.get("existing",[])},"helper":{i:key(i) in b for i in x.get("existing",[])},"share_main":len(all_),"share_any":len(set(all_)|set(allb)),"helpers":len(sub),"chars":len(a)}
if __name__=="__main__":
    out={}
    for r in sorted((H/"runs").glob("*/result.json")):
        i,s=r.parent.name.rsplit("-",1)
        if i not in tasks: continue
        out[r.parent.name]=scan(r.parent,tasks[i])
    (H/"items/seen.json").write_text(json.dumps(out,indent=0)); print(len(out))
