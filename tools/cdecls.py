"""Lists the functions with C linkage (extern "C", and every function of a .c unit) whose declarations differ, by what
matters when pointers are 8 bytes: a pointer against an integer, integers of two widths, an integer against a float,
in a parameter or the result. C++ names are mangled with their types and cannot disagree; C names are not.

    python tools/cdecls.py            every disagreeing name, each declaration and the definition, by file and line
    python tools/cdecls.py --all      every C-linkage name of the game's sources, agreeing or not
    python tools/cdecls.py NAME ...   those names only

Compiles each unit of build/src as tools/widecheck.py does (all pointers 8 bytes), syntax only, and reads clang's text
AST dump to depth 3. A K&R declaration and a variadic one are listed apart. Run after build.py has made build/src."""
import os, re, subprocess, sys, json
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
PORT = Path(__file__).resolve().parent.parent
ARGS = [a for a in sys.argv[1:] if not a.startswith('--')]
ALL = '--all' in sys.argv
sys.path.insert(0, str(PORT)); sys.path.insert(0, str(PORT / 'tools'))
os.chdir(PORT)
import build
env = build.msvc_env()
include = [p for p in env['INCLUDE'].split(';') if p and not re.search(r'[\\/](um|shared|winrt|cppwinrt)[\\/]?$', p)]
cl_env = dict(env, INCLUDE=';'.join([str(PORT / 'x64/wide'), str(build.X64_FUNCS / 'include')] + include + [str(build.XDK64)]))
COMPILER = json.loads((build.JET2 / 'config/project.json').read_text())['compiler']
units = sorted(u for u in build.SHADOW.rglob('*') if u.suffix in ('.cpp', '.c') and u.relative_to(build.SHADOW).as_posix().startswith(build.UNITS))
SRC = str(build.SHADOW).replace('\\', '/').lower()
def shorten(f):
    f = f.replace('\\', '/')
    return f[len(SRC) + 1:] if f.lower().startswith(SRC + '/') else f
NODE = re.compile(r"^([|` -]*)(\w+) 0x[0-9a-f]+ (?:prev 0x[0-9a-f]+ )?(?:parent 0x[0-9a-f]+ )?(?:<([^>]*)>)?(.*)$")
LOC = re.compile(r"^(?:line:(\d+):\d+|col:\d+|(.+?):(\d+):\d+)")
import threading
LOCAL = threading.local()
FALLBACK = {'HRESULT': 'i32', 'LONG': 'i32', 'ULONG': 'i32', 'DWORD': 'i32', 'UINT': 'i32', 'BOOL': 'i32', 'WORD': 'i16', 'BYTE': 'i8', 'FLOAT': 'float', 'size_t': 'i64', 'SIZE_T': 'i64'}
HOST = '--host' in sys.argv
def kind(t):
    t = t.strip()
    c0 = re.sub(r'(const|volatile)', '', t).strip()
    if c0 in LOCAL.td:
        return LOCAL.td[c0]
    if t.endswith('*') or '(*)' in t or t.endswith('&') or t.endswith('[]') or re.search(r'\[\d*\]$', t):
        return 'ptr'
    c = re.sub(r'\b(const|volatile|unsigned|signed)\b', '', t).strip()
    size = {'char': 1, 'bool': 1, '_Bool': 1, 'short': 2, 'int': 4, 'long': 4, 'long long': 8, '__int64': 8, 'wchar_t': 2, 'char8_t': 1, 'char16_t': 2, 'char32_t': 4}
    if c in size:
        return 'i%d' % (8 * size[c])
    if c in ('float', 'double', 'long double'):
        return c
    if c == 'void':
        return 'void'
    if c.startswith('enum '):
        return 'i32'
    if c in FALLBACK:
        return FALLBACK[c]
    return 'x:' + c            # a structure by value, or what the dump does not say
def types_of(quoted):
    return re.findall(r"'((?:[^']|'')*?)'(?::'((?:[^']|'')*?)')?", quoted)
