"""specc와 같은 명령. 상황 판정(Board.judge)만 여러 프로세스로 나눈다."""
import sys,os,multiprocessing as mp,time
sys.path.insert(0,'/home/user/spec-contract/src')
from speccontract import confirm,cli
_b=None
def _j(i): return _b.judge(i)
def assess(m,res,cases=True):
    global _b
    proved={x["id"] for x in res["properties"] if x["verdict"]=="proved"}
    start=res["start"]["contracts"] if res["start"]["verdict"]=="proved" else ()
    print('properties',round(res['seconds']),'s',file=sys.stderr,flush=True)
    for c in res['components']+res['properties']:
        if c['verdict'] not in('proved','conditional'): print('!!',c.get('name') or c.get('id'),c['verdict'],str(c.get('conflicts') or c.get('trace') or c.get('error'))[:1500],file=sys.stderr,flush=True)
    if os.environ.get('NOSIT'): return {"recorded":[],"cases":0,"missing":[],"unknown":[],"board":None}
    t=time.time(); b=_b=confirm.Board(m,proved,start)
    with mp.get_context('fork').Pool(4) as pool: told=pool.map(_j,list(b.recorded),chunksize=8)
    print('judged',len(told),round(time.time()-t),'s',file=sys.stderr,flush=True)
    wanted,unknown=b.wanted() if cases else ([],[])
    print('wanted',len(wanted),round(time.time()-t),'s',file=sys.stderr,flush=True)
    good=[x["id"] for x in told if x["verdict"]=="proved"]
    r={"recorded":told,"cases":len(wanted),"missing":b.unseen(wanted,good),"unknown":unknown,"board":b}
    print('missing',len(r['missing']),round(time.time()-t),'s',file=sys.stderr,flush=True)
    return r
confirm.assess=assess
import hashlib,glob,pickle
from speccontract import verify as V
_v=V.verify
def verify(p,jobs=None,fresh=False,only=None):
    h=hashlib.sha256()
    for f in sorted(glob.glob('specs/*')+glob.glob('dictionary/*')+['project.yaml']): h.update(open(f,'rb').read())
    f='/tmp/w/cache-'+h.hexdigest()[:16]
    if os.path.exists(f): return pickle.load(open(f,'rb'))
    r=_v(p,jobs,fresh,only); pickle.dump(r,open(f,'wb')); return r
V.verify=verify
sys.exit(cli.main())
