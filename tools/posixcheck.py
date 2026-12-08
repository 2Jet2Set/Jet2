"""posixcheck.py [TARGET [UNIT]]: compiles every unit of the game for another system (x86_64-linux-gnu, or
aarch64-linux-gnu), syntax only, and tallies the errors by kind. The whole output is build/posixcheck.txt."""
import collections, re, subprocess, sys, os
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

PORT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(PORT)); sys.path.insert(0, str(PORT / 'tools'))
os.chdir(PORT)
import build
ZIG = PORT / ".local/zig/ziglang/lib"   # the C library headers of the other systems (the ziglang package, unpacked)
CLANG = build.CLANG / 'clang.exe'
TARGET = sys.argv[1] if len(sys.argv) > 1 else 'x86_64-linux-gnu'
ARCH = {'x86_64': 'x86'}.get(TARGET.split('-')[0], TARGET.split('-')[0])
libc = ZIG / 'libc/include'
system = [ZIG / 'libcxx/include', ZIG / 'libcxxabi/include', build.CLANG.parent / 'lib/clang/23/include',
          libc / f'{ARCH}-linux-gnu', libc / 'generic-glibc', libc / f'{ARCH}-linux-any', libc / 'any-linux-any']
common = [str(CLANG), f'--target={TARGET}', '-fsyntax-only', '-nostdinc', '-nostdinc++', '-fms-extensions', '-fms-compatibility', '-fms-compatibility-version=19.40',
          '-fdeclspec', '-fshort-wchar', '-Xclang', '-fno-wchar', '-mms-bitfields', '-fpack-struct=4', '-fno-strict-aliasing', '-fwrapv',
          '-Wno-c++11-narrowing', '-Wno-incompatible-pointer-types', '-Wno-implicit-function-declaration', '-Wno-int-conversion',
          '-w', '-ferror-limit=30', '-D_LIBCPP_HAS_NO_VENDOR_AVAILABILITY_ANNOTATIONS', '-D_LIBCPP_HARDENING_MODE_DEFAULT=_LIBCPP_HARDENING_MODE_NONE', '-D_LIBCPP_ASSERTION_SEMANTIC_DEFAULT=_LIBCPP_ASSERTION_SEMANTIC_IGNORE',
          '-include', 'posix.h', '-include', 'ptr32.h',
          f'-I{build.X64_FUNCS / "posix"}', f'-I{build.X64_FUNCS / "include"}', '-idirafter', str(build.XDK64)]
for s in system:
    common += ['-isystem', str(s)]
units = sorted(u for u in build.SHADOW.rglob('*') if u.suffix in ('.cpp', '.c') and u.relative_to(build.SHADOW).as_posix().startswith(build.UNITS))
if len(sys.argv) > 2:
    units = [u for u in units if sys.argv[2] in u.as_posix()]

def one(unit):
    lang = ['-std=gnu++17', '-fno-rtti'] if unit.suffix == '.cpp' else ['-std=gnu99']
    r = subprocess.run([*common, *lang, str(unit)], cwd=unit.parent, capture_output=True, text=True, errors='replace')
    return unit, r.stderr

with ThreadPoolExecutor(os.cpu_count()) as pool:
    results = list(pool.map(one, units))
kinds, bad = collections.Counter(), 0
out = open(PORT / 'build/posixcheck.txt', 'w', encoding='utf-8')
for unit, err in results:
    errors = [l for l in err.splitlines() if ' error: ' in l]
    bad += bool(errors)
    out.write(f'== {unit.relative_to(build.SHADOW).as_posix()}\n{err}\n')
    for l in errors:
        text = l.split(' error: ', 1)[1]
        kinds[re.sub(r"'[^']*'", "'_'", text)[:110]] += 1
print(f'{bad} of {len(units)} units with errors')
for k, n in kinds.most_common(40):
    print(n, k)
