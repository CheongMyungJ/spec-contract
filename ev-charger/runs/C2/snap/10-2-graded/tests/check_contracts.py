"""spec/의 계약식, 성질, 상황 예를 그대로 읽어 controller.c의 결과와 비교한다.
실행 (ctrl 폴더에서): python3 -I tests/check_contracts.py [종류마다 무작위 주기 수 [씨앗 [random|prio|outage|service]]]
마지막 것을 주면 그 종류의 무작위 검사만 한다. 종류마다 따로 동시에 돌리면 빠르다.
씨앗을 달리해 여러 개를 동시에 돌리면 더 넓게 본다.
식을 손으로 옮기지 않으므로 tests/test_controller.c의 검사와 서로 독립이다."""
import ctypes, os, random, re, subprocess, sys, tempfile
from collections import Counter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CAR = ['NoCar', 'NotReady', 'Request', 'Full']
LAMP = ['Dark', 'Plugged', 'Charging', 'Done', 'Waiting']
MSG = ['Silent', 'Accepted', 'Rejected']
FAULT = ['NoFault', 'Leak', 'Overheat']

# 신호 이름 -> C 식. {c}는 커넥터 번호, {x}는 a/b
IN2 = {'Car': 'car_{x}', 'StartBtn': 'start_btn_{x}', 'StopBtn': 'stop_btn_{x}', 'Cable': 'cable_{x}_da', 'Meas': 'meas_{x}_da',
       'SchedOn': 'sched_on_{x}', 'SchedBegin': 'sched_start_{x}_min', 'SchedEnd': 'sched_end_{x}_min',
       'Leak': 'leak_{x}', 'Temp': 'temp_{x}_dc', 'SolarOn': 'solar_on_{x}', 'PrioBtn': 'prio_btn_{x}',
       'SavedLamp': 'saved_lamp_{x}', 'SavedUser': 'saved_user_{x}', 'SavedPrio': 'saved_prio_{x}', 'SavedFault': 'saved_fault_{x}', 'SavedNeedReset': 'saved_need_reset_{x}', 'TestBtn': 'test_btn_{x}'}
IN1 = {'HomeLimit': 'home_limit_da', 'HomeLoad': 'home_load_da', 'Clock': 'clock_min', 'CardId': 'card_id', 'ResetBtn': 'reset_btn', 'SolarSpare': 'solar_spare_da',
       'SavedOk': 'saved_ok', 'OutageMin': 'outage_min', 'ServiceKey': 'service_key'}
OUT2 = {'Relay': 'relay_{x}', 'Offer': 'offer_{x}_da', 'Lamp': 'lamp_{x}', 'Lock': 'lock_{x}', 'Owner': 'user_{x}',
        'Fault': 'fault_{x}', 'NeedReset': 'need_reset_{x}', 'Prio': 'prio_{x}', 'TestOn': 'test_on_{x}'}
ST2 = {'AutoReq': 'auto_req', 'DropAge': 'drop_age', 'HoldCount': 'hold_count', 'LongRest': 'long_rest', 'OverCount': 'over_count',
       'OwnerStop': 'owner_stop', 'Paused': 'paused', 'RestAge1': 'rest_age1', 'RestAge2': 'rest_age2', 'Room': 'room_da',
       'SchedSeen': 'sched_seen', 'SchedSkip': 'sched_skip', 'Session': 'session', 'StartHeld': 'start_held', 'StopHeld': 'stop_held',
       'WaitCount': 'wait_count', 'WasFull': 'was_full', 'YieldCount': 'yield_count',
       'OwnerBar': 'owner_bar', 'SchedMiss': 'sched_miss', 'Guard': 'guard', 'FaultKeep': 'fault_keep', 'FaultClear': 'fault_clear',
       'FaultCount': 'fault_count', 'Hot': 'hot', 'HotCap': 'hot_cap_da',
       'SunHold': 'sun_hold', 'GridUse': 'grid_use', 'Behind': 'behind', 'SessionMin': 'session_min', 'PrioHeld': 'prio_held',
       'ResumeDue': 'resume_due', 'ResumeHold': 'resume_hold', 'ExtLeft': 'ext_left_min', 'BackLeft': 'back_left', 'BackPrio': 'back_prio',
       'TestHeld': 'test_held', 'TestLeft': 'test_left', 'StopEat': 'stop_eat', 'SvcOn': 'svc_on'}
ST1 = {'LastLoad': 'last_load_da', 'BadCount': 'bad_count', 'Both': 'both', 'JoinWait': 'join_wait',
       'CardHeld': 'card_held', 'PendCard': 'pend_card', 'PendAge': 'pend_age', 'ResetHeld': 'reset_held',
       'BootAge': 'boot_age', 'ResumeGap': 'resume_gap', 'ResumeBFirst': 'resume_b_first'}
# 상황 예에서 직전 값을 넣을 때만 쓴다
PRE2 = {'Relay': 'charge_on', 'Offer': 'offer_da', 'Lock': 'lock', 'Owner': 'owner', 'Car': 'car', 'SchedOn': 'sched_on', 'SchedArmed': 'sched_armed',
        'Fault': 'fault', 'NeedReset': 'need_reset', 'Prio': 'prio', 'SchedOutS': 'sched_out'}
