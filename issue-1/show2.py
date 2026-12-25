from proto import *
import random
o=json.load(open("out.json"))
m=[(s,[x for x in d if x!=3756],r) for s,d,r in o["miss"]]; m=[x for x in m if x[1]]
print("forward flags without the page-footer artefact:",len(m), "| artefact in",sum(3756 in nums(t["text"]) for t in text.values()),"statements")
for sid,d,rs in m:
    t=re.sub(r"\s+"," ",text[sid]["text"]); 
    w=[]
    for x in d[:3]:
        for pat in (rf"(?<![\w.]){x}(?![\w])",rf"\b0*{x:X}h\b" if isinstance(x,int) else "$^",rf"\b0*{x:b}b\b" if isinstance(x,int) else "$^"):
            k=re.search(pat,t)
            if k: w.append(t[max(0,k.start()-60):k.end()+45]); break
    der=[r for r in rs if p.reqs[r].raw.get("derived")]
    print(f"@ {sid} {d} -> {','.join(rs[:3])}{' D' if der else ''} | "+" || ".join(w))