def scan(unit, host=False):
    if host:
        rel = unit.name
        cmd = [str(build.CLANG / 'clang-cl.exe'), '/nologo', '/std:c++20', '/EHsc', '/DWIN32_LEAN_AND_MEAN', '/DNOMINMAX', '/D_CRT_SECURE_NO_WARNINGS',
               f'/I{build.VULKAN_HEADERS}', f'/I{build.DXC / "inc"}', f'/I{build.sdl3.windows() / "include"}', '/DJET2_VERSION="0"', '-Xclang', '-ast-dump', '/clang:-fsyntax-only', '/clang:-w', str(unit)]
        environ = env
    else:
        rel = unit.relative_to(build.SHADOW).as_posix()
        text = unit.read_text(encoding='utf-8', errors='replace')
        m = build.COMPILE_FLAGS.search(chr(10).join(text.splitlines()[:20]))
        default = {'.cpp': COMPILER['flags_cpp'], '.c': COMPILER['flags_c']}[unit.suffix]
        flags = build.x64_flags((m.group(1) if m else default).split()) + COMPILER['flags_game'].split() + ['/FIptr32.h']
        cmd = [str(build.CLANG / 'clang-cl.exe'), '/nologo', *build.X64_CL, *flags, '-Xclang', '-ast-dump', '/clang:-fsyntax-only', '/clang:-w', str(unit)]
        environ = cl_env
    p = subprocess.Popen(cmd, env=environ, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, cwd=str(unit.parent), bufsize=1 << 20)
    cfile, cline = '', 0
    LOCAL.td = {}
    implicit = {}
    found = []          # [name, file, line, result, [params], variadic, defined, knr]
    spec = None         # the depth of the open extern "C", else None
    cur = None
    is_c = unit.suffix == '.c' and not host
    for raw in p.stdout:
        line = raw.decode('utf-8', 'replace').rstrip('\r\n')
        m = NODE.match(line)
        if not m:
            continue
        prefix, node, rng, rest = m.groups()
        depth = len(prefix) // 2
        if rng:
            lm = LOC.match(rng)
            if lm:
                if lm.group(2):
                    cfile, cline = lm.group(2), int(lm.group(3))
                elif lm.group(1):
                    cline = int(lm.group(1))
        if is_c and node == 'DeclRefExpr' and "'int ()' Function" in rest:
            im = re.search(r"Function 0x[0-9a-f]+ '(\w+)' 'int \(\)'", rest)
            if im:      # a call of what nothing declared: the compiler's own unprototyped declaration
                implicit.setdefault(im.group(1), (cfile, cline))
            continue
        if depth > 3:
            continue
        if node == 'TypedefDecl' and depth in (1, 2, 3):
            tm = re.search(r" (\w+) '((?:[^']|'')*)'(?::'((?:[^']|'')*)')?\s*$", rest)
            if tm:
                LOCAL.td[tm.group(1)] = kind(tm.group(3) or tm.group(2))
            continue
        if depth <= 1:
            spec = None
            cur = None
        if node == 'LinkageSpecDecl':
            spec = 'C' if rest.split()[-1:] == ['C'] else None
            continue
        if node == 'FunctionDecl' and (is_c or (spec and depth >= 2)) and depth in (1, 2):
            if depth == 2 and not spec:
                continue
            nm = re.match(r"\s*(?:(?:col|line:\d+):\d+ )?(?:implicit )?(?:used )?(?:referenced )?(\S+) '", rest)
            q = types_of(rest[rest.find(" '"):])
            if not nm or not q:
                cur = None
                continue
            full = q[0][1] or q[0][0]
            depth_p, i = 0, len(full) - 1
            while i >= 0:
                depth_p += (full[i] == ')') - (full[i] == '(')
                if depth_p == 0:
                    break
                i -= 1
            res = full[:i].strip()
            if ' static' in rest[len(nm.group(0)):] or rest.rstrip().endswith('static'):
                cur = None
                continue
            cur = [nm.group(1), cfile, cline, kind(res), [], '...' in full, False, full.endswith('()') and is_c]
            found.append(cur)
            continue
        if cur and node == 'ParmVarDecl' and depth == (2 if not spec else 3) :
            q = types_of(rest[rest.find(" '"):])
            if q:
                cur[4].append(kind(q[0][1] or q[0][0]))
            continue
        if cur and node == 'CompoundStmt':
            cur[6] = True
    p.wait()
    for name, (f, l) in implicit.items():
        if not any(x[0] == name for x in found):
            found.append([name, f, l, 'i32', [], False, False, True])
    return rel, found
