#!/bin/sh
# 시나리오 시험과 명세 비교 시험. 실행: sh tests/run.sh
set -e
cd "$(dirname "$0")/.."
bin=$(mktemp)
trap 'rm -f "$bin"' EXIT
gcc -std=c99 -Wall -Wextra -Wshadow -Wconversion -Werror -c controller.c -o "$bin"
gcc -std=c99 -g -Wall -Wextra -Wno-format-extra-args -fsanitize=address,undefined controller.c tests/test_controller.c -o "$bin"
"$bin"
python3 tests/spec_diff.py "${1:-20}" "${2:-20000}"
