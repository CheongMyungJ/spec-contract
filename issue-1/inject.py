"""Recall: change one number, or the strength, of a correct requirement; does a mechanical check see it?"""
from proto import *
random.seed(7)
def srcs(r): s=r.raw.get("src"); s=[s] if isinstance(s,str) else s or []; return s
N=dict(total=0,caught=0,noflagbefore=0); numeric=0; allreq=0
for rid,r in p.reqs.items():
    S=[s for s in srcs(r) if s in text]
    if not S or len(S)<len(srcs(r)): continue
    allreq+=1
    sent=ears.sentence(r.raw); ns=sorted(nums(sent)-TRIV)
    if not ns: continue
    numeric+=1
    base=set().union(*(nums(text[s]["text"],True)|{int(x) for x in re.findall(r"\d+",text[s]["text"]) if len(x)<16} for s in S))
    for x in ns:
        if not isinstance(x,int): continue
        y=random.choice([x*10,x+1,max(2,x//10),x-1]); 
        if y==x: continue
        N["total"]+=1; N["noflagbefore"]+=x in base
        N["caught"]+= (y not in base and x in base)
print("requirements with text sources only:",allreq,"with a number other than 0/1:",numeric); print("number faults",N)
G=dict(total=0,caught=0)
for rid,r in p.reqs.items():
    S=[s for s in srcs(r) if s in text]
    if not S or r.raw["priority"]=="may": continue
    T=" ".join(text[s]["text"] for s in S); strong=bool(re.search(r"\b(shall|must|mandatory|prohibited|required)\b",T,re.I)); weak=bool(re.search(r"\bshould\b|\brecommended\b|encouraged",T,re.I))
    G["total"]+=1; q="should" if r.raw["priority"]=="must" else "must"
    G["caught"]+=(q=="must" and not strong) or (q=="should" and not weak)
print("strength faults",G)
# kinds of content a number check cannot see
cmpn=sum(bool(re.search(r"이상|이하|초과|미만|넘|밑",ears.sentence(r.raw))) for r in p.reqs.values()); print("requirements whose sentence has a boundary word:",cmpn,"of",len(p.reqs))
