#!/bin/bash
# waits until the named runs have ended (finished or stopped); prints the last lines, without grading lines
cd $(dirname $0); . ./alive.sh; for a in "$@"; do while alive $a; do sleep 15; done; echo "== $a"; grep -vE "grade|-fix-" run-$a.txt | tail -n 3 | cut -c1-300; done