BOOLS = {'StartBtn', 'StopBtn', 'SchedOn', 'Relay', 'Lock', 'AutoReq', 'LongRest', 'OwnerStop', 'Paused', 'SchedSeen', 'SchedSkip',
         'Session', 'StartHeld', 'StopHeld', 'WasFull', 'Both', 'SchedArmed',
         'Leak', 'NeedReset', 'OwnerBar', 'SchedMiss', 'Guard', 'FaultKeep', 'Hot', 'ResetBtn', 'ResetHeld', 'SolarOn', 'Prio', 'PrioBtn', 'PrioHeld', 'Behind',
         'SavedOk', 'SavedPrio', 'SavedNeedReset', 'ResumeDue', 'ResumeHold', 'BackPrio', 'ResumeBFirst',
         'TestBtn', 'ServiceKey', 'ServiceOn', 'TestOn', 'TestHeld', 'StopEat', 'SvcOn'}
AB = [(0, 'A', 'a'), (1, 'B', 'b')]


def two(d, pre):
    return {n + s: pre.format(c=c) + v.format(x=x) for n, v in d.items() for c, s, x in AB}


INPUTS = {**two(IN2, 'in.'), **{n: 'in.' + v for n, v in IN1.items()}}
OUTS = {**two(OUT2, 'out.'), 'CardMsg': 'out.card_msg', 'ServiceOn': 'out.service_on'}
STATE = {**two(ST2, 's.c[{c}].'), **{n: 's.' + v for n, v in ST1.items()}}
PRE = {**two(PRE2, 's.c[{c}].'), **STATE}


def base(n):
    return n[:-1] if n[-1] in 'AB' and n[:-1] in {**IN2, **OUT2, **ST2, **PRE2} else n


def decoder(n):
    b = base(n)
    table = {'Car': CAR, 'Lamp': LAMP, 'CardMsg': MSG, 'Fault': FAULT, 'SavedLamp': LAMP, 'SavedFault': FAULT}.get(b)
    return table.__getitem__ if table else bool if b in BOOLS else int


DEC = {n: decoder(n) for n in {**INPUTS, **OUTS, **STATE}}
ALL_OUT = [(n, DEC[n]) for n in {**OUTS, **STATE}]
ALL_IN = [(n, DEC[n]) for n in INPUTS]


def dec(n, v):
    return DEC[n](v)


def enc(v):
    return CAR.index(v) if v in CAR else LAMP.index(v) if v in LAMP else MSG.index(v) if v in MSG else FAULT.index(v) if v in FAULT else int(v)


def build(tmp):
    src = ['#include "%s/controller.c"' % ROOT, 'static ctrl_in_t in; static ctrl_out_t out;',
           'void t_init(void){ctrl_init();}', 'void t_step(const int32_t*i,int32_t*o){int k=0;']
    src += ['%s=i[k++];' % e for e in INPUTS.values()] + ['ctrl_step(&in,&out);k=0;']
    src += ['o[k++]=%s;' % e for e in {**OUTS, **STATE}.values()] + ['}', 'void t_get(int32_t*o){int k=0;']
    src += ['o[k++]=%s;' % e for e in STATE.values()] + ['}', 'void t_set(int n,int32_t v){switch(n){']
    src += ['case %d:%s=v;break;' % (i, e) for i, e in enumerate(PRE.values())] + ['}}']
    with open(tmp + '/t.c', 'w') as f:
        f.write('\n'.join(src))
    subprocess.check_call(['cc', '-std=c99', '-O2', '-shared', '-fPIC', '-o', tmp + '/t.so', tmp + '/t.c'])
    return ctypes.CDLL(tmp + '/t.so')


def read(*p):
    with open(os.path.join(ROOT, 'spec', *p), encoding='utf-8') as f:
        return f.read()


def py(expr):
    expr = re.sub(r'pre\((\w+)\)', r"p_\1", expr)
    return re.sub(r"(?<!['\w])([A-Z]\w*)(?!['\w])", lambda m: m[1] if m[1] in ('True', 'False') else 'c_' + m[1], expr)


def compile_docs():
    defs = dict(re.findall(r'^\| `(\w+)` \| `([^`]+)` \|', read('docs', 'dictionary.md').split('## 정의식')[1], re.M))
    # PrioOn은 정의식이 아니라 계약(EVC-094, 194)으로 정해지고 구현이 남겨 두지 않으므로 계약식의 값을 쓴다
    for f in ('EVC-CON.md', 'EVC-CONB.md'):
        defs.update(re.findall(r'^\| C1 \| 항상 \| `iff\((PrioOn[AB]), (.*)\)` \|', read('docs', 'specs', f), re.M))
    assert 'PrioOnA' in defs and 'PrioOnB' in defs
    order, seen = [], set()

    def visit(n):
        if n in defs and n not in seen:
            seen.add(n)
            for m in re.findall(r'\b[A-Z]\w*', re.sub(r'pre\(\w+\)', '', defs[n])):
                visit(m)
            order.append(n)
    for n in defs:
        visit(n)
    rules = []
    body = ["c_%s=C[%r]=%s" % (n, n, py(defs[n])) for n in order]
    for f in ('EVC-CON.md', 'EVC-CONB.md'):
        cur = None
        for line in read('docs', 'specs', f).splitlines():
            m = re.match(r'### (EVC-\d+)', line)
            cur = m[1] if m else cur
            m = re.match(r'\| C\d+ \| (항상|`([^`]+)`) \| `([^`]+)` \|', line)
            if m:
                rules.append((cur, m[2] or 'True', m[3]))
            m = re.match(r'\| (EVC-P\d+) \| .* \| `([^`]+)` \| 증명됨', line)
            if m:
                rules.append((m[1], 'True', m[2]))
    # 조건이 맞은 횟수도 함께 센다
    checks = ["if %s:\n  H[%r]+=1\n  if not (%s): F.append(%r)" % (py(a), i, py(g), i) for i, a, g in rules]
    # 신청을 정하는 요구사항이 하나도 적용되지 않으면 직전 값을 유지한다
    for s in 'AB':
        own = [py(a) for _, a, g in rules if re.search(r'(^|and )(not )?Session%s( and|$)' % s, g) and 'implies' not in g]
        checks.append("F.append('keep%s') if not (%s) and c_Session%s!=p_Session%s else None" % (s, ' or '.join('(%s)' % a for a in own), s, s))
    checks += ["if c_%s: H[%r]+=1" % (n, n) for n in order if n != 'HomeRoom' and n != 'Share']
    ns = {'implies': lambda a, b: (not a) or b, 'iff': lambda a, b: bool(a) == bool(b)}
    code = '\n '.join(["c_LimitUse=C['LimitUse']=200 if C['HomeLimit']<100 else C['HomeLimit']"] + body + checks)
    # 사전을 거듭 찾지 않도록 쓰는 값을 먼저 지역 변수로 꺼낸다
    done = set(order) | {'LimitUse'}
    load = ['c_%s=C[%r]' % (n, n) for n in sorted(set(re.findall(r'\bc_(\w+)', code)) - done)]
    load += ['p_%s=P[%r]' % (n, n) for n in sorted(set(re.findall(r'\bp_(\w+)', code)))]
    exec('def check(C,P,F,H):\n ' + '\n '.join(load) + '\n ' + code,
         ns)
    return ns['check'], len(rules), order, [i for i, _, _ in rules]


