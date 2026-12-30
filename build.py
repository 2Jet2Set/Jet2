r"""Builds Jet2 for Windows, macOS, Linux and Android with clang and lld.

The game comes from the Jet2Decomp submodule. Files in src/ replace the submodule's file at the same path. The merged
tree goes to build/src, where structures get the Xbox's layout (tools/x64rewrite.py), and links with host/ in place of
the Xbox libraries. Tools and libraries are downloaded to .local (tools/fetch.py).

    python build.py                    this machine
    python build.py --target TRIPLE    another system
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

PORT = Path(__file__).resolve().parent
JET2 = PORT / 'Jet2Decomp'
BUILD = PORT / 'build'
HOST = PORT / 'host'
sys.path.insert(0, str(PORT / 'tools'))
import sdl3   # noqa: E402  (tools/sdl3.py: the SDL every system's build has)
import fetch   # noqa: E402  (tools/fetch.py: what a build is made with)
OVERLAY = PORT / 'src'
SHADOW = BUILD / 'src'
UNITS = ('JSRF/', 'MUSASHI/', 'CRI/', 'XDK/Uuid/')
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', re.M)
COMPILE_FLAGS = re.compile(r'^[ \t]*(?://|;)[ \t]*CompileFlags:[ \t]*(.+?)[ \t]*$', re.M)


# Functions that write a pointer through an argument before they return. A 32-bit member's address is passed to them
# through OUTP (ptr32.h).
X64_OUT_FUNCTIONS = [
    'CreateQuadBatch', 'CreateGammaRamp', 'CreateEntryList', 'CreateBuffers', 'MakeEventGroup', 'MakeCubicCurve', 'MakeLinearCurve',
    'CreatePixelShader', 'CreateQuadBuffer', 'LockVertices', 'Lock', 'OpenStream', 'OpenWave', 'GetFormat',
    'D3DDevice_GetBackBuffer', 'D3DDevice_GetDepthStencilSurface', 'CreateSurface', 'CreateManager',
    'DirectInput8Create', 'StartAlertableThread', 'BuildTree', 'CharacterHitFromContacts', 'ContactSide',
    'RetainEffectBin', 'LoadEffects', 'NearestContact', 'FindFarthestContact', 'QueryInterface',
    'CreateVertexShader', 'CreateMemStreamFromBuffer', 'Direct3D_CreateDevice',
]
# Functions that keep the address and write to it later. They take a `void * __ptr32 *` (x64/edits.py) and get P32P
# (ptr32.h).
X64_KEEP_FUNCTIONS = ['BeginReadFromPath']
DOUBLE_CAST = re.compile(r'\(\s*((?:const\s+|unsigned\s+|struct\s+)?[A-Za-z_][\w:]*(?:\s*\*(?:\s*(?:const|volatile)\b)*){2,})\s*\)\s*&(?!&)')
SOURCE_SUFFIXES = {'.c', '.cpp', '.h', '.hpp', '.inl'}
# (regex, replacement) for every source in build/src. Changes to a single file go in src/.
X64_REWRITES = [
    # the matrix library's pointer variables, declared like the host and MeshLists declare them
    (re.compile(r'^((?:extern )?[\w ]+?)((?:\*\s*)+)(?=(?:g_lplpCurrentMatrix|s_lpSinCosTable|g_lpMMatrixLookAt|'
                r'g_lpMatrixStackBase|g_lpMatrixStackHead|g_lpMMatrix1Vector|g_currentMatrixSlot|g_sinCosTable)\b)', re.M),
     lambda m: m.group(1) + m.group(2).replace(' ', '').replace('*', '* __ptr32 ')),
    (re.compile(r'= \(float \* \*\)(?=lpState->m_lplpCurrentMatrix;)'), '= '),
    # size checks only hold on x86
    (re.compile(r'^[ \t]*typedef char \w+\[.*\? 1 : -1\];.*$', re.M), r'/* x64: \g<0> */'),
    # arrays of pointers allocated as count * 4
    (re.compile(r'(\((?P<T>[\w: ]+?(?:\s*\*\s*__ptr32)+)\s*\*\)operator new\()(?P<e>[^;]*?)\s*(?:\*\s*4|<<\s*2)\)'),
     lambda m: m.group(1) + m.group('e') + ' * sizeof(' + m.group('T') + '))'),
    (re.compile(r'\boperator new\(unsigned(?: int)?\b'), r'operator new(size_t'),
    (re.compile(r'__asm nop\b'), r'__nop();'),
    # this from a second interface: one vtable pointer back
    (re.compile(r'\(char \*\)this - 4\)'), r'(char *)this - sizeof(void *))'),
    # an unset list iterator equals a default one in every library
    (re.compile(r'\b(\w+)\._Mynode\(\) != NULL'), r'\1 != decltype(\1)()'),
    # declares strtoul with a 32-bit long
    (re.compile(r'^extern unsigned long strtoul\(const char \*s, char \*\*endp, int base\);$', re.M), '#include <stdlib.h>'),
    # CRI declares these itself with 32-bit sizes
    (re.compile(r'^(extern [\w \*]*\b(?:memset|memcpy|memcmp|memmove|strncpy|strncat|strlen|strncmp)\([^;\n]*;)', re.M),
     lambda m: m.group(1).replace('unsigned int', 'P32_SIZE')),
    # Some functions are inline in one unit and called from others. MSVC emits them, clang doesn't (INLINE_EMITTED,
    # ptr32.h).
    (re.compile(r'^inline (?=[\w:~*& ]+\()', re.M), r'INLINE_EMITTED '),
    (re.compile(r'^void main\(void\)', re.M), r'int main(void)'),
]
# Units with string literals in 32-bit `char *` tables. clang needs a cast (literal_elements in x64rewrite.py).
X64_LITERAL_TABLES = {
    'JSRF/data_001CC118.cpp', 'JSRF/data_0021D5D0.cpp', 'JSRF/Files/EventFiles.cpp', 'JSRF/Files/TalkEventFiles.cpp',
    'JSRF/Graffiti/GraffitiPicker.cpp', 'JSRF/Menu/CharacterGridMenu.cpp', 'JSRF/Menu/VersusModeSelect.cpp',
    'JSRF/Menu/VersusTagSaves.cpp', 'JSRF/Sound/CTrtADXStreamManagerXbox.cpp',
}


X64_FUNCS = PORT / 'x64'
SIGNATURE = re.compile(r'^(?=[A-Za-z_])(?:__declspec\([^()]*\)|[^;(){}=\n#/])*?([A-Za-z_~][\w:~]*)\s*\((?:[^;{}()]|\([^;{}()]*\))*\)\s*'
                       r'(?:const\s*)?\{', re.M)


def functions(text):
    """(name, start, end) of each top-level function in a C or C++ text."""
    out = []
    pos = 0
    while True:
        m = SIGNATURE.search(text, pos)
        if not m:
            return out
        depth, i = 0, m.end() - 1
        while i < len(text):
            c = text[i]
            if text.startswith('//', i):
                i = text.find('\n', i)
                continue
            if text.startswith('/*', i):
                i = text.find('*/', i) + 2
                continue
            if c in '"\'':
                j = i + 1
                while text[j] != c:
                    j += 2 if text[j] == '\\' else 1
                i = j + 1
                continue
            depth += {'{': 1, '}': -1}.get(c, 0)
            i += 1
            if depth == 0:
                break
        out.append((m.group(1), m.start(), i))
        pos = i


def replace_asm_functions(rel, text):
    """Replaces each function that has x86 assembly with the one of the same name in x64/<rel>."""
    if '__asm' not in text:
        return text
    port = X64_FUNCS / rel
    if not port.exists():
        return text
    own = port.read_text(encoding='latin-1')
    asm = [(name, start, end) for name, start, end in functions(text) if '__asm' in text[start:end]]
    wanted = {name for name, _, _ in asm}
    mine = {}
    prologue, last = [], 0
    for name, start, end in functions(own):
        if name in wanted:
            mine.setdefault(name, []).append(own[start:end])
            prologue.append(own[last:start])
            last = end
    # the rest of the file (includes, helpers) goes before the first function
    prologue = ''.join(prologue) + own[last:]
    used = {}
    out, last = [], 0
    for name, start, end in asm:
        bodies = mine.get(name, [])
        k = used.get(name, 0)
        if k >= len(bodies):
            sys.exit(f'x64/{rel} has no {name} (#{k + 1}) for the assembly of Jet2\'s')
        used[name] = k + 1
        out += [text[last:start], bodies[k]]
        last = end
    out.append(text[last:])
    text = ''.join(out)
    m = SIGNATURE.search(text)
    at = text.rfind('\n', 0, m.start()) + 1 if m else len(text)
    return text[:at] + prologue + text[at:]


def x64_edits():
    """Reads EDITS and FIXES: ({path: [(old, new), ...]}, {path: [...]})."""
    scope = {}
    text = (X64_FUNCS / 'edits.py').read_text(encoding='utf-8')
    # a file named twice in one dict would silently lose its first list
    for part in re.split(r'^HOOKS = \{', text, flags=re.M):
        keys = re.findall(r"^    '([^']+)': \[", part, re.M)
        if len(keys) != len(set(keys)):
            sys.exit(f'x64/edits.py names a file twice: {sorted(k for k in keys if keys.count(k) > 1)}')
    exec(compile(text, 'x64/edits.py', 'exec'), scope)
    fixes = {}
    if (X64_FUNCS / 'ptr32_fixes.py').exists():
        exec(compile((X64_FUNCS / 'ptr32_fixes.py').read_text(encoding='utf-8'), 'x64/ptr32_fixes.py', 'exec'), fixes)
    edits = dict(scope['EDITS'])
    for rel, hooks in scope.get('HOOKS', {}).items():
        edits[rel] = [*edits.get(rel, ()), *hooks]
    fixes = dict(fixes.get('FIXES', {}))
    if (X64_FUNCS / 'wide.py').exists():
        wide = {}
        exec(compile((X64_FUNCS / 'wide.py').read_text(encoding='utf-8'), 'x64/wide.py', 'exec'), wide)
        for rel, changes in wide.get('WIDE', {}).items():
            fixes[rel] = [*fixes.get(rel, ()), *changes]
    return edits, fixes


sys.path.insert(0, str(PORT / 'tools'))
from x64rewrite import enum_int, ptr32_members, out_arguments, deref_casts, delete_operands, literal_elements, pointer_cast_operands


SECTION_PRAGMA = re.compile(r'^[ \t]*#[ \t]*pragma[ \t]+(?:code_seg|data_seg|const_seg|bss_seg)\b.*$', re.M)


def x64_rewrite(rel, text, edits, fixes={}):
    # src/MUSASHI/CInputDevice.cpp has CRLF line ends
    text = text.replace('\r\n', '\n')
    for old, new in [*edits.get(rel, ()), *fixes.get(rel, ())]:
        n = text.count(old)
        if n != 1:
            sys.exit(f'x64/edits.py: {rel} has {n} of {old!r}, not one')
        text = text.replace(old, new)
    text = replace_asm_functions(rel, text)
    if rel.startswith(('JSRF/', 'MUSASHI/', 'CRI/')):
        text = ptr32_members(text)
        if not rel.endswith('.c'):
            text = enum_int(text)   # plain enums are int, as in MSVC
        if not rel.endswith(('.c', '.h')):
            text = deref_casts(text)
            text = DOUBLE_CAST.sub(r'PPCAST<\1>() * &', text)
            text = out_arguments(text, X64_OUT_FUNCTIONS)
            text = out_arguments(text, X64_KEEP_FUNCTIONS, keep=True)
            text = delete_operands(text)
            text = pointer_cast_operands(text)
            if rel in X64_LITERAL_TABLES:
                text = literal_elements(text)
    for pattern, replacement in X64_REWRITES:
        text = pattern.sub(replacement, text)
    if MAC:   # Mach-O sections are named segment,section
        text = SECTION_PRAGMA.sub('', text)
    return text


def online_defines():
    """Defines for the online server's address and key, from server= and serverkey= in .local/online.txt."""
    path = PORT / '.local' / 'online.txt'
    if not path.exists():
        print('no .local/online.txt (server= and serverkey=): Online shows only when jsrf.ini names a server')
    lines = dict(l.strip().split('=', 1) for l in (path.read_text().splitlines() if path.exists() else []) if '=' in l)
    # discord= is the Application ID for host/discord.cpp
    if path.exists() and not lines.get('discord'):
        sys.exit('.local/online.txt has no discord= line: the game would have no Discord presence')
    return [f'-DMOTHER_SERVER="{lines.get("server", "")}"', f'-DMOTHER_KEY="{lines.get("serverkey", "")}"',
            f'-DDISCORD_APP="{lines.get("discord", "")}"']


