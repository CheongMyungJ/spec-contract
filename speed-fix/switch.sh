#!/bin/bash
# puts the faster comparison into the plugin folder that C1 uses, at the moment C1 finishes request 5
cd /tmp/claude-0/s/864564962849/scratchpad/exp2
git -C /home/user/spec-contract fetch -q origin main
until grep -q '"label": "5-end"' runs/C1/log.jsonl; do kill -0 $(cat C1.pid) 2>/dev/null || { echo "C1 ended before the switch"; exit 1; }; sleep 1; done
{ date -u; git -C /home/user/spec-contract merge --ff-only -q FETCH_HEAD && git -C /home/user/spec-contract log --oneline -1; git -C /home/user/spec-contract status --short; ps -eo pid,etimes,args | grep '[s]peccontract' || echo "no specc was running"; tail -n 2 run-C1.txt; } | tee plugin-switch.txt
