#!/usr/bin/env python3
"""spec/docs의 계약과 증명된 성질을 적힌 식 그대로 계산해 controller.c의 출력과 비교한다.
사용: tests/check_spec.py [판 수] [판마다 주기 수] [씨앗]
약 1분 걸린다. 끝값 1은 불일치가 있거나, 한 번도 조건이 맞지 않은 계약이 있어 덜 확인된 것이다."""
import ctypes, os, random, re, subprocess, sys, tempfile
from collections import Counter
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RUNS, STEPS, SEED = [int(a) for a in sys.argv[1:4]] + [36, 8000, 1][len(sys.argv) - 1:]

# ---- 문서의 식 읽기 ----
def expr(s):
    s = re.sub(r'pre\((\w+)\)', r'p_\1', s)
    return compile(s, s, 'eval')
defs, consts, rules, props = {}, {}, [], []
for l in open(f'{ROOT}/spec/docs/dictionary.md', encoding='utf-8'):
    m = re.match(r'\| `(\w+)` \| `(.+?)` \|', l)
    if m: defs[m[1]] = expr(m[2])
for f in ('CHG-A', 'CHG-B', 'CHG-AB'):
    req = ''
    for l in open(f'{ROOT}/spec/docs/specs/{f}.md', encoding='utf-8'):
        if l.startswith('### '): req = l.split()[1]
        m = re.match(r'\| C\d+ \| (.+?) \| `(.+)` \|', l)
        if m:
            cond, g = m[1].strip('`'), m[2]
            d = re.fullmatch(r'(\w+) == (\(.*\)|\w+)', g) or re.fullmatch(r'iff\((\w+), (.*)\)', g)
            if cond == '항상' and d: consts[d[1]] = expr(d[2])
            else: rules.append((req, expr('True' if cond == '항상' else cond), expr(g), g))
        m = re.match(r'\| (CHG-P\d+) \| .* \| `(.+)` \| 증명', l)
        if m: props.append((m[1], expr(m[2])))
sess = {k: [(r, c, re.match(r"session_\w == '(\w+)'", g)[1]) for r, c, _, g in rules
            if g.startswith(f'session_{k} ==')] for k in 'ab'}
FN = dict(dA=int, cycle=int, min=min, max=max, implies=lambda a, b: not a or b,
          iff=lambda a, b: bool(a) == bool(b))
ORDER = [f'{n}_{k}' if '%' not in n else n.strip('%') for n in
         ('%home_last_da%', '%home_bad_cnt%', 'over_cnt', 'wait_cnt', 'resume_cnt', 'join_cnt',
          'session', 'long_rest', 'rest_age2', 'rest_age1', '%home_share_da%',
          'relay', 'offer_X', 'lamp', 'start_seen') for k in 'ab' if '%' not in n or k == 'a']
ORDER = [re.sub(r'offer_X_(\w)', r'offer_\1_da', n) for n in ORDER]
STORED = [n for n in ORDER if not n.startswith('lamp')]
missing = [n for n in ORDER if n not in consts and not n.startswith(('session', 'lamp'))]
assert not missing, missing
assert len(props) == 29 and len(sess['a']) == len(sess['b']) >= 20, (len(props), len(sess['a']))

class Env(dict):               # 정의식은 쓰일 때 계산한다
    def __missing__(self, n):
        if n in defs: return eval(defs[n], FN, self)
        if n[0].isupper(): return n
        raise KeyError(n)
FN['__builtins__'] = {}
def ev(c, e): return eval(c, FN, e)
CAR = ['NoCar', 'NotReady', 'Request', 'Full']
LAMP = ['LampOff', 'LampPlugged', 'LampCharging', 'LampDone', 'LampWaiting']
INIT = dict(start_seen=True, over_cnt=0, wait_cnt=0, join_cnt=0, resume_cnt=0, session='Idle',
            long_rest=False, rest_age1=36001, rest_age2=36001, relay=False, lamp='LampOff')

# ---- 실물 ----
IN = ['car_a','start_btn_a','stop_btn_a','cable_a_da','meas_a_da','home_limit_da','home_load_da',
      'car_b','start_btn_b','stop_btn_b','cable_b_da','meas_b_da']
OUT = ['relay_a','offer_a_da','lamp_a','relay_b','offer_b_da','lamp_b']
class In(ctypes.Structure): _fields_ = [(n, ctypes.c_int32) for n in IN]
class Out(ctypes.Structure): _fields_ = [(n, ctypes.c_int32) for n in OUT]
tmp = tempfile.mkdtemp()
subprocess.check_call(['cc', '-std=c99', '-O1', '-shared', '-fPIC', '-o', f'{tmp}/c.so', f'{ROOT}/controller.c'])
lib = ctypes.CDLL(f'{tmp}/c.so')

