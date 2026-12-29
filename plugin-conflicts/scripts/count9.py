"""How many of the 1,931 existing requirements did each run (its helpers too) have on its screen? sentence = first 25 letters of the demand; list = the one-line product rule list."""
import json,re,yaml,statistics as st
from pathlib import Path
from multiprocessing import Pool
import seen9,grade9
Z=seen9.Z; Q={r['id']:r for f in sorted(Path('full/spec/specs').glob('*.yaml')) for r in yaml.safe_load(f.read_text())['requirements']}
P={i for i,r in Q.items() if any(re.match(r'P\d-\d+$',str(s)) for s in r['src'])}
def one(a):
    k,(m,d)=a; t=seen9.shown([d] if k[0]=='b' else sorted(d.glob('[0-9]')))
    s={i for i in Q if Z(Q[i]['shall'])[:25] in t}; n={i for i in P if any(re.search(rf'{q}:\{{(section|note)',t) for q in Q[i]['src'])}
    return dict(method=k[0],model=k[1],problem=k[2],run=k[3],sentences=len(s),product=len(s&P),product_or_list=len((s&P)|n))
if __name__=='__main__':
    print(len(Q),len(P))
    with Pool(4) as p: o=p.map(one,list(grade9.answers().items()))
    Path('count.json').write_text(json.dumps(o,indent=1))
    for m in ('previous','middle'):
        for b in 'bc': L=[x for x in o if x['model']==m and x['method']==b]; print(m,b,len(L),[round(st.mean(x[q] for x in L),1) for q in ('sentences','product','product_or_list')])
