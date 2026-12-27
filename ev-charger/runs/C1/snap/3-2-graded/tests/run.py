"""시험 전체를 실행한다. 실행: python3 tests/run.py   (PyYAML, cc 필요)"""
import os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
with tempfile.TemporaryDirectory() as d:
    subprocess.run([sys.executable, f'{HERE}/gen_contracts.py', f'{d}/contracts.h'], check=True)
    subprocess.run(['cc', '-std=c99', '-O1', '-Wall', '-Wextra', '-Werror', '-fsanitize=undefined',
                    '-fno-sanitize-recover=all', '-Wno-unused-but-set-variable',
                    '-I', d, f'{HERE}/test_controller.c', '-o', f'{d}/t'], check=True)
    a = subprocess.run([f'{d}/t']).returncode
b = subprocess.run([sys.executable, f'{HERE}/test_situations.py']).returncode
sys.exit(a != 0 or b != 0)
