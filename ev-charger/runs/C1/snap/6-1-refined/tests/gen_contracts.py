"""문서(spec/docs)의 정의식, 계약, 성질을 C로 옮긴다. 구현을 보고 적은 것이 아니라 문서에서 바로 만든다.
실행: python3 tests/gen_contracts.py 나올파일.h   (시험 전체는 python3 tests/run.py)"""
import ast, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IN = dict(Car='car_%s', StartBtn='start_btn_%s', StopBtn='stop_btn_%s', Cable='cable_%s_da', Meas='meas_%s_da',
          SchedOn='sched_on_%s', SchedStart='sched_start_%s_min', SchedEnd='sched_end_%s_min')
IN_BOTH = dict(HomeLimit='home_limit_da', HomeLoad='home_load_da', Clock='clock_min', CardId='card_id')
ST = dict(Relay='relay', Offer='offer_da', Lamp='lamp', Pending='pending', WaitTime='wait_ms',
          OverTime='over_ms', StartHeld='start_held', StopHeld='stop_held', HoldLive='hold_live',
          NeedPress='need_press', Paused='paused', BeenOn='been_on', LongRest='long_rest',
          RoomTime='room_ms', PauseAge='pause_age_ms', PrevPauseAge='prev_pause_age_ms',
          JoinLeft='join_left_ms', BeenFull='been_full', RefillLeft='refill_left_ms', LowerAge='lower_age_ms',
          Skip='skip', WasOpen='was_open', SchedHold='sched_hold',
          User='user', Owner='owner', Lock='lock', Stopped='stopped')
ST_BOTH = dict(LastLoad='last_load_da', BadTime='bad_ms', CardHeld='card_held', CardOff='card_off_ms', CardWait='card_wait',
               CardAge='card_age_ms', CardMsg='card_msg', ClockHeld='clock_held')
# 문서보다 나중에 받은 버그 신고로 달라진 식: 카드를 대고 두 시작을 같은 주기에 새로 누르면 그 카드가 두 커넥터의 것이 된다.
BOTH_PRESS = 'StartPressA and StartPressB'


def revise_defs(defs):
    old = defs['StartBindB']
    defs['StartBindB'] = old.replace('not StartBindA', f'(not StartBindA or ({BOTH_PRESS}))')
    assert defs['StartBindB'] != old


def revise(pid, e):
    if pid != 'CHG-P41': return e
    for x in 'AB':
        old, e = e, e.replace(f'pre(User{x}) != User{x},', f'pre(User{x}) != User{x} and not (StartBindA and StartBindB),')
        assert e != old
    return e


ENUM = dict(NoCar=0, NotReady=1, Request=2, Full=3, Dark=0, Plugged=1, Charging=2, Done=3, Waiting=4, NoMsg=0, Accepted=1, Refused=2)


def field(name):
    """신호 이름 -> (입력인지, C 필드). 신호가 아니면 None."""
    if name in IN_BOTH: return True, IN_BOTH[name]
    if name in ST_BOTH: return False, ST_BOTH[name]
    base, side = name[:-1], name[-1]
    if side in 'AB' and base in IN: return True, IN[base] % side.lower()
    if side in 'AB' and base in ST: return False, f'c[{"AB".index(side)}].{ST[base]}'
    return None


def read(rel): return open(os.path.join(ROOT, rel), encoding='utf-8').read()


def rows(text, pat): return re.findall(pat, text, re.M)


OPS = {ast.Eq: '==', ast.NotEq: '!=', ast.Lt: '<', ast.LtE: '<=', ast.Gt: '>', ast.GtE: '>=',
       ast.Add: '+', ast.Sub: '-', ast.FloorDiv: '/'}


