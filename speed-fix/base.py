"""base.py SRC SPEC OUT PART : runs one part of the situation work and stores a comparable result."""
import sys, time, json, pickle, os, hashlib
sys.dont_write_bytecode = True
src, spec, out, part = sys.argv[1:5]
sys.path.insert(0, src)
from pathlib import Path
from speccontract import confirm, verify, model
t0 = time.time(); p = model.Project(Path(spec)); rf = f'{spec}.res'
if part == 'verify':
    r = verify.verify(p, jobs=4); pickle.dump(r, open(rf, 'wb')); print('verify %.0fs' % (time.time() - t0)); sys.exit()
res = pickle.load(open(rf, 'rb')); proved = {x['id'] for x in res['properties'] if x['verdict'] == 'proved'}
b = confirm.Board(verify.Model(p), proved, res['start']['contracts'] if res['start']['verdict'] == 'proved' else ())
print(part, 'load %.1fs' % (time.time() - t0), len(b.recorded), flush=True); t = time.time()
kid = lambda c: hashlib.sha256((c.kind + c.z.sexpr() + (c.clauses[0].id if c.kind == 'forbidden' else '')).encode()).hexdigest()[:20]
name = lambda c: [kid(c), c.kind, [[r, None if a is None else confirm.show(a), h] for r, a, h in c.why], [x.id for x in c.clauses]]
if part.startswith('judge'):
    n, k = map(int, part[5:].split('/')); r = {i: b.judge(i) for i in list(b.recorded)[n::k]}
elif part == 'cases':
    w, u = b.wanted(); print('wanted %d %.0fs' % (len(w), time.time() - t), flush=True)
    json.dump({'wanted': [name(c) for c in w], 'unknown': u}, open(f'{out}-wanted.json', 'w'), ensure_ascii=False); t = time.time()
    m = b.unseen(w, list(b.recorded)); print('missing %d %.0fs' % (len(m), time.time() - t), flush=True)
    json.dump([kid(c) for c in m], open(f'{out}-missing.json', 'w')); t = time.time()
    got = b.choose(m); r = [{'given': x.given, 'expect': x.expect, 'by': x.by, 'open': x.open, 'notes': x.notes, 'cases': [kid(c) for c in x.cases]} for x in got]
    print('chosen %d %.0fs' % (len(r), time.time() - t), flush=True)
json.dump(r, open(f"{out}-{part.replace('/', '_')}.json", 'w'), ensure_ascii=False); print(part, 'done %.0fs' % (time.time() - t), flush=True)