def sync_shadow():
    """Makes build/src: Jet2's src with src/ on top. Returns the replaced paths."""
    if not (JET2 / 'src').is_dir():
        sys.exit('Jet2Decomp/ is empty: run git submodule update --init')
    overlaid = {p.relative_to(OVERLAY).as_posix() for p in OVERLAY.rglob('*') if p.is_file()} if OVERLAY.exists() else set()
    # PORT_SKIP=JSRF/Player/,... leaves files of src/ out
    skip = [x for x in os.environ.get('PORT_SKIP', '').split(',') if x]
    overlaid = {rel for rel in overlaid if not any(rel.startswith(x) for x in skip)}
    wanted = set()
    edits, fixes = x64_edits()
    for base in (JET2 / 'src', OVERLAY):
        if not base.exists():
            continue
        for path in base.rglob('*'):
            if not path.is_file():
                continue
            rel = path.relative_to(base).as_posix()
            if base != OVERLAY and rel in overlaid or base == OVERLAY and rel not in overlaid:
                continue
            wanted.add(rel)
            to = SHADOW / rel
            data = path.read_bytes()
            if path.suffix in SOURCE_SUFFIXES:
                data = x64_rewrite(rel, data.decode('latin-1'), edits if base != OVERLAY else {}, fixes).encode('latin-1')
            if to.exists() and to.read_bytes() == data:
                continue
            to.parent.mkdir(parents=True, exist_ok=True)
            to.write_bytes(data)
    for path in list(SHADOW.rglob('*')):
        if path.is_file() and path.relative_to(SHADOW).as_posix() not in wanted:
            path.unlink()
    return overlaid


