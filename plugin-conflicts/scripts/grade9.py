"""usage: grade9.py judge NAME BATCHES [-j N] | table NAME | how [-j N]    Runs: runs/b-MODEL/ID-N, runs/c-MODEL/ID/{0,1,2}"""
import json,random,re,shutil,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import run9,sess
H=run9.H; hard=run9.hard; load=hard.load; dump=hard.dump; G4=(H.parent/'exp4/grade.txt').read_text()
def answers():
    """(method, model, id, n) -> (message, folder)"""
    out={}
    for d in sorted((H/'runs').glob('*/*')):
        arm,who=d.parent.name.split('-'); i,n=(d.name.rsplit('-',1) if arm=='b' else (d.name,'1'))
        recs=[d/'result.json'] if arm=='b' else sorted(d.glob('[0-9]/result.json'))
        if recs and all(r.exists() for r in recs): out[(arm,who,i,int(n))]=('\n\n---\n\n'.join(load(r)['message'] for r in recs),d)
    return out
def diff(arm,d):
    parts=[('requirements','requirements')] if arm=='b' else [(f'spec/{x}',f'spec/{x}') for x in ('specs','dictionary','decisions')]
    return ''.join(subprocess.run(['diff','-ruN','-U1',str(H/'full'/a),str(d/'w'/b)],capture_output=True,text=True).stdout.replace(str(H/'full'),'전').replace(str(d/'w'),'후') for a,b in parts)
def session(rec,W,prompt):
    r=sess.run(H/rec,W,prompt,effort='high',tools='Bash Read Write Edit Grep Glob',timeout=5400); print(rec,r.get('cost'),r.get('wall'),(r.get('message') or r.get('failed'))[-120:].replace('\n',' '),flush=True); return r
def prepare(name,batches):
    A=answers(); ks=list(A); R=random.Random(name); R.shuffle(ks); codes={}
    for z,k in enumerate(ks):
        c=f'{R.randrange(16**5):05x}'; assert c not in codes; n=z%batches; codes[c]=dict(key=list(k),batch=n); m,d=A[k]; df=diff(k[0],d)
        for j in (1,2): W=H/f'grade/{name}/{j}-{n}/runs'; W.mkdir(parents=True,exist_ok=True); (W/f'{c}.md').write_text(f'문제: {k[2]}\n\n{m}\n',encoding='utf-8'); (W/f'{c}.diff').write_text(df,encoding='utf-8')
    for j in (1,2):
        for n in range(batches): dump(H/f'grade/{name}/{j}-{n}/key.json',[hard.keyrow(i) for i in sorted({v['key'][2] for v in codes.values() if v['batch']==n})])
    dump(H/f'grade/{name}/codes.json',codes); print('codes',len(codes))
def levels(name):
    G=H/f'grade/{name}'; C=load(G/'codes.json'); J={j:{x['code']:x for n in {v['batch'] for v in C.values()} for x in load(next((G/f'{j}-{n}').rglob('out.json')))} for j in (1,2)}
    assert set(J[1])==set(J[2])==set(C); return C,J
def judge(name,batches,ex):
    if not (H/f'grade/{name}/codes.json').exists(): prepare(name,batches)
    list(ex.map(lambda a: session(f'grade/{name}/rec-{a[0]}-{a[1]}',H/f'grade/{name}/{a[0]}-{a[1]}',G4),[(j,n) for j in (1,2) for n in range(batches)])); C,J=levels(name)
    def third(c):
        W=H/f'grade/{name}/third-{c}'; (W/'runs').mkdir(parents=True,exist_ok=True); [shutil.copy(H/f"grade/{name}/1-{C[c]['batch']}/runs/{c}.{e}",W/'runs') for e in ('md','diff')]; dump(W/'key.json',[hard.keyrow(C[c]['key'][2])]); session(f'grade/{name}/rec-third-{c}',W,G4)
    list(ex.map(third,[c for c in C if J[1][c]['level']!=J[2][c]['level']]))
def final(name):
    C,J=levels(name); return {tuple(C[c]['key']): J[1][c]['level'] if J[1][c]['level']==J[2][c]['level'] else load(next((H/f'grade/{name}/third-{c}').rglob('out.json')))[0]['level'] for c in C}
def table(name):
    F=final(name)
    for who in run9.MODELS:
        print(who)
        for i in run9.IDS: print('  ',i,'B',[F.get(('b',who,i,n)) for n in (1,2,3)],'plugin',F.get(('c',who,i,1)))
        b=[F[k] for k in F if k[0]=='b' and k[1]==who]; c=[F[k] for k in F if k[0]=='c' and k[1]==who]; print('   B found',b.count('found'),'/',len(b),' plugin found',c.count('found'),'/',len(c))
if __name__=='__main__':
    a=sys.argv[1:]; j=int(a[a.index('-j')+1]) if '-j' in a else 4; ex=ThreadPoolExecutor(j)
    if a[0]=='judge': judge(a[1],int(a[2]),ex)
    if a[0]=='table': table(a[1])
