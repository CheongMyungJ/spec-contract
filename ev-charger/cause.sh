#!/bin/bash
# two independent judges group the same material. usage: cause.sh NAME ARM...   (material in NAME/, results NAME/judge1.json, judge2.json)
cd $(dirname $0); n=$1; shift; python3 mkcause.py $n "$@"
fs=$(ls -d $PWD/$n/* | grep -v names.json)
for j in 1 2; do (./side2.sh $n-j$j cause.txt $fs > $n/judge$j.txt; cp "$(cat .$n-j$j)/causes.json" $n/judge$j.json) & done; wait