def closure(path, seen):
    """path and every file it includes with quotes, under build/src."""
    if path in seen or not path.is_file():
        return seen
    seen.add(path)
    for name in INCLUDE.findall(path.read_text(encoding='utf-8', errors='replace')):
        closure((path.parent / name).resolve(), seen)
    return seen


def x64_flags(flags):
    """A unit's VC7 flags for the current compiler."""
    out = []
    for f in flags:
        if f in ('/GX',):
            out.append('/EHsc')
        elif re.fullmatch(r'/O[gityb12]+', f):
            out.append('/O1' if '1' in f and 'b' not in f else '/O2')
            m = re.search(r'b(\d)', f)
            if m:
                out.append(f'/Ob{m.group(1)}')
        else:
            out.append(f)
    return out


# Make clang as forgiving as VC7: integers wrap, pointers alias, null checks after use stay, and a function may end
# without a return value. No fused multiply-add, which ARM would use and the Xbox can't. No loop vectorization.
CLANG = PORT / '.local/llvm/bin'
MAC = sys.platform == 'darwin'


def tool(name):
    """"""
    return str(CLANG / (name + fetch.EXE))


def compiler(target, name):
    """clang for a system. Android uses the NDK's."""
    return str(NDK / 'bin' / name) if target == ANDROID else tool(name)


# -ftrivial-auto-var-init=zero: the original reads some locals before setting them. Zero keeps every machine in sync.
CLANG_FLAGS = [
    '-fno-strict-aliasing', '-fwrapv', '-fno-delete-null-pointer-checks', '-fno-strict-return', '-ffp-contract=off',
    '-ftrivial-auto-var-init=zero',
    '-fno-vectorize', '-fno-slp-vectorize', '-Wno-c++11-narrowing', '-Wno-incompatible-pointer-types',
    '-Wno-implicit-function-declaration', '-Wno-int-conversion', '-w']
# Extra builds of the game's units with their own objects. The host's units are shared.
#     cover   line coverage
#     bounds  checks every array index (host/bounds.cpp)
#     tests   test switches (tests/, private)
VARIANT = ''
VARIANT_FLAGS = {'': [], '-cover': ['-fprofile-instr-generate', '-fcoverage-mapping'],
                 '-bounds': ['-fsanitize=array-bounds', '-fno-sanitize-trap=all'],
                 '-tests': ['-DJET2_TESTS', f'-I{PORT / "tests"}']}
OUT = BUILD / 'wide'   # objects and link output
EXE = ''   # --exe
JOBS = int(os.environ.get('JOBS', os.cpu_count()))   # parallel compilers
# Linux headers and libraries, copied from Ubuntu
SYSROOTS = {'x86_64-linux-gnu': PORT / '.local/sysroot-linux-x64'}
# macOS on Apple silicon. Uses Xcode's SDK and translates SSE to NEON with sse2neon (x64/arm64).
DARWIN = f'arm64-apple-macos{fetch.DEPLOYMENT}'
# Android on ARM64 with Google's NDK. The game and launcher are libraries of one app (tools/android.py).
ANDROID = 'aarch64-linux-android33'
ANDROID_SDK = Path(os.environ.get('ANDROID_HOME') or Path.home() / 'Library/Android/sdk')
ANDROID_WORK = PORT / '.local/android'
NDK = max((ANDROID_SDK / 'ndk').glob('*'), default=None, key=lambda p: [int(n) for n in re.findall(r'\d+', p.name)])
# Windows with mingw-w64's headers and libraries
WINDOWS = 'x86_64-w64-windows-gnu'
SYSROOTS[WINDOWS] = PORT / '.local/mingw'
if MAC and NDK:
    NDK = NDK / 'toolchains/llvm/prebuilt/darwin-x86_64'
    SYSROOTS[ANDROID] = NDK / 'sysroot'
SYSTEM = {DARWIN: 'macos', WINDOWS: 'windows', 'x86_64-linux-gnu': 'linux', ANDROID: 'android'}
if MAC:
    SYSROOTS[DARWIN] = Path(subprocess.run(['xcrun', '--show-sdk-path'], capture_output=True, text=True).stdout.strip())


def target_flags(target):
    """clang's target, sysroot and header flags for a system."""
    if target == ANDROID:   # _FORTIFY_SOURCE: see macOS below
        return [f'--target={target}', *fetch.RELATIVE, f'--sysroot={SYSROOTS[target]}', '-U_FORTIFY_SOURCE', '-D_FORTIFY_SOURCE=0']
    if target == WINDOWS:
        return [f'--target={target}', *fetch.RELATIVE, f'--sysroot={SYSROOTS[target]}', '-fgnuc-version=4.2.1', '-D_WIN32_WINNT=0x0A00', '-D_FILE_OFFSET_BITS=64',
                '-D_POSIX_THREAD_SAFE_FUNCTIONS']
    if target == DARWIN:
        return [f'--target={target}', *fetch.RELATIVE, '-isysroot', str(SYSROOTS[target]), f'-I{X64_FUNCS / "darwin"}',
                # stop clang claiming to be GCC, which the SDK headers check. Fortified memcpy etc. are macros and
                # break the game's own declarations.
                '-fgnuc-version=4.2.1', '-D_FORTIFY_SOURCE=0']
    # glibc_compat.h pins functions to old versions, so the game runs on glibc 2.35 and up (checked by
    # tools/package.py)
    return [f'--target={target}', *fetch.RELATIVE, f'--sysroot={SYSROOTS[target]}', '-include', str(HOST / 'posix/glibc_compat.h')]


def arm64_includes(target):
    """sse2neon flags for ARM: exact min, max, division and square root, and x86 float to int conversion
    (x64/arm64/sse_x86.h).
    """
    if not target.startswith(('arm64', 'aarch64')):
        return []
    # PRECISE_SQRT and PRECISE_DIV are for 32-bit ARM. On ARM64 they make these less exact.
    return [f'-I{X64_FUNCS / "arm64"}', f'-I{fetch.HEADERS}', '-DSSE2NEON_PRECISE_MINMAX=1']


