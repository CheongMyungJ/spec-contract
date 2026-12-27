#!/bin/bash
# when the three proof stores are rebuilt: check that nothing but the proof store changed, then start requests 8-10 side by side
cd $(dirname $0); until [ "$(wc -l < gates.log 2>/dev/null || echo 0)" = 3 ]; do sleep 5; done; cat gates.log
[ $(grep -c 'exit 0 .*PASS' gates.log) = 3 ] || { echo "a gate did not pass: not started"; exit 1; }
for a in C2 C3 C4; do w=$(cat runs/$a/ws); s=$(ls -d runs/$a/snap/7-*-graded | sort -V | tail -1); n=$(diff -rq --no-dereference -x proof -x '*.so' -x '*.o' $w $s | wc -l); echo "$a differences from the state after request 7: $n"; [ $n = 0 ] || bad=1; done
[ -z "$bad" ] || { echo "not started"; exit 1; }
[ -d /proc/$(cat mem.pid_) ] || { setsid -f ./mem.sh >/dev/null 2>&1 </dev/null; }
setsid -f python3 pair.py C1 C2 C3 C4 >> pair.log 2>&1 </dev/null; sleep 2; pgrep -f 'pair.py C1 C2 C3 C4' | head -1 > pair.pid; sleep 90; tail -3 pair.log
python3 - <<'P'
import json,glob,os
for a in ("C2","C3","C4"):
    f=max(glob.glob(f"runs/{a}/projects/*/*.jsonl"),key=os.path.getmtime)
    print(a,"new session:",{(d["message"].get("model"),d.get("effort")) for d in map(json.loads,open(f)) if d.get("type")=="assistant"})
P
