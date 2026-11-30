"""Builds the PC port: the game, MUSASHI and CRI objects of the last real link (tools/truth.py), compiled by VC7, and
the host layer in port/host in place of the Xbox libraries, linked with the current MSVC linker into port/build/jsrf.exe.
A library function the host does not define yet gets a stub that reports its first call.

port/src holds the port's own versions of files of Jet2's src, at the same paths. The tree is copied to port/build/src
with them laid over it; each unit that is one of them or includes one is compiled there by VC7 with the flags the
real link uses, and its object stands in for the real link's."""
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

PORT = Path(__file__).resolve().parent
ROOT = PORT.parent
BUILD = PORT / 'build'
HOST = PORT / 'host'
OVERLAY = PORT / 'src'
SHADOW = BUILD / 'src'
VC7 = ROOT / '.local/xdk/4361/vc7'
XDK_INCLUDE = ROOT / '.local/xdk/4361/include'
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', re.M)
COMPILE_FLAGS = re.compile(r'^[ \t]*//[ \t]*CompileFlags:[ \t]*(.+?)[ \t]*$', re.M)
VS = Path(r'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools')
VCVARS = VS / r'VC\Auxiliary\Build\vcvarsall.bat'


def msvc_env():
    out = subprocess.run(f'"{VCVARS}" x86 >nul && set', shell=True, capture_output=True, text=True).stdout
    env = dict(l.split('=', 1) for l in out.splitlines() if '=' in l)
    for name in ('LINK', 'CL'):
        env.pop(name, None)
    return env


def run(env, args, **kw):
    path = next(v for k, v in env.items() if k.upper() == 'PATH')
    exe = shutil.which(args[0], path=path)
    return subprocess.run([exe, *args[1:]], env=env, capture_output=True, text=True, errors='replace', **kw)


def sync_shadow():
    """port/build/src: Jet2's src with port/src over it. Returns the overlaid paths, relative."""
    overlaid = {p.relative_to(OVERLAY).as_posix() for p in OVERLAY.rglob('*') if p.is_file()} if OVERLAY.exists() else set()
    # PORT_SKIP=JSRF/Player/,...: leave those of port/src out, while they are being changed
    skip = [x for x in os.environ.get('PORT_SKIP', '').split(',') if x]
    overlaid = {rel for rel in overlaid if not any(rel.startswith(x) for x in skip)}
    for base in (ROOT / 'src', OVERLAY):
        if not base.exists():
            continue
        for path in base.rglob('*'):
            if not path.is_file():
                continue
            rel = path.relative_to(base).as_posix()
            if base != OVERLAY and rel in overlaid or base == OVERLAY and rel not in overlaid:
                continue
            to = SHADOW / rel
            if to.exists() and to.stat().st_size == path.stat().st_size and to.stat().st_mtime >= path.stat().st_mtime:
                continue
            to.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(path, to)
    # a file taken out of port/src goes back to Jet2's
    for path in SHADOW.rglob('*'):
        rel = path.relative_to(SHADOW).as_posix()
        original = ROOT / 'src' / rel
        if path.is_file() and rel not in overlaid and original.exists() and path.read_bytes() != original.read_bytes():
            shutil.copy2(original, path)
    return overlaid


def closure(path, seen):
    """path and every file it includes by a quoted name, under the shadow tree."""
    if path in seen or not path.is_file():
        return seen
    seen.add(path)
    for name in INCLUDE.findall(path.read_text(encoding='utf-8', errors='replace')):
        closure((path.parent / name).resolve(), seen)
    return seen


