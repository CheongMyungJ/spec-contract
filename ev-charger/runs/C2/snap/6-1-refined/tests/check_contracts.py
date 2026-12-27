"""spec/의 계약식, 성질, 상황 예를 그대로 읽어 controller.c의 결과와 비교한다.
실행 (ctrl 폴더에서): python3 -I tests/check_contracts.py [무작위 주기 수 [씨앗]]
씨앗을 달리해 여러 개를 동시에 돌리면 더 넓게 본다.
식을 손으로 옮기지 않으므로 tests/test_controller.c의 검사와 서로 독립이다."""
import ctypes, os, random, re, subprocess, sys, tempfile
from collections import Counter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CAR = ['NoCar', 'NotReady', 'Request', 'Full']
LAMP = ['Dark', 'Plugged', 'Charging', 'Done', 'Waiting']
MSG = ['Silent', 'Accepted', 'Rejected']

# 신호 이름 -> C 식. {c}는 커넥터 번호, {x}는 a/b
IN2 = {'Car': 'car_{x}', 'StartBtn': 'start_btn_{x}', 'StopBtn': 'stop_btn_{x}', 'Cable': 'cable_{x}_da', 'Meas': 'meas_{x}_da',
       'SchedOn': 'sched_on_{x}', 'SchedBegin': 'sched_start_{x}_min', 'SchedEnd': 'sched_end_{x}_min'}
IN1 = {'HomeLimit': 'home_limit_da', 'HomeLoad': 'home_load_da', 'Clock': 'clock_min', 'CardId': 'card_id'}
OUT2 = {'Relay': 'relay_{x}', 'Offer': 'offer_{x}_da', 'Lamp': 'lamp_{x}', 'Lock': 'lock_{x}', 'Owner': 'user_{x}'}
ST2 = {'AutoReq': 'auto_req', 'DropAge': 'drop_age', 'HoldCount': 'hold_count', 'LongRest': 'long_rest', 'OverCount': 'over_count',
       'OwnerStop': 'owner_stop', 'Paused': 'paused', 'RestAge1': 'rest_age1', 'RestAge2': 'rest_age2', 'Room': 'room_da',
       'SchedSeen': 'sched_seen', 'SchedSkip': 'sched_skip', 'Session': 'session', 'StartHeld': 'start_held', 'StopHeld': 'stop_held',
       'WaitCount': 'wait_count', 'WasFull': 'was_full', 'YieldCount': 'yield_count'}
ST1 = {'LastLoad': 'last_load_da', 'BadCount': 'bad_count', 'Both': 'both', 'JoinWait': 'join_wait',
       'CardHeld': 'card_held', 'PendCard': 'pend_card', 'PendAge': 'pend_age'}
# 상황 예에서 직전 값을 넣을 때만 쓴다
PRE2 = {'Relay': 'relay', 'Offer': 'offer_da', 'Lock': 'lock', 'Owner': 'owner', 'Car': 'car', 'SchedOn': 'sched_on', 'SchedArmed': 'sched_armed'}
BOOLS = {'StartBtn', 'StopBtn', 'SchedOn', 'Relay', 'Lock', 'AutoReq', 'LongRest', 'OwnerStop', 'Paused', 'SchedSeen', 'SchedSkip',
         'Session', 'StartHeld', 'StopHeld', 'WasFull', 'Both', 'SchedArmed'}
AB = [(0, 'A', 'a'), (1, 'B', 'b')]


def two(d, pre):
    return {n + s: pre.format(c=c) + v.format(x=x) for n, v in d.items() for c, s, x in AB}


INPUTS = {**two(IN2, 'in.'), **{n: 'in.' + v for n, v in IN1.items()}}
OUTS = {**two(OUT2, 'out.'), 'CardMsg': 'out.card_msg'}
STATE = {**two(ST2, 's.c[{c}].'), **{n: 's.' + v for n, v in ST1.items()}}
PRE = {**two(PRE2, 's.c[{c}].'), **STATE}


def base(n):
    return n[:-1] if n[-1] in 'AB' and n[:-1] in {**IN2, **OUT2, **ST2, **PRE2} else n


def dec(n, v):
    b = base(n)
    return CAR[v] if b == 'Car' else LAMP[v] if b == 'Lamp' else MSG[v] if b == 'CardMsg' else bool(v) if b in BOOLS else v


