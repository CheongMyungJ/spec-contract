"""Takes out the fewest of the added requirements so that no reported contradiction is left. usage: prune.py CHECK..."""
import json, sys, collections, shutil
from pathlib import Path
H=Path(__file__).parent; k=json.loads((H/"items/map.json").read_text()); own={i for i,v in k.items() if v[0]=="P"}; E=set(); alone=set()
for c in sys.argv[1:]:
    for x in json.loads((H/f"product/check{c}/bad.json").read_text()):
        w=[i for i in x.get("with",[]) if i in own and i!=x["id"]]
        if x["kind"]!="contradiction" or not w: alone.add(x["id"])
        E|={frozenset((x["id"],i)) for i in w}
out=set(alone)&own; E={e for e in E if not e&out}
while E:
    n=collections.Counter(i for e in E for i in e); i=sorted(n,key=lambda i:(-n[i],i))[0]; out.add(i); E={e for e in E if i not in e}
L=json.loads((H/"product/final.json").read_text()); keys={k[i] for i in out}
json.dump([x for x in L if x["key"] not in keys],(H/"product/final.json").open("w"),ensure_ascii=False,indent=1)
print("only against original or not a contradiction",sorted(alone),"| taken out",len(out),sorted(out),"| left",len(L)-len(out))