def posix_command(target, suffix, flags):
    """clang's command for a game unit: MSVC's language rules and the unit's VC7 flags, translated."""
    own = []
    for f in flags:
        own += {'/O2': ['-O2'], '/O1': ['-Os'], '/Ob0': ['-fno-inline'], '/Ob1': ['-finline-hint-functions'],
                '/Zp4': ['-fpack-struct=4']}.get(f, [])
    return [compiler(target, 'clang++' if suffix == '.cpp' else 'clang'), *target_flags(target),
            '-c', '-g', '-fPIC', *(['-std=gnu++17', '-stdlib=libc++'] if suffix == '.cpp' else ['-std=gnu99']),
            '-fms-extensions', '-fms-compatibility', '-fms-compatibility-version=19.40', '-fdeclspec', '-fshort-wchar',
            '-Xclang', '-fno-wchar', '-mms-bitfields', *CLANG_FLAGS, '-ferror-limit=30', *own, *os.environ.get('GAME_CFLAGS', '').split(),
            '-include', 'posix.h', '-include', 'ptr32.h', *arm64_includes(target), f'-I{X64_FUNCS / "posix"}', f'-I{X64_FUNCS / "include"}',
            *(android_includes() if target == ANDROID else []), *VARIANT_FLAGS[VARIANT]]


def android_includes():
    """Copies of the NDK's C++ headers without the wchar_t overloads, which clash because the game's wchar_t is unsigned
    short (x64/include/posix.h).
    """
    own = OUT / 'ndk-libcxx'
    for name in ('__type_traits/is_integral.h', '__functional/hash.h'):
        text = (NDK / 'sysroot/usr/include/c++/v1' / name).read_text()
        text = text.replace('#if _LIBCPP_HAS_WIDE_CHARACTERS', '#if 0')
        to = own / name
        if not to.exists() or to.read_text() != text:
            to.parent.mkdir(parents=True, exist_ok=True)
            to.write_text(text)
    return [f'-I{own}']


def size_externs():
    """Makes build/src-bounds, where tables declared as `extern int table[];` get their real size so indexes can be
    checked. Tables with conflicting sizes are left alone.
    """
    files = {p: p.read_text(encoding='latin-1') for p in SHADOW.rglob('*') if p.suffix in SOURCE_SUFFIXES}
    sizes = {}
    for text in files.values():
        for name, size in re.findall(r'^[A-Za-z_][^\n;=()]*?\b(\w+)\[(\w+)\](?:\[\w+\])*\s*[=;]', text, re.M):
            sizes.setdefault(name, set()).add(str(int(size, 0)) if size[0].isdigit() else size)

    def sized(m):
        known = sizes.get(m.group(2), ())
        return m.group(1) + (next(iter(known)) if len(known) == 1 else '')

    for path, text in files.items():
        new = re.sub(r'^(extern [^\n;()]*?\b(\w+)\[)(?=\])', sized, text, flags=re.M)
        if new != text:
            path.write_bytes(new.encode('latin-1'))


def compile_game(target):
    """Compiles every unit in build/src for a target. Skips units whose source, includes and flags haven't changed.
    Returns the objects sorted by path.
    """
    out = OUT / f'obj-{target}{VARIANT}'
    out.mkdir(parents=True, exist_ok=True)
    own_headers = b''.join(f.read_bytes() for f in sorted([*(X64_FUNCS / 'include').glob('*'), *(X64_FUNCS / 'posix').glob('*')]))
    if target == 'x86_64-linux-gnu':
        own_headers += (HOST / 'posix/glibc_compat.h').read_bytes()
    COMPILER = json.loads((JET2 / 'config/project.json').read_text())['compiler']
    units = sorted(u for u in SHADOW.rglob('*') if u.suffix in ('.cpp', '.c')
                   and u.relative_to(SHADOW).as_posix().startswith(UNITS))

    def build(unit):
        rel = unit.relative_to(SHADOW).as_posix()
        text = unit.read_text(encoding='utf-8', errors='replace')
        m = COMPILE_FLAGS.search('\n'.join(text.splitlines()[:20]))
        default = {'.cpp': COMPILER['flags_cpp'], '.c': COMPILER['flags_c']}[unit.suffix]
        flags = x64_flags((m.group(1) if m else default).split())
        # the game packs structures by 4 (flags_game). On x64 the libraries must match since they share structures
        # with pointers.
        flags += COMPILER['flags_game'].split()
        files = closure(unit.resolve(), set())
        command = posix_command(target, unit.suffix, flags)
        digest = hashlib.sha256(json.dumps([*flags, *command]).encode())
        digest.update(own_headers)
        for f in sorted(files):
            digest.update(str(f.relative_to(SHADOW.resolve())).encode()); digest.update(f.read_bytes())
        for f in sorted((PORT / 'tests').glob('*.inc')) if VARIANT else ():
            if f'"{f.name}"' in text: digest.update(f.read_bytes())
        obj = out / (rel.replace('/', '__') + '.o')
        stamp = obj.with_suffix('.key')
        key = digest.hexdigest()
        if obj.exists() and stamp.exists() and stamp.read_text() == key:
            return obj, False
        r = subprocess.run([*command, '-o', str(obj), str(unit)], cwd=unit.parent, capture_output=True, text=True, errors='replace')
        if r.returncode:
            obj.unlink(missing_ok=True)
            return f'{rel}:\n{(r.stdout + r.stderr)[-3000:]}', False
        stamp.write_text(key)
        return obj, True

    with ThreadPoolExecutor(JOBS) as pool:
        results = list(pool.map(build, units))
    failed = [r for r, _ in results if isinstance(r, str)]
    if failed:
        (BUILD / 'errors.txt').write_text('\n'.join(failed))
        sys.exit(f'{len(failed)} of {len(units)} units failed: build/errors.txt')
    built = sum(1 for _, b in results if b)
    print(f'{len(units)} units, {built} compiled')
    return [str(r) for r, _ in results]


def undname(names):
    """Demangles VC7 names with x64/names.txt, or llvm-undname for new ones (llvm-mingw has none, so Windows needs the
    file complete).
    """
    kept = X64_FUNCS / 'names.txt'
    known = dict(l.split('\t') for l in kept.read_text().splitlines()) if kept.exists() else {}
    if any(n not in known for n in names):
        for n in names:
            read = subprocess.run([tool('llvm-undname'), n], capture_output=True, text=True).stdout.splitlines()
            known[n] = next((l.strip() for l in read if l.strip() and not l.startswith('?')), None) or sys.exit(f'llvm-undname did not read {n}')
        kept.write_text(''.join(f'{n}\t{known[n]}\n' for n in sorted(known)), newline='\n')
    return [known[n] for n in names]


