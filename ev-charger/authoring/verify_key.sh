#!/bin/bash
# One review round: a reviewer plus two blind implementations, each in its own folder, then the blind ones against the hidden tests.
# usage: verify_key.sh ROUND
S=/tmp/claude-0/s/864564962849/scratchpad; E=$S/exp3; K=$(cat $E/.key); R=$1
rnd(){ head -c4 /dev/urandom | od -An -tx1 | tr -d ' '; }
go(){ # name, prompt, files...
  local n=$1 p=$2 d=$S/v$(rnd); shift 2; mkdir -p $d /work/$(basename $d); for f in "$@"; do cp $K/$f $d/; done; echo $d > $E/.$n-$R
  unshare -m bash -c "mkdir -p $E/proj-$n-$R && mount --bind $E/proj-$n-$R /root/.claude/projects && mount --bind $d /work/$(basename $d) && mount -t tmpfs tmpfs /tmp && cd /work/$(basename $d) && exec timeout 3400 claude -p --strict-mcp-config --permission-mode acceptEdits --allowedTools 'Bash Read Write Edit Grep Glob' --output-format json" < $E/$p.txt > $E/$n-$R.json 2> $E/$n-$R.err
}
go review review interface.json requests.json decisions.json picks.json free.json intent.json plant.py tests.json grade.py &
go blindA blind interface.json requests.json intent.json & go blindB blind interface.json requests.json intent.json & wait
for n in review blindA blindB; do echo "=== $n"; python3 -c "import json;d=json.load(open('$E/$n-$R.json'));print(round(d['total_cost_usd'],2),round(d['duration_ms']/1000),'s');print(d['result'][:3000] if '$n'=='review' else '')"; done
python3 -c "import json;d='$(cat $E/.review-$R)/';print('problems',len(json.load(open(d+'review.json'))));c=json.load(open(d+'conflicts.json'));print('conflicts',len(c),'real',sum(x['real'] for x in c),'minimal',sum(x['minimal'] for x in c),[x['id'] for x in c if not(x['real'] and x['minimal'])])"
for n in blindA blindB; do for s in 1 2 3 4 5 6 7 8 9 10; do python3 $E/grade.py $K $(cat $E/.$n-$R)/impl.c $s --define > $E/$n-$R-$s.out; done; done
python3 - $E $R <<'P'
import json,sys
E,R=sys.argv[1:]
for s in range(1,11):
    a,b=(json.load(open(f'{E}/{n}-{R}-{s}.out')) for n in ('blindA','blindB'))
    print(s,a['ran'],'both',sorted(set(a['failed'])&set(b['failed'])),'only A',sorted(set(a['failed'])-set(b['failed'])),'only B',sorted(set(b['failed'])-set(a['failed'])),a['build'][:150],b['build'][:150])
P