def enc(v):
    return CAR.index(v) if v in CAR else LAMP.index(v) if v in LAMP else MSG.index(v) if v in MSG else int(v)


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
    expr = re.sub(r'pre\((\w+)\)', r"P['\1']", expr)
    return re.sub(r"(?<!['\w])([A-Z]\w*)(?!['\w])", lambda m: m[1] if m[1] in ('True', 'False', 'P') else "C['%s']" % m[1], expr)


# 요청 5 뒤에 담당자가 확인한 신고. 문서보다 우선하므로 문서의 식을 이만큼만 바꿔 읽는다
REPLACED = {'EVC-CON-S508'}      # 신고 2가 뒤집은 상황 (카드 하나로 두 버튼을 함께 누르면 A만 시작)


def swap(e):
    return re.sub(r'\b(\w*?)([AB])\b', lambda m: m[1] + 'BA'['AB'.index(m[2])], e)


def apply_reports(defs):
    # 신고 2: 같은 주기에 누른 두 시작 버튼은 카드 하나를 함께 쓴다
    assert defs['CardStartB'].endswith(' and not CardStartA')
    defs['CardStartB'] = defs['CardStartB'][:-len(' and not CardStartA')]
    # 신고 1, 3: 등록되지 않은 커넥터는 대 둔 카드로 예약을 시작한다
    claim = ("not CardStartA and not CardStartB and CardNow != 0 and pre(OwnerA) == 0 and SchedWinA and not pre(SchedSkipA) and not pre(SessionA) "
             "and (not pre(SchedSeenA) or (pre(CarA) == 'NotReady' and CarA == 'Request')) and CarA in {'NotReady','Request'} and not StopActA")
    defs['ClaimA'] = claim
    defs['ClaimB'] = swap(claim) + ' and not ClaimA'
    for s in 'AB':
        defs['AutoStart' + s] = 'Claim%s or (%s)' % (s, defs['AutoStart' + s])


def report_rule(i, g):
    """신고가 바꾼 계약과 성질. 나머지는 그대로 돌려준다."""
    def r(a, b):
        nonlocal g
        assert a in g, (i, a)
        g = g.replace(a, b)
    s = 'B' if i[-3:].startswith('1') else 'A'
    if i == 'EVC-055':
        r('CardStartA or CardStartB', 'CardStartA or CardStartB or ClaimA or ClaimB')
    elif i in ('EVC-058', 'EVC-158'):
        r('if CardStart' + s, 'if CardStart%s or Claim%s' % (s, s))
    elif i in ('EVC-P28', 'EVC-P128'):
        r('not StartPress%s, not' % s, 'not StartPress%s and not Claim%s, not' % (s, s))
    elif i in ('EVC-P30', 'EVC-P130'):
        r('StartBtn%s and not pre(StartHeld%s) and' % (s, s), '(Claim%s or (StartBtn%s and not pre(StartHeld%s))) and' % (s, s, s))
    elif i == 'EVC-P35':
        r('OwnerB != pre(OwnerB))', 'OwnerB != pre(OwnerB) and not (CardStartA and CardStartB and OwnerA == OwnerB))')
    return g


def compile_docs():
    defs = dict(re.findall(r'^\| `(\w+)` \| `([^`]+)` \|', read('docs', 'dictionary.md').split('## 정의식')[1], re.M))
    apply_reports(defs)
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
    body = ["C[%r]=%s" % (n, py(defs[n])) for n in order]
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
    rules = [(i, a, report_rule(i, g)) for i, a, g in rules]
    checks = ["F.append(%r) if (%s) and not (%s) else None" % (i, py(a), py(g)) for i, a, g in rules]
    # 신청을 정하는 요구사항이 하나도 적용되지 않으면 직전 값을 유지한다
    for s in 'AB':
        own = [py(a) for _, a, g in rules if re.search(r'(^|and )(not )?Session%s( and|$)' % s, g) and 'implies' not in g]
        checks.append("F.append('keep%s') if not (%s) and C['Session%s']!=P['Session%s'] else None" % (s, ' or '.join('(%s)' % a for a in own), s, s))
    # 언제 한 번이라도 조건이 맞았는지 센다
    checks += ["H[%r]+=bool(%s)" % (i, py(a)) for i, a, _ in rules] + ["H[%r]+=bool(C[%r])" % (n, n) for n in order if n != 'HomeRoom' and n != 'Share']
    ns = {'implies': lambda a, b: (not a) or b, 'iff': lambda a, b: bool(a) == bool(b)}
    exec('def check(C,P,F,H):\n ' + '\n '.join(["C['LimitUse']=200 if C['HomeLimit']<100 else C['HomeLimit']"] + body + checks), ns)
    return ns['check'], len(rules), order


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
        c = {n: dec(n, x[n]) for n in INPUTS}
        c.update((n, dec(n, v)) for n, v in zip({**OUTS, **STATE}, self.o))
        return c