def alias_pairs():
    """(alias, target) pairs from Jet2's JSRF/aliases.asm, mangled and demangled."""
    text = (SHADOW / 'JSRF/aliases.asm').read_text(encoding='latin-1')
    pairs = re.findall(r'^ALIAS\s*<(\?[^>]+)>\s*=\s*<(\?[^>]+)>', text, re.M)   # C++ names only, the host has the C ones
    read = undname([n for pair in pairs for n in pair])
    return [(pairs[i], read[2 * i], read[2 * i + 1]) for i in range(len(pairs))]


def signature_key(text):
    """(qualified name, parameter count) of a demangled function."""
    depth, end = 0, text.rfind(')')
    if end < 0:
        return text, 0
    i = 0
    for i in range(end, -1, -1):
        depth += {')': 1, '(': -1}.get(text[i], 0)
        if depth == 0:
            break
    inside = text[i + 1:end].strip()
    count, depth = (0 if inside in ('', 'void') else 1), 0
    for c in inside:
        depth += {'<': 1, '(': 1, '>': -1, ')': -1}.get(c, 0)
        count += c == ',' and depth == 0
    return text[:i].split(' ')[-1], count


def virtual_aliases():
    """Writes build/src/MUSASHI/VirtualAlias_CLASS.cpp.

    The Xbox's linker folded identical functions, and Jet2 leaves some of them undefined (JSRF/aliases.asm). If one is
    a class's first virtual function, clang needs its definition to emit the vtable, so each gets one here that calls
    its alias. The other class is forward-declared because the two headers don't always go together.
    """
    def header_of(name):
        for h in sorted(SHADOW.rglob('*.hpp')):
            if re.search(r'^(?:struct|class)\s+%s\b[^;{]*\{' % name, h.read_text(encoding='latin-1'), re.M):
                return h
        sys.exit(f'no header defines {name}, which JSRF/aliases.asm has a virtual function of')

    for _, alias, target in alias_pairs():
        m = re.fullmatch(r'public: virtual (.+?) __stdcall (\w+)::(\w+)\((.*)\)', alias)
        if not m:
            continue
        result, owner, method, parameters = m.groups()
        other = re.search(r'(\w+)::(\w+)\(', target).group(1)
        parameters = [] if parameters == 'void' else [x.strip() for x in parameters.split(',')]
        named = ', '.join(f'{kind} a{i}' for i, kind in enumerate(parameters))
        passed = ', '.join(f'a{i}' for i in range(len(parameters)))
        text = '\n'.join([
            '// Made by build.py (virtual_aliases) from JSRF/aliases.asm.',
            f'#include "{Path(os.path.relpath(header_of(owner), SHADOW / "MUSASHI")).as_posix()}"',
            f'struct {other} {{ {result} {method}({", ".join(parameters)}); }};',
            f'{result} {owner}::{method}({named}) {{ return (({other} *)this)->{method}({passed}); }}', ''])
        to = SHADOW / f'MUSASHI/VirtualAlias_{owner}.cpp'
        if not to.exists() or to.read_text() != text:
            to.write_text(text)


