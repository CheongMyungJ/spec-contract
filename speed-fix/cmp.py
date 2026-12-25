# old method (one question per pair) against the new one, over every case, with only some situations recorded so that some cases stay unseen
import sys,time,random
from pathlib import Path
import z3
from speccontract import confirm,verify,model
root,some,part,parts=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4])
p=model.Project(Path(root)); b=confirm.Board(verify.Model(p),[q['id'] for q in p.properties],())
w,_=b.wanted(); random.seed(5); ids=sorted(b.recorded)
good=sorted(random.sample(ids,min(some,len(ids))))
def shows(i,c):
    said=b.recorded[i]["expect"]
    if (said if isinstance(said,str) else "do")!=c.kind: return False
    s=b.s if c.kind=="do" else b._bare()
    return s.check(*b.known[i][0],z3.Not(c.z))==z3.unsat
t=time.time(); new={id(c) for c in b.unseen(w,good)}; tn=time.time()-t
mine=w[part::parts]; t=time.time(); bad=miss=0
for c in mine:
    o=not any(shows(i,c) for i in good); miss+=o; bad+=o!=(id(c) in new)
print(f"{root} part {part}: {len(mine)} of {len(w)} cases, {len(good)} situations, unseen {miss}, DIFFERENT {bad}; new {tn:.0f}s, old {time.time()-t:.0f}s for this part",flush=True)
