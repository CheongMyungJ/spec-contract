#!/bin/bash
# starts or continues runs. usage: start.sh ARM[:LAST]...   (LAST = stop after that request; practice = the plugin on the old task)
# Each run gets its own process namespace, so that a session's "pkill -f name" cannot reach another run.
cd $(dirname $0); . ./alive.sh
# the comparison is made with one model and one effort; new sessions of this account got another default from 2026-12-26 ~14:00Z
export ANTHROPIC_MODEL=<model> CLAUDE_CODE_EFFORT_LEVEL=medium
for x in "$@"; do
  a=${x%%:*}; last=; [ "$x" != "$a" ] && last=" ${x#*:}"
  alive $a && { echo "$a already runs"; continue; }
  case $a in practice) export EXP_KEY=$PWD/../exp2/key-final EXP_RUNS=practice EXP_LIMIT=60 EXP_TIMEOUT=14400; w="C1 2";;
    C*) unset EXP_KEY EXP_RUNS; export EXP_LIMIT=1000 EXP_TIMEOUT=14400; w=$a$last;; *) unset EXP_KEY EXP_RUNS; export EXP_LIMIT=120 EXP_TIMEOUT=3600; w=$a$last;; esac
  echo "$(date -u +%FT%TZ) $a$last" >> starts.txt
  setsid -f bash -c 'echo $$ > '$a.pid'; exec unshare -p -f --mount-proc --kill-child '"${EXP_CMD:-python3 run.py}"' '"$w"' >> run-'$a.txt' 2>&1 < /dev/null'
  sleep 2; echo "$a $(cat $a.pid) $(ps -o cmd= -p $(cat $a.pid))"
done
