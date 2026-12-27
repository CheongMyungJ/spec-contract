"""spec/docs의 정의식과 계약에서 기준 모형을 만들어 controller.c와 무작위 입력으로 비교한다.
사용: python3 tests/spec_diff.py [씨앗 수] [씨앗마다 주기 수] [첫 씨앗]
절반은 시간 상수를 줄인 빌드(긴 시간을 자주 넘기려고), 절반은 원래 상수로 돌린다."""
import ctypes, os, random, re, subprocess, sys, tempfile
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DOC = os.path.join(ROOT, 'spec/docs')
rd = lambda p: open(os.path.join(DOC, p), encoding='utf-8').read()

# ---- 명세 읽기
dic = rd('dictionary.md')
sec = lambda n: dic.split('## ' + n)[1].split('\n## ')[0]
defs = dict(re.findall(r'^\| `(\w+)` \| `(.*?)` \|', sec('정의식'), re.M))
contracts, props = [], []
for f in ('CHG-A', 'CHG-B', 'CHG-AB'):
    cur = None
    for l in rd(f'specs/{f}.md').split('\n'):
        if m := re.match(r'### (CHG-\d+)', l): cur = m[1]
        if m := re.match(r'\| C\d+ \| (항상|`.*?`) \| `(.*?)` \|', l):
            contracts.append((cur, 'True' if m[1] == '항상' else m[1].strip('`'), m[2]))
        if m := re.match(r'\| (CHG-P\d+) \|.*? \| `(.*?)` \| 증명됨', l):
            props.append((m[1], m[2]))
# 신고 10-1, 10-2가 문서의 CHG-310을 바꿨다: 옆 차가 충전 중이어도 1초를 기다리지 않고 바로 시험한다.
# 문서(spec/)가 신고를 반영하면 지운다
for c, i in (('a', 'CHG-310'), ('b', 'CHG-410')):
    k, = [k for k, x in enumerate(contracts) if x[0] == i]
    assert contracts[k][2].startswith(f'iff(test_on_{c}, test_busy_{c} and ('), contracts[k]
    contracts[k] = (i, 'True', f'iff(test_on_{c}, test_busy_{c})')
E = {}
for enum in ('NoCar NotReady Request Full', 'LampOff LampPlugged LampCharging LampDone LampWaiting',
             'NoMsg Accepted Rejected', 'NoFault Leak Overheat'):
    E.update({n: i for i, n in enumerate(enum.split())})
h = open(os.path.join(ROOT, 'controller.h'), encoding='utf-8').read()
fields = lambda k: re.findall(r'int32_t (\w+);', h.split('typedef struct {')[k].split('}')[0])
INS, OUTS = fields(1), fields(2)

def py(e):
    e = re.sub(r"pre\((\w+)\)", r"P['\1']", e)
    return re.sub(r"'(\w+)'", lambda m: str(E[m[1]]) if m[1] in E else m[0], e)
def top_eq(g):
    m = re.match(r'(\w+) == (.*)$', g); n = re.match(r'iff\((\w+), (.*)\)$', g)
    return (m[1], m[2]) if m else (n[1], 'bool(' + n[2] + ')') if n else None

expr = {n: py(e) for n, e in defs.items()}
cases = {}
for cid, a, g in contracts:
    t = top_eq(g)
    if a == 'True' and t: expr[t[0]] = py(t[1])
    elif t and re.match(r'(session|lamp)_[ab]$', t[0]) and " and " not in t[1]:
        cases.setdefault(t[0], []).append((cid, py(a), py(t[1])))
for c in 'ab':
    expr[f'fault_{c}'] = f"(1 if leak_{c} else 2 if temp_{c}_dc > 900 else saved_fault_{c} if reset_back_{c} else P['fault_{c}']) if faulted_{c} else 0"
expr['card_msg'] = ("(1 if card_new or card_id == P['user_a'] or card_id == P['user_b'] else 2) if card_tap"
                    " else (P['card_msg'] if card_id != 0 or msg_cnt < cycle(30) else 0)")
for v, cs in cases.items():
    expr[v] = f"pick('{v}', [" + ', '.join(f"('{i}', {b}) if {a} else None" for i, a, b in cs) + '])'
words = lambda e: set(re.findall(r"(?<!\[')\b[a-z]\w*", re.sub(r"P\['\w+'\]|'[^']*'", '', e)))
order, seen = [], set()
def visit(n, path=()):
    if n in seen or n not in expr: return
    assert n not in path, path + (n,)
    for w in sorted(words(expr[n])): visit(w, path + (n,))
    seen.add(n); order.append(n)
for n in sorted(expr): visit(n)

