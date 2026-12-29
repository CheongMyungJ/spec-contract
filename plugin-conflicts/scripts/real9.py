"""One reviewer checks that the 8 conflicts still hold on the new sentence document. Output review/real/w/verdicts.json"""
import json,re,shutil
from pathlib import Path
import sess,run9,review9,lists
H=Path(__file__).parent; L=json.loads((H/'lists.json').read_text()); at={x['at']:f'P{g}-{n:02d}' for g in L for n,x in enumerate(L[g],1)}
for g in L:
    for x,y in zip(L[g],json.loads((H/f'base/{g}/w/rules.json').read_text())): assert x['text']==y['text'],(x,y)
R=review9.reqs(); W=H/'review/real/w'
def build(ids):
    global W; T=[]; shutil.rmtree(W,ignore_errors=True); W.mkdir(parents=True); shutil.copytree(H/'full/requirements',W/'requirements')
    for i in ids:
        q=[at[f'{f}#{n}'] for f,n in lists.parse(lists.KEY[i])]; rs=[r for r in R.values() if set(r.get('src') or [])&set(q)]
        T.append(dict(id=i,request=run9.text(i),rules=[dict(file=r['id'].rsplit('-',1)[0]+'.md',id=r['id'],title=r['title']) for r in rs])); print(i,len(q),'rules ->',len(rs),'requirements')
    (W/'tasks.json').write_text(json.dumps(T,ensure_ascii=False,indent=1))
P=(H.parent/'exp8/review.txt').read_text().replace('`[제품]`과 `[결정]`은 이 제품에서 정한 의무입니다. ','').replace('(rules: 파일, 제목, 문장)','(rules: 파일, 번호, 제목. 문장은 파일에서 보세요. 부딪침과 관계없는 것도 많습니다)').replace('[규칙 순서대로, 그 규칙을 빼면 나머지를 모두 지킬 수 있게 되면 true]','["모순에 꼭 필요한 요구사항 번호"]')
assert '관계없는' in P and '꼭 필요한' in P
if __name__=='__main__':
    import sys; W=H/f'review/{sys.argv[1]}/w'; build(sys.argv[3:]); mod={'outside-2':'outside-2','ref':None}[sys.argv[2]]
    r=sess.run(W.parent,W,P,effort='high',tools='Bash Read Write Grep Glob',timeout=7200,model=mod); print(r.get('cost'),r.get('wall'),r.get('message',r.get('failed')))
    for x in json.loads((W/'verdicts.json').read_text()): print(x['id'],x['conflict'],'sure',x['sure'],'real',x['realistic'],x['needed'],'|',x['why'][:500],'| amb',x['ambiguous_request'][:200],'| stated',x['stated'][:200])
