import sys,time,random
sys.dont_write_bytecode=True
sys.path.insert(0,'/home/user/spec-contract/src')
from pathlib import Path
from speccontract import confirm,verify,model
p=model.Project(Path(sys.argv[1]))
b=confirm.Board(verify.Model(p),[q['id'] for q in p.properties],())
told=[]
good=list(b.recorded)
t=time.time(); w,_=b.wanted(); print('wanted %d cases %.0fs'%(len(w),time.time()-t),'proved',len(good),flush=True)
random.seed(1); s=random.sample(w,40)
n=0; t=time.time(); hit=0; useful=0; checked=0
for c in s:
    for i in good:
        n+=1
        if b.shows(i,c): hit+=1; break
    if time.time()-t>60: break
    checked+=1
d=time.time()-t
print('sampled cases',checked,'pairs tried',n,'%.1f ms per pair'%(d/n*1000),'shown',hit)
print('all cases: about %.0f min'%(d/max(1,checked)*len(w)/60))
# would a cheap test first give the same answer? evaluate which recorded situations can show a case at all: they must speak about a variable of it
import collections
kv={i:{k for e in b.facts[i][0] for k in e.vars()} for i in good}
kind={i:(x if isinstance(x:=b.recorded[i]['expect'],str) else 'do') for i in good}
n0=n1=n2=0
for c in w:
    vs=b._vars(c.z)
    for i in good:
        n0+=1
        if kind[i]==c.kind:
            n1+=1
            if kv[i]&vs: n2+=1
print('pairs',n0,'same kind',n1,'also share a signal',n2)
