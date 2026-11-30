#!/usr/bin/env python3
"""Run every tool test: the fixtures behave and the tools do what they say.

    python tests/run_tests.py
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STEPS = [
    [sys.executable, str(ROOT / 'tests/verify_match.py')],
    [sys.executable, str(ROOT / 'tests/test_tools.py')],
    [sys.executable, str(ROOT / 'tests/test_sidebyside.py')],
    [sys.executable, str(ROOT / 'tests/test_xbewrite.py')],
]


def main():
    failed = 0
    for cmd in STEPS:
        print('>', ' '.join(Path(c).name if Path(c).exists() else c for c in cmd))
        proc = subprocess.run(cmd, cwd=ROOT)
        if proc.returncode:
            failed += 1
    print('run_tests:', 'ok' if not failed else f'{failed} step(s) failed')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
