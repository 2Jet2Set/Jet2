#!/usr/bin/env python3
"""Compile the source tree with the original compiler and verify every claimed function.

Every src/**/*.cpp, src/**/*.c and src/**/*.asm is one translation unit. C and C++ are compiled with the pinned
VC7 compiler (config/project.json: /Ogityb1 /GF /GX /Gy for C++, /O1giy for C; a unit may
override with a `// CompileFlags: ...` comment in its first 20 lines). JSRF was built
without link-time code generation, so each function's bytes depend only on its own
translation unit; the link only says what lies where.

A unit with `// Include: dsp` in its first 20 lines includes programs for the audio processor's DSPs: an
`#include "NAME.h"` in the braces of an array's definition names the DSP56300 source NAME.asm beside the unit, which
tools/dsp56k.py assembles into the folder `dsp` of the build drive, and the compiler gets that folder as an include
directory. Such a source is no unit of its own.

A .asm unit is code that was assembly in the original (CRT string routines and the like).
It is assembled with MASM (paths.ML, `ml /c /coff /Cx`) into a COFF object and verified
exactly like a compiled unit. The claim comments use the assembler's comment character:

    ; Address: 0x0017CEC0
    ; Status: matching
    ; Symbol: _memmove       (optional)
    ; CompileFlags: /c /coff /Cx /Zm      (optional, first 20 lines; replaces the defaults)

Claims are comments directly above a definition:

    // Address: 0x0007BC10
    // Status: matching          (or nonmatching / unimplemented)
    // Symbol: ??0CActSequence@@QAE@PAUCActBase@@W4eACTID@@W4eACTFLAG@@@Z   (optional)

A whole-tree run links the objects after compiling them (tools/link.py), and the link's
map names each claimed function: the symbol of the unit's own object at the claimed
address. `// Symbol:` names it where the map cannot: a function whose body the linker
keeps in another copy, so that no name of its object is at the claimed address. A run
of some units reads the map of the last whole-tree run; a test tree brings its own
(--map).

Comparison, our object against the XBE at the claimed address, byte for byte except
relocated dwords. Each relocation must refer to the same thing as the original
operand:
  - a code symbol with a known address: another claim in the object, a symbol in a
    section whose base is already known, an absolute CRT symbol, or for an undefined
    external the address the link's map gives its name;
  - a symbol defined in this object (initialized data, literals such as __real@ and
    strings, compiler-generated handlers in .text$x, unwind data in .xdata$x,
    vtables): verified recursively by content at the original operand address, with
    their own relocations checked the same way. The first such reference pins that
    section's original base, which every later reference must agree with;
  - file-local uninitialized storage: accepted with a note (no content to verify).
Anything else is unresolved and fails the claim. Conversely, a dword the original
relocates (a vtable or another symbol of the map at that value, AddressEvidence) that
our object leaves unrelocated fails the claim: a hard-coded address. Trailing int3/nop padding is
ignored; a function shorter than the original fails.

Results per claim: match, nonmatch (first difference), error (compile/lookup). A
`nonmatching` claim stays `skipped`, but its row gets an informational `probe` (`match`,
or `differs at ...`), shown by --unit-report and --diff; it never changes the counts.
The tree passes when every `matching` claim matches and every unit compiles;
Compiler warnings are reported, not errors: the original code has its own defects
(e.g. reads of uninitialized locals) that matching source must reproduce.
Report: <LOCAL>/build/verify/match/report.json (rows sorted by address, then name); a run
restricted to some units writes report-partial.json instead, so the whole-tree report
that truth.py reads is only replaced by a whole-tree run.

    python tools/match.py                      whole tree
    python tools/match.py ActSequence          units whose path contains the text
    python tools/match.py --unit-report Action.cpp   one unit: one line per claim
    python tools/match.py --diff               side-by-side disassembly for nonmatches
    python tools/match.py --all-claims         verify nonmatching/unimplemented claims too
    python tools/match.py --compose OUT.xbe    original + matched bytes; must hash equal
    python tools/match.py --map FILE           names from this map instead (test trees)
    python tools/match.py --extra-flags /G6    flag experiment: appended to every unit's flags
"""
import argparse
import bisect
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

from capstone import Cs, CS_ARCH_X86, CS_MODE_32

sys.path.insert(0, str(Path(__file__).resolve().parent))
import paths  # noqa: E402
import coff  # noqa: E402
import link  # noqa: E402
import dsp56k  # noqa: E402
from binary import Image  # noqa: E402

ROOT = paths.ROOT
# C4103 (pack) is spurious with #pragma bss_seg on this compiler build.
WARN_FLAGS = ['/W3', '/wd4103']
DEFAULT_FLAGS = {'.cpp': paths.CONFIG['compiler']['flags_cpp'].split(),
                 '.c': paths.CONFIG['compiler']['flags_c'].split(),
                 '.asm': ['/c', '/coff', '/Cx']}
# What the game's project adds to every C and C++ unit under src/JSRF, whatever else the unit sets.
GAME_FLAGS = paths.CONFIG['compiler']['flags_game'].split()
# Absolute symbols the CRT defines; a relocation against them carries the value itself.
KNOWN_ABSOLUTE = {'__tls_array': 4, '__except_list': 0}
DATA_START = 0x18CB40   # below this an address note means code
CLAIM = re.compile(r'^[ \t]*(?://|;)[ \t]*Address:[ \t]*(0x[0-9A-Fa-f]+)[ \t]*$', re.M)
STATUS = re.compile(r'^[ \t]*(?://|;)[ \t]*Status:[ \t]*(matching|nonmatching|unimplemented)\b', re.M)
DEFINES = re.compile(r'((?:\w+::)*~?\w+)\s*\(')   # the name a definition gives, up to its parameter list
SYMBOL = re.compile(r'^[ \t]*(?://|;)[ \t]*Symbol:[ \t]*(\S+)', re.M)
FLAGS = re.compile(r'^[ \t]*(?://|;)[ \t]*CompileFlags:[ \t]*(.+?)[ \t]*$', re.M)
PCH = re.compile(r'^[ \t]*//[ \t]*Pch:[ \t]*(\S+)[ \t]*$', re.M)   # a header compiled first, as a precompiled header
DSP_INCLUDE = re.compile(r'^[ \t]*//[ \t]*Include:[ \t]*dsp[ \t]*$', re.M)   # the unit includes assembled DSP programs
DSP_TABLE = re.compile(r'=\s*\{\s*#include[ \t]+"(\w+)\.h"\s*\};')
PADDING = (0xCC, 0x90)
MAX_DATA_COMPARE = 4096
MAX_DEPTH = 16   # throw info -> copy constructors -> unwind data reaches depth 9


class ToolError(Exception):
    pass


# --- units and claims ---------------------------------------------------------------

def dsp_sources(folder):
    """The DSP56300 sources in a folder: those a unit beside them includes assembled."""
    out = set()
    for path in sorted(list(folder.glob('*.cpp')) + list(folder.glob('*.c'))):
        text = path.read_text(encoding='utf-8', errors='replace')
        if DSP_INCLUDE.search('\n'.join(text.splitlines()[:20])):
            out |= {folder / f'{name}.asm' for name in DSP_TABLE.findall(text)}
    return out


def collect_units(src, patterns):
    units = []
    dsp = {}
    for path in sorted(list(src.rglob('*.cpp')) + list(src.rglob('*.c')) + list(src.rglob('*.asm'))):
        rel = path.relative_to(src).as_posix()
        if patterns and not any(p in rel for p in patterns):
            continue
        if path.suffix.lower() == '.asm':
            if path.parent not in dsp:
                dsp[path.parent] = dsp_sources(path.parent)
            if path in dsp[path.parent]:
                continue
        text = path.read_text(encoding='utf-8', errors='replace')
        head = '\n'.join(text.splitlines()[:20])
        m = FLAGS.search(head)
        flags = m.group(1).split() if m else list(DEFAULT_FLAGS[path.suffix.lower()])
        if rel.startswith('JSRF/') and path.suffix.lower() != '.asm':
            flags += GAME_FLAGS
        h = PCH.search(head)
        units.append({'file': path, 'rel': rel, 'flags': flags, 'pch': h.group(1) if h else None, 'text': text,
                      'dsp': bool(DSP_INCLUDE.search(head)), 'claims': parse_claims(text, rel)})
    return units


