"""The product rules that go into the base: the rules every problem rests on, mixed with rules of the same files drawn at random. The authors do not learn which is which."""
import json,random,re
from pathlib import Path
import pick
KEY={  # problem -> the rules of its chain
'A-3':'sanitize-thermal-pause#13,14,49 temperature-reporting#11,19,23,24,26 thermal-management#9',
'D-3':'async-event-request#51,91,97,99,107 ana-commands#11,18,24,45,66,67 ana-transition#33,176,177',
'Ds1':'persistent-event-types#12,22,127 persistent-event-retention#17 controller-types#39,40,58,60 namespace-management#88,89',
'C-5':'telemetry#163,165,173,204,205,211,214,215,217 internal-error#9,14,17,24,29 stream-lifecycle#125',
'C-1':'internal-error#28 internal-error-limit#13,14,17,20,32 admin-commands#74,75 write-protection-state#86',
'C-2':'completion-queue-full#12 reservation-write-wait#10,31,32,54,59,70 power-states#70,76',
'Co1':'completion-queue-full#89 namespace-attachment#45,46,48,54,56 write-protection-state#60,62,71,74',
'Co2':'power-loss-recovery#55,57,91,99,100,102 sanitize-command#74,89 write-protection-state#12,52'}
GROUP={1:'sanitize-thermal-pause temperature-reporting thermal-management async-event-request ana-commands ana-transition',
2:'persistent-event-types persistent-event-retention controller-types namespace-management telemetry internal-error internal-error-limit stream-lifecycle admin-commands',
3:'completion-queue-full reservation-write-wait power-states namespace-attachment write-protection-state power-loss-recovery sanitize-command'}
R=random.Random(9)
def parse(s):
    return [(a.split('#')[0],int(n)) for a in s.split() for n in a.split('#')[1].split(',')]
key={x for v in KEY.values() for x in parse(v)}
def build():
    out={}
    for g,fs in GROUP.items():
        L=[]
        for f in fs.split():
            r=pick.rules(f); k=sorted(n for a,n in key if a==f); assert all(n in r for n in k),(f,k)
            pool=[n for n,(h,s) in r.items() if n not in k and re.search(r'\[제품\]|\[결정\]',s) and 40<len(s)<420 and not re.search('^예|예$',h) and '제품 담당자가' not in s]
            L+=[(f,n,*r[n],n in k) for n in sorted(k+R.sample(pool,min(len(pool),max(2,round(len(k)*.5)))))]
        out[g]=L
    return out
if __name__=='__main__':
    o=build(); json.dump({g:[dict(at=f'{f}#{n}',heading=h,text=s,key=k) for f,n,h,s,k in L] for g,L in o.items()},open('lists.json','w'),ensure_ascii=False,indent=1)
    for g,L in o.items(): print(g,len(L),'key',sum(x[4] for x in L))
    for g,L in o.items():
        for f,n,h,s,k in L:
            if not k: print(g,f'{f}#{n}',s[:150])
