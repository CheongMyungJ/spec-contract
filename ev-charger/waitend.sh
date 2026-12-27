#!/bin/bash
# quieter than waitpair.sh: ends at the end of the runs or trouble, when something other than a proof (python) is killed, or after MORE (default 15) further kills. usage: waitend.sh [MORE]
cd $(dirname $0); more=${1:-15}; c() { grep -cE 'look at|nothing|all finished' pair.log; }; k() { awk '/^oom_kill /{print $2}' /proc/vmstat; }
o() { dmesg | grep 'Killed process' | grep -cv '(python)'; }; n=$(c); k0=$(k); o0=$(o)
while [ -d /proc/$(cat pair.pid) ] && [ $(c) = $n ] && [ $(($(k)-k0)) -lt $more ] && [ $(o) = $o0 ]; do sleep 15; done; sleep 5; tail -8 pair.log; echo "killed since boot: $(k), not python: $(o)"