def parse_claims(text, rel):
    claims = []
    lines = text.splitlines()
    for i, line in enumerate(lines):
        m = CLAIM.match(line)
        if not m:
            continue
        status, symbol = None, None
        for j in range(i + 1, min(i + 4, len(lines))):
            s = STATUS.match(lines[j])
            if s:
                status = s.group(1)
            y = SYMBOL.match(lines[j])
            if y:
                symbol = y.group(1)
        if status is None:
            continue   # an address note on data, or an incomplete annotation
        j = i + 1
        while j < len(lines) and lines[j].lstrip().startswith(('//', ';')):
            j += 1
        d = DEFINES.search(' '.join(lines[j:j + 3]))
        claims.append({'address': int(m.group(1), 16), 'status': status, 'symbol': symbol,
                       'line': i + 1, 'unit': rel, 'defines': d.group(1) if d else None})
    return claims


def parse_data_notes(text):
    '''The `// Address:` lines with no status: data definitions, each checked against the original.'''
    notes = []
    lines = text.splitlines()
    for i, line in enumerate(lines):
        m = CLAIM.match(line)
        if not m or int(m.group(1), 16) < DATA_START:
            continue
        if line.lstrip().startswith(';'):
            # assembly: the decorated name is on the next line
            pin = SYMBOL.match(lines[i + 1]) if i + 1 < len(lines) else None
            d = pin and re.match(r'^(?:\?|_)(\w+)', pin.group(1))
            if d:
                notes.append({'address': int(m.group(1), 16), 'name': d.group(1), 'owner': None, 'line': i + 1})
            continue
        j = i + 1
        while j < len(lines) and lines[j].lstrip().startswith('//'):
            j += 1
        if j >= len(lines) or any(STATUS.match(l) for l in lines[i + 1:j]):
            continue
        # a definition a macro writes names its symbol in a pin
        pin = next((SYMBOL.match(l) for l in lines[i + 1:j] if SYMBOL.match(l)), None)
        d = pin and re.match(r'^(?:\?|_)(\w+)', pin.group(1))
        if d:
            notes.append({'address': int(m.group(1), 16), 'name': d.group(1), 'owner': None, 'line': i + 1, 'symbol': pin.group(1)})
            continue
        decl = re.sub(r'__declspec\(\s*\w+(?:\(\d+\))?\s*\)\s*', '', lines[j])
        d = re.match(r'^[^=;]*?\(\s*(?:__(?:cdecl|stdcall|fastcall)\s+)?(?:\w+::)?\*\s*(?:const\s+)?(?:\w+::)*(\w+)\s*(?:\[[^\]]*\]\s*)*\)\s*\(', decl) or \
            re.match(r'^[^=;(]*?\b(\w+)\s*(?:\[[^\]]*\]\s*)*(?:=|;|$)', decl)
        if d:
            owner = re.search(r'\b(\w+)::' + d.group(1) + r'\b', lines[j])
            notes.append({'address': int(m.group(1), 16), 'name': d.group(1), 'owner': owner.group(1) if owner else None, 'line': i + 1})
    return notes


def note_pattern(note):
    '''The symbol of a data note: the pinned decorated name, or the one its declarator gives.'''
    if note.get('symbol'):
        return re.compile('^' + re.escape(note['symbol']) + '$')
    return data_symbol_pattern(note['name'], note['owner'])


def data_symbol_pattern(name, owner=None):
    if owner:
        return re.compile(r'^\?' + name + r'@' + owner + r'@(?:\w+@)*@[0-3].*$')
    return re.compile(r'^(?:_' + name + r'|\?' + name + r'@(?:\w+@)*@[0-3].*)$')


# --- compiling ----------------------------------------------------------------------

def _tool_fingerprint(vc=None, asm=False):
    digest = hashlib.sha256(b'jsrf-match-v3')   # v3: compiled from the build drive
    digest.update(DRIVE_TMP.encode())           # the TMP folder's name moves the front end's heap
    if asm:
        digest.update(b'masm'); digest.update(paths.ML.read_bytes())
        return digest.hexdigest()
    for p in sorted((vc or paths.VC7).glob('*')):
        if p.is_file():
            digest.update(p.name.encode()); digest.update(p.read_bytes())
    return digest.hexdigest()


def _header_fingerprint(src):
    digest = hashlib.sha256()
    for p in sorted(list(src.rglob('*.h')) + list(src.rglob('*.hpp')) + list(src.rglob('*.flt')) + list(src.rglob('*.idx'))):   # included data tables too
        digest.update(p.as_posix().encode()); digest.update(p.read_bytes())
    return digest.hexdigest()


def _unit_key(unit, tool_fp, header_fp):
    digest = hashlib.sha256(tool_fp.encode())
    digest.update(header_fp.encode())
    digest.update(str(paths.XDK_INCLUDE).encode())   # system include path: objects built without it are not reused
    digest.update(json.dumps(unit['flags'] + WARN_FLAGS).encode())
    if unit.get('extra'):   # flag experiments never share cache entries with plain runs
        digest.update(('extra:' + json.dumps(unit['extra'])).encode())
    digest.update(unit['rel'].encode())
    digest.update(unit['text'].encode('utf-8', 'replace'))
    for table in unit.get('tables', ()):
        digest.update(table.read_bytes())
    return digest.hexdigest()


# The build drive. The front end keeps some lists in the order of its heap, and the lengths of the paths it is
# given (its own, the include path, the source, the working directory, TMP) move that order: CSoundSystem's
# adjustor thunks come out in the original's order or the other by those lengths alone. So the compiler sees
# every path on a drive letter mapped onto <BUILD>/drive (the junctions src and local, and the TMP folder), the
# same length in every checkout; the letter, the environment and the object path do not matter. The TMP
# folder's name is the one free length. Renames in the unit's headers move the heap too and with it the lengths
# that work: this name is in the middle of a run of them (82 to 97 characters).
DRIVE_TMP = 'temporary-files-in-order-of-source' + '-' * 55
_DRIVE = None


def _drive_letters_in_use():
    if os.name == 'nt':
        import ctypes
        mask = ctypes.windll.kernel32.GetLogicalDrives()
        return {chr(ord('A') + i) for i in range(26) if mask >> i & 1}
    return {p.name[0].upper() for p in (paths.WINEPREFIX / 'dosdevices').glob('?:')}


def _link(link, target):
    """A junction (a symbolic link outside Windows) at link to the folder target; an old one is replaced."""
    if os.path.lexists(link):
        if os.path.islink(link) or (os.name == 'nt' and os.path.isjunction(link)):
            if os.path.normcase(os.path.realpath(link)) == os.path.normcase(os.path.realpath(target)):
                return
            os.unlink(link) if os.path.islink(link) else os.rmdir(link)   # removes the link, not what it points to
        else:
            raise ToolError(f'{link} is in the way of the build drive')
    if os.name == 'nt':
        import _winapi
        _winapi.CreateJunction(str(target), str(link))
    else:
        os.symlink(target, link)


def build_drive():
    """The letter of the build drive, mapped on first use (`subst` on Windows, a dosdevices link under Wine)."""
    global _DRIVE
    if _DRIVE:
        return _DRIVE
    folder = paths.BUILD / 'drive'
    (folder / DRIVE_TMP).mkdir(parents=True, exist_ok=True)
    _link(folder / 'src', ROOT / 'src')
    _link(folder / 'local', paths.LOCAL)
    for _ in range(3):
        if os.name == 'nt':
            maps = {}
            for line in subprocess.run(['subst'], capture_output=True, text=True).stdout.splitlines():
                m = re.match(r'^([A-Z]):\\: => (.+)$', line.strip())
                if m:
                    maps[m.group(1)] = m.group(2)
        else:
            maps = {p.name[0].upper(): os.readlink(p) for p in (paths.WINEPREFIX / 'dosdevices').glob('?:')}
        for letter, target in maps.items():
            if os.path.normcase(os.path.realpath(target)) == os.path.normcase(os.path.realpath(folder)):
                _DRIVE = letter + ':'
                return _DRIVE
        free = [c for c in 'ZYXWVUTSRQPONMLKJIHGFED' if c not in _drive_letters_in_use() | set(maps)]
        if not free:
            raise ToolError('no free drive letter for the build drive')
        if os.name == 'nt':
            subprocess.run(['subst', free[0] + ':', str(folder)], capture_output=True)
        else:
            try:
                os.symlink(folder, paths.WINEPREFIX / 'dosdevices' / (free[0].lower() + ':'))
            except FileExistsError:
                pass
    raise ToolError(f'could not map a drive letter onto {folder}')


