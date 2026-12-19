#!/usr/bin/env python3
"""Compile and execute actual portable firmware C with a native GCC compiler."""
import argparse
from pathlib import Path
import subprocess
parser = argparse.ArgumentParser()
parser.add_argument('--cc', default='gcc')
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
(root / 'out').mkdir(exist_ok=True)
cases = {
    'test_ir_tcl': ['-Isrc/svc', 'src/svc/ir_protocol.c', 'src/svc/ir_tcl.c', 'tests/test_ir_tcl.c'],
    'test_ir_runtime': ['-Itests/stubs', '-Isrc', 'src/hal/hal_ir.c', 'src/svc/ir_protocol.c', 'src/svc/ir_tcl.c', 'src/svc/svc_ir.c', 'tests/test_ir_runtime.c'],
}
for name, sources in cases.items():
    target = root / 'out' / (name + '.exe')
    subprocess.run([args.cc, '-DIR_HOST_TEST', '-Wall', '-Wextra', '-Werror', '-Wno-misleading-indentation', *sources, '-o', str(target)], cwd=root, check=True)
    subprocess.run([str(target)], cwd=root, check=True)
