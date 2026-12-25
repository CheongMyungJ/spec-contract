import json,re,random
K='../k05f5bc81/'
I={x['id']:x for x in json.load(open(K+'intent.json')) } if isinstance(json.load(open(K+'intent.json')),list) else {x['id']:x for v in json.load(open(K+'intent.json')).values() if isinstance(v,list) for x in v if isinstance(x,dict) and 'id' in x}
T={x['id']:x for x in json.load(open(K+'tests.json'))}
def mask(s):
    s=re.sub(r'`?requirements\.md`?|`?spec/[\w./-]*`?|`?SPEC\.md`?','[요구사항 문서]',s)
    s=re.sub(r'\bSpec\b|\bspec\b|스펙','[요구사항 문서]',s)
    s=re.sub(r'`?specc[ \w-]*`?','[도구]',s)
    s=re.sub(r'\b[A-Z]{1,6}-\d+(-[AS]?\d+)*(?:~[A-Z]*-?\d+)?\b','[번호]',s)
    return re.sub(r'(/[\w.-]+){2,}','[경로]',s)
arms=['B1','B2','B3','C1']; random.Random(20261225).shuffle(arms); name=dict(zip(arms,['P','Q','R','S']))
items=[]
for a in arms:
    L=[json.loads(l) for l in open(f'runs/{a}/log.jsonl')]
    out=[]
    for d in L:
        if d['phase'] in('refine','answer'):
            r=json.load(open(f"runs/{a}/raw/{d['label']}.json"))['result']
            if d['phase']=='answer':
                try: r=json.loads(r[r.index('{'):r.rindex('}')+1])['answer']
                except Exception: pass
            out.append(f"\n\n######## 요청 {d['stage']} / {'개발팀 메시지' if d['phase']=='refine' else '담당자 답변'} ({d['label'].split('-')[-1]})\n\n"+mask(r))
        if d['phase']=='grade' and d['label'].endswith('-grade-0') and d['failed_n']:
            g={}
            for t,f in d['failed'].items(): g.setdefault(T[t]['intents'][0],[]).append((t,f))
            for i,fs in g.items(): items.append((name[a],d['stage'],i,fs))
    open(f'judge/dialogue-{name[a]}.md','w').write(''.join(out))
items.sort(key=lambda x:(x[0],x[1],int(x[2].split('-')[1])))
o=[]
for n,(a,s,i,fs) in enumerate(items,1):
    o.append(f"## 항목 {n} (대화 {a}, 요청 {s})\n- 의도: {I[i]['text']}")
    for t,f in fs: o.append(f"- 실패한 시험: {T[t]['title']} / 신고: {T[t]['report']}\n  - 관찰: {f['msg']}\n  - 절차: `{json.dumps(T[t]['steps'],ensure_ascii=False)}`")
    o.append('')
open('judge/items.md','w').write('\n'.join(o)); json.dump({'name':name,'items':[(n,a,s,i,[t for t,_ in fs]) for n,(a,s,i,fs) in enumerate(items,1)]},open('judge-key.json','w'),ensure_ascii=False,indent=1)
print(len(items)); print(open('judge-key.json').read()[:200])