hit, seen, bad, n_steps = Counter(), Counter(), 0, 0
def fail(*a):
    global bad
    bad += 1
    if bad < 10: print('FAIL', *a)

rnd = random.Random(SEED)
for run in range(RUNS):
    lib.ctrl_init()
    pre = {f'{n}_{k}': v for n, v in INIT.items() for k in 'ab'}
    pre.update(home_last_da=0, home_bad_cnt=601, home_share_da=0, offer_a_da=0, offer_b_da=0,
               start_btn_a=True, start_btn_b=True, stop_btn_a=False, stop_btn_b=False)
    x = dict.fromkeys(IN, 0)
    x.update(cable_a_da=320, cable_b_da=320, home_limit_da=400, home_load_da=100, car_a=2, car_b=2)
    o, calm, slow = Out(), rnd.random() < .6, rnd.choice([60, 700])
    for t in range(STEPS):
        chance = lambda n: rnd.random() * n < 1
        for k in 'ab':
            if chance(6000 if calm else 250): x['car_' + k] = rnd.randrange(4)
            elif x['car_' + k] != 2 and chance(slow): x['car_' + k] = 2
            s = pre['session_' + k]
            x['start_btn_' + k] = int(not x['start_btn_' + k]) if chance(
                5 if x['start_btn_' + k] else 30 if s == 'Idle' else 5000 if calm else 200) else x['start_btn_' + k]
            x['stop_btn_' + k] = int(not x['stop_btn_' + k]) if chance(
                4 if x['stop_btn_' + k] else 8000 if calm else 300) else x['stop_btn_' + k]
            if chance(900): x[f'cable_{k}_da'] = rnd.choice([60, 61, 160, 320, rnd.randint(60, 320)])
            if chance(150): over = rnd.random() < .25; x['over' + k] = over
            off = pre[f'offer_{k}_da']
            x[f'meas_{k}_da'] = min(400, off + (rnd.choice([11, 12, 60]) if x.get('over' + k) else rnd.choice([0, 9, 10])))
        if chance(2500): x['home_limit_da'] = rnd.choice([0, 99, 100, 400, 400, 600, rnd.randint(0, 1000)])
        weird = not 0 <= x['home_load_da'] <= 1000
        if chance(700 if weird else 220):
            lim = 200 if x['home_limit_da'] < 100 else x['home_limit_da']
            x['home_load_da'] = rnd.choice([
                rnd.choice([-1, 1001, 2**31 - 1, -2**31]),
                lim - rnd.choice([58, 59, 60, 61, 119, 120, 121]), lim, 0, rnd.randint(0, lim), rnd.randint(0, lim // 2)])
            if not weird and rnd.random() < .5: x['home_load_da'] = max(0, min(1000, x['home_load_da']))
        i = In(*[x[n] for n in IN])
        lib.ctrl_step(ctypes.byref(i), ctypes.byref(o))
        n_steps += 1

        e = Env({n: (CAR[v] if n.startswith('car') else bool(v) if 'btn' in n else v) for n, v in x.items() if n in IN})
        e.update({'p_' + n: v for n, v in pre.items()})
        for n in ORDER:
            if n.startswith('session'):
                k, got = n[-1], {}
                for r, c, v in sess[k]:
                    if ev(c, e): got.setdefault(v, []).append(r)
                if len(got) != 1: fail('계약이 한 상태로 모이지 않음', run, t, n, got); got = got or {'Idle': []}
                e[n] = next(iter(got))
                hit.update(r for rs in got.values() for r in rs)
            elif n.startswith('lamp'):
                k = n[-1]
                e[n] = LAMP[getattr(o, n)]           # 표시등은 아래에서 조건부 계약으로 확인
            else: e[n] = ev(consts[n], e)
        for n in OUT:
            want = e[n] if n[:4] != 'lamp' else None
            if want is not None and getattr(o, n) != int(want):
                fail(run, t, n, 'C', getattr(o, n), '계약', int(want), dict(x), e['session_a'], e['session_b'])
        for r, c, g, s in rules:
            if ev(c, e):
                if not ev(g, e): fail(run, t, r, s)
                hit[r] += 1
        for r, c in props:
            if not ev(c, e): fail(run, t, r)
        seen[e['session_a'] + '/' + e['session_b']] += 1
        for k in 'ab':
            seen['long_rest'] += e['long_rest_' + k]; seen['overcut'] += e['over_cnt_' + k] > 50
        pre = {n: e[n] for n in ORDER}
        pre.update({n: e[n] for n in IN if 'btn' in n})
        if bad > 20: break
unhit = sorted({r for r, *_ in rules} - set(hit))
print(f'{n_steps}주기, 실패 {bad}, 조건부 계약 {len(rules)}개 중 한 번도 조건이 맞지 않은 것: {unhit}')
print(dict(seen))
sys.exit(bad != 0 or bool(unhit))