def link(target, objs):
    """Compiles the host's units and links Jet2 into fetch.programs' folder."""
    sysroot = SYSROOTS[target]
    out = OUT / f'host-{target}{VARIANT}'
    out.mkdir(parents=True, exist_ok=True)
    clang = [compiler(target, 'clang++'), *target_flags(target), '-stdlib=libc++']
    common = [*clang, '-c', '-g', '-O2', '-fPIC', '-std=c++20', '-fms-extensions', '-fdeclspec', '-ffp-contract=off', '-w',
              '-ferror-limit=40', *([f'-DJET2_{VARIANT[1:].upper()}', f'-I{PORT / "tests"}'] if VARIANT else []), '-DNOMINMAX', f'-DJET2_VERSION="{(PORT / "VERSION").read_text().strip()}"',
              *online_defines(), *arm64_includes(target), f'-I{HOST / "posix"}', f'-I{HOST}',
              *([f'-I{sdl3.macos() / "include"}', f'-I{fetch.spirv_cross() / "include"}'] if target == DARWIN else []),
              *([f'-I{ANDROID_WORK / "sdl/include"}'] if target == ANDROID else []),
              *([f'-I{sdl3.windows() / "include"}', f'-I{fetch.HEADERS}'] if target == WINDOWS else [])]
    pictures = max(p.stat().st_mtime for p in (PORT / 'hd').glob('*.png'))   # compiled into textures.cpp
    headers = max(p.stat().st_mtime for p in [*HOST.glob('*.h'), *(HOST / 'posix').glob('*.h'), PORT / 'build.py', PORT / 'tools/fetch.py', PORT / 'VERSION'])   # VERSION is compiled in
    sources = sorted(HOST.glob('*.cpp')) + sorted((HOST / 'posix').glob('*.cpp'))
    if target == DARWIN:
        sources = sources + sorted(HOST.glob('*.mm'))   # gpu_vulkan.cpp is built too, for JSRF_RENDERER=vulkan

    def host_unit(src):
        # host/ and host/posix/ both have a window.cpp
        obj = out / (('posix_' if src.parent.name == 'posix' else '') + src.stem + '.o')
        if obj.exists() and obj.stat().st_mtime >= max(src.stat().st_mtime, headers, pictures if src.stem == 'textures' else 0):
            return obj
        if src.suffix == '.mm':
            # Xcode's clang. LLVM's uses objc_msgSendClass$ stubs, which only Apple's linker can make.
            r = subprocess.run(['xcrun', 'clang++', *common[1:], '-x', 'objective-c++', '-fobjc-arc', '-o', str(obj), str(src)],
                               capture_output=True, text=True, errors='replace')
        else:
            # these use Windows' own headers
            words = [w for w in common if w != f'-I{HOST / "posix"}'] if src.name in ('sys_windows.cpp', 'gpu_d3d11.cpp') else common
            r = subprocess.run([*words, '-o', str(obj), str(src)], capture_output=True, text=True, errors='replace')
        if r.returncode:
            obj.unlink(missing_ok=True)
            return src.name + ':\n' + (r.stdout + r.stderr)[-12000:]
        return obj

    with ThreadPoolExecutor(JOBS) as pool:
        results = list(pool.map(host_unit, sources))
    failed = [r for r in results if isinstance(r, str)]
    if failed:
        (BUILD / 'errors.txt').write_text('\n'.join(failed))
        if not os.environ.get('PARTIAL'):   # PARTIAL=1 links what compiled, to show what is missing
            sys.exit(f'{len(failed)} of {len(sources)} host units failed: build/errors.txt')
        print(f'{len(failed)} host units failed and are left out: ' + ' '.join(f.split(':')[0] for f in failed))
    hosts = [str(r) for r in results if not isinstance(r, str)]

    # CRI's common blocks from data_00269A40.asm as C arrays, twice the size to fit 64-bit pointers
    text = (SHADOW / 'CRI/data_00269A40.asm').read_text(encoding='latin-1')
    lines = [f'__attribute__((aligned(16))) char {name}[{int(size) * 2}];' for name, size in re.findall(r'^COMM\s+NEAR\s+_(\w+):BYTE:(\d+)', text, re.M)]
    (out / 'commons.c').write_text('\n'.join(lines) + '\n')
    r = subprocess.run([compiler(target, 'clang'), f'--target={target}', '-c', '-fPIC', '-o', str(out / 'commons.o'), str(out / 'commons.c')],
                       capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stderr[-3000:])

    # The first definition wins, so the host's units go first. malloc and free are wrapped so only the program's
    # objects use the host's (crt.cpp).
    folder = fetch.programs(SYSTEM[target])
    folder.mkdir(parents=True, exist_ok=True)
    exe = folder / (EXE or f'Jet2{VARIANT.replace("-", "_")}{".exe" if target == WINDOWS else ""}')
    mac = target == DARWIN
    if mac:
        # ld64 has no --allow-multiple-definition or --wrap. Make the game's symbols weak and rename malloc, free,
        # calloc and realloc to __wrap_ ourselves.
        (out / 'real.c').write_text('#include <stdlib.h>\n' + ''.join(
            f'{r} __real_{n}{a} {{ {"return " if r != "void" else ""}{n}{c}; }}\n' for r, n, a, c in (
                ('void *', 'malloc', '(size_t n)', '(n)'), ('void', 'free', '(void * p)', '(p)'),
                ('void *', 'calloc', '(size_t c, size_t n)', '(c, n)'), ('void *', 'realloc', '(void * p, size_t n)', '(p, n)'))))
        r = subprocess.run([tool('clang'), *target_flags(target), '-c', '-O2', '-o', str(out / 'real.o'), str(out / 'real.c')], capture_output=True, text=True)
        if r.returncode:
            sys.exit(r.stderr[-3000:])
        wrap = [f'--redefine-sym=_{n}=___wrap_{n}' for n in ('malloc', 'free', 'calloc', 'realloc')]
        (out / 'weak').mkdir(exist_ok=True)

        def prepared(obj, weak):
            to = out / 'weak' / (('g_' if weak else 'h_') + Path(obj).name)
            if not to.exists() or to.stat().st_mtime < Path(obj).stat().st_mtime:
                r = subprocess.run([tool('llvm-objcopy'), *(['--weaken'] if weak else []), *wrap, str(obj), str(to)], capture_output=True, text=True)
                if r.returncode:
                    sys.exit(f'{obj}: {r.stderr}')
            return str(to)

        with ThreadPoolExecutor(JOBS) as pool:
            hosts = list(pool.map(lambda o: prepared(o, False), hosts))
            objs = list(pool.map(lambda o: prepared(o, True), objs))
        commons = prepared(out / 'commons.o', True)
        # macOS only enables Game Mode for programs with a games Info.plist, embedded here as a section
        (out / 'Info.plist').write_text(f'''<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
	<key>CFBundleExecutable</key><string>Jet2</string>
	<key>CFBundleIdentifier</key><string>io.github.2jet2set.jet2</string>
	<key>CFBundleName</key><string>Jet2</string>
	<key>CFBundleVersion</key><string>{(PORT / "VERSION").read_text().strip()}</string>
	<key>LSApplicationCategoryType</key><string>public.app-category.action-games</string>
	<key>LSSupportsGameMode</key><true/>
	<key>GCSupportsGameMode</key><true/>
	<key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
''')
        link = [*clang, f'-Wl,-sectcreate,__TEXT,__info_plist,{out / "Info.plist"}', f'--ld-path={tool("ld64.lld")}', f'-Wl,-oso_prefix,{PORT}/', *os.environ.get('GAME_LDFLAGS', '').split(), *(['-fprofile-instr-generate'] if VARIANT == '-cover' else []), '-o', str(exe), '-Wl,--error-limit=0', '-Wl,-dead_strip_dylibs', '-Wl,-no_fixup_chains',   # structures are packed by 4,
																																																																																						  # which chained fixups can't
																																																																																						  # handle
                f'-L{sdl3.MACOS}', '-Wl,-rpath,@executable_path']
        spirv = fetch.spirv_cross() / 'lib'
        libs = ['-lSDL3', '-lm', *[str(spirv / f'libspirv-cross-{p}.a') for p in ('c', 'msl', 'hlsl', 'cpp', 'reflect', 'glsl', 'util', 'core')],
                *[a for f in ('Metal', 'QuartzCore', 'CoreGraphics', 'AppKit', 'IOKit', 'Foundation') for a in ('-framework', f)]]
        inputs = [*hosts, str(out / 'real.o'), commons, *objs]
        defsym = lambda name, to: f'-Wl,-alias,{to},{name}'
    elif target == ANDROID:
        # SDL's activity loads this library and only needs SDL_main. Hide everything else so names don't clash with
        # the system's.
        exe = out / 'libJet2.so'
        (out / 'exports.txt').write_text('{ global: SDL_main; Java_*; local: *; };\n')
        link = [*clang, '-shared', '-fuse-ld=lld', '-static-libstdc++', '-o', str(exe), '-Wl,-soname,libJet2.so', '-Wl,-z,defs', '-Wl,-Bsymbolic',
                '-Wl,-z,max-page-size=16384', '-Wl,--build-id', '-Wl,--allow-multiple-definition', '-Wl,--error-limit=0', '-Wl,--no-demangle',
                *[f'-Wl,--wrap={n}' for n in ('malloc', 'free', 'calloc', 'realloc')]]
        libs = [f'-Wl,--version-script={out / "exports.txt"}', f'-L{ANDROID_WORK / "sdl-build"}', '-lSDL3', '-llog', '-landroid', '-lm', '-ldl']
        inputs = [*hosts, str(out / 'commons.o'), *objs]
        defsym = lambda name, to: f'-Wl,--defsym={name}={to}'
    elif target == WINDOWS:
        link = [*windows_link(clang), '-o', str(exe), '-Wl,--stack,8388608', '-Wl,--error-limit=0', '-Wl,--no-demangle',
                f'-Wl,-Map={out / "jsrf.map"}', *[f'-Wl,--wrap={n}' for n in ('malloc', 'free', 'calloc', 'realloc')]]
        libs = WINDOWS_LIBS
        inputs = [*hosts, str(out / 'commons.o'), *objs, resources(out, 'Jet2', 'Jet2')]
        defsym = lambda name, to: f'-Wl,-Xlink=-alternatename:{name}={to}'
    else:
        # -rpath $ORIGIN: look for SDL3 next to the program first
        link = [*clang, '-fuse-ld=lld', '-static-libstdc++', '-o', str(exe), '-Wl,-rpath,$ORIGIN', '-Wl,--allow-multiple-definition', '-Wl,--error-limit=0', '-Wl,--no-demangle',
                *[f'-Wl,--wrap={n}' for n in ('malloc', 'free', 'calloc', 'realloc')]]
        libs = ['-lSDL3', '-lvulkan', '-lm']
        inputs = [*hosts, str(out / 'commons.o'), *objs]
        defsym = lambda name, to: f'-Wl,--defsym={name}={to}'

    def run_link(extra):
        rsp = out / 'link.rsp'
        rsp.write_text('\n'.join('"' + a.replace('\\', '/') + '"' for a in [*inputs, *extra]))
        return subprocess.run([*link, f'@{rsp}', *libs], capture_output=True, text=True, errors='replace')

    def undefined(r):
        if not mac:
            return sorted(set(re.findall(r'undefined symbol: (\S+)', r.stderr)))
        # ld64.lld prints demangled names, so match them to the mangled ones
        said = set(re.findall(r'undefined symbol: (.+)$', r.stderr, re.M))
        if not said:
            return []
        (out / 'objects.rsp').write_text('\n'.join('"' + a + '"' for a in inputs))
        names = sorted({l.split()[-1] for l in subprocess.run([tool('llvm-nm'), '-u', '-j', f'@{out / "objects.rsp"}'], capture_output=True,
                        text=True).stdout.splitlines() if l.strip() and not l.endswith(':')})
        read = subprocess.run([tool('llvm-cxxfilt'), '--strip-underscore'], input='\n'.join(names), capture_output=True, text=True).stdout.splitlines()
        return sorted({n for n, d in zip(names, read) if d in said or n.lstrip('_') in said})

    r = run_link([])
    missing = undefined(r)
    extra = []
    if missing:
        # link missing names to the functions Jet2 says they alias
        nm = subprocess.run([tool('llvm-nm'), '--defined-only', '-g', '-j', f'@{out / "link.rsp"}'], capture_output=True, text=True).stdout
        defined = sorted({l.strip() for l in nm.splitlines() if l.strip() and not l.endswith(':')})
        filt = lambda names: subprocess.run([tool('llvm-cxxfilt'), *(['--strip-underscore'] if mac else [])], input='\n'.join(names), capture_output=True, text=True).stdout.splitlines()
        by_key = {}
        for name, text in zip(defined, filt(defined)):
            if '(' in text:
                by_key.setdefault(signature_key(text), name)
        aliases = {signature_key(alias): signature_key(to) for _, alias, to in alias_pairs()}
        # constructors and destructors have two names (complete and base). Inline ones are only emitted as base.
        for name in missing:
            other = name.replace('C1E', 'C2E').replace('D1E', 'D2E')
            if other != name and other in defined:
                extra.append(defsym(name, other))
        # C names that alias a C++ function (NoOp)
        text = (SHADOW / 'JSRF/aliases.asm').read_text(encoding='latin-1')
        for c_name, to in re.findall(r'^ALIAS\s*<_(\w+)>\s*=\s*<(\?[^>]+)>', text, re.M):
            key = signature_key(undname([to])[0])
            c_name = '_' + c_name if mac else c_name   # Mach-O C names start with _
            if c_name in missing and key in by_key:
                extra.append(defsym(c_name, by_key[key]))
        for name, text in zip(missing, filt(missing)):
            if '(' in text and signature_key(text) in aliases and aliases[signature_key(text)] in by_key:
                extra.append(defsym(name, by_key[aliases[signature_key(text)]]))
        r = run_link(extra)
        missing = undefined(r)
    unknown = [n for n in missing if n.lstrip('_') != 'XGCompressRect']   # never called
    if unknown and not os.environ.get('PARTIAL'):
        sys.exit('nothing linked has: ' + ', '.join(unknown))
    if missing:
        # anything still missing gets a stub that logs its first call and returns 0 (host/stubs.cpp)
        lines = ['void HostStubCalled(const char * name);']
        for i, name in enumerate(missing):
            lines.append(f'long stub{i}(void) __asm__("{name}");\nlong stub{i}(void) {{ HostStubCalled("{name}"); return 0; }}')
        (out / 'missing.c').write_text('\n'.join(lines) + '\n')
        s = subprocess.run([compiler(target, 'clang'), f'--target={target}', '-c', '-fPIC', '-o', str(out / 'missing.o'), str(out / 'missing.c')],
                           capture_output=True, text=True)
        if s.returncode:
            sys.exit(s.stderr[-3000:])
        r = run_link([*extra, str(out / 'missing.o')])
    (out / f'link-{target}.log').write_text(r.stderr)
    (out / f'stubbed-{target}.txt').write_text('\n'.join(missing))
    if r.returncode:
        print('\n'.join(r.stderr.splitlines()[-40:]))
        sys.exit(1)
    # copy the HLSL compiler next to the program. Skip if unchanged, since overwriting it crashes a running game.
    def beside(src, to):
        if not to.exists() or (to.stat().st_size, int(to.stat().st_mtime)) != (src.stat().st_size, int(src.stat().st_mtime)):
            shutil.copy2(src, to)
    if mac:
        beside(Path(fetch.dxc()), folder / 'libdxcompiler.dylib')
    elif target == WINDOWS:
        beside(sdl3.WINDOWS / 'SDL3.dll', folder / 'SDL3.dll')
        beside(PORT / '.local/dxc-windows/dxcompiler.dll', folder / 'dxcompiler.dll')
    elif target != ANDROID:   # tools/android.py packs Android's
        beside(fetch.dxc_linux(), folder / 'libdxcompiler.so')
    print(f'linked {exe.relative_to(PORT)}, {len(extra)} aliases, {len(missing)} stubbed')
    if not VARIANT and not EXE:   # --exe builds only the game
        build_launcher(target, out, clang)
    if target == WINDOWS and (PORT / 'server/server.cpp').exists():
        # jet2-server.exe, if its source is here
        r = subprocess.run([*windows_link(clang), '-mconsole', '-O2', '-std=c++20', '-w', '-o', str(folder / 'jet2-server.exe'), str(PORT / 'server/server.cpp'),
                            str(HOST / 'monocypher.cpp'), '-lws2_32', '-lbcrypt', '-lwinpthread'], capture_output=True, text=True, errors='replace')
        if r.returncode:
            sys.exit('server:\n' + r.stderr[-6000:])