def drive_path(path):
    """path as the compiler sees it: on the build drive if it lies in the tree or under LOCAL, else as it is."""
    path = Path(path)
    for name, base in (('src', ROOT / 'src'), ('local', paths.LOCAL)):
        try:
            rel = path.relative_to(base)
        except ValueError:
            continue
        return '\\'.join([build_drive(), name, *rel.parts])
    return str(path)


def run_cl(args, cwd, vc=None):
    cl = drive_path((vc / 'CL.Exe') if vc else paths.CL)
    if os.name == 'nt':
        command = [cl, *args]
        env = dict(os.environ)
    else:
        command = [str(paths.WINE), cl, *args]
        env = dict(os.environ, WINEPREFIX=str(paths.WINEPREFIX), WINEDEBUG='-all', WINEDLLOVERRIDES='mscoree,mshtml=')
    env['INCLUDE'] = drive_path(paths.XDK_INCLUDE)   # the XDK's system headers (<vector>, <string>, ...)
    env.pop('CL', None); env.pop('_CL_', None)
    # CL writes uniquely named intermediate files to TMP on every run. The drive folder is under <LOCAL>/build,
    # which is excluded from Defender scanning: in the user's temp folder the kernel's per-name caches grew
    # during long batches of compiles (measured: about 1 GB per hour).
    env['TMP'] = env['TEMP'] = build_drive() + '\\' + DRIVE_TMP
    result = subprocess.run(command, cwd=drive_path(cwd) if os.name == 'nt' else cwd, env=env, capture_output=True,
                            text=True, encoding='utf-8', errors='replace', timeout=600)
    text = result.stdout + result.stderr
    for name, base in (('src', ROOT / 'src'), ('local', paths.LOCAL)):   # messages name the real files
        text = re.sub(re.escape(build_drive() + '\\' + name), lambda m: str(base), text, flags=re.I)
    return result.returncode, text


def run_ml(args, cwd):
    """Run MASM (paths.ML) the way run_cl runs the compiler; include path is the unit's own directory."""
    command = [str(paths.ML), *args] if os.name == 'nt' else [str(paths.WINE), str(paths.ML), *args]
    env = dict(os.environ)
    if os.name != 'nt':
        env.update(WINEPREFIX=str(paths.WINEPREFIX), WINEDEBUG='-all', WINEDLLOVERRIDES='mscoree,mshtml=')
    for var in ('INCLUDE', 'ML', 'LIB'):
        env.pop(var, None)
    build_drive()
    env['TMP'] = env['TEMP'] = str(paths.BUILD / 'drive' / DRIVE_TMP)
    result = subprocess.run(command, cwd=cwd, env=env, capture_output=True, text=True,
                            encoding='utf-8', errors='replace', timeout=600)
    return result.returncode, result.stdout + result.stderr


def dsp_tables(unit):
    """Assembles the DSP programs a unit with `// Include: dsp` includes, each into NAME.h, eight words to a line.
    Returns the files."""
    where = paths.BUILD / 'drive' / 'dsp'
    where.mkdir(parents=True, exist_ok=True)
    out = []
    for name in DSP_TABLE.findall(unit['text']):
        try:
            text = dsp56k.c_items(dsp56k.Program(unit['file'].parent / f'{name}.asm').assemble())
        except dsp56k.AsmError as e:
            raise ToolError(f'{unit["rel"]}: {e}') from None
        path = where / f'{name}.h'
        if not path.is_file() or path.read_text(encoding='ascii') != text:
            path.write_text(text, encoding='ascii', newline='\n')
        out.append(path)
    return out


def pch_flags(unit, vc):
    """A unit with `// Pch: HEADER` (first 20 lines) is built as a library made with a precompiled header was:
    HEADER is compiled first (/Yc) and the unit uses it (/Yu), so the unit's first include is HEADER. Measured
    effect: the unit's uninitialized data comes out in the reverse of its definition order instead of by a hash
    of the names. Returns the compiler's exit code and output for HEADER, and the flags for the unit. The stub
    and the precompiled header lie on the build drive, so their paths are the same length in every checkout."""
    if not unit.get('pch'):
        return 0, '', []
    rel = unit['rel'].replace('/', '__')
    where = paths.BUILD / 'drive' / 'pch' / rel
    where.mkdir(parents=True, exist_ok=True)
    stub = 'stub' + unit['file'].suffix
    (where / stub).write_text(f'#include "{unit["pch"]}"\n', encoding='utf-8')
    there = '\\'.join([build_drive(), 'pch', rel])
    pch = there + '\\unit.pch'
    code, text = run_cl(['/nologo', '/c', *WARN_FLAGS, *unit['flags'], f'/I{drive_path(unit["file"].parent)}',
                         f'/Yc{unit["pch"]}', f'/Fp{pch}', f'/Fo{where / "stub.obj"}', there + '\\' + stub],
                        unit['file'].parent, vc)
    return code, text, [f'/Yu{unit["pch"]}', f'/Fp{pch}']


def compile_units(units, src, out, cache):
    out.mkdir(parents=True, exist_ok=True)
    tool_fps = {}
    header_fp = _header_fingerprint(src)
    for unit in units:
        obj = out / (unit['rel'].replace('/', '__') + '.obj')
        unit['obj'] = obj
        is_asm = unit['file'].suffix.lower() == '.asm'
        vc = 'masm' if is_asm else paths.VC7
        if vc not in tool_fps:
            tool_fps[vc] = _tool_fingerprint(None if is_asm else vc, is_asm)
        if unit.get('dsp'):
            unit['tables'] = dsp_tables(unit)
        key =_unit_key(unit, tool_fps[vc], header_fp)
        cached = cache / key[:2] / (key + '.obj')
        log = cached.with_suffix('.log')
        if cached.is_file():
            shutil.copyfile(cached, obj)
            unit['compile'] = {'cached': True, 'code': 0, 'output': log.read_text(encoding='utf-8') if log.exists() else ''}
            continue
        if obj.exists():
            obj.unlink()
        if is_asm:
            flags = ['/nologo', *unit['flags'], f'/Fo{obj}', str(unit['file'])]
            code, text = run_ml(flags, unit['file'].parent)
        else:
            code, text, pre = pch_flags(unit, vc)
            if code == 0:
                if unit.get('dsp'):
                    pre = [*pre, '/I' + build_drive() + '\\dsp']
                flags = ['/nologo', '/c', *WARN_FLAGS, *unit['flags'], *pre, f'/Fo{obj}', drive_path(unit['file'])]
                code, text = run_cl(flags, unit['file'].parent, vc)
        text = '\n'.join(l for l in text.splitlines() if l.strip() != unit['file'].name)
        unit['compile'] = {'cached': False, 'code': code, 'output': text}
        if code == 0 and obj.is_file():
            cached.parent.mkdir(parents=True, exist_ok=True)
            tmp = cached.with_suffix('.tmp')
            shutil.copyfile(obj, tmp)
            os.replace(tmp, cached)
            log.write_text(text, encoding='utf-8')
        else:
            unit['compile']['code'] = code or 1


# --- comparing ----------------------------------------------------------------------

def code_length(data, start_va, md, reloc_sites):
    """Length of the code: up to the first instruction boundary after which only
    padding remains. Relocated dwords at instruction boundaries (jump tables) are
    skipped as data, not decoded."""
    if not data.strip(b'\xcc\x90'):
        return 0
    pos = 0
    while pos < len(data):
        if not data[pos:].strip(b'\xcc\x90'):
            return pos
        if pos in reloc_sites and pos + 4 <= len(data):
            pos += 4
            continue
        insn = next(md.disasm(data[pos:], start_va + pos, 1), None)
        if insn is None:
            return len(data.rstrip(b'\xcc'))
        pos += insn.size
    return len(data)


