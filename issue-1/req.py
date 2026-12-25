"""The same number check on projects whose source is a person's request (text is stored verbatim)."""
import sys,re,json,yaml,random
from pathlib import Path
sys.path.insert(0,"/home/user/spec-contract/src")
from speccontract.model import Project
from speccontract import trace, ears
sys.argv=[sys.argv[0]]+sys.argv[1:]
import importlib.util
src=open("proto.py").read().split("if __name__")[0]
ns={}
code=src[src.index("HEX="):src.index("def reqtext")]; exec("import re,json\n"+code,ns); nums=ns["nums"]
KO=re.compile(r"(\d+(?:\.\d+)?)\s*(만|천|백)?\s*(ms|밀리초|초|분|시간|mL|ml|도|%|℃|번|잔|g|L|리터|V|W|cm|회|개|일)?")
def kn(t):
    out=set()
    for m in KO.finditer(re.sub(r"REQ-\d+(-A\d+)?|`[^`]*`"," ",t)):
        v=float(m[1])*{"만":1e4,"천":1e3,"백":100}.get(m[2],1); u=m[3] or ""
        out.add((round(v*{"초":1000,"분":6e4,"시간":3.6e6}.get(u,1),3), "ms" if u in("ms","밀리초","초","분","시간") else {"ml":"mL","℃":"도"}.get(u,u)))
    return out
random.seed(3)
for root in sys.argv[1:]:
    root=Path(root); p=Project(root) if not hasattr(Project,"load") else Project.load(root)
    T={s["id"]:s for s in p.inventory()["statements"]}; key=next(k for k in ("text","lead") if k in next(iter(T.values())))
    n=f=nd=0; tot=caught=0; ex=[]
    for rid,r in p.reqs.items():
        S=r.raw.get("src"); S=[S] if isinstance(S,str) else S or []
        S=[s for s in S if s in T]
        a=kn(ears.sentence(r.raw)); a={x for x in a if x[0] not in(0,1)}
        if not a: continue
        n+=1; b=set().union(*(kn(str(T[s][key])) for s in S)) if S else set(); bv={x[0] for x in b}|{x[0]*10 for x in b if x[1]!="ms"}
        d={x for x in a if x[0] not in bv}
        if d:
            f+=1; der=bool(r.raw.get("derived")); nd+=not der
            if not der: ex.append((rid,sorted(d),ears.sentence(r.raw)[:170],S))
        for x in a:
            y=x[0]*random.choice([10,.1,2]); tot+=1; caught+=x[0] in bv and y not in bv
    print(f"== {root}: requirements {len(p.reqs)}, statements {len(T)} (key {key}); with a number {n}; number not in the cited request {f}, without `derived` {nd}; injected number faults caught {caught}/{tot}")
    for e in ex[:9]: print("   ",e)