def pick(v, hits):
    hits = [x for x in hits if x]
    assert hits, f'{v}: 정하는 계약이 없음'
    assert len({x[1] for x in hits}) == 1, (v, hits)
    return hits[0][1]
BOOL = [i for i in INS if re.match(r'(start_btn|stop_btn|sched_on|leak|solar_on|prio_btn|test_btn)_|reset_btn|service_key|saved_ok|saved_prio|saved_need_reset', i)]
src = ['def step(I, P):'] + [f'  {i} = {"bool" if i in BOOL else ""}(I["{i}"])' for i in INS]
src += [f'  {n} = {expr[n]}' for n in order]
src += [f'  if ({py(a)}) and not ({py(g)}): raise AssertionError("계약 {i}")' for i, a, g in contracts]
src += [f'  if not ({py(e)}): raise AssertionError("성질 {i}")' for i, e in props]
src += ['  return {**P, ' + ', '.join(f'"{n}": {n}' for n in INS + order) + '}']

# ---- 시간 상수. 줄인 빌드는 순서를 지킨 채 작게 바꾼다
SCALE = {10: 3, 30: 4, 50: 5, 100: 7, 300: 15, 600: 20, 1200: 30, 3000: 40, 6000: 60, 36000: 150}
def scaled(n):
    return SCALE.get(n, SCALE[n - 1] + 1 if n - 1 in SCALE else n)
INIT = {f'{k}_{c}': v for c in 'ab' for k, v in dict(
    session='Idle', start_seen=True, tap_age=6001, safe_cnt=601, hot=True, rest_age1=36001,
    rest_age2=36001, prio_seen=True, test_seen=True).items()}
INIT.update({f'heat_lim_{c}_da': 320 for c in 'ab'}, home_bad_cnt=601, reset_seen=True,
            solar_cap_da=320, msg_cnt=30)
TIMES = ('tap_age', 'safe_cnt', 'rest_age', 'home_bad', 'msg_cnt')

def make(small, tmp):
    cyc = scaled if small else (lambda n: n)
    ns = dict(cycle=cyc, dA=lambda n: n, dC=lambda n: n, minute=lambda n: n, pick=pick, implies=lambda a, b: (not a) or b,
              iff=lambda a, b: bool(a) == bool(b))
    exec('\n'.join(src), ns)
    init = {n: 0 for n in INS + order}
    init.update({k: cyc(v) if k.startswith(TIMES) else v for k, v in INIT.items()})
    code = open(os.path.join(ROOT, 'controller.c'), encoding='utf-8').read()
    if small:
        names = ('OVER_LIMIT WAIT_LIMIT BAD_LIMIT RESUME_CYCLES LONG_REST HOUR JOIN_CYCLES RESUME_GAP START_GAP '
                 'REFILL_WAIT CARD_LIMIT MSG_CYCLES SAFE_CYCLES SUN_CYCLES SUN_LOW_LIMIT BACK_WAIT BACK_GAP TEST_CYCLES').split()
        for n in names:
            code, k = re.subn(rf'(#define {n}\s+)(\d+)', lambda m: m[1] + str(SCALE[int(m[2])]), code)
            assert k == 1, n
    c, so = os.path.join(tmp, f'c{small:d}.c'), os.path.join(tmp, f'c{small:d}.so')
    open(c, 'w', encoding='utf-8').write(code)
    subprocess.check_call(['gcc', '-std=c99', '-O2', '-shared', '-fPIC', '-I', ROOT, c, '-o', so])
    return ns['step'], init, ctypes.CDLL(so)

class In(ctypes.Structure): _fields_ = [(n, ctypes.c_int32) for n in INS]
class Out(ctypes.Structure): _fields_ = [(n, ctypes.c_int32) for n in OUTS]

