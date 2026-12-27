#!/bin/bash
# time, cost and questions per request of the named runs (no grading results)
cd $(dirname $0); python3 - "$@" <<'P'
import json,sys
for a in sys.argv[1:]:
    t={}
    for l in open(f'runs/{a}/log.jsonl'):
        r=json.loads(l); d=t.setdefault(r.get('stage'),[0,0,0,'-'])
        d[0]+=r.get('wall') or 0; d[1]+=r.get('cost') or 0; d[2]+=r.get('asked') or 0
        if r.get('phase')=='gate': d[3]=str(r.get('gate'))
    print(a,'total min',round(sum(d[0] for d in t.values())/60),'$',round(sum(d[1] for d in t.values()),1),'asked',sum(d[2] for d in t.values()))
    for s,d in t.items(): print('  ',s,round(d[0]/60),'min $',round(d[1],1),'asked',d[2],d[3])
P
