#!/bin/bash
# two independent judges per run say why each deviation happened. usage: why.sh ARM...
cd $(dirname $0)
for a in "$@"; do for j in 1 2; do (./side2.sh why-$a-$j why.txt $PWD/why/$a/* > why/$a-$j.txt; cp "$(cat .why-$a-$j)/why.json" why/$a-$j.json; echo "$a $j done: $(tail -c 200 why/$a-$j.txt | tr '\n' ' ')") & sleep 1; done; done; wait