def windows_link(clang):
    """Link flags for a Windows program: static, no console, no symbols (tools/package.py keeps the map).
    host/posix/kernel.cpp defines functions with kernel32's names, and the libraries reach Windows' through __imp_.
    """
    return [*clang, '-fuse-ld=lld', '-static', '-Wl,-s', '-mwindows', '-rtlib=compiler-rt', '-unwindlib=libunwind', f'-resource-dir={SYSROOTS[WINDOWS] / "clang"}', '-Wl,--high-entropy-va', '-Wl,--allow-multiple-definition']


WINDOWS_LIBS = [f'-L{sdl3.WINDOWS}', '-Wl,-Bdynamic', '-lSDL3', '-Wl,-Bstatic', '-lws2_32', '-lbcrypt', '-lole32', '-lwinmm', '-lavrt', '-lntdll', '-luuid', '-lwinpthread']


def resources(out, name, description):
    """A program's icon, version and manifest (host/program.rc)."""
    version = (PORT / 'VERSION').read_text().strip()
    text = (HOST / 'program.rc').read_text()
    for word, value in (('NUMBERS', ', '.join([*re.findall(r'\d+', version), '0', '0', '0'][:4])), ('"VERSION"', f'"{version}"'), ('NAME', name), ('DESCRIPTION', description)):
        text = text.replace(word, value)
    (out / f'{name}.rc').write_text(text)
    res = out / f'{name}.res'
    r = subprocess.run([tool('llvm-rc') if fetch.EXE else str(SYSROOTS[WINDOWS] / 'bin/llvm-rc'), '/no-preprocess', '/I', str(HOST), f'/fo{res}', '--', str(out / f'{name}.rc')], capture_output=True, text=True)
    if r.returncode:
        sys.exit('program.rc:\n' + r.stdout[-3000:] + r.stderr[-3000:])
    return str(res)


