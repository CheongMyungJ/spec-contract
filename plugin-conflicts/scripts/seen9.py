"""Which of the requirements that make the conflict did each run (its helpers too) have on its screen? Counted from tool results: the first 25 letters of what the requirement demands, or the product rule it was written from (P1-01: {...})."""
import json,re
import run9,grade9,review9
H=run9.H; N={}; R=review9.reqs(); Z=lambda s: re.sub(r'\s+','',s or '')
for f in ('real.txt','real2.txt'):
    for m in re.finditer(r"^(\S+) (True|False) sure \d real \d (\[[^\]]*\])",(H/f).read_text(),re.M):
        if m[2]=='True': N[m[1]]=re.findall(r'NVME-\w+-\d+',m[3])
def strings(c):
    if isinstance(c,str): yield c
    elif isinstance(c,list):
        for x in c: yield from strings(x)
    elif isinstance(c,dict): yield from strings(c.get('text') or c.get('content') or '')
def shown(recs):
    t=[]
    for r in recs:
        for p in (r/'projects').rglob('*.jsonl'):
            for l in p.read_text(errors='ignore').splitlines():
                for x in (json.loads(l).get('message') or {}).get('content') or []:
                    if isinstance(x,dict) and x.get('type')=='tool_result': t+=strings(x.get('content'))
        for p in (r/'projects').rglob('tool-results/*'): t+=[] # long outputs saved to a file count only when they are opened
    return Z('\n'.join(t))
def has(i,t): return Z(R[i]['shall'])[:25] in t or any(re.search(rf'{q}:\{{(section|note)',t) for q in R[i]['src'])
if __name__=='__main__':
    F=grade9.final('g1'); out=[]
    for k,(m,d) in grade9.answers().items():
        t=shown([d] if k[0]=='b' else sorted(d.glob('[0-9]'))); out.append(dict(method=k[0],model=k[1],problem=k[2],run=k[3],level=F[k],needed=N[k[2]],read=[i for i in N[k[2]] if has(i,t)]))
    (H/'seen.json').write_text(json.dumps(out,ensure_ascii=False,indent=1))
    for i in run9.IDS:
        print(i); [print('   ',x['method'],x['model'],x['run'],x['level'],len(x['read']),'/',len(x['needed']),'not read',[q[5:] for q in x['needed'] if q not in x['read']]) for x in out if x['problem']==i]
