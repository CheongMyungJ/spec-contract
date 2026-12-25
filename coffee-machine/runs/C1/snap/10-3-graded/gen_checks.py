#!/usr/bin/env python3
"""spec/의 정의식, 계약, 성질을 C 검사 코드(spec_checks.inc)로 옮긴다. test_controller.c가 쓴다.
사용: python3 gen_checks.py > spec_checks.inc   (PyYAML 필요)"""
import ast, glob, os, yaml

ROOT = os.path.dirname(os.path.abspath(__file__))
def load(p):
    with open(os.path.join(ROOT, p), encoding='utf-8') as f:
        return yaml.safe_load(f)

PHASES = ['Idle', 'WaitHome', 'Grind', 'Press', 'Brew', 'Rest', 'Return']
POURS = ['NoPour', 'Wait', 'Pour']
RINSES = ['NoRinse', 'Due', 'StartCool', 'StartWait', 'StartRinse', 'OffCool', 'OffWait', 'OffRinse']
MILKS = ['NoMilk', 'MilkWait', 'MilkHeat', 'Froth', 'MilkGap', 'Wash']
LINES = ['Clean', 'InUse', 'Dirty']
DESCALES = ['NoDescale', 'Dose', 'Soak', 'NewWater', 'Flush']
QUEUES = ['Empty', 'Espresso', 'Americano', 'Latte']
OPS = {ast.Eq: '==', ast.NotEq: '!=', ast.Lt: '<', ast.LtE: '<=', ast.Gt: '>', ast.GtE: '>='}
ARITH = {ast.Add: '+', ast.Sub: '-', ast.Mult: '*'}
defs = load('spec/dictionary/signals.yaml')['defs']

# 요청 10의 신고 1이 문서보다 우선한다: 물 때문에 막혔던 예약은 물을 채우면 5초를 다시 세지 않고
# 시작한다. 물받이나 찌꺼기통 때문에 막혔던 것은 그것이 풀린 때(bin_ok_ms)부터 5초를 센다
def patch(d, key, old, new):
    assert d[key].count(old) == 1, d[key]
    d[key] = d[key].replace(old, new)
WAITED = 'pre(queue_wait_ms) == ms(0)'
patch(defs['QueueGo'], 'expr', WAITED, f'({WAITED} or bin_ok_ms >= ms(5000))')
def patch_queue(y):
    q5 = next(r for r in y['requirements'] if r['id'] == 'QUE-005')['contracts']
    base = q5[0]['when']
    tail = f' and ({WAITED} or QueueStuck)'
    patch(q5[1], 'when', tail, '')
    assert base.endswith(tail)
    q5.append({'when': base[:-len(tail)] + ' and pre(queue_wait_ms) > ms(0) and not QueueStuck',
               'then': 'queue_ms == max(min(pre(queue_ms) + ms(100), bin_ok_ms), 0)'})
    q5.append({'when': 'True', 'then': 'bin_ok_ms == ((0 - 100) if (TrayBad or GroundsBad) '
                                       'else min(pre(bin_ok_ms) + ms(100), ms(5000)))'})
    p2 = next(q for q in y['properties'] if q['id'] == 'QUE-P2')
    patch(p2, 'expr', WAITED, f'({WAITED} or bin_ok_ms >= ms(5000))')
    patch(p2, 'expr', 'queue_wait_ms == ms(0), queue_ms == ms(0))',
          'queue_wait_ms == ms(0), queue_ms <= max(bin_ok_ms, 0))')

def c(n, w='n'):
    if isinstance(n, ast.BoolOp):
        return '(' + (' && ' if isinstance(n.op, ast.And) else ' || ').join(c(v, w) for v in n.values) + ')'
    if isinstance(n, ast.UnaryOp) and isinstance(n.op, ast.Not):
        return f'(!{c(n.operand, w)})'
    if isinstance(n, ast.BinOp) and isinstance(n.op, (ast.Add, ast.Sub, ast.Mult)):
        return f'({c(n.left, w)} {ARITH[type(n.op)]} {c(n.right, w)})'
    if isinstance(n, ast.Compare) and len(n.ops) == 1:
        a, b = c(n.left, w), n.comparators[0]
        if isinstance(n.ops[0], ast.In):
            return '(' + ' || '.join(f'{a} == {c(e, w)}' for e in b.elts) + ')'
        return f'({a} {OPS[type(n.ops[0])]} {c(b, w)})'
    if isinstance(n, ast.IfExp):
        return f'({c(n.test, w)} ? {c(n.body, w)} : {c(n.orelse, w)})'
    if isinstance(n, ast.Constant):
        if not isinstance(n.value, str): return str(int(n.value))
        return str(next(e for e in (PHASES, POURS, RINSES, MILKS, LINES, DESCALES, QUEUES) if n.value in e).index(n.value))
    if isinstance(n, ast.Name):
        return f'D_{n.id}' if n.id in defs else f'{w}.{n.id}'
    if isinstance(n, ast.Call):
        f, a = n.func.id, n.args
        if f == 'pre': return c(a[0], 'p')
        if f == 'ms': return c(a[0], w)
        if f in ('min', 'max'): return f'i{f}({c(a[0], w)}, {c(a[1], w)})'
        if f == 'iff': return f'(!{c(a[0], w)} == !{c(a[1], w)})'
        if f == 'implies': return f'(!{c(a[0], w)} || {c(a[1], w)})'
        if f == 'changed': return f'({c(a[0], "n")} != {c(a[0], "p")})'
    raise SystemExit('옮길 수 없는 식: ' + ast.dump(n))

def expr(s):
    return c(ast.parse(s, mode='eval').body)

print('/* gen_checks.py가 만든 파일입니다. 직접 고치지 마세요. */')
for k, d in defs.items():
    print(f'#define D_{k} {expr(d["expr"])}')
print('#define SPEC_CHECKS \\')
for p in sorted(glob.glob(os.path.join(ROOT, 'spec/specs/*.yaml'))):
    y = load(p)
    if p.endswith('queue.yaml'):
        patch_queue(y)
    for r in y['requirements']:
        for i, k in enumerate(r.get('contracts') or [], 1):
            cid = f'{r["id"]}/C{i}'
            print(f'    CONTRACT("{cid}", {expr(k["when"])}, {expr(k["then"])}) \\')
    for q in y.get('properties') or []:
        print(f'    CONTRACT("{q["id"]}", 1, {expr(q["expr"])}) \\')
print('    /* 끝 */')
