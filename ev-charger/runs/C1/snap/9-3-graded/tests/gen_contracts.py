"""문서(spec/docs)의 정의식, 계약, 성질을 C로 옮긴다. 구현을 보고 적은 것이 아니라 문서에서 바로 만든다.
실행: python3 tests/gen_contracts.py 나올파일.h   (시험 전체는 python3 tests/run.py)"""
import ast, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IN = dict(Car='car_%s', StartBtn='start_btn_%s', StopBtn='stop_btn_%s', Cable='cable_%s_da', Meas='meas_%s_da',
          SchedOn='sched_on_%s', SchedStart='sched_start_%s_min', SchedEnd='sched_end_%s_min',
          Leak='leak_%s', Temp='temp_%s_dc',
          SolarOn='solar_on_%s', PrioBtn='prio_btn_%s',
          SavedLamp='saved_lamp_%s', SavedUser='saved_user_%s', SavedPrio='saved_prio_%s', SavedFault='saved_fault_%s', SavedNeedReset='saved_need_reset_%s')
IN_BOTH = dict(HomeLimit='home_limit_da', HomeLoad='home_load_da', Clock='clock_min', CardId='card_id', ResetBtn='reset_btn',
               SolarSpare='solar_spare_da', SavedOk='saved_ok', OutageMin='outage_min')
ST = dict(Relay='relay', Offer='offer_da', Lamp='lamp', Pending='pending', WaitTime='wait_ms',
          OverTime='over_ms', StartHeld='start_held', StopHeld='stop_held', HoldLive='hold_live',
          NeedPress='need_press', Paused='paused', BeenOn='been_on', LongRest='long_rest',
          RoomTime='room_ms', PauseAge='pause_age_ms', PrevPauseAge='prev_pause_age_ms',
          JoinLeft='join_left_ms', BeenFull='been_full', RefillLeft='refill_left_ms', LowerAge='lower_age_ms',
          Skip='skip', WasOpen='was_open', SchedHold='sched_hold',
          User='user', Owner='owner', Lock='lock', Stopped='stopped',
          Fault='fault', ClearTime='clear_ms', FaultCount='fault_count', NeedReset='need_reset', Missed='missed',
          Hot='hot', HotCap='hot_cap_da', HeatLow='heat_low',
          ShortTime='short_ms', SunTime='sun_ms', SunOnly='sun_only', AuthAge='auth_age_min',
          Prio='prio', PrioHeld='prio_held', Back='back', BackCard='back_card', BackClock='back_clock', Extra='extra_min')
ST_BOTH = dict(LastLoad='last_load_da', BadTime='bad_ms', CardHeld='card_held', CardOff='card_off_ms', CardWait='card_wait',
               CardAge='card_age_ms', CardMsg='card_msg', CardClock='card_clock', EvenTime='even_ms', ClockHeld='clock_held', ResetHeld='reset_held', BackAge='back_age_ms', GapLeft='gap_left_ms')
ENUM = dict(NoCar=0, NotReady=1, Request=2, Full=3, Dark=0, Plugged=1, Charging=2, Done=3, Waiting=4, NoMsg=0, Accepted=1, Refused=2,
            NoFault=0, Leaking=1, Overheated=2)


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
       ast.Add: '+', ast.Sub: '-', ast.Mult: '*', ast.FloorDiv: '/', ast.Mod: '%'}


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
            if f in ('dA', 'ms', 'dC', 'minute'): return a[0]
            if f == 'min': return f'min_i32({a[0]}, {a[1]})'
            if f == 'max': return f'({a[0]} > {a[1]} ? {a[0]} : {a[1]})'
            if f == 'implies': return f'(!{a[0]} || {a[1]})'
            if f == 'iff': return f'(!!{a[0]} == !!{a[1]})'
        raise ValueError(ast.dump(n))
    return go(ast.parse(expr, mode='eval'))


