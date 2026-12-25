import sys,time
sys.dont_write_bytecode=True
sys.path.insert(0,'/home/user/spec-contract/src')
from pathlib import Path
import z3
from speccontract import confirm,verify,model
p=model.Project(Path(sys.argv[1])) if not hasattr(model,'load') else model.load(Path(sys.argv[1]))
limit=float(sys.argv[2]); t0=time.time()
props=[q['id'] for q in p.properties]
b=confirm.Board(verify.Model(p),props,())
print('board %.1fs cone %d rules, before %d, domain %d, consts %d, reqs %d'%(time.time()-t0,len(b.cone),len(b.before),len(b.domain),len(b.env.consts),len(b.reqs)),flush=True)
ts=[]; oc=z3.Solver.check
def check(self,*a):
    t=time.time(); r=oc(self,*a); d=time.time()-t; ts.append((d,str(r)))
    if time.time()-t0>limit: raise KeyboardInterrupt
    return r
z3.Solver.check=check
try: c,u=b.wanted(); print('wanted done',len(c),'unknown',len(u))
except KeyboardInterrupt: print('stopped at the limit')
import statistics as st
print('checks',len(ts),'total %.0f'%sum(x for x,_ in ts),'median %.3f'%st.median(x for x,_ in ts),'max %.1f'%max(x for x,_ in ts))
for k in ('sat','unsat','unknown'):
    v=[x for x,r in ts if r==k]
    if v: print(k,len(v),'total %.0f'%sum(v),'mean %.2f'%(sum(v)/len(v)))
