cd /tmp/claude-0/s/864564962849/scratchpad/exp4; sleep 15
until [ $(ps aux | grep -E -c "python3 (review|closed)[.]py") -eq 0 ]; do sleep 5; done
(python3 judge_closed.py 1 & python3 judge_closed.py 2 & python3 match.py & wait) > review/run-step2.txt 2>&1
cat review/run-*.txt; python3 agree.py; python3 - <<'P'
import json
a,b=({x['id']:x['level'] for x in json.load(open(f'closed/_judge{n}/out.json'))} for n in (1,2))
print('closed book',{i:(a[i],b.get(i)) for i in sorted(a)}); print('situations that differ',[x for x in json.load(open('review/match/out.json')) if not(x['r1_same'] and x['r2_same'])])
P
