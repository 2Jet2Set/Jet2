"""Compiles the game's units of build/src for Windows x64 with clang, syntax only, with every pointer a native one of
64 bits (x64/wide/ptr32.h in place of x64/include/ptr32.h), and counts what the compiler says of it: a cast between a
pointer and a smaller integer, a 32-bit integer whose address is taken for a pointer's, a mismatch of pointer types.
Each is a place where the game keeps a pointer in 32 bits.

    python tools/widecheck.py            every unit; the counts by kind and by unit
    python tools/widecheck.py PART ...   the units whose path has one of the parts; their diagnostics in full

Run after build.py has made build/src. Each unit's output is left in build/wide/."""
import os, re, subprocess, sys, json
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
PORT = Path(__file__).resolve().parent.parent
PARTS = sys.argv[1:]
sys.path.insert(0, str(PORT)); sys.path.insert(0, str(PORT / 'tools'))
os.chdir(PORT)
import build
env = build.msvc_env()
include = [p for p in env['INCLUDE'].split(';') if p and not re.search(r'[\\/](um|shared|winrt|cppwinrt)[\\/]?$', p)]
cl_env = dict(env, INCLUDE=';'.join([str(PORT / 'x64/wide'), str(build.X64_FUNCS / 'include')] + include + [str(build.XDK64)]))
COMPILER = json.loads((build.JET2 / 'config/project.json').read_text())['compiler']
units = sorted(u for u in build.SHADOW.rglob('*') if u.suffix in ('.cpp', '.c') and u.relative_to(build.SHADOW).as_posix().startswith(build.UNITS))
out = PORT / 'build/wide'; out.mkdir(exist_ok=True)
if PARTS:
    units = [u for u in units if any(part in u.relative_to(build.SHADOW).as_posix() for part in PARTS)]
strict = [f'/clang:{f}' for f in ('-fno-strict-aliasing', '-fwrapv', '-Wno-c++11-narrowing', '-Wno-everything', '-Wno-unused-command-line-argument', '-Wpointer-to-int-cast', '-Wvoid-pointer-to-int-cast', '-Wint-to-pointer-cast', '-Wint-to-void-pointer-cast', '-Wint-conversion', '-Wincompatible-pointer-types', '-ferror-limit=0', '-fsyntax-only')]
def check(unit):
    rel = unit.relative_to(build.SHADOW).as_posix()
    text = unit.read_text(encoding='utf-8', errors='replace')
    m = build.COMPILE_FLAGS.search('\n'.join(text.splitlines()[:20]))
    default = {'.cpp': COMPILER['flags_cpp'], '.c': COMPILER['flags_c']}[unit.suffix]
    flags = build.x64_flags((m.group(1) if m else default).split()) + COMPILER['flags_game'].split() + ['/FIptr32.h']
    r = subprocess.run([str(build.CLANG / 'clang-cl.exe'), '/nologo', '/c', *build.X64_CL, *flags, *strict, str(unit)],
                       env=cl_env, capture_output=True, text=True, errors='replace', cwd=str(unit.parent))
    errors = [l for l in (r.stdout + r.stderr).splitlines() if (': error:' in l or ': warning:' in l) and 'unused-command-line-argument' not in l]
    (out / (rel.replace('/', '__') + '.txt')).write_text(r.stdout + r.stderr, errors='replace')
    return rel, errors
with ThreadPoolExecutor(build.JOBS) as pool:
    results = list(pool.map(check, units))
bad = [(rel, e) for rel, e in results if e]
print(f'{len(units)} units, {len(units) - len(bad)} clean, {sum(len(e) for _, e in bad)} diagnostics in {len(bad)}')
if PARTS:
    for rel, errs in bad:
        print(rel)
        for e in errs:
            print('  ' + e[e.find(rel.rsplit('/', 1)[-1]):][:230])
    sys.exit(1 if bad else 0)
for rel, errs in sorted(bad, key=lambda x: -len(x[1]))[:25]:
    print(f'{len(errs):5d}  {rel}')
kinds = {}
for rel, errs in bad:
    for e in errs:
        k = re.sub(r"'[^']*'", "'T'", e.split(': ', 2)[2] if e.count(': ')>1 else e)[:110]
        kinds[k] = kinds.get(k, 0) + 1
for k, n in sorted(kinds.items(), key=lambda x: -x[1])[:40]:
    print(f'{n:5d}  {k}')
