"""spec/의 정의식, 계약, 성질을 C 식으로 옮긴다. 사용: python3 -I gen_contracts.py spec폴더 > contracts.inc"""
import ast, sys, yaml

root = sys.argv[1]
sig = yaml.safe_load(open(f'{root}/dictionary/signals.yaml'))
ENUM = {n: i for t in ('CarState', 'LampState') for i, n in enumerate(sig['types'][t]['values'])}
ENUM.update(Idle='S_IDLE', Waiting='S_WAITING', Charging='S_CHARGING', Done='S_DONE',
            Queued='S_QUEUED', Joining='S_JOINING', Paused='S_PAUSED')
# 요청 4 뒤의 신고 1: 예약 시각을 기다리던 차의 예약을 끄면 시작 신호이다. 문서보다 신고가 우선이다
RELEASED = {k: f"(pre(lamp_{k}) == 'LampWaiting' and pre(session_{k}) == 'Idle' and not sched_on_{k} and not stop_btn_{k})"
            for k in 'ab'}
for k in 'ab':
    d = sig['defs'][f'start_sig_{k}']
    d['expr'] = f'({d["expr"]}) or {RELEASED[k]}'
EXCEPT = {'CHG-P2': 'a', 'CHG-P5': 'a', 'CHG-P102': 'b', 'CHG-P105': 'b'}  # 버튼 없이는 통하지 않는다는 성질
OPS = {ast.Eq: '==', ast.NotEq: '!=', ast.Lt: '<', ast.LtE: '<=', ast.Gt: '>', ast.GtE: '>=',
       ast.Add: '+', ast.Sub: '-', ast.Mult: '*'}


def c(n, src='cur'):
    if isinstance(n, ast.Name):
        if n.id in sig['defs']:
            assert src == 'cur', n.id
            return f'D_{n.id}()'
        assert n.id in sig['signals'], n.id
        return f'{src}.{n.id}'
    if isinstance(n, ast.Constant):
        return str(ENUM[n.value]) if isinstance(n.value, str) else str(int(n.value))
    if isinstance(n, ast.BoolOp):
        return '(' + (' && ' if isinstance(n.op, ast.And) else ' || ').join(c(v, src) for v in n.values) + ')'
    if isinstance(n, ast.UnaryOp):
        return ('(!' if isinstance(n.op, ast.Not) else '(-') + c(n.operand, src) + ')'
    if isinstance(n, ast.BinOp):
        if isinstance(n.op, ast.FloorDiv):
            return f'FDIV({c(n.left, src)}, {c(n.right, src)})'
        return f'({c(n.left, src)} {OPS[type(n.op)]} {c(n.right, src)})'
    if isinstance(n, ast.IfExp):
        return f'({c(n.test, src)} ? {c(n.body, src)} : {c(n.orelse, src)})'
    if isinstance(n, ast.Compare):
        assert len(n.ops) == 1
        l = c(n.left, src)
        if isinstance(n.ops[0], ast.In):
            return '(' + ' || '.join(f'{l} == {c(e, src)}' for e in n.comparators[0].elts) + ')'
        return f'({l} {OPS[type(n.ops[0])]} {c(n.comparators[0], src)})'
    if isinstance(n, ast.Call):
        f, a = n.func.id, n.args
        if f == 'pre':
            return c(a[0], 'old')
        if f in ('dA', 'cycle', 'minute'):
            return c(a[0], src)
        if f == 'implies':
            return f'(!{c(a[0], src)} || {c(a[1], src)})'
        if f == 'iff':
            return f'(!{c(a[0], src)} == !{c(a[1], src)})'
        r = c(a[0], src)
        for x in a[1:]:
            r = f'{f.upper()}({r}, {c(x, src)})'
        return r
    raise SystemExit(ast.dump(n))


def conv(e):
    return c(ast.parse(' '.join(e.split()), mode='eval').body)


print('typedef struct {')
for s in sig['signals']:
    print(f'    int64_t {s};')
print('} sig_t;\nstatic sig_t cur, old;')
for d in sig['defs']:
    print(f'static int64_t D_{d}(void);')
for d, v in sig['defs'].items():
    print(f'static int64_t D_{d}(void) {{ return {conv(v["expr"])}; }}')
rows = []
for f in ('charge', 'charge_b', 'shared'):
    doc = yaml.safe_load(open(f'{root}/specs/{f}.yaml'))
    for r in doc['requirements']:
        for i, k in enumerate(r.get('contracts', [])):
            rows.append((f'{r["id"]}-C{i + 1}', k.get('when', '1 == 1'), k['then']))
    for p in doc['properties']:
        k = EXCEPT.get(p['id'])
        rows.append((p['id'], f'not {RELEASED[k]}' if k else '1 == 1', p['expr']))
print('static const char *const RULE[] = {' + ', '.join(f'"{r[0]}"' for r in rows) + '};')
print(f'enum {{ N_RULE = {len(rows)} }};\nstatic long hit[N_RULE];')
print('/* 어긴 규칙의 번호, 없으면 -1 */\nstatic int check_rules(void)\n{')
for i, (_, w, t) in enumerate(rows):
    print(f'    if ({conv(w)}) {{ hit[{i}]++; if (!{conv(t)}) return {i}; }}')
print('    return -1;\n}')
