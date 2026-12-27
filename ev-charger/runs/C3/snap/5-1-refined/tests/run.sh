#!/bin/sh
# 모든 시험을 임시 폴더에서 빌드해, 서로 독립인 조각으로 나눠 동시에 돌린다.
# 사용: tests/run.sh [무작위 실행 수] [조각 수]
set -e
t=$(cd "$(dirname "$0")" && pwd); o=$(mktemp -d); trap 'rm -rf "$o"' EXIT
total=${1:-3000}; n=${2:-2}
F="-std=c99 -O2 -Wall -Wextra -fsanitize=undefined -fno-sanitize-recover=all"
gcc $F -Wconversion -Wpedantic -c "$t/../controller.c" -o "$o/c.o"
gcc $F -Wno-misleading-indentation -I"$t/.." "$t/test_controller.c" "$o/c.o" -o "$o/scenario"
python3 -I "$t/gen_contracts.py" "$t/../spec" > "$o/contracts.inc"
gcc $F -Wno-unused-function -I"$o" "$t/test_contracts.c" -o "$o/contracts"
"$o/scenario" 0 & pids=$!
"$o/scenario" 1 & pids="$pids $!"
i=0
while [ "$i" -lt "$n" ]; do
    "$o/contracts" $((total * i / n)) $((total * (i + 1) / n)) 2> "$o/unseen.$i" & pids="$pids $!"
    i=$((i + 1))
done
bad=0
for p in $pids; do wait "$p" || bad=1; done
sort "$o"/unseen.* | uniq -c | awk -v n="$n" '$1 == n { print "확인 안 됨 또는 오류:", $0; f = 1 } END { exit f }' || bad=1
[ "$bad" = 0 ] && echo "모두 통과" || { echo "실패 있음"; exit 1; }
