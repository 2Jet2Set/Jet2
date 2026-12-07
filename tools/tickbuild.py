"""tools/tickbuild.py: build.py --no-x86, one at a time (several sessions change the sources at once): waits for the
others' builds, then prints the units that failed with their first errors. A unit of someone else's may be among them."""
import os
import pathlib
import subprocess
import sys
import time

PORT = pathlib.Path(__file__).resolve().parent.parent
lock = PORT / 'build' / 'tickbuild.lock'
start = time.time()
while True:
    try:
        os.mkdir(lock)
        break
    except FileExistsError:
        if time.time() - lock.stat().st_mtime > 900:   # a build that died
            try:
                os.rmdir(lock)
            except OSError:
                pass
        time.sleep(3)
try:
    errors = PORT / 'build' / 'errors.txt'
    if errors.exists():
        errors.unlink()
    out = subprocess.run([sys.executable, str(PORT / 'build.py'), '--no-x86'], capture_output=True, text=True, cwd=PORT)
    print('\n'.join((out.stdout + out.stderr).splitlines()[-8:]))
    if errors.exists():
        print(errors.read_text(encoding='utf-8', errors='replace')[:6000])
finally:
    os.rmdir(lock)
print(f'({time.time() - start:.0f} s)')
