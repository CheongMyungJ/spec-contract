"""시험 전체를 실행한다. 실행: python3 tests/run.py   (PyYAML, cc 필요)"""
import os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
with tempfile.TemporaryDirectory() as d:
    subprocess.run([sys.executable, f'{HERE}/gen_contracts.py', f'{d}/contracts.h'], check=True)
    subprocess.run(['cc', '-std=c99', '-O1', '-Wall', '-Wextra', '-Werror', '-fsanitize=undefined',
                    '-fno-sanitize-recover=all', '-Wno-unused-but-set-variable',
                    '-I', d, f'{HERE}/test_controller.c', '-o', f'{d}/t'], check=True)
    # 서로 독립이라 동시에 돌린다
    runs = [subprocess.Popen(c) for c in ([f'{d}/t'], [sys.executable, f'{HERE}/test_situations.py'])]
    codes = [r.wait() for r in runs]
sys.exit(any(codes))