def build_launcher(target, out, clang):
    """Builds the launcher."""
    mac = target == DARWIN
    folder = fetch.programs(SYSTEM[target])
    flags = [*clang, '-c', '-g', '-O2', '-fPIC', '-std=c++20', '-fms-extensions', '-fdeclspec', '-w', '-DNOMINMAX', '-DUNICODE',
             f'-DJET2_VERSION="{(PORT / "VERSION").read_text().strip()}"', *online_defines(), *arm64_includes(target), f'-I{HOST / "posix"}',
             f'-I{HOST}', *([f'-I{sdl3.MACOS / "include"}'] if mac else []),
             *([f'-I{ANDROID_WORK / "sdl/include"}', f'-I{ANDROID_WORK / "archive/include"}'] if target == ANDROID else []),
             *([f'-I{sdl3.WINDOWS / "include"}'] if target == WINDOWS else [])]
    objs = []
    for src in [PORT / 'launch/launcher.cpp', HOST / 'posix/kernel.cpp', HOST / 'posix/sys_posix.cpp', HOST / 'posix/sys_windows.cpp', HOST / 'pads.cpp', HOST / 'png.cpp', HOST / 'monocypher.cpp']:   # monocypher is for the Link
																																																		# page (host/vault.h)
        obj = out / f'launcher_{src.stem}.o'
        words = [w for w in flags if w != f'-I{HOST / "posix"}'] if src.name == 'sys_windows.cpp' else flags
        r = subprocess.run([*words, '-o', str(obj), str(src)], capture_output=True, text=True, errors='replace')
        if r.returncode:
            sys.exit(f'{src.name}:\n' + (r.stdout + r.stderr)[-6000:])
        objs.append(str(obj))
    if mac:
        link = [*clang, f'--ld-path={tool("ld64.lld")}', f'-Wl,-oso_prefix,{PORT}/', '-o', str(folder / 'launcher'), *objs, f'-L{sdl3.MACOS}',
                '-Wl,-rpath,@executable_path', '-Wl,-rpath,@executable_path/../Frameworks', '-lSDL3',
                '-framework', 'CoreFoundation']
    elif target == ANDROID:
        link = [*clang, '-shared', '-fuse-ld=lld', '-static-libstdc++', '-o', str(out / 'liblauncher.so'), '-Wl,-soname,liblauncher.so', '-Wl,-z,defs',
                '-Wl,-Bsymbolic', '-Wl,-z,max-page-size=16384', *objs, f'-Wl,--version-script={out / "exports.txt"}',
                f'-L{ANDROID_WORK / "sdl-build"}', '-lSDL3', f'-L{ANDROID_WORK / "archive/lib"}', '-larchive', '-llzma', '-lz', '-llog', '-landroid', '-lm']
    elif target == WINDOWS:
        link = [*windows_link(clang), '-o', str(folder / 'launcher.exe'), *objs, resources(out, 'launcher', 'Jet2 launcher'), *WINDOWS_LIBS]
    else:
        link = [*clang, '-fuse-ld=lld', '-static-libstdc++', '-o', str(folder / 'launcher'), *objs, "-Wl,-rpath,$ORIGIN", '-lSDL3', '-lpthread']
    r = subprocess.run(link, capture_output=True, text=True, errors='replace')
    if r.returncode:
        sys.exit('launcher:\n' + r.stderr[-6000:])
    print('linked launcher')


def main():
    parser = argparse.ArgumentParser(description='Builds the game and the launcher: this system\'s in the repository root, beside game, as in a release; another\'s in build/windows or build/linux.')
    parser.add_argument('--target', choices=sorted(SYSROOTS), default=DARWIN if MAC else WINDOWS, help='the system to build for (this one unless told)')
    parser.add_argument('--cover', action='store_true', help='Jet2_cover, the game with line coverage (LLVM_PROFILE_FILE)')
    parser.add_argument('--tests', action='store_true', help='Jet2_tests, the game with the switches of its tests (needs tests/)')
    parser.add_argument('--bounds', action='store_true', help='Jet2_bounds, the game saying each index past the end of a table')
    parser.add_argument('--exe', help='link the game to this name (Jet2_music.exe, on a Mac Jet2_music) and build nothing else: a test build beside a Jet2 that is running')
    args = parser.parse_args()
    global EXE, VARIANT, SHADOW
    OUT.mkdir(parents=True, exist_ok=True)
    if args.exe:
        EXE = args.exe
    if args.cover + args.bounds + args.tests > 1:
        sys.exit('--cover, --bounds or --tests, one at a time')
    if args.tests and not (PORT / 'tests').is_dir():
        sys.exit('tests/ is not in the public repository')
    VARIANT = '-cover' if args.cover else '-bounds' if args.bounds else '-tests' if args.tests else ''
    if args.bounds:
        SHADOW = BUILD / 'src-bounds'   # changed by size_externs
    fetch.llvm()
    fetch.headers()
    if args.target == WINDOWS:
        fetch.mingw()
    BUILD.mkdir(exist_ok=True)
    (BUILD / 'errors.txt').unlink(missing_ok=True)
    overlaid = sync_shadow()
    if overlaid:
        print(f'{len(overlaid)} files of src/')
    if args.bounds:
        size_externs()
    virtual_aliases()
    link(args.target, compile_game(args.target))


if __name__ == '__main__':
    main()
