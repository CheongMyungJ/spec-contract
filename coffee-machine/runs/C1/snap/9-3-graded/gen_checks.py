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
OPS = {ast.Eq: '==', ast.NotEq: '!=', ast.Lt: '<', ast.LtE: '<=', ast.Gt: '>', ast.GtE: '>='}
ARITH = {ast.Add: '+', ast.Sub: '-', ast.Mult: '*'}
defs = load('spec/dictionary/signals.yaml')['defs']
# 요청 9의 신고 1이 문서보다 우선한다: 세정액은 내보내던 중에도 100mL 밑이면 멈춘다
_old = "descale == pre(descale) and (pre(valve_hot_water)"
assert _old in defs['DescalePump']['expr']
defs['DescalePump']['expr'] = defs['DescalePump']['expr'].replace(_old, "descale == 'Flush' and " + _old)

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
        return str(next(e for e in (PHASES, POURS, RINSES, MILKS, LINES, DESCALES) if n.value in e).index(n.value))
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
    for r in y['requirements']:
        for i, k in enumerate(r.get('contracts') or [], 1):
            cid = f'{r["id"]}/C{i}'
            print(f'    CONTRACT("{cid}", {expr(k["when"])}, {expr(k["then"])}) \\')
    for q in y.get('properties') or []:
        print(f'    CONTRACT("{q["id"]}", 1, {expr(q["expr"])}) \\')
print('    /* 끝 */')