class Mismatch(Exception):
    pass


BITWISE = {'test', 'and', 'or', 'xor', 'not', 'bt', 'bts', 'btr', 'btc', 'shl', 'shr', 'sar', 'rol', 'ror'}


class AddressEvidence:
    """Where the original has an absolute address that our object must relocate.

    The XBE carries no relocation table (fixed base), so "the original relocates this
    dword" is inferred from what the link's map has at the value, never from the value
    alone (flag masks such as 0x200000 lie inside the image too):
      - a vtable (a `??_7` symbol): always an address;
      - in code, the start of a data symbol, unless the instruction is a bitwise
        operation or the value a one- or two-bit mask;
      - in data, the start of a data symbol other than a string literal, held in an
        aligned dword (numbers in tables coincide with code and string addresses).
    Function addresses used as code immediates are not inferred (code-range constants
    such as 0x40300 coincide with function entries); see docs/building.md.
    config/false-references.tsv lists, with the reason, the dwords and whole tables
    reviewed as not being addresses, by the dword's address in data and by the
    instruction's in code."""

    def __init__(self, linkmap):
        self.not_addresses, self.tables, self.used = set(), [], set()
        for line in (paths.ROOT / 'config/false-references.tsv').read_text(encoding='utf-8').splitlines():
            if not line.strip() or line.startswith('#'):
                continue
            p = line.split('	')
            if len(p) < 3 or not p[2].strip():
                raise SystemExit(f'false-references.tsv: {p[0]} needs a reason')
            if p[1] == '*':      # a whole table: LO-HI (exclusive)
                self.tables.append(tuple(int(x, 16) for x in p[0].split('-')))
            else:
                self.not_addresses.add((int(p[0], 16), int(p[1], 16)))
        self.vtables, self.labels = {}, {}
        for a, rows in linkmap.at.items():
            for name, _, function in rows:
                if name.startswith('??_7'):
                    self.vtables[a] = coff.undecorate(name)[0]
                elif not function:
                    self.labels.setdefault(a, name)
        self.code = linkmap.code

    def is_code(self, va):
        return any(lo <= va <= hi for lo, hi in self.code)

    def listed(self, at, value):
        """Whether the reviewed list says the dword at `at` (or the instruction there) holding value is no address."""
        if (at, value) in self.not_addresses:
            self.used.add((at, value))
            return True
        table = next((t for t in self.tables if t[0] <= at < t[1]), None)
        if table:
            self.used.add(table)
        return table is not None

    def unused(self):
        """Entries of the reviewed list that kept no dword from failing."""
        return sorted((set(self.not_addresses) | set(self.tables)) - self.used)

    def operand(self, image, insn_addr, mnemonic, value):
        """Why the original operand `value` of the instruction at insn_addr is an address, or None."""
        if value in self.vtables:
            return f'vtable of {self.vtables[value]}'
        if not image.in_image(value) or self.is_code(value):
            return None
        if mnemonic in BITWISE or bin(value).count('1') <= 2:
            return None
        if value in self.labels and not self.listed(insn_addr, value):
            return f'data symbol {self.labels[value]}'
        return None

    def data(self, image, addr, value):
        """Why the original dword `value` stored at addr is an address, or None."""
        if (addr % 4 == 0 and value in self.labels and not self.labels[value].startswith('??_C@') and image.in_image(value)
                and not self.listed(addr, value)):
            return f'address of {self.labels[value]}'
        return None


def is_alignment_nop(data):
    """VC7 pads to alignment with lea/mov forms that do nothing (lea esp,[esp], mov edi,edi)."""
    heads = [bytes.fromhex(h) for h in (
        '8d4900', '8d642400', '8da42400000000', '8d9b00000000', '8d4000', '8d8000000000', '8d5200',
        '8d9200000000', '8d7600', '8db600000000', '8d7f00', '8dbf00000000', '8d5b00', '8d6d00',
        '8bff', '8bc0', '8bc9', '8bd2', '8bdb', '8be4', '8bed', '8bf6', '8d00')]
    return any(data.startswith(h) for h in heads)


class UnitContext:
    """Per-unit state: which object symbols are claimed at which original addresses."""

    def __init__(self, obj, mapping):
        self.obj = obj
        self.mapping = mapping            # symbol index -> claim (with 'address')


class ClaimContext:
    """Per-claim verification state: original base of each object section once known,
    and the symbols already verified by content. Bases are pinned per claim because a
    unit's definition order need not (yet) reproduce the original object layout; the
    driver reports layout disagreements between claims separately."""

    def __init__(self, unit_ctx, sym, address):
        self.obj = unit_ctx.obj
        self.mapping = unit_ctx.mapping
        self.bases = {}
        self.verified = {}
        self.code_verified = []           # (original address, length) of other code verified by content
        self.coverage = []                # compared storage ranges; bss entries are declarations only
        self.top_extent = None            # (original address, length) compared for the claimed function itself
        self.pin(sym.section, address - sym.value, f'claim {sym.name}')

    def deferred_ends(self):
        """Original addresses of symbols that follow a claimed function in its own section
        (unwind funclets emitted after the body); they are verified through the unwind map."""
        out = set()
        for idx, addr in self.verified.items():
            s = self.obj.by_index[idx]
            for t in self.obj.symbols_in(s.section):
                if t.value > s.value and t.index not in self.verified:
                    out.add(addr - s.value + t.value)
        return out

    def pin(self, section, base, why):
        if section in self.bases and self.bases[section] != base:
            raise Mismatch(f'section {self.obj.section(section).name} #{section} would need base {base:#x} ({why}) but is {self.bases[section]:#x}')
        self.bases[section] = base


