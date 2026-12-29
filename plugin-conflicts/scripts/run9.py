"""usage: run9.py doc | b MODEL ID N ... | plugin MODEL ID...   Base: full/spec (plugin), full/requirements (B)."""
import json,re,shutil,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import sess
H=Path(__file__).parent; sys.path.insert(0,str(H.parent/'exp8')); import importlib.util
spec=importlib.util.spec_from_file_location('hard',H.parent/'exp8/hard.py'); hard=importlib.util.module_from_spec(spec); sys.modules['hard']=hard
mine=sys.modules['sess']; spec.loader.exec_module(hard); sys.modules['sess']=mine
MODELS={'previous':'previous','middle':'middle'}
IDS=json.loads((H/'chosen.json').read_text()) if (H/'chosen.json').exists() else 'A-3 C-5 D-3 Ds1 Co1 Co2 C-2 C-1'.split()
text=lambda i: hard.items()[i]['request']
B=re.search(r'P = """(.*?)"""',(H.parent/'exp4/b.py').read_text(),re.S)[1]
C="""/spec-contract:spec {text}

- NVMe 컨트롤러 펌웨어에 들어온 새 요청입니다. Spec 프로젝트는 spec 폴더입니다.
- 이번 요청은 requests/new.md에 있습니다.
- 이 환경에는 질문 도구가 없습니다. 제품 담당자에게 물을 것은 답변에 번호를 붙여 적고 끝내면, 답을 받아 이어서 진행합니다.
- 개발자가 spec/docs만 보고 구현할 수 있어야 합니다.
- 이 폴더 밖은 보지 마세요."""
GO="목적은 요청문에 적은 그대로입니다. 다른 질문은 모두 추천하신 대로 해 주세요. 계약 작성과 증명까지 끝낸 뒤 알려 주세요."
def doc():
    """the same requirements as sentences only"""
    out=H/'full/requirements'; shutil.rmtree(out,ignore_errors=True); out.mkdir(parents=True); rows=[]
    for f in sorted((H/'full/spec/docs/specs').glob('*.md')):
        t='\n'.join(l for l in f.read_text(encoding='utf-8').split('\n') if not l.startswith(('|','<!--','상태: ','- **출처:**','**계약 없음')))
        t=re.sub(r'\n{3,}','\n\n',t).strip()+'\n'; (out/f.name).write_text(t,encoding='utf-8')
        rows.append(f"| [{f.stem}]({f.name}) | {t.split(chr(10))[0][2:].split(' ',1)[1]} | {len(re.findall('(?m)^### ',t))} |")
    (out/'README.md').write_text('# NVMe 컨트롤러 요구사항\n\n장마다 파일 하나입니다.\n\n| 장 | 제목 | 요구사항 수 |\n|---|---|---:|\n'+'\n'.join(rows)+'\n',encoding='utf-8'); print(len(rows),'chapters')
def workspace(R,src,name):
    W=R/'w'; shutil.rmtree(W,ignore_errors=True); shutil.copytree(src,W/name); (W/'requests').mkdir(); return W
def b(who,i,n):
    R=H/f'runs/b-{who}/{i}-{n}'
    if not (R/'result.json').exists(): (workspace(R,H/'full/requirements','requirements')/'requests/new.md').write_text(text(i)+'\n',encoding='utf-8')
    r=sess.run(R,R/'w',B.format(text=text(i)),effort='medium',timeout=3600,model=MODELS[who]); print('b',who,i,n,r.get('cost'),r.get('wall'),r.get('models'),r.get('failed',''),flush=True)
def calls(R):
    """tool calls of the main session in order: (kind, text)"""
    out=[]
    for f in sorted((R/'projects').glob('*/*.jsonl')):
        for l in f.read_text(encoding='utf-8').splitlines():
            d=json.loads(l)
            for x in (d.get('message') or {}).get('content') or []:
                if isinstance(x,dict) and x.get('type')=='tool_use': out.append((x['name'],json.dumps(x['input'],ensure_ascii=False)))
    return out
def plugin(who,i):
    R=H/f'runs/c-{who}/{i}'
    if not (R/'0/result.json').exists(): (workspace(R,H/'full/spec','spec')/'requests/new.md').write_text(text(i)+'\n',encoding='utf-8')
    total=0; prev=None
    for n in range(3):
        S=R/str(n)
        if n and not (S/'result.json').exists(): shutil.copytree(R/str(n-1)/'projects',S/'projects',dirs_exist_ok=True)
        r=sess.run(S,R/'w',C.format(text=text(i)) if n==0 else GO,effort='medium',timeout=14400,model=MODELS[who],plugin=2,resume=prev and prev['session'],before=prev['total'] if prev else 0,tries=2)
        if r.get('failed'): print('c',who,i,n,'FAILED',r['failed'],flush=True); return
        total+=r['cost']; ok=proved_at(R,n); print('c',who,i,n,'cost',r['cost'],'wall',r['wall'],'proved',ok,r.get('models'),flush=True)
        if ok: break
        prev=r
    print('c',who,i,'total',round(total,2),flush=True)
def proved_at(R,n):
    """new contracts exist and a proof was run"""
    s,z=H/'full/spec/specs',R/'w/spec/specs'; names={f.name for f in s.iterdir()}
    changed=names!={f.name for f in z.iterdir()} or any((z/k).read_bytes()!=(s/k).read_bytes() for k in names if (z/k).exists())
    return changed and any(k=='Bash' and re.search(r'specc.*\b(check|gate|build)\b',t) for k,t in calls(R/str(n)))
if __name__=='__main__':
    w,*a=sys.argv[1:]; j=int(a[a.index('-j')+1]) if '-j' in a else 4; a=a[:a.index('-j')] if '-j' in a else a; ex=ThreadPoolExecutor(j)
    if w=='doc': doc()
    if w=='b': [f.result() for f in [ex.submit(b,m,i,n) for n in range(1,4) for i in IDS for m in (a or MODELS)]]
    if w=='plugin': [f.result() for f in [ex.submit(plugin,*x.split(':')) for x in a]]