def compile_overlay(overlaid):
    """Compiles the units the overlay touches. Returns {object name of the real link: our object}."""
    if not overlaid:
        return {}
    touched = {(SHADOW / rel).resolve() for rel in overlaid}
    out = BUILD / 'obj'
    out.mkdir(exist_ok=True)
    env = dict(os.environ, INCLUDE=str(XDK_INCLUDE), TMP=str(out), TEMP=str(out))
    env.pop('CL', None)
    objects = {}
    for unit in sorted(list(SHADOW.rglob('*.cpp')) + list(SHADOW.rglob('*.c'))):
        rel = unit.relative_to(SHADOW).as_posix()
        if not rel.startswith(('JSRF/', 'MUSASHI/', 'CRI/')):
            continue
        files = closure(unit.resolve(), set())
        if not files & touched:
            continue
        text = unit.read_text(encoding='utf-8', errors='replace')
        m = COMPILE_FLAGS.search('\n'.join(text.splitlines()[:20]))
        flags = m.group(1).split() if m else (['/Ogityb1', '/GF', '/GX', '/Gy'] if unit.suffix == '.cpp' else ['/O1giy', '/Gy'])
        digest = hashlib.sha256(json.dumps(flags).encode())
        for f in sorted(files):
            digest.update(str(f).encode()); digest.update(f.read_bytes())
        name = rel.replace('/', '__') + '.obj'
        obj = out / name
        stamp = obj.with_suffix('.key')
        key = digest.hexdigest()
        if not (obj.exists() and stamp.exists() and stamp.read_text() == key):
            r = subprocess.run([str(VC7 / 'CL.Exe'), '/nologo', '/c', '/W3', '/wd4103', *flags, f'/Fo{obj}', str(unit)],
                               cwd=unit.parent, env=env, capture_output=True, text=True, errors='replace')
            if r.returncode:
                sys.exit(f'{rel}:\n{r.stdout[-3000:]}')
            stamp.write_text(key)
        objects[name] = str(obj)
    return objects


def game_objects():
    keep = []
    for line in (ROOT / '.local/build/truth/t.rsp').read_text().splitlines():
        line = line.strip().strip('"')
        name = Path(line).name
        if line.endswith('.obj') and name.startswith(('JSRF__', 'MUSASHI__', 'CRI__', 'XDK__Uuid__')):
            keep.append(line)
    return keep


def stub_args(name):
    """The bytes a stub pops: stdcall and fastcall names say it."""
    if name[0] in '_@':
        m = re.search(r'@(\d+)$', name)
        if m:
            n = int(m.group(1))
            return max(n - 8, 0) if name[0] == '@' else n
    return 0


def write_stubs(names):
    lines = ['.686', '.model flat', 'extern _HostStubCalled@4:near']
    data, code = [], []
    for i, n in enumerate(sorted(names)):
        raw = n.encode() + b'\0'
        for k in range(0, len(raw), 16):
            data.append((f's{i} ' if k == 0 else '    ') + 'db ' + ','.join(f'0{b:x}h' for b in raw[k:k + 16]))
        code += [f'public {n}', f'{n} label near', f' push offset s{i}', ' call _HostStubCalled@4', ' xor eax, eax',
                 f' ret {stub_args(n)}']
    src = BUILD / 'autostubs.asm'
    src.write_text('\n'.join(lines + ['.data'] + data + ['.code'] + code + ['end']) + '\n')
    return src


