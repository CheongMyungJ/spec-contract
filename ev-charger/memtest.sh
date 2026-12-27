#!/bin/bash
# memory of a full fresh proof of C1's spec after request K; usage: memtest.sh K
cd $(dirname $0); k=$1; rm -rf memtest/$k; cp -r runs/C1/snap/$k-1-refined/spec memtest/$k
s=$(date +%s); peak=0; n=0
timeout ${T:-540} /opt/spec-contract-b2eaf4d/scripts/specc -C memtest/$k check --fresh --no-review --limit 300 > memtest/$k.out 2>&1 & p=$!
while kill -0 $p 2>/dev/null; do m=0; for q in $(pgrep -f "C memtest/$k "); do x=$(awk '/^Pss:/{print $2}' /proc/$q/smaps_rollup 2>/dev/null); m=$((m+${x:-0})); done; [ $m -gt $peak ] && peak=$m; sleep 1; done; wait $p
echo "request $k: peak $((peak/1024)) MB, $(( $(date +%s)-s )) s, exit $?, $(tail -n 1 memtest/$k.out | cut -c1-80)"