def to_c(expr, defs):
    def sig(name, old):
        f = field(name)
        if f: return f'({("pi" if old else "i") if f[0] else ("p" if old else "s")}.{f[1]})'
        assert name in defs and not old, name
        return name
    def go(n, old=False):
        if isinstance(n, ast.Expression): return go(n.body)
        if isinstance(n, ast.Name): return sig(n.id, old)
        if isinstance(n, ast.Constant): return str(ENUM[n.value] if isinstance(n.value, str) else int(n.value))
        if isinstance(n, ast.BoolOp):
            return '(' + (' && ' if isinstance(n.op, ast.And) else ' || ').join(go(v) for v in n.values) + ')'
        if isinstance(n, ast.UnaryOp) and isinstance(n.op, ast.Not): return f'(!{go(n.operand)})'
        if isinstance(n, ast.BinOp):   # 나눗셈은 Room뿐. 음수도 내림이 되게 한다
            a, b = go(n.left), go(n.right)
            return f'floordiv({a}, {b})' if isinstance(n.op, ast.FloorDiv) else f'({a} {OPS[type(n.op)]} {b})'
        if isinstance(n, ast.IfExp): return f'({go(n.test)} ? {go(n.body)} : {go(n.orelse)})'
        if isinstance(n, ast.Compare):
            out, a = [], go(n.left)
            for op, r in zip(n.ops, n.comparators):
                if isinstance(op, ast.In): out += ['(' + ' || '.join(f'{a} == {go(e)}' for e in r.elts) + ')']
                else: b = go(r); out.append(f'({a} {OPS[type(op)]} {b})'); a = b
            return '(' + ' && '.join(out) + ')'
        if isinstance(n, ast.Call):
            f = n.func.id
            if f == 'pre': return sig(n.args[0].id, True)
            if f == 'rise': return f'({go(n.args[0])} && !{sig(n.args[0].id, True)})'
            a = [go(x) for x in n.args]
            if f in ('dA', 'ms'): return a[0]
            if f == 'min': return f'min_i32({a[0]}, {a[1]})'
            if f == 'max': return f'({a[0]} > {a[1]} ? {a[0]} : {a[1]})'
            if f == 'implies': return f'(!{a[0]} || {a[1]})'
            if f == 'iff': return f'(!!{a[0]} == !!{a[1]})'
        raise ValueError(ast.dump(n))
    return go(ast.parse(expr, mode='eval'))


def main(path):
    defs = dict(rows(read('spec/docs/dictionary.md').split('## 정의식')[1].split('## 열거형')[0],
                     r'^\| `(\w+)` \| `(.+?)` \|'))
    revise_defs(defs)
    order = []
    def visit(d):
        if d in order: return
        for w in re.findall(r'\w+', defs[d]):
            if w in defs: visit(w)
        order.append(d)
    for d in defs: visit(d)

    spec = read('spec/docs/specs/EVC-CHG.md')
    checks, n = [], 0
    for part in re.split(r'^### ', spec.split('## 증명된 성질')[0], flags=re.M)[1:]:
        rid = part.split()[0]
        for cid, cond, then in rows(part, r'^\| (C\d+) \| (.+?) \| `(.+?)` \|'):
            cond = 'True' if cond == '항상' else cond.strip('`')
            checks.append((f'{rid} {cid}', f'(!{to_c(cond, defs)} || {to_c(then, defs)})'))
    for pid, e in rows(spec, r'^\| (CHG-P\d+) \| .+? \| `((?:[^`])+)` \| 증명됨'):
        checks.append((pid, to_c(revise(pid, e), defs)))
    assert len(rows(spec, r'^\| (?:C\d+|CHG-P\d+) \|')) == len(checks), '못 읽은 계약이 있음'

    with open(path, 'w', encoding='utf-8') as f:
        f.write('/* tests/gen_contracts.py가 문서에서 만든 파일 */\n'
                'static int32_t floordiv(int32_t a, int32_t b) { return a / b - (a % b < 0); }\n'
                f'#define CONTRACT_COUNT {len(checks)}\n'
                'static void contracts(state_t p, ctrl_in_t pi, ctrl_in_t i)\n{\n')
        f.writelines(f'    const int32_t {d} = {to_c(defs[d], defs)};\n' for d in order)
        f.writelines(f'    (void){d};\n' for d in order)
        f.writelines(f'    CONTRACT("{k}", {e});\n' for k, e in checks)
        f.write('}\n')


if __name__ == '__main__':
    main(sys.argv[1])