class Dut:
    def __init__(self, lib):
        self.lib = lib
        self.i = (ctypes.c_int32 * len(INPUTS))()
        self.o = (ctypes.c_int32 * (len(OUTS) + len(STATE)))()

    def init(self, order):
        self.lib.t_init()
        g = (ctypes.c_int32 * len(STATE))()
        self.lib.t_get(g)
        p = {n: dec(n, v) for n, v in zip(STATE, g)}
        p.update({n: dec(n, 0) for n in {**INPUTS, **OUTS}})
        p.update({n: False for n in order})
        p['LimitUse'] = 200
        return p

    def step(self, x):
        for k, n in enumerate(INPUTS):
            self.i[k] = x[n]
        self.lib.t_step(self.i, self.o)
        c = {n: d(x[n]) for n, d in ALL_IN}
        c.update([(n, d(v)) for (n, d), v in zip(ALL_OUT, self.o)])
        return c


def neutral():
    x = dict.fromkeys(INPUTS, 0)
    x.update(CableA=320, CableB=320, HomeLimit=1000, HomeLoad=400, TempA=250, TempB=250)
    return x


def service_inputs(x, rnd, on, off, tap):
    """정비 열쇠를 on주기에 한 번 돌리고 off주기에 한 번 되돌리며, 시험 버튼을 tap주기에 한 번 누른다. 기존 실행에 섞는다."""
    some = lambda k: rnd.random() * k < 1
    if some(off if x['ServiceKey'] else on):
        x['ServiceKey'] ^= 1
    for s in 'AB':
        x['TestBtn' + s] = int(some(4) if x['TestBtn' + s] else some(tap))