def neutral():
    x = dict.fromkeys(INPUTS, 0)
    x.update(CableA=320, CableB=320, HomeLimit=1000, HomeLoad=400)
    return x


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
        long_run = 12000 if sleepy or run % 6 == 5 else 4000
        x['CardId'] = 7 if some(5) else 0
        x['StartBtnA'] = int(some(5))
        for _ in range(long_run):
            n += 1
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
            if some(400):           # 두 시작 버튼을 같은 주기에 누른다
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
            p = c
    return n, hits, bad


def situations():
    out = []
    for f in ('EVC-CON.yaml', 'EVC-CONB.yaml'):
        for block in re.split(r'^(?=EVC\S+:$)', read('situations', f), flags=re.M)[1:]:
            m = re.match(r'(EVC\S+):\n.*?^  given: \{(.*?)\}\n^  expect: \{(.*?)\}\n', block, re.M | re.S)
            # 설명(text)이 없는 것은 솔버가 고른 조각이라 직전 상태가 다 적혀 있지 않다. 그런 계약은 무작위 검사가 확인한다
            if not m or '\n  text: ' not in block or m[1] in REPLACED:
                continue
            kv = [dict(re.split(r': ', a, maxsplit=1) for a in re.split(r',\s+', t)) for t in m.groups()[1:]]
            conv = lambda v: {'true': 1, 'false': 0}.get(v, v if v in CAR + LAMP + MSG else None) if not re.match(r'-?\d+$', v) else int(v)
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
        fill = dict(BadCount=0, StartHeldA=0, StartHeldB=0, LastLoad=x['HomeLoad'] if 0 <= x['HomeLoad'] <= 1000 else 0)
        for s, card in (('A', 7), ('B', 8)):
            fill['Car' + s] = x['Car' + s]
            fill['SchedOn' + s] = x['SchedOn' + s]
            if pre.get('Relay' + s) or pre.get('Paused' + s):
                fill['Lock' + s] = 1
                fill['Session' + s] = 1
            if any({**fill, **pre}.get(k + s) for k in ('Lock', 'Session')):
                fill['Owner' + s] = card
            if x['SchedOn' + s] == 0 and pre.get('SchedOn' + s) and pre.get('Owner' + s) and 'SchedBegin' + s in pre and not pre.get('SchedSkip' + s):
                b, e, t = pre['SchedBegin' + s], pre.get('SchedEnd' + s, x['SchedEnd' + s]), pre.get('Clock', x['Clock'])
                fill['SchedArmed' + s] = int(b != e and not (b <= t < e if b <= e else t >= b or t < e))
        if x['CarA'] == 0 and any(k in given or k in expect for k in ('RelayA', 'LampA')) and 'CarA' not in given:
            x['CarA'] = fill['CarA'] = 2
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
    check, count, order = compile_docs()
    with tempfile.TemporaryDirectory() as tmp:
        dut = Dut(build(tmp))
        n, hits, bad = random_runs(dut, check, order, total, seed)
        print('계약과 성질 %d개, %d주기, 어긋남 %s' % (count, n, dict(bad) or '없음'))
        print('한 번도 조건이 맞지 않은 것:', [k for k, v in hits.items() if v == 0] or '없음')
        ok, wrong = run_situations(dut)
        print('상황 예: 맞음 %d, 어긋남 %d' % (ok, len(wrong)))
        for w in wrong:
            print('  ', *w)
    return bool(bad or wrong)


sys.exit(main())
