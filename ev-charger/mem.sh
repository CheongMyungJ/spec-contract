#!/bin/bash
# every 20 s: time, used memory (MB), load, name of runs alive
cd $(dirname $0); . ./alive.sh; while :; do echo "$(date -u +%FT%TZ) $(free -m | awk 'NR==2{print $3}') $(cut -d' ' -f1 /proc/loadavg) $(for f in [ABC][0-9].pid; do alive ${f%.pid} && echo -n "${f%.pid} "; done)" >> mem.log; sleep 20; done
