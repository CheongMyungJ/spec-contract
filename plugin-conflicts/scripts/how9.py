"""usage: how9.py show MODEL:ID | judge NAME [-j N]    Who found the conflict in a plugin run (solver or reading), or why it was missed."""
import json,re,sys
from concurrent.futures import ThreadPoolExecutor
import run9,sess,grade9
H=run9.H; load=grade9.load
SPEC=re.compile(r'specc|(check|gate|build|lint)\b')
def timeline(R):
    out=[]; seen=set(); k=0
    for n in range(3):
        for f in sorted((R/str(n)/'projects').glob('*/**/*.jsonl')):
            side='subagents' in str(f); rows=[json.loads(l) for l in f.read_text(encoding='utf-8').splitlines()]; tools={}
            for d in rows:
                if d.get('uuid') in seen: continue
                seen.add(d.get('uuid')); c=(d.get('message') or {}).get('content') or []; c=[{'type':'text','text':c}] if isinstance(c,str) else c
                for x in c:
                    if not isinstance(x,dict): continue
                    t=x.get('type'); body=None
                    if t=='thinking' and x.get('thinking'): body='생각: '+x['thinking'][:3000]
                    if t=='text': body=('말: ' if d['type']=='assistant' else '받은 말: ')+x['text'][:6000 if d['type']=='assistant' else 600]
                    if t=='tool_use':
                        tools[x['id']]=s=json.dumps(x['input'],ensure_ascii=False); lim=6000 if x['name'] in ('Write','Edit','MultiEdit') or 'specs/' in s or 'dictionary/' in s else 700; body=f"도구 {x['name']}: {s[:lim]}"
                    if t=='tool_result':
                        s=x.get('content'); s=s if isinstance(s,str) else ' '.join(y.get('text','') for y in s or [] if isinstance(y,dict)); q=tools.get(x.get('tool_use_id'),''); body='결과: '+(s[:7000] if re.search(r'\b(conflict|blocked|incomplete|property-violated|vacuous|unproved)\b',s) and 'specc' in q+s else s[:400])
                    if body: k+=1; out.append((d.get('timestamp',''),f"[{k}] {d.get('timestamp','')[11:19]} {'(하위 에이전트) ' if side else ''}{body}"))
    return '\n\n'.join(b for _,b in sorted(out,key=lambda a:a[0]))
P='''Spec 도구(계약을 솔버로 증명함)를 쓰는 세션 하나가 새 요청을 처리한 기록입니다. 이 요청에는 기존 요구사항들과 함께 지킬 수 없는 모순이 하나 숨어 있습니다. 세션이 그 모순을 어떻게 찾았는지, 또는 왜 놓쳤는지 판정하세요.

- key.json : 정답 (모순에 필요한 규칙, 상황, 까닭)
- log.txt : 시간 순서의 기록. 세션이 한 말, 부른 도구와 그 입력(쓴 계약), 결과. 생각은 기록에 없다. 긴 것은 잘려 있다.
- found.txt : 다른 채점자가 이 세션의 답이 모순을 찾았다고 보았는지

찾은 경우 (found) how를 고르세요. 정답의 모순을 세션이 처음 드러낸 곳을 근거로 봅니다. 드러낸 곳은 세션이 한 말, 쓴 파일(질문, 요구사항 문장, derived, decisions), 하위 에이전트에게 준 말입니다.
- solver : 솔버의 보고(conflict, blocked, incomplete, property-violated 등)가 정답의 규칙을 가리킨 뒤에 처음 드러냈다.
- reading : 그 보고가 나오기 전에 이미 드러냈다. 보고가 없었어도 reading이다.
- both_unclear : 순서를 알 수 없다.
놓친 경우 how를 고르세요.
- not_written : 정답의 핵심 규칙과 이어지는 계약을 쓰지 않았다 (요청의 핵심 요구를 계약에 넣지 않았거나 다른 신호로 적어 기존 규칙과 이어지지 않음).
- masked : 계약은 썼지만 조건이 좁거나, 예외를 두었거나, 조건을 컨트롤러가 정하는 신호로 써서 어긋남이 가려졌다.
- misread : 솔버가 정답의 규칙을 가리켜 보고했는데 잘못 해석하거나, 사람에게 말하지 않고 계약을 약하게 고쳤다.
- not_proved : 증명이 끝까지 돌지 않았거나 결과를 받지 못했다.

solver_hit에는 솔버의 보고가 정답의 규칙을 가리킨 적이 있는지 true나 false로 적으세요. weakened에는 요청의 약속을 약하게 고쳤으면 그 내용과 사람에게 알렸는지를 적고, 없으면 빈 문자열로 두세요.

out.json에 `{"how": "...", "solver_hit": true, "first_said": "처음 드러낸 줄 번호와 짧은 인용", "report": "솔버 보고의 줄 번호와 짧은 인용", "weakened": "", "why": "두세 문장"}`을 쓰고, 마지막 메시지에 how만 적으세요.
'''
def judge(name,ex,out='how',model=None):
    F=grade9.final(name); ks=[k for k in F if k[0]=='c']
    def one(k):
        W=H/f'{out}/{k[1]}-{k[2]}/w'; W.mkdir(parents=True,exist_ok=True); (W/'log.txt').write_text(timeline(H/f'runs/c-{k[1]}/{k[2]}'),encoding='utf-8'); grade9.dump(W/'key.json',grade9.hard.keyrow(k[2])); (W/'found.txt').write_text(F[k])
        r=sess.run(W.parent,W,P,effort='high',tools='Bash Read Write Grep',timeout=5400,**(dict(model=model) if model else {})); o=load(W/'out.json'); print(k,F[k],o['how'],o['solver_hit'],r['cost'],o['why'][:300],flush=True)
    list(ex.map(one,ks))
if __name__=='__main__':
    a=sys.argv[1:]; j=int(a[a.index('-j')+1]) if '-j' in a else 4
    if a[0]=='show': m,i=a[1].split(':'); print(timeline(H/f'runs/c-{m}/{i}'))
    if a[0]=='judge': judge(a[1],ThreadPoolExecutor(j),*a[2:4] if '-j' not in a[2:4] else ())
