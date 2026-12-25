"""specc와 같은 명령. 상황 판정과 후보 고르기만 여러 프로세스로 나눈다. 증명 결과는 계약, 정의, 신호가 같을 때만 다시 쓴다."""
import sys,os,multiprocessing as mp,time,hashlib,json,pickle
sys.path.insert(0,'/home/user/spec-contract/src')
import z3
from speccontract import confirm,cli,verify as V
from speccontract.confirm import Case
log=lambda *a:print(*a,file=sys.stderr,flush=True)
_b=None
def _j(i): return _b.judge(i)
def _w(k):
    r=_b.reqs[k]; out=[]
    for c in r.clauses:
        free=None
        for kind,zs,a,how in _b._wanted(c):
            if kind=='forbidden': s=free=free or _b._with(c.id)
            else: s=_b.s
            edge=_b._edge(a) if a is not None else None
            v=[]
            for t in [x for z in zs for x in ([z3.And(z,edge)] if edge is not None else [])+[z]]:
                v.append(str(s.check(t)))
                if v[-1]=='sat': break
            out.append(v)
    return out
def votes_of(b,pool):
    f='/tmp/w/votes-'+key(b.p)
    if os.path.exists(f): return pickle.load(open(f,'rb'))
    v=pool.map(_w,range(len(b.reqs)),chunksize=1); pickle.dump(v,open(f,'wb')); return v
def wanted(b,pool):
    got,unknown={},[]
    for r,votes in zip(b.reqs,votes_of(b,pool)):
        votes=iter(votes)
        for c in r.clauses:
            for kind,zs,a,how in b._wanted(c):
                edge=b._edge(a) if a is not None else None; v=next(votes)
                for t,x in zip([x for z in zs for x in ([z3.And(z,edge)] if edge is not None else [])+[z]],v):
                    k=(kind,t.sexpr(),c.id if kind=='forbidden' else '')
                    if k in got: got[k].add(c,a,how); break
                    if x=='sat': got[k]=Case(kind,t).add(c,a,how); break
                    if x=='unknown': unknown.append(c.id)
    for c in b.cone:
        if c.kind=='frame':
            n=c.id.split(':')[1]
            reqs=[r.id for r in b.reqs if any((n,False) in getattr(x,'code',x.then).vars() for x in r.clauses)]
            z=b.env(c.guard)
            if reqs and b.s.check(z)==z3.sat: got['idle',n]=Case('do',z).add(c,None,'idle',reqs)
    order={'safety':0,'security':0}
    return sorted(got.values(),key=lambda x:min(order.get(b.p.reqs[r].get('type'),1) for r in x.reqs)),list(dict.fromkeys(unknown))
_c=None;_g=None
def _seen(q):
    n,k=q; t=time.time(); left=[(i,c) for i,c in enumerate(_c)][n::k]
    for i in _g:
        said=_b.recorded[i]['expect']; kind=said if isinstance(said,str) else 'do'
        maybe=[c for _,c in left if c.kind==kind]
        if not maybe: continue
        s=_b.s if kind=='do' else _b._bare()
        s.push(); s.add(*_b.known[i][0]); shown={id(c) for c in _b._always(s,maybe)}; s.pop()
        left=[(j,c) for j,c in left if id(c) not in shown]
    return [i for i,_ in left]
def _pick(q):
    out=[]
    for x in _b.choose([_c[i] for i in q]):
        out.append((_b.p.reqs[x.cases[0].reqs[0]].spec,list(x.notes),x.given,x.expect,x.open))
    return out
def assess(m,res,cases=True):
    global _b,_c
    proved={x['id'] for x in res['properties'] if x['verdict']=='proved'}
    start=res['start']['contracts'] if res['start']['verdict']=='proved' else ()
    for c in res['components']+res['properties']:
        if c['verdict'] not in('proved','conditional'): log('!!',c.get('name') or c.get('id'),c['verdict'])
    log('proved',round(res['seconds']),'s')
    if os.environ.get('NOSIT'): return {"recorded":[],"cases":0,"missing":[],"unknown":[],"board":None}
    t=time.time(); b=_b=confirm.Board(m,proved,start)
    f='/tmp/w/told-'+key(m.p)
    old=pickle.load(open(f,'rb')) if os.path.exists(f) else {}
    k=lambda i:json.dumps([b.recorded[i]['given'],b.recorded[i]['expect']],sort_keys=True,default=str)
    with mp.get_context('fork').Pool(4) as pool:
        todo=[i for i in b.recorded if k(i) not in old]
        for i,x in zip(todo,pool.map(_j,todo,chunksize=8)): old[k(i)]=x
        pickle.dump(old,open(f,'wb')); told=[{**old[k(i)],'id':i} for i in b.recorded]
        log('judged',len(todo),'of',len(told),round(time.time()-t),'s')
        want,unknown=wanted(b,pool) if cases else ([],[])
    log('wanted',len(want),round(time.time()-t),'s')
    good=[x['id'] for x in told if x['verdict']=='proved']; _c=want
    global _g; _g=good; miss=[]
    if want:
        with mp.get_context('fork').Pool(4) as pool: ix=sorted(sum(pool.map(_seen,[(n,4) for n in range(4)],chunksize=1),[]))
        miss=[want[n] for n in ix]
        log('missing',len(miss),round(time.time()-t),'s')
        if os.environ.get('PICK') and ix:
            import yaml
            n=max(1,len(ix)//24+1)
            with mp.get_context('fork').Pool(4) as pool: got=sum(pool.map(_pick,[ix[k:k+n] for k in range(0,len(ix),n)],chunksize=1),[])
            used=set(b.recorded); out={}; c={}
            for spec,notes,g,e,o in got:
                c[spec]=c.get(spec,40000)+1; out[f'{spec}-S{c[spec]}']={'given':g,'expect':e,**({'open':o} if o else {})}
            yaml.safe_dump(out,open(os.environ['PICK'],'w'),allow_unicode=True,sort_keys=False,width=200); log('picked',len(out),round(time.time()-t),'s')
    log('missing',len(miss),round(time.time()-t),'s')
    return {"recorded":told,"cases":len(want),"missing":miss,"unknown":unknown,"board":b}
confirm.assess=assess
def key(p):
    x=[[(c.id,str(c.guard),str(getattr(c,'code',c.then)),c.kind) for c in p.clauses],[(q['id'],str(q['expr'])) for q in p.properties],
       {n:str(d['expr']) for n,d in p.defs.items()},{n:[s.ty.show(),s.owner,str(s.cover),str(s.init),str(s.default)] for n,s in p.signals.items()}]
    return hashlib.sha256(json.dumps(x,sort_keys=True,default=str).encode()).hexdigest()[:16]
_v=V.verify
def verify(p,jobs=None,fresh=False,only=None):
    f='/tmp/w/res-'+key(p)
    if os.path.exists(f): V._M=V.Model(p); return pickle.load(open(f,'rb'))
    r=_v(p,jobs,fresh,only); pickle.dump(r,open(f,'wb')); return r
V.verify=verify
if __name__=='__main__': sys.exit(cli.main())
