import json,rank,base,collections
IT=base.items(base.chapters()); own={x['id'] for x in json.load(open('product/own.json'))}; use=collections.Counter()
for T in ('T1','T2','T3','N'):
    try: L=json.load(open(f'author/{T}/items.json'))
    except Exception as e: print(T,e); continue
    print(T,len(L),'items; mean length',sum(len(x['request']) for x in L)//len(L))
    for x in L:
        E=x.get('existing',x.get('near',[])); ids=E+x.get('repeats',[]); r=rank.ranks('full',x['request']); bad=[]
        if [i for i in ids if i not in IT]: bad.append('missing number')
        if T in('T1','T2') and (len(E)!=1 or E[0] not in own): bad.append('not one own')
        if T=='T1' and r[E[0]]>20: bad.append('rank')
        if T=='T2' and min(r[i] for i in ids)<=150: bad.append('rank')
        if T=='T3' and (len(E)<2 or len({IT[i][0] for i in E})<2 or not own&set(E)): bad.append('T3 rule')
        if T!='N': use.update(E)
        print(' ',x['id'],[r.get(i) for i in E],'own',[i in own for i in E].count(True),'repeats',len(x.get('repeats',[])),'chapters',len({IT[i][0] for i in E}),*bad)
print('used twice',[k for k,v in use.items() if v>1])