class Comparer:
    def __init__(self, image, linkmap):
        self.image = image
        self.map = linkmap
        self.md = Cs(CS_ARCH_X86, CS_MODE_32)
        self.md_detail = Cs(CS_ARCH_X86, CS_MODE_32)
        self.md_detail.detail = True
        self.evidence = AddressEvidence(linkmap)

    # ----- names

    def external_addresses(self, decorated):
        """The addresses the link gave a name, and the name undecorated for messages."""
        return list(self.map.address.get(decorated, ())), coff.undecorate(decorated)[0]

    def find_symbol(self, obj, claim):
        """(symbol, problem, how): how is 'pin', 'map', or 'source' for a unit the map does not know yet (a new or
        renamed one in a run of some units), named by the definition below the claim."""
        if claim['symbol']:
            sym = obj.by_name.get(claim['symbol'])
            if sym is None or not sym.is_function:
                return None, f'pinned symbol {claim["symbol"]} is not a function in the object', 'pin'
            return sym, None, 'pin'
        here = link.object_path(claim['unit']).name
        names = sorted({name for name, owner, _ in self.map.at.get(claim['address'], ()) if owner == here})
        syms = [obj.by_name[n] for n in names if n in obj.by_name and obj.by_name[n].is_function]
        def defined(x):
            q = coff.undecorate(x.name)[0]
            return q == claim['defines'] or q.endswith('::' + claim['defines'])
        how = 'map'
        if len(syms) > 1 and claim.get('defines'):
            # the linker kept one copy of identical functions of the object: the source says which this one is
            syms = [x for x in syms if defined(x)] or syms
        if not syms and claim.get('defines') and not any(owner == here for rows in self.map.at.values() for _, owner, _ in rows):
            syms, how = [x for x in obj.function_symbols() if defined(x)], 'source'
        if not syms:
            what = f'function {claim["defines"]}' if claim.get('defines') else 'function'
            return None, f'no {what} of this unit at {claim["address"]:#010x}: pin it with // Symbol:', None
        if len(syms) > 1:
            return None, f'{", ".join(x.name for x in syms)} share {claim["address"]:#010x}: pin one with // Symbol:', None
        return syms[0], None, how

    def resolve_claims(self, obj, unit):
        mapping = {}
        for claim in unit['claims']:
            sym, problem, how = self.find_symbol(obj, claim)
            claim['decorated'] = sym.name if sym else None
            claim['name'] = coff.undecorate(sym.name)[0] if sym else ''
            claim['problem'] = problem
            claim['lookup'] = how if sym is not None else None
            if claim['symbol'] and sym is not None:
                # would the map alone have chosen the same symbol? then the pin is redundant
                alt, _, _ = self.find_symbol(obj, {**claim, 'symbol': None})
                claim['pin_redundant'] = alt is not None and alt.index == sym.index
            if sym is not None:
                if sym.index in mapping:
                    claim['problem'] = f'symbol {sym.name} claimed twice'
                    claim['decorated'] = None
                else:
                    mapping[sym.index] = claim
        return mapping

    # ----- verification

    def compare_claim(self, unit_ctx, claim, sym):
        notes = []
        ctx = ClaimContext(unit_ctx, sym, claim['address'])
        self.last_ctx = ctx
        try:
            self.verify_symbol(ctx, sym, claim['address'], notes, 0, top=True)
        except Mismatch as m:
            return 'nonmatch', str(m), notes
        return 'match', '', notes

    def extent(self, ctx, sym):
        """(section, start, end, data, relocs within) for a symbol's storage."""
        obj = ctx.obj
        sec = obj.section(sym.section)
        start = sym.value
        end = obj.next_symbol_offset(sym)
        if not sec.is_code:
            end = min(end, start + MAX_DATA_COMPARE)
        data = sec.data[start:end] if sec.data else b''
        relocs = sorted((rva - start, si, typ) for rva, si, typ in sec.relocs if start <= rva < end)
        return sec, start, end, data, relocs

    def verify_symbol(self, ctx, sym, orig_addr, notes, depth, top=False):
        """Verify that the object's content at sym corresponds to the original at orig_addr."""
        obj, img = ctx.obj, self.image
        if sym.section <= 0:
            raise Mismatch(f'{sym.name} has no storage in the object')
        prev = ctx.verified.get(sym.index)
        if prev is not None:
            if prev != orig_addr:
                raise Mismatch(f'{sym.name} verified at {prev:#x} but also referenced as {orig_addr:#x}')
            return
        sec = obj.section(sym.section)
        if sec.is_bss:
            addrs, qname = self.external_addresses(sym.name)
            if addrs and orig_addr not in addrs:
                raise Mismatch(f'{qname} is at {[hex(a) for a in addrs]} in the link, original operand {orig_addr:#x}')
            if not addrs:
                if sym.storage != 3 and not top:
                    raise Mismatch(f'uninitialized global {sym.name} is not in the link map (original {orig_addr:#x})')
                if not img.in_image(orig_addr):
                    raise Mismatch(f'static storage {sym.name}: original {orig_addr:#x} outside the image')
                notes.append(f'static storage {sym.name} unverified at {orig_addr:#x}')
            ctx.verified[sym.index] = orig_addr   # bss layout is not reproduced; no section base
            self.record_coverage(ctx, sym, orig_addr, obj.next_symbol_offset(sym) - sym.value, 'bss')
            return
        if depth > MAX_DEPTH:
            raise Mismatch(f'reference chain too deep at {sym.name}')
        ctx.pin(sym.section, orig_addr - sym.value, sym.name)
        ctx.verified[sym.index] = orig_addr
        _, start, end, data, relocs = self.extent(ctx, sym)
        sites = {off for off, _, _ in relocs}
        if sec.is_code:
            length = code_length(data, orig_addr, self.md, sites)
            if length == 0:
                raise Mismatch(f'{sym.name}: empty function body')
        else:
            length = len(data)
        if sec.is_code and not img.backed(orig_addr, length):
            raise Mismatch(f'{sym.name}: original range {orig_addr:#x}+{length:#x} is not backed by the image')
        ours = data[:length]
        try:
            theirs = img.read(orig_addr, length) if sec.is_code else img.read_loaded_data(orig_addr, length)
        except ValueError as exc:
            raise Mismatch(f'{sym.name}: {exc}') from exc
        masked = bytearray(length)
        for off, si, typ in relocs:
            if off + 4 > length:
                continue
            target = obj.by_index.get(si)
            if target is None:
                raise Mismatch(f'{sym.name}+{off:#x}: relocation to unknown symbol index {si}')
            addend = struct.unpack_from('<i', ours, off)[0]
            orig = struct.unpack_from('<I', theirs, off)[0]
            site = orig_addr + off
            if typ == coff.IMAGE_REL_I386_REL32:
                orig_target = (orig + site + 4) & 0xFFFFFFFF
            elif typ == coff.IMAGE_REL_I386_DIR32:
                orig_target = orig
            elif typ == coff.IMAGE_REL_I386_SECREL:
                self.verify_tls_offset(ctx, target, addend, orig, f'{sym.name}+{off:#x}')
                masked[off:off + 4] = b'\1\1\1\1'
                continue
            else:
                raise Mismatch(f'{sym.name}+{off:#x}: unsupported relocation type {typ}')
            where = f'{sym.name}+{off:#x}' if not top else f'+{off:#x}'
            self.verify_reference(ctx, target, addend, orig_target, notes, depth, where)
            masked[off:off + 4] = b'\1\1\1\1'
        for k in range(length):
            if not masked[k] and ours[k] != theirs[k]:
                where = f'+{k:#x}' if top else f'{sym.name}+{k:#x}'
                if sec.is_code:
                    raise Mismatch(f'{where}: ' + self.describe(ours, theirs, k, orig_addr, sites))
                raise Mismatch(f'{where}: data byte {ours[k]:#04x}, original {theirs[k]:#04x} at {orig_addr + k:#x}')
        self.check_unrelocated(sym, ours, theirs, orig_addr, sites, sec.is_code, top)
        self.record_coverage(ctx, sym, orig_addr, length, 'code' if sec.is_code else 'data')
        if sec.is_code and not top:
            ctx.code_verified.append((orig_addr, length))   # EH funclets, initializers: whole body compared
        if top and sec.is_code:
            ctx.top_extent = (orig_addr, length)
        if top and sec.is_code and img.backed(orig_addr + length, 8):
            after = orig_addr + length
            nxt = img.read(after, 8)
            if (nxt[0] not in PADDING and nxt[0] != 0 and not is_alignment_nop(nxt)
                    and after not in ctx.verified.values() and after not in ctx.deferred_ends()):
                notes.append(f'original continues with {nxt[0]:#04x} at +{length:#x}')

    @staticmethod
    def record_coverage(ctx, sym, address, size, kind):
        """Record only the extent actually checked, never a whole inferred section.

        BSS is an address/declaration witness, not a content comparison. The driver
        publishes these records only when the entire referring claim succeeds.
        """
        if size > 0:
            ctx.coverage.append({'address': f'{address:#x}', 'size': size, 'kind': kind,
                                 'section': sym.section, 'section_name': ctx.obj.section(sym.section).name,
                                 'offset': sym.value, 'symbol': sym.name})

    def check_unrelocated(self, sym, ours, theirs, orig_addr, sites, is_code, top):
        """Equal bytes are not enough where the original relocates a dword (an absolute
        address) and our object does not: a hard-coded address would not survive a relink."""
        ev, img = self.evidence, self.image
        length = len(ours)

        def fail(off, value, why):
            where = f'+{off:#x}' if top else f'{sym.name}+{off:#x}'
            raise Mismatch(f'{where}: original relocation (address {value:#x}, {why}) has no counterpart '
                           f'in our object: hard-coded address, declare the real symbol')

        if not is_code:
            if sym.name.startswith('??_C@'):
                return   # a string literal holds no addresses, whatever its bytes read as
            for k in range(length - 3):
                if any(s <= k + 3 and k < s + 4 for s in sites):
                    continue
                why = ev.data(img, orig_addr + k, struct.unpack_from('<I', theirs, k)[0])
                if why:
                    fail(k, struct.unpack_from('<I', theirs, k)[0], why)
            return
        pos = 0
        while pos < length:
            if pos in sites:
                pos += 4
                continue
            insn = next(self.md_detail.disasm(ours[pos:length], orig_addr + pos, 1), None)
            if insn is None:
                return
            for off, size in ((insn.disp_offset, insn.disp_size), (insn.imm_offset, insn.imm_size)):
                k = pos + off
                if size != 4 or not off or k in sites or k + 4 > length:
                    continue
                value = struct.unpack_from('<I', theirs, k)[0]
                why = ev.operand(img, orig_addr + pos, insn.mnemonic, value)
                if why:
                    fail(k, value, why)
            pos += insn.size

    def verify_tls_offset(self, ctx, target, addend, orig, where):
        """SECREL operand of a __declspec(thread) variable: an offset into the TLS block.
        The XBE's TLS directory gives the block size (template raw data plus zero fill);
        the target must live in a .tls section, every reference must imply one base for
        that section, and our TLS contribution must equal the template (here: zero fill). A variable another object
        defines is at the offset the link gave it in the TLS section."""
        raw, zero_fill = self.image.tls()
        size = raw + zero_fill
        if target.section == 0:
            places = self.map.place.get(target.name, ())
            qname = coff.undecorate(target.name)[0]
            if len(places) != 1 or not (places[0][0] or '').startswith('.tls'):
                raise Mismatch(f'{where}: section-relative fixup to {qname} outside .tls')
            if places[0][1] + addend != orig:
                raise Mismatch(f'{where}: {qname}+{addend:#x} is TLS offset {places[0][1] + addend:#x}, original {orig:#x}')
            return
        if target.section <= 0 or not ctx.obj.section(target.section).name.startswith('.tls'):
            raise Mismatch(f'{where}: section-relative fixup to {target.name} outside .tls')
        if not 0 <= orig < size:
            raise Mismatch(f'{where}: original TLS offset {orig:#x} outside the {size:#x}-byte TLS block')
        if raw or any(ctx.obj.section(target.section).data):
            raise Mismatch(f'{where}: initialized TLS data is not compared yet')
        base = orig - addend - target.value
        bases = ctx.__dict__.setdefault('tls_bases', {})
        if target.section in bases and bases[target.section] != base:
            raise Mismatch(f'{where}: {target.name} implies TLS base {base:#x}, earlier {bases[target.section]:#x}')
        bases[target.section] = base

    def verify_reference(self, ctx, target, addend, orig_target, notes, depth, where):
        """A relocation against target+addend must correspond to the original operand."""
        obj = ctx.obj
        if target.is_weak_external and target.weak_tag in obj.by_index:
            target = obj.by_index[target.weak_tag]     # e.g. vector deleting destructor -> scalar one
        if target.index in ctx.mapping:
            want = ctx.mapping[target.index]['address'] + addend
            if want != orig_target:
                raise Mismatch(f'{where}: {target.name}+{addend:#x} is {want:#x}, original {orig_target:#x}')
            return
        if target.section > 0:
            if obj.section(target.section).is_bss:
                self.verify_symbol(ctx, target, (orig_target - addend) & 0xFFFFFFFF, notes, depth + 1)
                return
            if target.section in ctx.bases:
                want = ctx.bases[target.section] + target.value + addend
                if want != orig_target:
                    # /OPT:ICF folded identical bodies: accept when the original target holds
                    # the same code as our (unclaimed) symbol. Folding merges whole functions
                    # only, so both sides must be function entries: a case label or a switch
                    # jump table (all of whose entries content_equal masks) never qualifies.
                    other = (orig_target - addend) & 0xFFFFFFFF
                    if (target.index not in ctx.mapping and target.type == 0x20 and self.map.function_at(other)
                            and addend == 0 and self.content_equal(ctx, target, other)):
                        notes.append(f'{where}: {target.name} folded into the function at {other:#x}')
                        return
                    raise Mismatch(f'{where}: {target.name}+{addend:#x} is {want:#x}, original {orig_target:#x}')
                tsec = obj.section(target.section)
                if tsec.is_bss or target.index in ctx.verified:
                    return
            # content verification at the implied original address of the symbol
            sym_addr = (orig_target - addend) & 0xFFFFFFFF
            if target.storage == 3 and target.value == 0 and target.type == 0 and target.name.startswith('.'):
                # section symbol: the operand points into the section at `addend`
                anchor = self.symbol_at(obj, target.section, addend)
                if anchor is None:
                    ctx.pin(target.section, sym_addr, f'section {target.name}')
                    notes.append(f'{where}: section-relative reference into {target.name}+{addend:#x} pinned at {sym_addr:#x}')
                    return
                self.verify_symbol(ctx, anchor, sym_addr + anchor.value, notes, depth + 1)
                return
            self.verify_symbol(ctx, target, sym_addr, notes, depth + 1)
            return
        # undefined external
        if target.name in KNOWN_ABSOLUTE:
            want = KNOWN_ABSOLUTE[target.name] + addend
            if want != orig_target:
                raise Mismatch(f'{where}: {target.name}+{addend:#x} is {want:#x}, original {orig_target:#x}')
            return
        addrs, qname = self.external_addresses(target.name)
        if any(a + addend == orig_target for a in addrs):
            return
        if not addrs:
            # VC7 can write an undefined row for a name and define it later in the same object (a vtable
            # emitted before its scalar deleting destructor). The linker resolves that by name, so verify
            # the definition against the original instead of stopping at the row.
            defined = next((s for s in obj.symbols if s.name == target.name and s.section > 0 and s.storage == 2), None)
            if defined is not None:
                self.verify_symbol(ctx, defined, (orig_target - addend) & 0xFFFFFFFF, notes, depth + 1)
                return
            raise Mismatch(f'{where}: external {target.name} ({qname}) is not in the link map; original target {orig_target:#x}')
        raise Mismatch(f'{where}: {qname}+{addend:#x} is {[hex(a) for a in addrs]}, original {orig_target:#x}')

    def content_equal(self, ctx, sym, orig_addr):
        """One-level byte comparison of a symbol's code with the original (relocations masked)."""
        _, start, end, data, relocs = self.extent(ctx, sym)
        sites = {off for off, _, _ in relocs}
        length = code_length(data, orig_addr, self.md, sites) if ctx.obj.section(sym.section).is_code else len(data)
        if length == 0 or not self.image.backed(orig_addr, length):
            return False
        theirs = self.image.read(orig_addr, length)
        return all(data[k] == theirs[k] for k in range(length) if not any(s <= k < s + 4 for s in sites))

    @staticmethod
    def symbol_at(obj, section, offset):
        best = None
        for s in obj.symbols_in(section):
            if s.value <= offset and (best is None or s.value >= best.value) and not (s.storage == 3 and s.value == 0 and s.type == 0 and s.name.startswith('.')):
                best = s
        return best

    def describe(self, ours, theirs, k, base, sites):
        # decode from the instruction containing k
        pos = 0
        while pos < k:
            if pos in sites:
                pos += 4
                continue
            insn = next(self.md.disasm(ours[pos:], base + pos, 1), None)
            if insn is None or pos + insn.size > k:
                break
            pos += insn.size
        a = next(self.md.disasm(theirs[pos:], base + pos, 1), None)
        b = next(self.md.disasm(ours[pos:], base + pos, 1), None)
        sa = f'{a.mnemonic} {a.op_str} [{theirs[pos:pos + (a.size if a else 4)].hex()}]' if a else theirs[k:k + 4].hex()
        sb = f'{b.mnemonic} {b.op_str} [{ours[pos:pos + (b.size if b else 4)].hex()}]' if b else ours[k:k + 4].hex()
        return f'original {sa}, ours {sb}'

    def side_by_side(self, ctx, claim, sym):
        sec, start, end, data, relocs = self.extent(ctx, sym)
        ours = data.rstrip(b'\xcc')
        theirs = self.image.read(claim['address'], len(ours))
        return side_by_side_text(self.md, theirs, ours, claim['address'], {off for off, _, _ in relocs})


