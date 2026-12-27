#!/bin/bash
# waits until any one of the named runs has ended; prints progress without grading lines
cd $(dirname $0); . ./alive.sh; while :; do for a in "$@"; do alive $a || { echo "ended: $a"; ./status.sh "$@"; exit; }; done; sleep 15; done
