#!/bin/bash
# waits for news from pair.py: C2 ended, a heavy run, trouble, a killed proof, or the end. usage: waitpair.sh
cd $(dirname $0); n=$(grep -cE 'heavy:|look at|nothing|all finished|starts request 8' pair.log); k=$(awk '/^oom_kill /{print $2}' /proc/vmstat)
while [ -d /proc/$(cat pair.pid) ] && [ $(grep -cE 'heavy:|look at|nothing|all finished|starts request 8' pair.log) = $n ] && [ $(awk '/^oom_kill /{print $2}' /proc/vmstat) = $k ]; do sleep 15; done; sleep 5; cat pair.log; echo "killed proofs since boot: $(awk '/^oom_kill /{print $2}' /proc/vmstat)"