def side_by_side_text(md, theirs, ours, base, sites):
    """Two disassembly columns, original and ours, paired by instruction index. A line is
    marked `*` when the pair differs in offset, length or any byte outside the 4-byte
    relocation fields of ours (`sites`, offsets from base): operands count, so a changed
    stack slot or register is marked, while an unrelocated call or address is not."""
    left = list(md.disasm(theirs, base))
    right = list(md.disasm(ours, base))
    masked = {k for s in sites for k in range(s, s + 4)}

    def text(i):
        return f'+{i.address - base:04x} {i.mnemonic} {i.op_str}' if i else ''

    def differs(a, b):
        if a is None or b is None:
            return True
        if a.address != b.address or a.size != b.size:
            return True
        off = a.address - base
        return any(x != y for k, (x, y) in enumerate(zip(a.bytes, b.bytes)) if off + k not in masked)

    width = max([len(text(i)) for i in left] + [20]) + 2
    lines = [f'  {"original":{width}}ours']
    for k in range(max(len(left), len(right))):
        a = left[k] if k < len(left) else None
        b = right[k] if k < len(right) else None
        lines.append(f'{"*" if differs(a, b) else " "} {text(a):{width}}{text(b)}')
    return '\n'.join(lines)


# --- driver -------------------------------------------------------------------------

