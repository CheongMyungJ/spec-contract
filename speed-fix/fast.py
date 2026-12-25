import sys,time,random
from pathlib import Path
import z3
from speccontract import confirm,verify,model
p=model.Project(Path(sys.argv[1]))
b=confirm.Board(verify.Model(p),[q['id'] for q in p.properties],())
w,_=b.wanted(); good=list(b.recorded)
t=time.time()
# a recorded situation can only show what holds in every example of it, so look at a few examples before asking for a proof
left={k:c for k,c in enumerate(w)}; proofs=0; by={}
for i in good:
    said=b.recorded[i]['expect']; kind=said if isinstance(said,str) else 'do'
    s=b.s if kind=='do' else b._bare()
    s.push(); s.add(*b.known[i][0])
    cand=[k for k,c in left.items() if c.kind==kind]
    while cand:
        if s.check()!=z3.sat: break
        m=s.model(); cand=[k for k in cand if z3.is_true(m.eval(left[k].z,model_completion=True))]
        # all remaining at once: proved together, or a counterexample that removes at least one
        while cand:
            proofs+=1
            r=s.check(z3.Not(confirm._all([left[k].z for k in cand])))
            if r==z3.unsat:
                for k in cand: by[k]=i; del left[k]
                cand=[]; break
            if r!=z3.sat: print('unknown',i); break
            m=s.model(); cand=[k for k in cand if z3.is_true(m.eval(left[k].z,model_completion=True))]
        break
    s.pop()
print('fast: %.0fs, %d solver questions, missing %d of %d'%(time.time()-t,proofs,len(left),len(w)),flush=True)
random.seed(2); n=bad=0; t=time.time()
for k in random.sample(range(len(w)),len(w)):
    if time.time()-t>45: break
    n+=1; bad+=any(b.shows(i,w[k]) for i in good)!=(k in by)
print('compared with the present method:',n,'cases, different',bad)