def same(a, b):
    if a[4] or b[4]:           # unprototyped: nothing to compare
        return True
    if a[0] != b[0] and 'void' not in (a[0], b[0]):
        return False
    if len(a[1]) != len(b[1]):
        return False
    return all(x == y for x, y in zip(a[1], b[1]))
def fmt(d):
    return f"{d[0]} ({', '.join(d[1])}{', ...' if d[2] else ''}){' K&R' if d[4] else ''}"
if HOST:
    hunits = sorted(build.HOST.glob('*.cpp'))
    with ThreadPoolExecutor(build.JOBS) as pool:
        game = list(pool.map(scan, units))
        host = list(pool.map(lambda u: scan(u, True), hunits))
    gdecl, hdef = {}, {}
    for rel, found in game:
        for name, f, l, res, params, var, defined, knr in found:
            gdecl.setdefault(name, {})[(shorten(f), l)] =(res, tuple(params), var, defined, knr)
    for rel, found in host:
        for name, f, l, res, params, var, defined, knr in found:
            if defined:
                hdef.setdefault(name, {})[(rel, l)] = (res, tuple(params), var, defined, knr)
    n = bad = 0
    for name in sorted(hdef):
        if name not in gdecl or (ARGS and name not in ARGS):
            continue
        n += 1
        h = next(iter(hdef[name].values()))
        odd = {k: v for k, v in gdecl[name].items() if not same(v, h)}
        if odd or ALL:
            bad += bool(odd)
            print(name + ('   DIFFERS' if odd else ''))
            for (s_, l_), v in hdef[name].items():
                print(f"  host {s_}:{l_}  {fmt(v)}")
            for (s_, l_), v in sorted(gdecl[name].items()):
                print(f"  game {s_}:{l_}  {fmt(v)}{'   <--' if (s_, l_) in odd else ''}")
    print(f'{n} host-defined C names the game declares, {bad} that differ')
    sys.exit(0)
with ThreadPoolExecutor(build.JOBS) as pool:
    results = list(pool.map(scan, units))
decls = {}
for rel, found in results:
    for name, f, l, res, params, var, defined, knr in found:
        f = f.replace('\\', '/')
        short = f[len(SRC) + 1:] if f.lower().startswith(SRC + '/') else f
        if short is f and not ALL:
            continue          # a system or XDK header's: the host's side is part 3, by hand
        decls.setdefault(name, {})[(short, l)] = (res, tuple(params), var, defined, knr)
n_names = n_bad = 0
for name in sorted(decls):
    if ARGS and name not in ARGS:
        continue
    where = decls[name]
    if not ALL and not ARGS and not any(s.startswith(('JSRF/', 'MUSASHI/', 'CRI/', 'XDK/', 'fold')) or True for s, _ in where):
        continue
    n_names += 1
    defs = [(k, v) for k, v in where.items() if v[3]]
    ref = defs[0][1] if defs else None
    odd = [(k, v) for k, v in where.items() if (ref is not None and not same(v, ref)) or (ref is None and not same(v, next(iter(where.values()))))]
    if not odd and not ALL and not ARGS:
        continue
    n_bad += bool(odd)
    print(name + ('   DIFFERS' if odd else ''))
    for (s, l), v in sorted(where.items()):
        print(f"  {'def ' if v[3] else 'decl'} {s}:{l}  {fmt(v)}{'   <--' if (s, l) in dict(odd) else ''}")
print(f'{n_names} names, {n_bad} with declarations that differ')
print('\nunprototyped (K&R, "()" in a .c unit) and variadic names, with every declaration:')
for name in sorted(decls):
    if ARGS and name not in ARGS:
        continue
    where = decls[name]
    if any(v[4] or v[2] for v in where.values()) and any(s.startswith(('JSRF/', 'MUSASHI/', 'CRI/', 'XDK/')) for s, _ in where) and (len(where) > 1 or ARGS):
        print(name)
        for (s, l), v in sorted(where.items()):
            print(f"  {'def ' if v[3] else 'decl'} {s}:{l}  {fmt(v)}")