def public(claim):
    row = {'unit': claim['unit'], 'line': claim['line'], 'address': f'{claim["address"]:#010x}',
           'claim': claim['status'], 'symbol': claim.get('decorated'), 'name': claim.get('name', ''),
           'lookup': claim.get('lookup')}
    if claim['symbol']:
        row['pin_redundant'] = bool(claim.get('pin_redundant'))
    return row


def sort_key(row):
    return (int(row['address'], 16), row['name'], row['unit'], row['line'])


def probe_claim(comparer, ctx, claim, obj, with_diff, row):
    """Informational only: a nonmatching claim is still skipped (status and counts are
    unchanged), but its bytes are compared so the report shows the first difference, or
    that it now matches and its claim can be raised to matching."""
    if claim.get('problem'):
        row['probe'] = f'unresolved: {claim["problem"]}'
        return
    sym = obj.by_name[claim['decorated']]
    status, detail, _ = comparer.compare_claim(ctx, claim, sym)
    row['probe'] = 'match' if status == 'match' else f'differs at {detail}'
    if with_diff and status == 'nonmatch':
        row['diff'] = comparer.side_by_side(ctx, claim, sym)


def probe_text(row):
    if row['probe'] == 'match':
        return 'now matches: update the claim to matching'
    return row['probe']