def main(path):
    defs = dict(rows(read('spec/docs/dictionary.md').split('## 정의식')[1].split('## 열거형')[0],
                     r'^\| `(\w+)` \| `(.+?)` \|'))
    spec = read('spec/docs/specs/EVC-CHG.md')
    # 다음 주기까지 기억하지 않는 내부 값은 계약(CHG-134~137)의 식으로 둔다
    for name, e in rows(spec, r'^\| C\d+ \| 항상 \| `iff\(((?:Want|GoOk|Ready|JoinHold)[AB]), (.+)\)` \|'): defs[name] = e
    # 요청 9의 버그 신고: 정전 뒤 5분을 기다리는 동안 카드와 시작. 문서보다 신고가 우선이라 바뀐 식만 덮어쓴다
    def swap(text, old, new):
        assert old in text, old
        return text.replace(old, new)
    for x in 'AB':
        in5 = 'pre(BackAge) + ms(100) < ms(300000)'
        defs[f'BackCan{x}'] = f'pre(BackCard{x}) != 0 and {in5}'
        defs[f'BackAgain{x}'] = f'StartBind{x} and BackCan{x} and (CardLive == 0 or CardLive == pre(BackCard{x}))'
        defs[f'BindMinutes{x}'] = f'CardMinutes if CardLive != 0 else (Clock + minute(1440) - pre(BackClock{x})) % 1440'
        defs[f'StartBind{x}'] = swap(defs[f'StartBind{x}'], 'CardLive != 0', f'(CardLive != 0 or BackCan{x})')
        defs[f'CardStop{x}'] += f' and not (PriorBack{x} and {in5} and StartPress{x})'
        defs[f'BackHold{x}'] = swap(defs[f'BackHold{x}'], f'PriorBack{x}', f'(PriorBack{x} or BackAgain{x})')
        spec = swap(spec, f'| `StartBind{x}` | `User{x} == CardLive`', f'| `StartBind{x}` | `User{x} == (CardLive if CardLive != 0 else pre(BackCard{x}))`')
        spec = swap(spec, f'(CardMinutes if StartBind{x}', f'(BindMinutes{x} if StartBind{x}')
        spec = swap(spec, f'iff(Back{x}, PriorBack{x} and', f'iff(Back{x}, (PriorBack{x} or BackAgain{x}) and')
        spec = swap(spec, f"(User{x} == PriorOwner{x} and SchedOn{x} and Window{x} and Car{x} != 'NoCar')",
                    f"(User{x} == PriorOwner{x} and SchedOn{x} and Window{x} and Car{x} != 'NoCar') or (User{x} == pre(BackCard{x}) and StartUse{x} and {in5})")
        spec = swap(spec, f'CardId == PriorUser{x} and CardId != pre(CardHeld), not Relay{x}',
                    f'CardId == PriorUser{x} and CardId != pre(CardHeld) and not (PriorBack{x} and {in5} and StartPress{x}), not Relay{x}')
        # 신고에서 끌어낸 계약: 5분 안에는 붙지 않고, 다시 건 차는 이어서 하기를 기다린다
        spec = spec.replace('## 증명된 성질', f'''### BUG-9{x}
| C1 | `BackAgain{x} and not Closed{x} and not StopOn{x}` | `Back{x} and not Relay{x}` |
| C2 | `CardStop{x} and PriorBack{x} and {in5} and PluggedNotFull{x}` | `BackCard{x} == CardId and BackClock{x} == Clock` |
| C3 | `BackCard{x} != 0` | `User{x} == 0 and Car{x} in {{'NotReady', 'Request'}} and BackAge < ms(300000)` |

## 증명된 성질''', 1)
    order = []
    def visit(d):
        if d in order: return
        for w in re.findall(r'\w+', defs[d]):
            if w in defs: visit(w)
        order.append(d)
    for d in defs: visit(d)

    checks, n = [], 0
    for part in re.split(r'^### ', spec.split('## 증명된 성질')[0], flags=re.M)[1:]:
        rid = part.split()[0]
        for cid, cond, then in rows(part, r'^\| (C\d+) \| (.+?) \| `(.+?)` \|'):
            cond = 'True' if cond == '항상' else cond.strip('`')
            checks.append((f'{rid} {cid}', f'(!{to_c(cond, defs)} || {to_c(then, defs)})'))
    for pid, e in rows(spec, r'^\| (CHG-P\d+) \| .+? \| `((?:[^`])+)` \| 증명됨'):
        checks.append((pid, to_c(e, defs)))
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
        # 같은 주기의 내부 값. 상황 대조에서만 쓴다
        local = [d for d in order if re.fullmatch('(Want|GoOk|Ready|JoinHold)[AB]', d)]
        f.write('struct internals { int32_t ' + ', '.join(local) + '; };\n'
                'static inline struct internals internals(state_t p, ctrl_in_t pi, ctrl_in_t i)\n{\n')
        f.writelines(f'    const int32_t {d} = {to_c(defs[d], defs)};\n' for d in order)
        f.writelines(f'    (void){d};\n' for d in order)
        f.write('    return (struct internals){ ' + ', '.join(local) + ' };\n}\n')


if __name__ == '__main__':
    main(sys.argv[1])
