import sys, time, random, collections
sys.dont_write_bytecode = True
sys.path.insert(0, '/home/user/spec-contract/src')
from pathlib import Path
import z3
from speccontract import confirm, verify, model, second
part, LIMIT = sys.argv[1], 50
T = collections.Counter(); N = collections.Counter()
def timed(o, name, key):
    f = getattr(o, name)
    def g(*a, **k):
        t = time.time(); r = f(*a, **k); T[key] += time.time() - t; N[key] += 1; return r
    setattr(o, name, g)
t0 = time.time()
p = model.Project(Path('s8')); m = verify.Model(p); b = confirm.Board(m, [q['id'] for q in p.properties], ())
print(part, 'load %.1fs' % (time.time() - t0), 'contracts', sum(c.kind == 'contract' for c in b.cone), 'assertions', len(b.s.assertions()), 'recorded', len(b.recorded), 'variables', len(b.env.consts), flush=True)
random.seed(8); ids = list(b.recorded); random.shuffle(ids)
timed(z3.Solver, 'check', 'z3 check'); timed(z3.Solver, 'to_smt2', 'write question'); 
if part == 'judge':
    timed(second, 'check', 'cvc5 (all)')
    t = time.time(); n = 0
    for i in ids:
        b.judge(i); n += 1
        if time.time() - t > LIMIT: break
    d = time.time() - t; b.s.push(); b.s.add(*b.known[ids[0]][0]); size = len(b.s.to_smt2())
    print('judge: %d situations, %.0f ms each, all: %.1f min' % (n, d / n * 1000, d / n * len(ids) / 60), 'question size', size)
else:
    asked = 0; t = time.time(); got = []; kinds = collections.Counter()
    reqs = list(b.reqs); random.shuffle(reqs); b.reqs = reqs; done = 0; full = len(reqs)
    # one requirement at a time so that the time can be cut off
    for r in reqs:
        b.reqs = [r]; cone = b.cone; b.cone = []; w, u = b.wanted(); b.cone = cone; got += w; done += 1
        if time.time() - t > 25: break
    d = time.time() - t
    print('wanted: %d of %d requirements, %d cases, %.1fs, all: about %.1f min' % (done, full, len(got), d, d / done * full / 60), dict(N), {k: round(v, 1) for k, v in T.items()})
    T.clear(); N.clear(); t = time.time(); n = 0
    for i in ids:
        b.unseen(got, [i]); n += 1
        if time.time() - t > 25: break
    d = time.time() - t
    print('unseen: %d situations against %d cases, %.0f ms each, all: about %.1f min at this many cases' % (n, len(got), d / n * 1000, d / n * len(ids) / 60))
print(part, {k: (N[k], round(T[k], 1), 'ms each %.1f' % (T[k] / N[k] * 1000)) for k in T})
