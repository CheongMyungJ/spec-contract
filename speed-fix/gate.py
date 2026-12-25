import sys,time
from pathlib import Path
from speccontract import confirm,verify,cli
T={}
def wrap(o,n,label):
    f=getattr(o,n)
    def g(*a,**k):
        t=time.time()
        try: return f(*a,**k)
        finally: T[label]=T.get(label,0)+time.time()-t
    setattr(o,n,g)
wrap(confirm.Board,'judge','judge recorded'); wrap(confirm.Board,'wanted','find cases'); wrap(confirm.Board,'unseen','compare'); wrap(verify,'verify','proofs'); wrap(confirm,'assess','assess'); wrap(cli,'similar','similar')
t=time.time()
try: r=cli.main(['-C',sys.argv[1],'gate'])
except SystemExit as e: r=e.code
print('exit',r,'total %.0fs'%(time.time()-t),{k:round(v,1) for k,v in T.items()})
