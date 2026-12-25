E=/tmp/claude-0/s/864564962849/scratchpad/exp2; K=$(cat $E/.key)
for n in reference blindA blindB; do f=$K/reference.c; [ $n != reference ] && f=$(cat $E/.$n-1)/impl.c
 for s in 1 2 3 4 5 6 7 8 9 10; do python3 $E/grade.py $K $f $s --define | python3 -c "import json,sys;d=json.load(sys.stdin);print('$n',$s,d['ran'],d['build'][:100],{k:v['msg'] for k,v in d['failed'].items()})"; done; done