def evaluate(units, src, out, with_diff=False, all_claims=False, map_path=None, relink=False):
    """Compiles the units, links the tree when relink is set (a whole-tree run), and verifies every claim through the
    map at map_path (default: the last link's)."""
    image = Image()
    compile_units(units, src, out / 'obj', paths.BUILD / 'objcache')
    if relink:
        link.build([(u['rel'], c['address']) for u in units for c in u['claims']],
                   [(u['rel'], n['address']) for u in units for n in parse_data_notes(u['text'])],
                   [u['rel'] for u in units])
    if not Path(map_path or link.MAP).exists():
        raise ToolError(f'no link map at {map_path or link.MAP}: run match.py on the whole tree first')
    comparer = Comparer(image, link.Map(map_path or link.MAP))
    objects = {}
    for unit in units:
        if unit['compile']['code'] == 0:
            objects[unit['rel']] = coff.Coff(unit['obj'].read_bytes())
    results, unit_rows, data_results = [], [], []
    for unit in units:
        for claim in unit['claims']:
            claim['name'] = ''
        comp = unit['compile']
        warnings = [l for l in comp['output'].splitlines() if 'warning' in l.lower()]
        unit_rows.append({'unit': unit['rel'], 'cached': comp['cached'], 'ok': comp['code'] == 0,
                          'warnings': warnings, 'output': comp['output'][-4000:]})
        if comp['code'] != 0:
            for claim in unit['claims']:
                results.append({**public(claim), 'status': 'error', 'detail': 'unit did not compile', 'notes': []})
            continue
        obj = objects[unit['rel']]
        mapping = comparer.resolve_claims(obj, unit)
        ctx = UnitContext(obj, mapping)
        implied_data = {}
        for claim in unit['claims']:
            row = public(claim)
            row['notes'] = []
            if claim['status'] != 'matching' and not all_claims:
                row.update(status='skipped', detail=f'claim status {claim["status"]}')
                if claim['status'] == 'nonmatching':
                    probe_claim(comparer, ctx, claim, obj, with_diff, row)
            elif claim.get('problem'):
                row.update(status='error', detail=claim['problem'])
            else:
                sym = obj.by_name[claim['decorated']]
                status, detail, notes = comparer.compare_claim(ctx, claim, sym)
                row.update(status=status, detail=detail, notes=notes)
                if status == 'match' and comparer.last_ctx.top_extent:
                    ext = comparer.last_ctx.top_extent
                    row['verified_extent'] = [f'{ext[0]:#x}', ext[1]]
                if status == 'match' and comparer.last_ctx.code_verified:
                    row['verified_code'] = [[f'{a:#x}', n] for a, n in comparer.last_ctx.code_verified]
                if status == 'match':
                    row['coverage'] = comparer.last_ctx.coverage
                if with_diff and status == 'nonmatch':
                    row['diff'] = comparer.side_by_side(ctx, claim, sym)
            results.append(row)
        # Every data definition with an address, referenced by matched code or not.
        for note in parse_data_notes(unit['text']):
            pattern = note_pattern(note)
            sym = next((s for s in obj.symbols if s.section > 0 and pattern.match(s.name)), None)
            row = {'unit': unit['rel'], 'line': note['line'], 'address': f"{note['address']:#x}", 'name': note['name']}
            if sym is None and any(pattern.match(s.name) and s.section == 0 and s.value > 0 and s.is_external for s in obj.symbols):
                row.update(status='common', detail='tentative definition: the linker allocates it')
            elif sym is None or obj.section(sym.section).is_code:
                row.update(status='absent', detail='no storage in the object')
            else:
                try:
                    claim_ctx = ClaimContext(ctx, sym, note['address'])
                    comparer.verify_symbol(claim_ctx, sym, note['address'], [], 0, top=True)
                    row.update(status='match', detail='', coverage=claim_ctx.coverage)
                    sec = obj.section(sym.section)
                    if not sec.is_bss:
                        # every section is a base of its own; the order of COMDATs is the link's to show
                        implied_data.setdefault((sec.name, sec.index, sec.comdat), set()).add(note['address'] - sym.value)
                except Mismatch as m:
                    row.update(status='nonmatch', detail=str(m))
            data_results.append(row)
        # plain sections of one name (a data_seg naming a standard section) are joined in the object's order: each
        # starts where the one before it ends, aligned, unless a COMDAT of that name lies between (the link may drop it)
        joined = 0
        plain = {(name, index): min(bases) for (name, index, comdat), bases in implied_data.items() if not comdat and len(bases) == 1}
        for (name, index), base in sorted(plain.items()):
            earlier = [i for (n, i) in plain if n == name and i < index]
            if not earlier:
                continue
            prev = max(earlier)
            between = [x for x in obj.sections if x.name == name and prev <= x.index < index]
            if any(x.comdat for x in between):
                joined += base < plain[(name, prev)]
                continue
            end = plain[(name, prev)]
            for x in between:
                align = 1 << (((x.flags >> 20) & 0xF) - 1) if (x.flags >> 20) & 0xF else 1
                end = -(-end // align) * align + len(x.data)
            align = 1 << (((obj.section(index).flags >> 20) & 0xF) - 1) if (obj.section(index).flags >> 20) & 0xF else 1
            joined += base != -(-end // align) * align
        unit_rows[-1]['data_sections_disordered'] = sum(len(v) > 1 for v in implied_data.values()) + joined
        unit['ctx'] = ctx
        # Layout. Claims in one object section imply its original base; disagreement means the
        # unit's order differs from the original object. Under /Gy almost every function is its
        # own section, so that check is nearly empty there; the linker keeps sections in object
        # order, so what must hold is that the unit's functions come out in ascending original
        # address order (docs/layout.md). Count the functions that do not: the unit's size
        # minus its longest ascending run.
        implied = {}
        for idx, claim in mapping.items():
            sym = obj.by_index[idx]
            implied.setdefault(sym.section, set()).add(claim['address'] - sym.value)
        unit_rows[-1]['layout_sections_disordered'] = sum(len(v) > 1 for v in implied.values())
        # The linker orders sections of different names (an object's .XPPCINIT code and its .XPPCODE code) by name, so the
        # run is counted for each name apart.
        emitted = sorted((obj.by_index[idx].section, obj.by_index[idx].value, claim['address'])
                         for idx, claim in mapping.items())
        runs = {}
        for section, _, address in emitted:
            ascending = runs.setdefault(obj.section(section).name, [])
            position = bisect.bisect_left(ascending, address)
            ascending[position:position + 1] = [address]
        unit_rows[-1]['layout_functions_disordered'] = len(emitted) - sum(len(r) for r in runs.values())
    if relink:
        for entry in comparer.evidence.unused():
            print(f'false-references.tsv: {"-".join(f"{x:#x}" for x in entry)} keeps nothing from failing')
    results.sort(key=sort_key)
    counts = {s: sum(r['status'] == s for r in results) for s in ('match', 'nonmatch', 'error', 'skipped')}
    counts['claimed_matching'] = sum(1 for u in units for c in u['claims'] if c['status'] == 'matching')
    counts['units'] = len(units)
    counts['units_failed'] = sum(not u['ok'] for u in unit_rows)
    counts['units_with_warnings'] = sum(bool(u['warnings']) for u in unit_rows)
    counts['units_disordered'] = sum(u.get('layout_sections_disordered', 0) > 0
                                     or u.get('layout_functions_disordered', 0) > 0 for u in unit_rows)
    counts['functions_disordered'] = sum(u.get('layout_functions_disordered', 0) for u in unit_rows)
    for s in ('match', 'nonmatch', 'absent', 'common'):
        counts['data_' + s] = sum(r['status'] == s for r in data_results)
    counts['data_units_disordered'] = sum(u.get('data_sections_disordered', 0) > 0 for u in unit_rows)
    return {'counts': counts, 'units': unit_rows, 'functions': results, 'data': data_results,
            'coverage_format': 1, 'xbe_sha256': hashlib.sha256(image.data).hexdigest()}


def compose(report, units, out_path, image):
    """Original image with every matched function's compiled bytes; relocated dwords
    keep the verified original values. The result must equal the original."""
    data = bytearray(image.data)
    matched = {(r['unit'], r['line']) for r in report['functions'] if r['status'] == 'match'}
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    for unit in units:
        if 'ctx' not in unit:
            continue
        obj = unit['ctx'].obj
        for claim in unit['claims']:
            if (unit['rel'], claim['line']) not in matched or not claim.get('decorated'):
                continue
            sym = obj.by_name[claim['decorated']]
            sec = obj.section(sym.section)
            start, end = sym.value, obj.next_symbol_offset(sym)
            sites = {rva - start for rva, _, _ in sec.relocs if start <= rva < end}
            ours = sec.data[start:end]
            length = code_length(ours, claim['address'], md, sites)
            off = image.offset(claim['address'])
            for k in range(length):
                if any(s <= k < s + 4 for s in sites):
                    continue
                data[off + k] = ours[k]
    Path(out_path).write_bytes(bytes(data))
    return hashlib.sha256(bytes(data)).hexdigest() == paths.XBE_SHA256


def unit_table(report, unit):
    """One line per claim of one unit: address, line, claim, result, lookup,
    name and the first difference (or the reason it did not match)."""
    rows = [r for r in report["functions"] if r["unit"] == unit["unit"]]
    lines = [f'{unit["unit"]}: {len(rows)} claim(s)',
             f'{"ADDRESS":<10} {"LINE":>4} {"CLAIM":<13} {"RESULT":<8} {"LOOKUP":<11} {"NAME":<40} FIRST DIFFERENCE / DETAIL']
    for r in rows:
        if r['status'] == 'skipped':
            detail = probe_text(r) if 'probe' in r else '-'
        else:
            detail = r['detail'] or ''
        lines.append(f'{r["address"]:<10} {r["line"]:>4} {r["claim"]:<13} {r["status"]:<8} '
                     f'{(r["lookup"] or "-"):<11} {(r["name"] or "-"):<40} {detail}')
    if unit['warnings']:
        lines.append('warnings:')
        lines.extend('    ' + l for l in unit['warnings'])
    if not unit['ok']:
        lines.append('compile failed:')
        lines.extend('    ' + l for l in unit['output'].splitlines()[-12:])
    return '\n'.join(lines)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('patterns', nargs='*', help='only units whose path contains one of these')
    parser.add_argument('--src', type=Path, default=ROOT / 'src')
    parser.add_argument('--out', type=Path, help='build directory (default <LOCAL>/build/verify/match)')
    parser.add_argument('--json', type=Path, help='report path (default <out>/report.json)')
    parser.add_argument('--diff', action='store_true')
    parser.add_argument('--all-claims', action='store_true', help='verify nonmatching/unimplemented claims too')
    parser.add_argument('--notes', action='store_true', help='print verification notes for matches')
    parser.add_argument('--unit-report', metavar='UNIT', help='print the per-claim table for one unit (path substring)')
    parser.add_argument('--map', type=Path, help='link map to name the claims from (test trees); no link is run')
    parser.add_argument('--compose', type=Path, help='write the composed XBE here and check it equals the original')
    parser.add_argument('--extra-flags', nargs='*', default=[], metavar='FLAG',
                        help='compiler flags appended to every unit (flag experiments; part of the cache key)')
    args = parser.parse_args(argv)
    if not paths.CL.exists():
        print(f'match: original compiler not installed at {paths.CL} (docs/building.md)', file=sys.stderr)
        return 2
    if args.unit_report:
        args.patterns = [args.unit_report]
    try:
        units = collect_units(args.src.resolve(), args.patterns)
        if not units:
            raise ToolError(f'no sources under {args.src}')
        for u in units:
            u['flags'] = u['flags'] + list(args.extra_flags)
            u['extra'] = list(args.extra_flags)
        if args.unit_report and len(units) != 1:
            raise ToolError(f'--unit-report needs one unit; {args.unit_report!r} matches {len(units)}')
        # absolute: the compiler runs inside each unit's source directory
        out = (args.out or paths.verify_dir() / 'match').resolve()
        out.mkdir(parents=True, exist_ok=True)
        # the tree is linked only when it is all there and its objects are where the link reads them
        relink = not (args.patterns or args.map or args.out) and args.src.resolve() == (ROOT / 'src').resolve()
        report = evaluate(units, args.src.resolve(), out, args.diff, args.all_claims, args.map, relink)
    except ToolError as error:
        print(f'match: {error}', file=sys.stderr)
        return 2
    if args.unit_report:
        print(unit_table(report, report['units'][0]))
        print(f"{report['units'][0]['unit']}: compiled {'ok' if report['units'][0]['ok'] else 'FAILED'}")
    for u in report['units']:
        if not args.unit_report and (not u['ok'] or u['warnings']):
            print(f"UNIT {'FAILED' if not u['ok'] else 'WARNINGS'} {u['unit']}")
            print('\n'.join('    ' + l for l in u['output'].splitlines()[-12:]))
    for row in report['functions']:
        if row['status'] == 'skipped':
            # a nonmatching probe prints only its first difference, and only with --diff
            if 'diff' in row:
                print(f"PROBE     {row['address']} {row['unit']}:{row['line']} {row['symbol'] or ''}: {probe_text(row)}")
                print(row['diff'])
            continue
        if args.unit_report:
            # the table above lists the claim; a diff (with --diff) follows it
            if 'diff' in row:
                print(row['diff'])
            continue
        print(f"{row['status'].upper():9} {row['address']} {row['unit']}:{row['line']} {row['symbol'] or ''}"
              + (f": {row['detail']}" if row['detail'] else ''))
        if args.notes:
            for n in row['notes']:
                print('    note:', n)
        if 'diff' in row:
            print(row['diff'])
    if args.compose:
        ok = compose(report, units, args.compose, Image())
        print(f'compose: {args.compose} {"equals" if ok else "DIFFERS FROM"} the original XBE')
        report['compose_equal'] = ok
    counts = report['counts']
    # a subset run (patterns, --unit-report) must not overwrite the whole-tree report that truth.py reads
    target = (args.json or out / ('report-partial.json' if args.patterns else 'report.json')).resolve()
    target.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(counts))
    ok = counts['nonmatch'] == counts['error'] == counts['units_failed'] == 0
    return 0 if ok and report.get('compose_equal', True) else 1


if __name__ == '__main__':
    sys.exit(main())
