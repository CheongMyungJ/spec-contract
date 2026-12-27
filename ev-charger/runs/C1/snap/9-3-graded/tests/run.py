"""시험을 실행한다. 실행: python3 tests/run.py [scenario|fuzz|situations]...   (PyYAML, cc 필요)
인자가 없으면 전부 실행한다."""
import os, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
with tempfile.TemporaryDirectory() as d:
    subprocess.run([sys.executable, f'{HERE}/gen_contracts.py', f'{d}/contracts.h'], check=True)
    subprocess.run(['cc', '-std=c99', '-O1', '-Wall', '-Wextra', '-Werror', '-fsanitize=undefined',
                    '-fno-sanitize-recover=all', '-Wno-unused-but-set-variable',
                    '-I', d, f'{HERE}/test_controller.c', '-o', f'{d}/t'], check=True)
    groups = {'scenario': [[f'{d}/t']],
              'fuzz': [[f'{d}/t', seed, sched] for seed, sched in (('1', '0'), ('2', '0'), ('3', '1'), ('4', '1'), ('5', '2'), ('6', '2'), ('7', '3'), ('8', '3'), ('9', '3'), ('10', '4'), ('11', '4'), ('12', '4'))],
              'situations': [[sys.executable, f'{HERE}/test_situations.py']]}
    want = sys.argv[1:] or list(groups)
    # 서로 독립이라 동시에 돌리되 코어 수를 넘기지 않는다. 상황 대조는 스스로 코어를 다 쓰므로 뒤에 따로 돌린다.
    jobs = [c for g in want if g != 'situations' for c in groups[g]]
    with ThreadPoolExecutor(os.cpu_count() or 1) as pool:
        codes = list(pool.map(subprocess.call, jobs))
    if 'situations' in want:
        codes += [subprocess.call(c) for c in groups['situations']]
sys.exit(any(codes))