def main():
    env = msvc_env()
    BUILD.mkdir(exist_ok=True)
    ours = compile_overlay(sync_shadow())
    real = game_objects()
    objs = [ours.get(Path(o).name, o) for o in real]
    objs += [o for name, o in sorted(ours.items()) if name not in {Path(r).name for r in real}]   # units the port adds
    if ours:
        print(f'{len(ours)} units of port/src')
    hosts = []
    headers = max((p.stat().st_mtime for p in HOST.glob('*.h')), default=0)
    for src in sorted(HOST.glob('*.cpp')):
        obj = BUILD / (src.stem + '.obj')
        if not obj.exists() or obj.stat().st_mtime < max(src.stat().st_mtime, headers):
            r = run(env, ['cl', '/nologo', '/c', '/O2', '/MT', '/EHsc', '/W3', '/Zi', '/std:c++20', '/arch:SSE2',
                          '/DWIN32_LEAN_AND_MEAN', '/DNOMINMAX', '/D_CRT_SECURE_NO_WARNINGS', f'/Fo{obj}',
                          f'/Fd{BUILD / "host.pdb"}', str(src)])
            if r.returncode:
                print(r.stdout)
                obj.unlink(missing_ok=True)
                sys.exit(1)
        hosts.append(str(obj))
    for src in sorted(HOST.glob('*.asm')):
        obj = BUILD / (src.stem + '_asm.obj')
        r = run(env, ['ml', '/nologo', '/c', '/coff', '/Cx', f'/Fo{obj}', str(src)], cwd=BUILD)
        if r.returncode:
            sys.exit(r.stdout[-3000:])
        hosts.append(str(obj))
    libs = ['libcmt.lib', 'libcpmt.lib', 'libvcruntime.lib', 'libucrt.lib', 'legacy_stdio_definitions.lib',
            'kernel32.lib', 'user32.lib', 'gdi32.lib', 'ole32.lib', 'winmm.lib', 'd3d11.lib', 'dxgi.lib',
            'd3dcompiler.lib', 'ntdll.lib', 'xaudio2.lib', 'dbghelp.lib', 'advapi32.lib']
    args = ['/nologo', '/machine:x86', '/subsystem:console', '/safeseh:no', '/incremental:no', '/force:multiple',
            '/largeaddressaware', '/dynamicbase:no', '/debug', *[f'/nodefaultlib:{n}' for n in ('libc.lib', 'libcp.lib', 'xapilib.lib', 'xboxkrnl.lib',
            'd3d8.lib', 'd3dx8.lib', 'dsound.lib', 'xgraphics.lib', 'xbdm.lib', 'uuid.lib', 'oldnames.lib')], '/ignore:4006,4088,4075,4099,4217,4286', '/nxcompat:no',
            f'/out:{BUILD / "jsrf.exe"}', f'/map:{BUILD / "jsrf.map"}', *hosts, *objs, *libs]

    def link(extra):
        rsp = BUILD / 'link.rsp'
        rsp.write_text('\n'.join(subprocess.list2cmdline([a]) for a in args + extra))
        return run(env, ['link', '@' + str(rsp)], cwd=BUILD)

    stubs_obj = BUILD / 'autostubs.obj'
    r = link([])
    missing = set()
    for line in r.stdout.splitlines():
        m = re.search(r'unresolved external symbol (?:"[^"]*" \((\S+?)\)|(\S+))(?: referenced|$)', line)
        if m:
            missing.add(m.group(1) or m.group(2))
    if missing:
        src = write_stubs(missing)
        a = run(env, ['ml', '/nologo', '/c', '/coff', '/Cx', f'/Fo{stubs_obj}', str(src)], cwd=BUILD)
        if a.returncode:
            sys.exit(a.stdout[-3000:])
        r = link([str(stubs_obj)])
    (BUILD / 'link.log').write_text(r.stdout)
    (BUILD / 'stubbed.txt').write_text('\n'.join(sorted(missing)))
    if r.returncode:
        print('\n'.join(r.stdout.splitlines()[-40:]))
        sys.exit(1)
    print(f'linked, {len(missing)} stubbed')
    r = run(env, ['cl', '/nologo', '/O2', '/MT', '/EHsc', '/W3', '/std:c++20', '/DUNICODE', f'/Fo{BUILD / "launcher.obj"}',
                  f'/Fe{BUILD / "launcher.exe"}', str(PORT / 'launcher/launcher.cpp'), '/link', '/subsystem:windows',
                  '/manifest:embed', 'user32.lib', 'gdi32.lib'])
    if r.returncode:
        sys.exit(r.stdout[-3000:])


if __name__ == '__main__':
    main()
