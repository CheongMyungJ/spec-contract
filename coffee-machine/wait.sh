#!/bin/bash
# waits until one of the given runs ends or a stage of C1 is finished past the given number; prints progress
cd /tmp/claude-0/s/864564962849/scratchpad/exp2; until=$1; shift
while :; do
  for a in "$@"; do kill -0 $(cat $a.pid) 2>/dev/null || { echo "$a has ended"; tail -n 4 run-$a.txt; exit; }; done
  [ "$(grep -c '"C1", .*"phase": "end"\|"phase": "end"' runs/C1/log.jsonl 2>/dev/null)" -ge "$until" ] && { echo "C1 finished stage $until"; tail -n 4 run-C1.txt; exit; }
  sleep 30
done