def random_runs(dut, check, order, total, seed):
    rnd = random.Random(seed)
    hits, bad, n, run = Counter(), Counter(), 0, 0
    some = lambda k: rnd.random() * k < 1
    while n < total:
        run += 1
        p, x = dut.init(order), neutral()
        rate = (4, 40, 400)[run % 3]
        sleepy = run % 5 == 1       # 차와 버튼과 카드가 아주 드물게 바뀌는 때 (60초와 10분의 기한을 넘기게 한다)
        slow = 2500 if sleepy else max(rate, 300) if run % 2 else rate
        sched = run % 5 > 1
        faulty = run % 7 in (0, 2, 3, 5)
        cloudy = run % 4 == 3       # 두 차를 함께 걸어 두고 태양광만 자주 바꾼다 (보탤 10분을 다 쓰게 한다)
        if cloudy:
            rate, slow, sched, faulty = 2000, 60000, run % 3 == 0, run % 5 == 0
        long_run = 20000 if cloudy else 12000 if sleepy or run % 6 == 5 else 4000
        x['CardId'] = 7 if some(5) else 0
        x['StartBtnA'] = int(some(5))
        x['ResetBtn'] = int(some(5))
        sunny = run % 11 not in (0, 1, 2, 3)    # 태양광 모드를 쓰는 때. 모드는 드물게 바뀐다
        for s in 'AB':
            x['SolarOn' + s] = int(sunny and not some(3))
        if cloudy:
            sunny = True
            x.update(CarA=2, CarB=2, SolarOnA=1, SolarOnB=int(not some(4)), CardId=0, StartBtnA=0, StartBtnB=0)
        for tick in range(long_run):
            n += 1
            if cloudy and tick < 6:     # 함께, 또는 A나 B를 먼저 시작한다
                x['CardId'] = {1: 7, 3: 8}.get(tick, 0)     # 같은 카드를 다시 대면 먼저 시작한 쪽이 풀린다
                x['StartBtnA'] = int(tick == (1, 1, 3)[run // 4 % 3])
                x['StartBtnB'] = int(tick == (1, 3, 1)[run // 4 % 3])
            for s in 'AB':
                if some(slow):
                    x['Car' + s] = 2 if some(1.5) else 1 if sleepy else rnd.randrange(4)
                if some(slow / 2):
                    x['StartBtn' + s] ^= 1
                elif x['StartBtn' + s] and some(5):
                    x['StartBtn' + s] = 0
                if some(slow):
                    x['StopBtn' + s] = int(some(3))
                if some(rate * 9):
                    x['Cable' + s] = rnd.randint(60, 320)
                x['Meas' + s] = min(400, p['Offer' + s] + (rnd.randint(0, 10) if not some(300) else rnd.randint(11, 30))) \
                    if run % 4 else (rnd.randrange(401) if some(rate) else x['Meas' + s])
                if sched:
                    if some(slow * 5):
                        x['SchedOn' + s] = int(not some(3))
                    if some(2000):
                        x['SchedBegin' + s] = x['SchedBeginA'] if some(2) else rnd.randrange(1440)
                        x['SchedEnd' + s] = x['SchedBegin' + s] if some(8) else rnd.randrange(1440)
                if some(3 if x['PrioBtn' + s] else (5000, 300, 60)[run % 3]):
                    x['PrioBtn' + s] ^= 1
                if faulty:              # 누설은 짧게, 온도는 경계값 근처와 넓은 범위를 오간다
                    if some(20 if x['Leak' + s] else 1500):
                        x['Leak' + s] ^= 1
                    if some(60 if x['Temp' + s] > 900 else 500):
                        x['Temp' + s] = rnd.choice([250, 749, 750, 760, 800, 801, 850, 900, 901, rnd.randint(-400, 1500)])
            if sunny:               # 남는 전기는 6A와 12A 근처와 넓은 범위를 오간다
                if some(12000 if cloudy else 3000):
                    x['SolarOn' + rnd.choice('AB')] ^= 1
                if some((60, 700, 2500)[run % 13 % 3]):
                    x['SolarSpare'] = rnd.choice([0, 59, 59, 80, 119] if cloudy and some(1.05 if run // 4 % 2 == 0 else 1.5) else [0, 59, 60, 61, 80, 119, 120, 121, 200, rnd.randrange(501)])
            if some(6 if x['ResetBtn'] else 900):
                x['ResetBtn'] ^= 1
            if some(20000 if cloudy else 400):     # 두 시작 버튼을 같은 주기에 누른다
                x['StartBtnA'] = x['StartBtnB'] = 1
            if some(slow * 3 if sleepy else slow / 2):      # 카드는 A와 B의 주인, 다른 카드, 경계값에서 고른다
                x['CardId'] = rnd.choice([0, 0, 7, 8, 7, 8, p['OwnerA'], p['OwnerB'], p['PendCard'], 1, 50, 51, 99])
            elif x['CardId'] and some(5):
                x['CardId'] = 0
            if p['SessionA'] is False and p['SessionB'] is False and p['PendCard'] == 0 and some(20):
                x['CardId'] = rnd.choice([7, 8, p['OwnerA'], p['OwnerB']])
            if some(rate * 10):
                x['HomeLimit'] = 400 if some(1.3) else rnd.randrange(1001)
            if some(rate * 4):
                x['HomeLoad'] = rnd.choice([-1, 1001, -2**31, 2**31 - 1]) if some(10) else rnd.randrange(401) if some(1.5) else rnd.randint(335, 345)
            if sched and some((3, 20)[run % 2]):
                x['Clock'] = (x['Clock'] + 1) % 1440
            service_inputs(x, rnd, 3000, 1500, slow * 2)
            c, f = dut.step(x), []
            check(c, p, f, hits)
            if f and not bad:
                print('첫 어긋남', run, n, f, {k: (p.get(k), v) for k, v in c.items()})
            bad.update(f)
            hits['30초 간격'] += c['JoinWait'] == 300
            hits['10초 간격'] += c['JoinWait'] == 100
            hits['10분 양보'] += 5990 in (c['YieldCountA'], c['YieldCountB'])
            hits['카드 하나로 둘 다 시작'] += c['CardStartA'] and c['CardStartB']
            hits['두 커넥터를 함께 품'] += c['UnlockTapA'] and c['UnlockTapB']
            hits['댄 카드가 10분을 넘김'] += p['PendAge'] == 6000 and p['PendCard'] != 0
            hits['같은 카드로 풀어 대기 카드가 없어짐'] += (c['UnlockTapA'] or c['UnlockTapB']) and p['PendCard'] == c['CardId'] and c['PendCard'] == 0
            count_prio(c, p, hits)
            for s in 'AB':
                hits['보탠 10분을 다 씀'] += c['GridUse' + s] == 6000
                hits['태양광이 모자라 쉼'] += c['SunRest' + s]
                hits['60초 뒤 태양광으로 이어 감'] += p['SunHold' + s] == 1 and c['Relay' + s]
            hits['둘 다 태양광 모드로 나눔'] += c['SunBoth'] and c['Split']
            p = c
    return n, hits, bad


def prio_runs(dut, check, order, total, seed):
    """두 차를 걸어 둔 채 우선 버튼과 경계값 근처의 집 여유, 온도, 태양광, 예약을 바꾼다. 우선을 거는 때를 자주 거치게 한다."""
    rnd = random.Random(seed * 7919)
    hits, bad, n, run = Counter(), Counter(), 0, 0
    some = lambda k: rnd.random() * k < 1
    while n < total:
        run += 1
        p, x = dut.init(order), neutral()
        x.update(CarA=2, CarB=2, HomeLimit=400, HomeLoad=100, Clock=720, SolarSpare=rnd.choice([0, 80, 200]))
        sched, solar, hot = some(2), some(2), some(3)
        for s in 'AB':
            x['Cable' + s] = rnd.choice([60, 80, 110, 160, 320, 320, 320])
            x['SolarOn' + s] = int(solar and some(2))
            x['SchedOn' + s] = int(sched and some(1.5))
            x['SchedBegin' + s], x['SchedEnd' + s] = 1380, 360
        gap = rnd.choice([1, 2, 5, 30])         # 두 시작 사이 (1과 2는 카드 때문에 B의 시작이 늦다)
        rate = rnd.choice([15, 60, 400])
        leaky = some(4)                         # 세 번째 고장까지 간다
        same = some(3)                          # 한 번 댄 카드로 두 커넥터를 함께 시작한다
        for tick in range(3000 if rate == 400 or leaky else 1200):
            n += 1
            busy = tick > gap + 4
            x['CardId'] = 7 if tick == 1 else 8 if tick == gap + 2 and not same else 0
            x['StartBtnA'] = int(tick == 2 or (busy and some(500)))
            x['StartBtnB'] = int(tick == (2 if same else gap + 3) or (busy and some(500)))
            for s in 'AB':
                x['PrioBtn' + s] = int(some(3) if x['PrioBtn' + s] else some(rate))
                if busy and p['Owner' + s] == 0 and p['PendCard'] == 0 and some(30):
                    x['CardId'] = rnd.choice([7, 8])
                if x['Car' + s] != 2 or some(rate * 12):
                    x['Car' + s] = rnd.choice([2, 2, 3, 1, 0]) if some(20) else x['Car' + s]
                x['Leak' + s] = int(some(4) if x['Leak' + s] else some(200 if leaky else rate * 40))
                x['StopBtn' + s] = int(some(4) if x['StopBtn' + s] else some(rate * 20))
                if hot and some(rate * 2):
                    x['Temp' + s] = rnd.choice([250, 749, 750, 780, 801, 850])
                if some(rate * 20):
                    x['SolarOn' + s] ^= int(solar)
                if some(rate * 20):
                    x['SchedOn' + s] ^= int(sched)
                x['Meas' + s] = p['Offer' + s] + (12 if some(400) else 0)
            x['ResetBtn'] = int(leaky and some(200))
            service_inputs(x, rnd, 400 if leaky else 3000, 1500, rate * 10)
            if busy and some(rate * 20):
                x['CardId'] = rnd.choice([p['OwnerA'], p['OwnerB'], 9])
            if some(rate):
                x['HomeLoad'] = 400 - rnd.choice([59, 60, 90, 100, 119, 120, 160, 170, 179, 180, 181, 200, 240, 300, 300, 400])
            if some(rate * 3):
                x['SolarSpare'] = rnd.choice([0, 59, 60, 80, 119, 120, 200, 400])
            if some(rate * 5):
                x['Clock'] = rnd.choice([(x['Clock'] + 1) % 1440, 720, 1379, 1380, 359, 360])
            if some(30):
                x['Clock'] = (x['Clock'] + 1) % 1440
            c, f = dut.step(x), []
            check(c, p, f, hits)
            if f and not bad:
                print('첫 어긋남 (우선)', run, n, f, {k: (p.get(k), v) for k, v in c.items()})
            bad.update(f)
            count_prio(c, p, hits)
            p = c
    return n, hits, bad


def outage_runs(dut, check, order, total, seed):
    """정전 직전의 기록으로 켠 뒤 5분과 1분의 기다림을 지난다. 기록은 앞 실행이 끝난 때의 출력이거나 무작위이다."""
    rnd = random.Random(seed * 104729)
    hits, bad, n, run = Counter(), Counter(), 0, 0
    some = lambda k: rnd.random() * k < 1
    last, x = None, neutral()
    while n < total:
        run += 1
        before, p = last, dut.init(order)
        chain = before is not None and some(3)      # 앞 실행에서 이어지는 정전
        if not chain:
            x = neutral()
            x.update(HomeLimit=400, HomeLoad=100, Clock=rnd.choice([720, 1375, 1380, 1385, 60, 354, 355, 359, 360, 420, rnd.randrange(1440)]),
                     SolarSpare=rnd.choice([0, 0, 80, 200]))
            for s in 'AB':
                x['Car' + s] = rnd.choice([2, 2, 2, 2, 2, 1, 3, 0])
                x['Cable' + s] = rnd.choice([80, 160, 320])
                x['SchedOn' + s] = int(some(2))
                x['SchedBegin' + s], x['SchedEnd' + s] = rnd.choice([(1380, 360), (1380, 420), (1380, 360), (0, 300), (600, 600)])
                x['SolarOn' + s] = int(some(4))
        x['SavedOk'] = int(not some(12))
        x['OutageMin'] = rnd.choice([0, 1, 5, 30, 120, 480, 600, 1440, 1500, 9999, 10000, rnd.randrange(10001)])
        if chain:
            x['Clock'] = (x['Clock'] + x['OutageMin']) % 1440
        for s in 'AB':
            x['SavedLamp' + s] = LAMP.index(before['Lamp' + s]) if chain else rnd.choice([2, 2, 2, 2, 4, 4, 4, 0, 1, 3])
            x['SavedUser' + s] = before['Owner' + s] if chain else rnd.choice([7, 7, 7, 8, 50, 0])
            x['SavedPrio' + s] = int(before['Prio' + s] if chain else some(4))
            x['SavedNeedReset' + s] = int(before['NeedReset' + s] if chain else some(8))
            x['SavedFault' + s] = FAULT.index(before['Fault' + s]) if chain else rnd.choice([1, 2]) if x['SavedNeedReset' + s] else rnd.choice([0, 0, 0, 1, 2])
            x['StopBtn' + s] = int(some(10))
            x['StartBtn' + s] = x['PrioBtn' + s] = int(some(10))
            x['Leak' + s] = int(some(15))
        x['CardId'] = 7 if some(10) else 0
        x['ResetBtn'] = int(some(10))
        quiet = rnd.choice([400, 3000, 100000])     # 사람과 차가 바뀌는 간격
        clock = rnd.choice([20, 100, 600])          # 1분이 지나는 주기 수. 끝 시각까지 가도록 빠르게도 한다
        for tick in range(rnd.choice([3300, 4500, 7000, 9500])):
            n += 1
            for s in 'AB':
                x['Meas' + s] = p['Offer' + s]
                x['Leak' + s] = int(some(3) if x['Leak' + s] else some(quiet * 5))
                if tick == 0:
                    continue
                for b in ('StartBtn', 'StopBtn', 'PrioBtn'):
                    x[b + s] = int(some(1.3) if x[b + s] else some(quiet * 2))
                if some(quiet * 6):
                    x['Car' + s] = rnd.choice([2, 2, 1, 3, 0])
                elif x['Car' + s] != 2 and some(200):
                    x['Car' + s] = 2
                if some(quiet * 12):
                    x['SchedOn' + s] ^= 1
                # 카드로 멈춘 차를 시작 버튼으로 다시 시작한다
                if p['BackLeft' + s] > 0 and some(100):
                    x['StartBtn' + s] = 1
            if tick:
                x['CardId'] = 0 if x['CardId'] else rnd.choice([p['OwnerA'], p['OwnerB'], 7, 9]) if some(quiet) else 0
                x['ResetBtn'] = int(some(500))
                service_inputs(x, rnd, quiet * 2, 2000, quiet)
            if some(quiet * 3):
                x['HomeLoad'] = rnd.choice([100, 100, 235, 290, 341, 390, -1])
            if some(quiet * 3):
                x['SolarSpare'] = rnd.choice([0, 80, 130, 200])
            if tick and tick % clock == 0:
                x['Clock'] = (x['Clock'] + 1) % 1440
            c, f = dut.step(x), []
            check(c, p, f, hits)
            if f and not bad:
                print('첫 어긋남 (정전)', run, tick, f, {k: (p.get(k), v) for k, v in c.items()})
            bad.update(f)
            for s, q in ('AB', 'BA'):
                due = p['ResumeDue' + s] and c['Relay' + s]
                hits['정전 뒤 5분에 이어서 함'] += due and c['BootAge'] == 3001
                hits['이어서 하는 둘째 차가 1분 뒤에 붙음 ' + s] += due and c['BootAge'] == 3601 and p['Relay' + q]
                hits['늦춘 끝 시각에 끊김'] += p['ExtLeft' + s] > 0 and c['ExtLeft' + s] == 0 and p['Relay' + s] and not c['Session' + s]
                hits['멈춘 차를 시작 버튼으로 다시 이어서 함'] += p['BackLeft' + s] > 0 and c['Session' + s]
                hits['되살린 우선을 다시 시작할 때 또 되살림'] += p['BackPrio' + s] and c['Prio' + s]
                hits['되살린 리셋 기다림을 리셋으로 풂'] += c['ResetOk' + s]
                hits['정지 버튼으로 이어서 할 예약을 건너뜀'] += p['ResumeDue' + s] and p['AutoReq' + s] and c['SchedSkip' + s]
            p = c
        last = p
    return n, hits, bad


def service_runs(dut, check, order, total, seed):
    """정비 열쇠를 자주 돌린 채 시험과 카드 없는 시작을 되풀이한다. 충전기 몫은 6A와 12A와 18A 근처를 오가고, 시작 시각이 정비 충전 중에 오게 한다."""
    rnd = random.Random(seed * 15485863)
    hits, bad, n, run = Counter(), Counter(), 0, 0
    some = lambda k: rnd.random() * k < 1
    while n < total:
        run += 1
        p, x = dut.init(order), neutral()
        rate = rnd.choice([40, 200, 1500])
        x.update(HomeLimit=400, HomeLoad=rnd.choice([100, 200, 270, 285]), Clock=rnd.choice([720, 1375, 355]), SolarSpare=rnd.choice([0, 80, 200]))
        sched, solar, leaky = some(1.7), some(3), some(3)
        for s in 'AB':
            x['Car' + s] = rnd.choice([2, 2, 2, 1, 0])
            x['Cable' + s] = rnd.choice([60, 160, 320])
            x['SchedOn' + s] = int(sched and some(1.5))
            x['SchedBegin' + s], x['SchedEnd' + s] = 1380, 360
            x['SolarOn' + s] = int(solar and some(2))
        for tick in range(rnd.choice([1500, 3000, 5000])):
            n += 1
            x['ServiceKey'] = x['ServiceKey'] ^ int(some(rate * 8 if x['ServiceKey'] else rate))
            for s in 'AB':
                x['Meas' + s] = p['Offer' + s] + (rnd.choice([12, 30]) if some(400) else 0)
                for b, k in (('TestBtn', 2), ('StartBtn', 2), ('StopBtn', 5), ('PrioBtn', 12)):
                    x[b + s] = int(some(3 if b != 'StopBtn' else 12) if x[b + s] else some(rate * k))
                if some(rate * 12):
                    x['Car' + s] = rnd.choice([2, 2, 1, 3, 0])
                elif x['Car' + s] != 2 and some(rate * 3):
                    x['Car' + s] = 2
                x['Leak' + s] = int(some(5) if x['Leak' + s] else some(300 if leaky else rate * 60))
                if some(rate * 15):
                    x['Temp' + s] = rnd.choice([250, 749, 780, 801, 850, 901])
                if some(rate * 40):
                    x['SchedOn' + s] ^= int(sched)
            if rate == 40 and some(700):        # 두 시험을 같은 주기에 시작한다
                x['TestBtnA'] = x['TestBtnB'] = 1
            x['ResetBtn'] = int(some(3) if x['ResetBtn'] else some(rate * 4))
            x['CardId'] = 0 if x['CardId'] and some(3) else x['CardId'] or (rnd.choice([7, 8, 7, 8, p['OwnerA'], p['OwnerB'], 99]) if some(rate * 2) else 0)
            if some(rate * 6):
                x['HomeLoad'] = 400 - rnd.choice([59, 60, 61, 110, 119, 120, 121, 170, 179, 180, 239, 240, 300, 300, 400]) if not some(12) else -1
            elif x['HomeLoad'] == -1 and some(900):
                x['HomeLoad'] = 200
            if some(rate * 6):
                x['SolarSpare'] = rnd.choice([0, 59, 60, 119, 120, 200])
            if some(30):
                x['Clock'] = (x['Clock'] + 1) % 1440
            c, f = dut.step(x), []
            check(c, p, f, hits)
            if f and not bad:
                print('첫 어긋남 (정비)', run, tick, f, {k: (p.get(k), v) for k, v in c.items()})
            bad.update(f)
            for s, q in ('AB', 'BA'):
                hits['시험이 2분을 채움 ' + s] += p['TestLeft' + s] == 1 and c['TestLeft' + s] == 0 and c['TestOk' + s]
                hits['시험 때문에 옆 차가 쉼 ' + s] += c['TestGo' + s] and c['TestOn' + s] and p['ChargeOn' + q] and not c['ChargeOn' + q]
                hits['시험하는 옆에서 계속 충전 ' + s] += c['TestOn' + s] and c['ChargeOn' + q]
                hits['몫이 모자라 옆이 시험 중이면 시험하지 않음 ' + s] += c['TestGo' + s] and p['TestBusy' + q] and not c['TestOn' + s]
                hits['정비 충전 뒤 예약으로 시작 ' + s] += p['SchedSeen' + s] is False and c['AutoStart' + s] and x['Clock'] != 1380
                hits['정비 충전을 정지 버튼으로 멈춤 ' + s] += p['SvcOn' + s] and c['StopAct' + s]
            hits['두 시험을 함께 함'] += c['TestOnA'] and c['TestOnB']
            hits['두 시험 가운데 A만 남음'] += p['TestBusyA'] and p['TestBusyB'] and c['TestOnA'] and c['TestOkB'] is False and not x['StopBtnB']
            p = c
    return n, hits, bad


def count_prio(c, p, hits):
    for s, q in ('AB', 'BA'):
        hits['우선이 옮겨 감'] += p['Prio' + s] and c['Prio' + q]
        hits['우선에 밀려 쉼'] += c['YieldPrio' + s] and p['Relay' + s]
        hits['우선이 상한에 걸려 옆이 더 받음'] += c['Prio' + s] and c['Relay' + s] and c['Offer' + q] > c['Offer' + s]
        hits['리셋을 기다리게 되어 우선이 풀림'] += p['Prio' + s] and c['NeedReset' + s] and not p['NeedReset' + s] and not c['Prio' + s]
        hits['예약을 기다리다 우선으로 시작'] += c['PrioTake' + s] and p['SchedArmed' + s] and c['Relay' + s]
        hits['태양광이 모자란데 우선으로 이어 감'] += p['SunHold' + s] > 1 and c['PrioTake' + s] and c['Relay' + s]
    hits['붙기 직전에 우선'] += p['JoinWait'] in range(1, 10) and c['JoinWait'] == 10


def sunny_runs(dut, check, order):
    """보탤 10분을 다 쓰고 쉬었다가 이어 가는 것을 두 커넥터에서 반드시 거친다. (태양광 모드 A, B, 이어 가는 남는 전기)"""
    hits, bad = Counter(), Counter()
    for sa, sb, last in ((1, 1, 200), (1, 0, 80), (0, 1, 80)):
        p, x = dut.init(order), neutral()
        x.update(CarA=2, CarB=2, SolarOnA=sa, SolarOnB=sb, HomeLimit=400, HomeLoad=100)
        for tick in range(8300):
            x['CardId'] = {1: 7, 3: 8}.get(tick, 0)
            x['StartBtnA'], x['StartBtnB'] = int(tick == 1), int(tick == 3)
            x['SolarSpare'] = 200 if tick < 100 else 80 if sa and sb and tick < 6500 else 0 if tick < 6500 or tick >= 8000 else last
            c, f = dut.step(x), []
            check(c, p, f, hits)
            bad.update(f)
            p = c
    # 해를 하루 기다리기만 한 신청이 지워진다. 중간에 시작 버튼을 다시 누르면(again) 거기서부터 하루이다
    for again in (0, 60):
        p, x = dut.init(order), neutral()
        x.update(CarA=2, CarB=2, SolarOnA=1, SolarOnB=1, Clock=720)
        for tick in range(400):
            x['CardId'] = {1: 7, 3: 8}.get(tick, 0)
            x['StartBtnA'], x['StartBtnB'] = int(tick == 1 or tick == again > 0), int(tick == 3)
            x['Clock'] = (x['Clock'] + 10 * (tick > 5)) % 1440
            c, f = dut.step(x), []
            check(c, p, f, hits)
            bad.update(f)
            p = c
    assert hits['SunExpireA'] and hits['SunExpireB'], '하루 만료를 거치지 않았다'
    assert hits['SunRestA'] and hits['SunRestB'], '태양광이 모자라 쉬는 때를 거치지 않았다'
    return hits, bad


def situations():
    out = []
    for f in ('EVC-CON.yaml', 'EVC-CONB.yaml'):
        for block in re.split(r'^(?=EVC\S+:$)', read('situations', f), flags=re.M)[1:]:
            m = re.match(r'(EVC\S+):\n.*?^  given: \{(.*?)\}\n^  expect: \{(.*?)\}\n', block, re.M | re.S)
            # 설명(text)이 없는 것은 솔버가 고른 조각이라 직전 상태가 다 적혀 있지 않다. 그런 계약은 무작위 검사가 확인한다
            if not m or '\n  text: ' not in block:
                continue
            kv = [dict(re.split(r': ', a, maxsplit=1) for a in re.split(r',\s+', t)) for t in m.groups()[1:]]
            conv = lambda v: {'true': 1, 'false': 0}.get(v, v if v in CAR + LAMP + MSG + FAULT else None) if not re.match(r'-?\d+$', v) else int(v)
            out.append((m[1], *[{k.strip(): conv(v.strip()) for k, v in d.items()} for d in kv]))
    return out


def run_situations(dut):
    """적히지 않은 값은 상황에 어긋나지 않는 보통 값으로 채운다. (맞음, 어긋남)"""
    ok, bad = 0, []
    names = list(PRE)
    for sid, given, expect in situations():
        dut.lib.t_init()
        x, pre = neutral(), {}
        for k, v in given.items():
            m = re.match(r'pre\((\w+)\)$', k)
            (pre if m else x)[m[1] if m else k] = v if isinstance(v, int) else enc(v)
        fill = dict(BootAge=6001, BadCount=0, StartHeldA=0, StartHeldB=0, LastLoad=x['HomeLoad'] if 0 <= x['HomeLoad'] <= 1000 else 0)
        for s, card in (('A', 7), ('B', 8)):
            fill['Car' + s] = x['Car' + s]
            fill['SchedOn' + s] = x['SchedOn' + s]
            if pre.get('Relay' + s) or pre.get('Paused' + s):
                fill['Lock' + s] = 1
                fill['Session' + s] = 1
            if {**fill, **pre}.get('Lock' + s):
                fill['Guard' + s] = 1
            if any({**fill, **pre}.get(k + s) for k in ('Lock', 'Session')):
                fill['Owner' + s] = card
            if x['SchedOn' + s] == 0 and pre.get('SchedOn' + s) and pre.get('Owner' + s) and 'SchedBegin' + s in pre and not pre.get('SchedSkip' + s):
                b, e, t = pre['SchedBegin' + s], pre.get('SchedEnd' + s, x['SchedEnd' + s]), pre.get('Clock', x['Clock'])
                fill['SchedArmed' + s] = int(b != e and not (b <= t < e if b <= e else t >= b or t < e))
        if x['CarA'] == 0 and any(k in given or k in expect for k in ('RelayA', 'LampA')) and 'CarA' not in given:
            x['CarA'] = fill['CarA'] = 2
        for s in 'AB':
            # sched_out은 문서에서 정의식이라 여기서 따로 넣는다
            b, e, t = (pre.get(k, x[k.rstrip('AB') + s] if k != 'Clock' else x[k]) for k in ('SchedBegin' + s, 'SchedEnd' + s, 'Clock'))
            out = {**fill, **pre}['SchedOn' + s] and not (b <= t < e if b <= e else t >= b or t < e)
            dut.lib.t_set(names.index('SchedOutS' + s), int(bool(out)))
        for k, v in {**fill, **pre}.items():
            if k in PRE:
                dut.lib.t_set(names.index(k), ctypes.c_int32(v))
        c = dut.step(x)
        wrong = {k: (v, c[k]) for k, v in expect.items() if k in c and c[k] != v}
        if wrong:
            bad.append((sid, wrong))
        ok += not wrong
    return ok, bad


def main():
    total = int(sys.argv[1]) if len(sys.argv) > 1 else 200000
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    only = sys.argv[3] if len(sys.argv) > 3 else None
    size = lambda kind: total if only in (None, kind) else 0
    check, count, order, ids = compile_docs()
    with tempfile.TemporaryDirectory() as tmp:
        dut = Dut(build(tmp))
        n, hits, bad = random_runs(dut, check, order, size('random'), seed)
        sun_hits, sun_bad = sunny_runs(dut, check, order)
        m, more, prio_bad = prio_runs(dut, check, order, size('prio'), seed)
        n += m
        bad.update(prio_bad)
        k, out_hits, out_bad = outage_runs(dut, check, order, size('outage'), seed)
        n += k
        bad.update(out_bad)
        k, svc_hits, svc_bad = service_runs(dut, check, order, size('service'), seed)
        n += k
        bad.update(svc_bad)
        # 더하기 전에 0인 항목도 남긴다
        total_hits = Counter(hits)
        for k in ids + [k for k in order if k not in ('HomeRoom', 'Share', 'EndLeftA', 'EndLeftB')] + list(more) + list(out_hits) + list(svc_hits):
            total_hits[k] = hits[k] + more[k] + sun_hits[k] + out_hits[k] + svc_hits[k]
        print('태양광 시나리오: 어긋남 %s' % (dict(sun_bad) or '없음'))
        print('계약과 성질 %d개, %d주기, 어긋남 %s' % (count, n, dict(bad) or '없음'))
        print('한 번도 조건이 맞지 않은 것:', [k for k, v in total_hits.items() if v == 0] or '없음')
        ok, wrong = run_situations(dut)
        print('상황 예: 맞음 %d, 어긋남 %d' % (ok, len(wrong)))
        for w in wrong:
            print('  ', *w)
    return bool(bad or sun_bad or wrong)


sys.exit(main())
