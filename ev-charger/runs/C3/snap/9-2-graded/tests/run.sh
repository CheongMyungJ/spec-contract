#!/bin/sh
# 시나리오 시험과 명세 비교 시험. 실행: sh tests/run.sh [씨앗 수] [씨앗마다 주기 수]
# 명세 비교는 씨앗을 코어 수만큼 나눠 동시에 돌린다. 나눠도 결과는 같다
set -e
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
gcc -std=c99 -Wall -Wextra -Wshadow -Wconversion -Werror -c controller.c -o "$tmp/c.o"
gcc -std=c99 -g -Wall -Wextra -Wno-format-extra-args -fsanitize=address,undefined controller.c tests/test_controller.c -o "$tmp/t"
"$tmp/t"
seeds=${1:-20} steps=${2:-20000} jobs=$(nproc)
[ "$jobs" -le "$seeds" ] || jobs=$seeds
pids= i=0
while [ "$i" -lt "$jobs" ]; do
    from=$((seeds * i / jobs)) to=$((seeds * (i + 1) / jobs))
    python3 tests/spec_diff.py $((to - from)) "$steps" "$from" >"$tmp/log$i" 2>&1 &
    pids="$pids $!" i=$((i + 1))
done
bad=0
for p in $pids; do wait "$p" || bad=1; done
cat "$tmp"/log*
exit $bad