def gen(r, small):
    """대체로 충전이 이어지는 입력. 씨앗마다 바뀌는 잦기가 다르다"""
    q = r.choice([1, 1, 3] if small else [.05, .15, .5])
    sunny = r.choice([0, .65])
    I = {n: 0 for n in INS}
    I.update(cable_a_da=320, cable_b_da=r.choice([320, 160, 60]), home_limit_da=r.choice([400, 400, 1000, 99, 250]),
             temp_a_dc=250, temp_b_dc=250, clock_min=700, solar_spare_da=r.choice([0, 80, 200]),
             solar_on_a=r.random() < sunny, solar_on_b=r.random() < sunny)
    calm = r.random() < .5
    sunq = r.choice([.0002, .001, .003, .03]) * (5 if small else 1)
    prioq = r.choice([0, .001, .01, .05])
    serve = r.choice([0, .3, 3])
    P = None
    off = True      # 전원이 막 들어왔는지. 첫 판의 기록은 P가 없으므로 꾸며 낸다
    while True:
        if off: outage(r, I, P)
        go = lambda p: r.random() < p * q
        for c, k in (('a', 5), ('b', 9)):
            if go(.04 if I['car_' + c] != 2 else .002): I['car_' + c] = r.choice([2] * 6 + [1, 3, 0])
            on = I['start_btn_' + c]
            idle = P and P['session_' + c] in ('Idle', 'Done') and P['user_' + c]
            if (r.random() < .5) if on else go(.2 if idle else .001): I['start_btn_' + c] = 1 - on
            on = I['stop_btn_' + c]
            if (r.random() < .5) if on else go(.003): I['stop_btn_' + c] = 1 - on
            if go(.001 if not I['sched_on_' + c] else .01): I['sched_on_' + c] ^= 1
            if go(.004): I[f'sched_start_{c}_min'], I[f'sched_end_{c}_min'] = r.choice([(600, 800), (701, 703), (702, 600), (700, 700), (0, 1439)])
            on = I['prio_btn_' + c]
            if (r.random() < .5) if on else go(prioq): I['prio_btn_' + c] = 1 - on
            if go(.008): I['solar_on_' + c] = int(r.random() < sunny)
            on = I['leak_' + c]
            if (r.random() < .3) if on else go(.0005 if calm else .006): I['leak_' + c] = 1 - on
            t = f'temp_{c}_dc'
            if I[t] > 750 and go(.05): I[t] = r.choice([250, 749, 750, 800])
            elif go(.001 if calm else .005): I[t] = r.choice([250, 749, 750, 800, 801, 900, 901])
            if go(.002): I[f'cable_{c}_da'] = r.choice([320, 200, 100, 60])
            offer = P['offer_%s_da' % c] if P else 0
            I[f'meas_{c}_da'] = offer
            if I.setdefault('_ov' + c, 0) or go(.001):
                I['_ov' + c] = r.random() < .97
                I[f'meas_{c}_da'] = min(400, offer + r.choice([10, 11, 11, 60]))
        if I['card_id']:
            if r.random() < .3: I['card_id'] = 0
        elif go(.1 if P and any(I['car_' + c] and (not P['user_' + c] or P['self_stop_' + c]) for c in 'ab') else .001):
            I['card_id'] = r.choice([5, 5, 6, 9, 50, 99])
        elif P and P['on_cnt'] < 3000 and any(P['cut_rest_' + c] for c in 'ab') and go(.01):
            I['card_id'] = I['saved_user_' + r.choice('ab')]
        if go(.004 if I['service_key'] else .003 * serve): I['service_key'] ^= 1
        for c in 'ab':
            on = I['test_btn_' + c]
            if (r.random() < .5) if on else go(.03 if I['service_key'] else .001): I['test_btn_' + c] = 1 - on
        on = I['reset_btn']
        if (r.random() < .5) if on else go(.02): I['reset_btn'] = 1 - on
        if go(.02): I['clock_min'] = r.choice([700, 701, 702, 703, 800, 599]) if r.random() < .5 else (I['clock_min'] + r.choice([1, 1, 60, 300])) % 1440
        if go(.006 if I['home_load_da'] < 300 else .03): I['home_load_da'] = r.choice([0] * 8 + [100, 220, 221, 240, 240, 280, 281, 300, 300, 300, 340, 341, 400, -1, 1001])
        if I['home_load_da'] in (-1, 1001) and go(.03): I['home_load_da'] = 0
        if go(.001): I['home_limit_da'] = r.choice([400, 99, 100, 1000])
        if r.random() < sunq: I['solar_spare_da'] = r.choice([0, 59, 60, 80, 119, 120, 121, 160, 300, 500])
        P, off = yield {n: int(I[n]) for n in INS}

