"""money of this experiment by part (result.json files; resumed sessions count only their own part)"""
import json,collections
from pathlib import Path
H=Path(__file__).parent; T=collections.Counter()
for f in H.rglob('result.json'):
    p=f.relative_to(H).parts
    if 'w' in p[:-1] or p[0]=='trash': continue
    try: d=json.loads(f.read_text())
    except Exception: continue
    if isinstance(d,dict) and 'cost' in d: T[p[0]+('/'+p[1] if p[0]=='runs' else '')]+=d['cost']+(d.get('lost') or 0)
for k,v in sorted(T.items()): print(k,round(v,2))
print('sum',round(sum(T.values()),2))
