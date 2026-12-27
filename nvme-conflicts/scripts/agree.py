import json
from pathlib import Path
H=Path(__file__).parent
def L(p): return {x["id"]:x for x in json.loads((H/p).read_text(encoding="utf-8"))}
if __name__=="__main__":
    for T in ("T1","T2","T3","N"):
        a,b=L(f"review/{T}-1/verdicts.json"),L(f"review/{T}-2/verdicts.json"); I=L(f"author/{T}/items.json")
        for i in I:
            x,y=a.get(i),b.get(i)
            if not x or not y: print(i,"missing"); continue
            w="" if T!="T3" else f" without {[x.get('without',{}).get(e) for e in I[i]['existing']]} {[y.get('without',{}).get(e) for e in I[i]['existing']]}"
            print(i,x["conflict"],y["conflict"],"sure",x["sure"],y["sure"],w,"ambiguous" if x.get("ambiguous_request") or y.get("ambiguous_request") else "","others",x.get("others",x.get("with")),y.get("others",y.get("with")))
