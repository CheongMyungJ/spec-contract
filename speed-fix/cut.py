import yaml,glob,os
old=set()
for f in glob.glob('../exp2/runs/C1/snap/9-2-graded/spec/situations/*.yaml'): old|=set(yaml.safe_load(open(f)) or {})
n=m=0
for f in glob.glob('s10n/situations/*.yaml'):
    d=yaml.safe_load(open(f)) or {}; k={i:v for i,v in d.items() if i in old}; n+=len(d); m+=len(k)
    if k: yaml.safe_dump(k,open(f,'w'),allow_unicode=True,sort_keys=False,width=200)
    else: os.remove(f)
print(n,m)
