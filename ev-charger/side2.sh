#!/bin/bash
# A separate session that sees only the given files. usage: side.sh NAME PROMPT FILE...
E=$(cd $(dirname $0) && pwd); S=$(dirname $E); K=$(cat $E/.key); n=$1; p=$2; shift 2
d=$S/v$(head -c4 /dev/urandom | od -An -tx1 | tr -d ' '); mkdir -p $d /work/$(basename $d) $E/proj-$n; for f in "$@"; do case $f in /*) cp $f $d/;; *) cp $K/$f $d/;; esac; done; echo $d > $E/.$n
unshare -m -p -f --mount-proc --kill-child bash -c "mount --bind $E/proj-$n /root/.claude/projects && mount --bind $d /work/$(basename $d) && mount -t tmpfs tmpfs /tmp && cd /work/$(basename $d) && exec timeout 3400 claude -p --strict-mcp-config --permission-mode acceptEdits --allowedTools 'Bash Read Write Edit Grep Glob' --output-format json" < $E/$p > $E/$n.json 2> $E/$n.err
python3 -c "import json;d=json.load(open('$E/$n.json'));print(d['session_id'],round(d['total_cost_usd'],2),round(d['duration_ms']/60000,1),'min');print(d['result'][:1500])"
