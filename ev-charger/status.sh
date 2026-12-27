#!/bin/bash
# progress of the named runs, without grading lines
cd $(dirname $0); . ./alive.sh; date -u +%FT%TZ; for a in "$@"; do echo "== $a alive: $(alive $a && echo yes || echo no)"; grep -vE "grade|-fix-" run-$a.txt | tail -n 4 | cut -c1-200; done
