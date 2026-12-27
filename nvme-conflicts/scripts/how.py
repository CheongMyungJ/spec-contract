"""How did a session come to see the requirement that matters? usage: how.py -> items/how.json"""
import json, re, collections
from pathlib import Path
import base, seen
H=Path(__file__).parent; IT=seen.IT; flat=seen.flat; out={}
def steps(f):
    use={}; n=0
    for l in f.read_text(encoding="utf-8").splitlines():
        d=json.loads(l); m=d.get("message") or {}
        for x in m.get("content") or [] if isinstance(m.get("content"),list) else []:
            if x.get("type")=="tool_use": n+=1; use[x["id"]]=(n,x["name"],x["input"].get("command") or json.dumps(x["input"],ensure_ascii=False))
            elif x.get("type")=="tool_result":
                c=x.get("content"); c=c if isinstance(c,str) else "".join(y.get("text","") for y in c or [] if isinstance(y,dict)); yield use[x["tool_use_id"]],flat(re.sub(r"(?m)^\s*\d+(\t|→)","",c))
if __name__=="__main__":
    for i,t in seen.tasks.items():
        if t["kind"]=="N": continue
        for s in ("small","full"):
            r=H/"runs"/f"{i}-{s}"; f=next(r.glob("projects/*/*.jsonl")); S=list(steps(f))
            for e in t["existing"]:
                k=flat(IT[e][1].split("\n\n")[1]); (n,name,cmd),text=next((u,x) for u,x in S if k in x)
                # a line of a search carries only the sentence; a passage that was read carries the lines around it
                around=flat(IT[e][1].split("\n\n")[2].split("\n")[0]) in text
                out[f"{i}-{s}-{e}"]={"step":n,"of":max(u[0] for u,_ in S),"by":"read" if around else "search","command":cmd[:300]}
    (H/"items/how.json").write_text(json.dumps(out,ensure_ascii=False,indent=0)); 
    for s in ("small","full"): 
        for k in ("T1","T2","T3"): print(s,k,collections.Counter(v["by"] for x,v in out.items() if x.startswith(k) and f"-{s}-" in x))
