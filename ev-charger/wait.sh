#!/bin/bash
# waits until any of the given runs ends or until ALL have finished the given request; prints progress
cd $(dirname $0); until=$1; shift
while :; do
  n=0; for a in "$@"; do
    if ! kill -0 $(cat $a.pid) 2>/dev/null; then grep -q finished run-$a.txt && { n=$((n+1)); continue; }; echo "$a stopped early"; tail -n 5 run-$a.txt; exit 1; fi
    [ "$(grep -c '"phase": "end"' runs/$a/log.jsonl 2>/dev/null)" -ge "$until" ] && n=$((n+1)); done
  [ $n = $# ] && { for a in "$@"; do echo "$a $(grep -c '"phase": "end"' runs/$a/log.jsonl) requests done"; tail -n 1 run-$a.txt; done; exit; }
  sleep 20
done
