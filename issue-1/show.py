import json,sys
from proto import *
o=json.load(open("out.json")); k=sys.argv[1]; a,b=int(sys.argv[2]),int(sys.argv[3])
if k=="extra":
    for rid,d,der,src in [e for e in o["extra"] if not e[2]][a:b]:
        print(f"\n@ {rid} {d}\n R {ears.sentence(p.reqs[rid].raw)[:420]}"); [print(f" S {s}: {text[s]['text'][:420]}") for s in src]
if k=="bad":
    for rid,q,der,ks,ex in [e for e in o["bad"] if not e[2]][a:b]:
        print(f"\n@ {rid} {q} (+{ex} extra sources)\n R {ears.sentence(p.reqs[rid].raw)[:330]}"); [print(f" S {s}: {text[s]['text'][:420]}") for s in ks]
if k=="miss":
    for sid,d,rs in o["miss"][a:b]:
        t=text[sid]["text"]; print(f"\n@ {sid} {d}\n S {t[:380]}"); [print(f" R {r}: {ears.sentence(p.reqs[r].raw)[:260]}") for r in rs[:4]]
