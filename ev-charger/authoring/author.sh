#!/bin/bash
# One author session in its own folder. usage: author.sh NAME PROMPT [session to resume]
E=$(cd $(dirname $0) && pwd); K=$(cat $E/.key); V=/work/$(basename $K); mkdir -p $V $E/proj-author
unshare -m bash -c "mount --bind $E/proj-author /root/.claude/projects && mount --bind $K $V && mount -t tmpfs tmpfs /tmp && cd $V && exec timeout 7000 claude -p ${3:+--resume $3} --strict-mcp-config --permission-mode acceptEdits --allowedTools 'Bash Read Write Edit Grep Glob' --output-format json" < $E/$2 > $E/$1.json 2> $E/$1.err
python3 -c "import json;d=json.load(open('$E/$1.json'));print(d['session_id'],round(d['total_cost_usd'],2),round(d['duration_ms']/60000,1),'min');print(d['result'])"
