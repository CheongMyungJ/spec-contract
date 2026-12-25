"""Prototype of the checks proposed in the issue, measured on NVMe (read only)."""
import json, re, sys, random, collections, yaml
from pathlib import Path
R=Path("/home/user/spec-contract"); sys.path.insert(0,str(R/"src"))
from speccontract.model import Project
from speccontract import trace, ears
P=R/"projects/nvme-1.4c"
p=Project(P) if not hasattr(Project,"load") else Project.load(P)
text={s["id"]:s for s in json.load(open(P/"private/statements.json"))}
tr,_=trace.analyse(p); fwd=tr["forward"]; exc=p.exclusions()
HEX=re.compile(r"\b([0-9A-Fa-f]+)h\b"); BIN=re.compile(r"\b([01]+)b\b"); DEC=re.compile(r"(?<![\w.])(\d+(?:,\d{3})*(?:\.\d+)?)(?![\w]|\.\d)")
WORD={"zero":0,"one":1,"two":2,"three":3,"four":4,"eight":8,"sixteen":16}
def strip_refs(t):
    t=re.sub(r"\b[Ss]ections?\s+[\dA-Z]+(?:\.\d+)*(?:(?:,| and| or)+\s*\d+(?:\.\d+)+)*"," ",t); t=re.sub(r"\b(Figure|Table|bits?|bytes?|Bytes?|Bits?|Dword|Dwords|revision|Revision|step|chapter)\s+\d+(?:[:.]\d+)*"," ",t)
    t=re.sub(r"\b\d{1,3}:\d{1,3}\b"," ",t); t=re.sub(r"\n\s*-\s*(?:\(?[a-z0-9]{1,2}[.)])"," ",t); return re.sub(r"^\s*\(?\d{1,2}[.)]\s"," ",t)
def nums(t,words=False):
    t=strip_refs(t); out=set()
    for m in HEX.finditer(t): out.add(int(m[1],16))
    t=HEX.sub(" ",t)
    for m in BIN.finditer(t): out.add(int(m[1],2))
    t=BIN.sub(" ",t)
    for m in DEC.finditer(t):
        v=float(m[1].replace(",","")); out.add(int(v) if v==int(v) else v)
    t2=re.sub(r"0x([0-9A-Fa-f]+)",lambda m:(out.add(int(m[1],16)) or " "),t)
    if words:
        for w,v in WORD.items():
            if re.search(rf"\b{w}\b",t,re.I): out.add(v)
    return out
def reqtext(r):
    raw=r.raw; s=ears.sentence(raw)+" "+str(raw.get("derived") or "")+" "+str(raw.get("title") or "")+" "+json.dumps(raw.get("contracts") or [],ensure_ascii=False)+" "+str(raw.get("noncontract") or "")
    for n in set(re.findall(r"[A-Za-z_][\w.]*",s)):      # one level of names the contract leans on
        if n in p.signals: s+=" "+str(p.signals[n].desc)
        elif n in p.defs: s+=" "+json.dumps(p.defs[n],ensure_ascii=False,default=str)
    return s
RT={rid:reqtext(r) for rid,r in p.reqs.items()}
TRIV={0,1}
if __name__=="__main__":
    miss=[];have=0
    for sid,rs in fwd.items():
        if sid not in text: continue
        a=nums(text[sid]["text"])-TRIV
        if not a: continue
        have+=1; b=set().union(*(nums(RT[r],True) for r in rs))
        loose=" ".join(RT[r] for r in rs)
        d={x for x in a-b if str(x) not in loose and format(int(x),"X") not in loose}
        if d: miss.append((sid,sorted(d),rs))
    print(f"G2 forward: statements with a number other than 0/1: {have}; a number absent from every requirement: {len(miss)}")
    extra=[]; hv=0
    for rid,r in p.reqs.items():
        src=[r.raw.get("src")] if isinstance(r.raw.get("src"),str) else r.raw.get("src") or []
        if not src or not all(s in text for s in src): continue
        a=nums(ears.sentence(r.raw))-TRIV
        if not a: continue
        hv+=1; d=a-set().union(*(nums(text[s]["text"],True)|{int(x) for x in re.findall(r"\d+",text[s]["text"]) if len(x)<16} for s in src))
        if d: extra.append((rid,sorted(d),bool(r.raw.get("derived")),src))
    print(f"G2 backward: requirements with a number {hv}; number not in the cited source {len(extra)}, of those without `derived` {sum(not e[2] for e in extra)}")
    bad=[]; tot=0
    for rid,r in p.reqs.items():
        src=[r.raw.get("src")] if isinstance(r.raw.get("src"),str) else r.raw.get("src") or []
        ks=[s for s in src if s in text]
        if not ks: continue
        tot+=1; T=" ".join(text[s]["text"] for s in ks)
        strong=bool(re.search(r"\b(shall|must|mandatory|prohibited|required|not (permitted|allowed))\b",T,re.I)); weak=bool(re.search(r"\bshould\b|\brecommended\b",T,re.I))
        q=r.raw["priority"]
        if (q=="must" and not strong) or (q=="should" and not weak) or (q=="may" and not re.search(r"\bmay\b|\boptional|\bpermitted\b|\ballowed\b",T,re.I)): bad.append((rid,q,bool(r.raw.get("derived")),ks,len(src)-len(ks)))
    print(f"G3: requirements compared {tot}; strength without a matching word in the source {len(bad)}, of those without `derived` {sum(not b[2] for b in bad)}", collections.Counter(b[1] for b in bad))
    refs=collections.Counter(); st=0
    for s in text.values():
        x=re.findall(r"\b[Ss]ection\s+(\d+(?:\.\d+)+|\d+)|\b(Figure\s+\d+)",s["text"]); st+=bool(x)
        for a,b in x: refs[a and "S"+a or b]+=1
    print(f"P3: statements with an internal reference {st} of {len(text)}; distinct targets {len(refs)}")
    json.dump(dict(miss=miss,extra=extra,bad=bad,refs=list(refs)),open("out.json","w"),ensure_ascii=False)
