"""Reference requests written by someone who knows the answers. usage: ref.py ID  (ref/ID = copy of the base)"""
import subprocess,sys,time,yaml,re
from pathlib import Path
H=Path(__file__).parent
R=lambda n,then,when=None: dict(id=f'NVME-REF-{n:03d}',title='새 요청',type='functional',priority='must',src=['P9-01'],actor='컨트롤러',shall='요청을 지켜야 한다',why='새 요청',verify=dict(method='test',criteria='요청대로 동작한다'),contracts=[dict(when=when,then=then) if when else dict(then=then)])
X={}
exec((H/'ref_defs.py').read_text())
def go(p):
    d=H/'ref'/p; x=X[p]
    dic=dict(k for k in x.get('dict',{}).items())
    yaml.safe_dump(dic or {'signals':{}},open(d/'dictionary/99-ref.yaml','w'),allow_unicode=True,sort_keys=False)
    s=dict(spec='NVME-REF',title='새 요청',status='active',purpose='새 요청',requirements=x['req'])
    if x.get('props'): s['properties']=[dict(id=f'NVME-REF-P{i}',text='요청',expr=e,why='요청') for i,e in enumerate(x['props'],1)]
    yaml.safe_dump(s,open(d/'specs/99-ref.yaml','w'),allow_unicode=True,sort_keys=False,width=400)
    (d/'sources/extra').mkdir(exist_ok=True); yaml.safe_dump({'P9-01':dict(section='제품',page=0,note='새 요청')},open(d/'sources/extra/ref.yaml','w'),allow_unicode=True)
    t=time.time(); r=subprocess.run(['/opt/spec-contract-b2eaf4d/scripts/specc','-C',str(d),'--jobs','1','check'],capture_output=True,text=True); (H/f'ref/{p}.txt').write_text(r.stdout+r.stderr)
    print('==',p,r.returncode,round(time.time()-t),'s'); print('\n'.join(l[:1500] for l in (r.stdout+r.stderr).splitlines() if l.startswith('ERROR') or 'components' in l or 'Traceback' in l)[:5000])
if __name__=='__main__': [go(p) for p in sys.argv[1:]]
