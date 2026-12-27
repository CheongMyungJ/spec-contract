#!/bin/bash
# memory of a full fresh proof of a plugin run's spec after request K; usage: memtest2.sh ARM K   (needs the exact snapshot name only)
cd $(dirname $0); d=memtest/$1-$2; rm -rf $d; mkdir -p memtest; cp -r runs/$1/snap/$2-1-refined/spec $d
s=$(date +%s); peak=0
(ulimit -v 9000000; exec timeout ${T:-240} /opt/spec-contract-b2eaf4d/scripts/specc -C $d check --fresh --no-review --limit 300 > $d.out 2>&1) & p=$!
while kill -0 $p 2>/dev/null; do m=0; for q in $(pgrep -f "C $d "); do x=$(awk '/^Pss:/{print $2}' /proc/$q/smaps_rollup 2>/dev/null); m=$((m+${x:-0})); done; [ $m -gt $peak ] && peak=$m; sleep 1; done; wait $p
echo "$1 request $2: peak $((peak/1024)) MB, $(( $(date +%s)-s )) s, exit $?"