def outage(r, I, P):
    """정전 뒤의 입력. 정전 직전의 출력을 그대로 적거나 앞뒤가 맞는 기록을 꾸며 낸다"""
    I['saved_ok'] = int(r.random() < .85)
    I['outage_min'] = r.choice([0, 1, 5, 60, 100, 200, 600, 1300, 1440, 3000, 10000])
    if P and r.random() < .6:
        for c in 'ab':
            for k in ('lamp', 'user', 'prio', 'fault', 'need_reset'): I[f'saved_{k}_{c}'] = P[f'{k}_{c}']
        I['clock_min'] = (I['clock_min'] + I['outage_min']) % 1440
    else:
        users, prio = r.sample([5, 6, 9, 50], 2), r.choice(['', '', 'a', 'b'])
        for c, u in zip('ab', users):
            lamp = r.choice([1, 2, 2, 2, 3, 4, 4])
            reset = r.random() < .15
            I[f'saved_lamp_{c}'] = 4 if reset and lamp == 2 else lamp
            I[f'saved_user_{c}'] = u if lamp in (2, 4) or r.random() < .7 else 0
            I[f'saved_prio_{c}'] = int(prio == c and lamp in (2, 4) and not reset)
            I[f'saved_need_reset_{c}'] = int(reset)
            I[f'saved_fault_{c}'] = r.choice([1, 2]) if reset or (lamp != 2 and r.random() < .1) else 0
            I[f'sched_on_{c}'] = int(r.random() < .5)
            I[f'sched_start_{c}_min'], I[f'sched_end_{c}_min'] = r.choice([(600, 800), (701, 703), (702, 600), (700, 700), (0, 1439)])
            I['car_' + c] = r.choice([2, 2, 2, 2, 1, 3, 0])
        I['clock_min'] = r.choice([599, 699, 700, 702, 750, 800, 810, 0, r.randrange(1440)])
    for k in ('start_btn_a', 'start_btn_b', 'stop_btn_a', 'stop_btn_b', 'card_id'):
        if r.random() < .8: I[k] = 0

def run(model, seed, steps, small, seen_ev):
    step, init, lib = model
    r = random.Random(seed)
    g, P, out = gen(r, small), dict(init), Out()
    lib.ctrl_init()
    I = next(g)
    life = r.choice([150, 1000, steps] if small else [4500, 8000, steps])
    for t in range(steps):
        N = step(I, P)
        lib.ctrl_step(ctypes.byref(In(**I)), ctypes.byref(out))
        bad = [(n, int(N[n]), getattr(out, n)) for n in OUTS if int(N[n]) != getattr(out, n)]
        assert not bad, f'씨앗 {seed} 주기 {t} 줄임={small}: (출력, 명세, 실제) {bad}'
        for c in 'ab':
            for k in ('sun_expire', 'sun_over', 'sun_ready', 'sun_user', 'release', 'overcut', 'burst', 'need_reset', 'miss_new', 'later', 'refill', 'sched_live', 'yield', 'long_rest', 'auth_swap', 'prio_new', 'prio', 'prio_lead', 'cut_back', 'reset_back', 'skip_back', 'cut_again', 'test_shut', 'test_later', 'test_on', 'ext_on'):
                if N[f'{k}_{c}']: seen_ev[k, c] = seen_ev.get((k, c), 0) + 1
        for c in 'ab':
            for k, v in (('back_on', P[f'cut_rest_{c}'] and N[f'relay_{c}']), ('back_gap', N[f'cut_gap_{c}'])):
                if v: seen_ev[k, c] = seen_ev.get((k, c), 0) + 1
        for c, o in ('ab', 'ba'):       # 시험과 옆 차가 겹친 일
            for k, v in (('test_beside', N[f'test_on_{c}'] and N[f'session_{o}'] == 'Charging'),
                         ('test_rests', N[f'test_busy_{c}'] and P[f'session_{o}'] == 'Charging' and N[f'session_{o}'] == 'Paused')):
                if v: seen_ev[k, c] = seen_ev.get((k, c), 0) + 1
        for k in ('relay_both', 'sun_both', 'over_both', 'low_goes_on'):
            if {'relay_both': N['relay_a'] and N['relay_b'], 'sun_both': N['sun_user_a'] and N['sun_user_b'],
                'low_goes_on': N['low_goes_on'], 'over_both': N['sun_over_a'] and N['sun_over_b'] and N['solar_enough']}[k]:
                seen_ev[k, ''] = seen_ev.get((k, ''), 0) + 1
        off = r.random() * life < 1
        P = N
        I = g.send((P, off))
        if off:
            P = dict(init)
            lib.ctrl_init()

if __name__ == '__main__':
    seeds = int(sys.argv[1]) if len(sys.argv) > 1 else 40
    steps = int(sys.argv[2]) if len(sys.argv) > 2 else 20000
    first = int(sys.argv[3]) if len(sys.argv) > 3 else 0
    print(f'정의식 {len(defs)}, 계약 {len(contracts)}, 성질 {len(props)}')
    ev = {}
    with tempfile.TemporaryDirectory() as tmp:
        models = {s: make(s, tmp) for s in (True, False)}
        for seed in range(first, first + seeds):
            small = seed % 2 == 0
            run(models[small], seed, steps, small, ev)
    print('겪은 일(주기 수):', ' '.join(f'{k}{"_" + c if c else ""}={n}' for (k, c), n in sorted(ev.items())))
    print(f'통과: {seeds * steps} 주기에서 출력이 모두 명세와 같다')
