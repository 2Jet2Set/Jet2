#!/usr/bin/env python3
"""The real link: every object of the tree, linked with the XDK linker in the order the original's objects lie in.

match.py links after it compiles and verifies every claim through the link's map, which says which symbol of which
object lies at each address; truth.py measures the image. The image (t.exe, rebased to the XBE's base), its map, the
linker's output and the response file land in <LOCAL>/build/truth.
"""
import bisect
import collections
import os
import re
import struct
import subprocess
from pathlib import Path

import coff
import paths
from binary import Image

OUT = paths.BUILD / 'truth'
OBJ = paths.BUILD / 'verify' / 'match' / 'obj'
MAP = OUT / 't.map'
LINK_BEFORE = re.compile(r'^// LinkBefore: (\S+)', re.M)
GENERATED_TAIL = (0x186BA0, 0x18CB30)   # .text$x up to the end of .text$yd in the original


def object_path(unit):
    return OBJ / (unit.replace('/', '__') + '.obj')


def order(functions, data, every):
    """The units in link order. functions and data: (unit, address) of every function claim and data note; every: all
    units of the tree."""
    where = collections.defaultdict(list)
    for unit, a in functions:
        # what the compiler puts in .text$x, .text$yc and .text$yd (funclets, static initializers and their finalizers)
        # lands behind all of .text, in the same object order: it says nothing about where the object goes
        if GENERATED_TAIL[0] <= a < GENERATED_TAIL[1]:
            continue
        where[unit].append(a)
    # objects by their middle function: a unit's lowest claim can be a folded body far from the rest of it
    middle = {u: sorted(v)[len(v) // 2] for u, v in where.items()}
    # the USB stack keeps its init code in a section of its own ahead of the rest (up to 0x1BD5D8): its objects go by their other
    # code, and one that has only init code follows the object before it in the init section
    usb = sorted((min(v), u) for u, v in where.items() if 0x1BC7C0 <= min(v) < 0x1C3F60)
    previous = None
    for i, (_, u) in enumerate(usb):
        code = sorted(a for a in where[u] if a >= 0x1BD5D8)
        middle[u] = code[len(code) // 2] if code else (middle[previous] + 0.01 if previous else usb[0][0])
        previous = u
    # objects keep one order across sections, and .bss places those with code in sections of their own: the USB stack comes among
    # the XAPI objects, right ahead of xapiinit (its .bss lies between pathmisc's and MUSASHI's, xapitls' words lie between xid's
    # and usbd's in .bss and between launch's and xapiinit's in .rdata, and mu's initializer comes ahead of d3dbase's), and the
    # matrix library right after MMath. Where the objects go does not change the order of the PE sections (measured).
    first = 'MUSASHI/CollisionPlane.cpp'
    if first in middle:
        usbset = {u for _, u in usb}
        for u in list(middle):
            if middle[u] >= 0x187000 and u not in usbset and u.startswith(('XDK/D3D', 'XDK/DSound', 'XDK/XGraphics')):
                middle[u] = middle[first] - 0.9 + (middle[u] - 0x187000) / 0x10000000
        if 'MUSASHI/MatrixStack.asm' in middle:
            xg = min(v for u, v in middle.items() if u.startswith('XDK/XGraphics'))
            middle['MUSASHI/MatrixStack.asm'] = xg - 0.0001
        before = middle.get('XDK/Xapi/xapiinit.c', middle[first])
        for _, u in usb:
            middle[u] = before - 0.5 + (middle[u] - 0x1BC000) / 0x1000000
        # the matrix library follows MMath, whose .rdata, .data and .bss come right behind the first object's
        base = middle.get('MUSASHI/MMath.cpp', middle[first])
        for offset, u in ((0.2, 'MUSASHI/MMatrix.cpp'), (0.3, 'MUSASHI/MatrixQuaternions.asm'), (0.4, 'MUSASHI/MatrixAngles.cpp')):
            if u in middle:
                middle[u] = base + offset
    # a data-only object goes right after the object whose data comes just before its own (a step smaller than any
    # between two objects, also among the libraries, whose places were scaled above)
    lowest_data = {}
    for unit, a in data:
        lowest_data[unit] = min(lowest_data.get(unit, 1 << 40), a)
    # the nearest data before it in the same section, of any object with code
    bounds = sorted((s['virtual_address'], s['virtual_address'] + s['virtual_size']) for s in Image().sections)
    def section_of(a):
        return next((b for b in bounds if b[0] <= a < b[1]), None)
    placed = sorted((a, unit) for unit, a in data if unit in middle)
    for d, u in sorted((d, u) for u, d in lowest_data.items() if u not in middle):
        # behind the latest of the objects whose data comes just before each of its own sections' data
        firsts = {}
        for unit, a in data:
            if unit == u:
                firsts[section_of(a)] = min(firsts.get(section_of(a), a), a)
        after = []
        for sec, a in firsts.items():
            before = [x for x in placed if x[0] <= a and x[1] != u and section_of(x[0]) == sec]
            if before:
                after.append(middle[before[-1][1]])
        middle[u] = max(after) + 1e-9 if after else 0
        # a data-only object placed counts for the ones behind it
        for unit, a in data:
            if unit == u:
                bisect.insort(placed, (a, u))
    # the object of the game's globals follows CPlayer, whose .bss comes right before it, and CLensFlare, whose
    # .bss (g_bssSpacer_MAYBE) comes right behind it, follows it: its own lowest data says nothing about the code
    if 'JSRF/data_00231D40.cpp' in middle and 'JSRF/Player/CPlayer.cpp' in middle:
        middle['JSRF/data_00231D40.cpp'] = middle['JSRF/Player/CPlayer.cpp'] + 0.5
    if 'JSRF/data_0022FCE0.cpp' in middle and 'JSRF/Stage/CSysColiManager.cpp' in middle:
        middle['JSRF/data_0022FCE0.cpp'] = middle['JSRF/Stage/CSysColiManager.cpp'] - 0.1
    # the libraries' addresses were scaled above, so half a byte is not a small step for this one
    if 'XDK/DSound/globals.c' in middle and 'XDK/DSound/hrtf.cpp' in middle:
        middle['XDK/DSound/globals.c'] = middle['XDK/DSound/hrtf.cpp'] + 1e-7
    # data-only objects the rule above misplaces: after the object whose constants their strings follow in .rdata (a
    # constant claimed at its literal's address, or an object whose own data is only .bss, misleads it)
    # nlsdata2 follows _stricmp and heapinit follows strchr: the empty paragraph-aligned .data of each pads the words ahead
    # of __lc_clike and _amblksiz. constpow follows tenpow, the user of its tables: ulldvrm's empty paragraph-aligned .data
    # then comes ahead of the tables, which start on a paragraph, and not between them and xstring's type descriptor
    for u, after in (('JSRF/data_001CC118.cpp', 'JSRF/Menu/CSaveMenu.cpp'), ('JSRF/data_0021D5D0.cpp', 'JSRF/Hud/CFramedTransmission.cpp'),
                     ('JSRF/data_0021B950.cpp', 'JSRF/Menu/ScreenBars.cpp'), ('JSRF/data_0021C9E0.cpp', 'JSRF/data_0021B950.cpp'),
                     ('XDK/CRT/nlsdata2.c', 'XDK/CRT/_stricmp.asm'),
                     ('XDK/CRT/heapinit.c', 'XDK/CRT/strchr.asm'),
                     ('XDK/CRT/constpow.c', 'XDK/CRT/tenpow.c')):
        if u in middle and after in middle:
            middle[u] = middle[after] + 1e-9
    # xapiatls (only __tls_array, with an empty .text aligned to 2) is pulled in right ahead of xapiinit
    if 'XDK/Xapi/xapiinit.c' in middle:
        middle['XDK/Xapi/xapiatls.asm'] = middle['XDK/Xapi/xapiinit.c'] - 1e-9
    # uuid.lib comes after the C++ library: its ids follow xstring's
    for k, u in enumerate(('XDK/Uuid/unknwn.c', 'XDK/Uuid/cguid.c')):
        if u in middle and 'XDK/CRT/xstring.cpp' in middle:
            middle[u] = middle['XDK/CRT/xstring.cpp'] + 1e-7 * (k + 1)
    # .data opens with this one
    if 'JSRF/data_001EB86C.cpp' in middle:
        middle['JSRF/data_001EB86C.cpp'] = -0.5
    # the end of .bss, after the libraries' code: XGRPH's statics, CRI's large commons, the USB commons, the runtime's
    top = max(v for v in middle.values() if v < (1 << 39))
    for i, u in enumerate(('XDK/XGraphics/s3_intrf.cpp', 'CRI/data_00269A40.c', 'XDK/Usb/data_0027DBC0.asm', 'XDK/CRT/data_0027DC80.asm')):
        if u in middle:
            middle[u] = top + 1 + i
    # D3D's encoding tables open .rdata, right after the imports
    if 'XDK/D3D/data_001C4160.cpp' in middle:
        middle['XDK/D3D/data_001C4160.cpp'] = -1
    # an object that holds only what the image drops (a library member pulled in by unused code, an unused function the
    # fold's sort needs) names the object it stands right ahead of (`// LinkBefore: UNIT`, in its first lines); several
    # ahead of one object keep the order of their names
    ahead = collections.defaultdict(list)
    for u in every:
        if u in middle:
            continue
        path = paths.ROOT / 'src' / u
        m = LINK_BEFORE.search(path.read_text(encoding='utf-8', errors='replace')[:3000]) if path.exists() else None
        if m:
            ahead[m.group(1)].append(u)
    # an object with neither (linker directives only) has no place to keep; it adds nothing to the image
    standing = {u for us in ahead.values() for u in us}
    for u in every:
        if u not in standing:
            middle.setdefault(u, 1 << 40)
    units = []

    def place(u):
        # what stands ahead of an object goes first, and what stands ahead of that before it
        for a in sorted(ahead.get(u, ())):
            place(a)
        units.append(u)
    for u, _ in sorted(middle.items(), key=lambda kv: kv[1]):
        place(u)
    return [u for u in units if object_path(u).exists()]


def dos_stub(size):
    """A DOS stub of this size. The XBE's own header takes the place of the PE headers below 0x11000, so the stub
    pads them to that size and the sections land where the XBE has them."""
    head = bytearray(max(size, 0x40))
    head[0:2] = b'MZ'
    head[0x18:0x1A] = (0x40).to_bytes(2, 'little')
    path = OUT / 'stub.dos'
    path.write_bytes(bytes(head))
    return path


def rebase(exe, base=0x10000):
    """Applies the image's relocations to move it to base, in the file and in its map, as the imagebuilder does."""
    pe = bytearray(exe.read_bytes())
    lfanew = struct.unpack_from('<I', pe, 0x3C)[0]
    count = struct.unpack_from('<H', pe, lfanew + 6)[0]
    size = struct.unpack_from('<H', pe, lfanew + 20)[0]
    was = struct.unpack_from('<I', pe, lfanew + 24 + 28)[0]
    rva, length = struct.unpack_from('<II', pe, lfanew + 24 + 96 + 5 * 8)
    sections = [struct.unpack_from('<IIII', pe, lfanew + 24 + size + i * 40 + 8) for i in range(count)]

    def offset(a):
        return next(raw + a - va for vs, va, rawsize, raw in sections if va <= a < va + max(vs, rawsize))
    delta = base - was
    at = offset(rva)
    end = at + length
    while at < end:
        page, block = struct.unpack_from('<II', pe, at)
        for i in range(8, block, 2):
            entry = struct.unpack_from('<H', pe, at + i)[0]
            if entry >> 12 == 3:
                o = offset(page + (entry & 0xFFF))
                struct.pack_into('<I', pe, o, (struct.unpack_from('<I', pe, o)[0] + delta) & 0xFFFFFFFF)
        at += block
    struct.pack_into('<I', pe, lfanew + 24 + 28, base)
    exe.write_bytes(pe)
    themap = exe.with_suffix('.map')

    def move(m):
        value = int(m.group(2), 16)
        return m.group(1) + (f'{value + delta:08x}' if value >= was else m.group(2))
    themap.write_text(re.sub(r'^(\s*[0-9a-f]{4}:[0-9a-f]{8}\s+\S+\s+)([0-9a-f]{8})', move, themap.read_text(errors='replace'), flags=re.M), errors='replace')


def link(objs, extra=(), stub_size=0x40):
    exe = OUT / 't.exe'
    # /subsystem:xbox: only the thunks of .idata$5 stay in .rdata and the rest of the import directory gets a section of its own,
    # as in the original. It also steps sections by 0x20 (.text ends at 0x18CB30, D3D starts at 0x18CB40) and ignores /base, so
    # rebase() does what the imagebuilder does
    args = ['/nologo', '/machine:i386', '/subsystem:xbox', '/entry:mainCRTStartup', '/nodefaultlib', '/incremental:no',
            '/opt:ref', '/force:multiple', '/filealign:32', '/merge:.CRT=.data', f'/stub:{dos_stub(stub_size)}',
            f'/out:{exe}', f'/map:{exe.with_suffix(".map")}',
            # the kernel imports in the original's order: there it follows the order libraries were searched in
            *[f'/include:{n}' for n in (paths.ROOT / 'config/kernel_imports.txt').read_text(encoding='utf-8').split()],
            *objs, *extra,
            str(paths.XDK_LIB / 'xboxkrnl.lib')]
    rsp = OUT / 't.rsp'
    rsp.write_text('\n'.join(subprocess.list2cmdline([x]) for x in args) + '\n')
    env = dict(os.environ)
    env.pop('LINK', None)
    env.pop('_LINK_', None)
    return subprocess.run([str(paths.LINK), '@' + str(rsp)], cwd=OUT, env=env, capture_output=True, text=True,
                          errors='replace', timeout=580)


def objects():
    """The objects of the last link, in the order the linker read them."""
    return [line.strip().strip('"') for line in (OUT / 't.rsp').read_text(errors='replace').splitlines()
            if line.strip().strip('"').endswith('.obj')]


def fold_listing():
    """The last link done again with /verbose, its image and map kept apart from the real link's: the listing of every
    folded function, the copy the linker kept and the copies it replaced."""
    out = OUT / 'fold'
    out.mkdir(exist_ok=True)
    lines = [x for x in (OUT / 't.rsp').read_text(errors='replace').splitlines() if not x.strip('"').lower().startswith(('/out:', '/map:'))]
    lines += [f'/out:{out / "t.exe"}', f'/map:{out / "t.map"}', '/verbose']
    (out / 't.rsp').write_text('\n'.join(lines) + '\n')
    env = {k: v for k, v in os.environ.items() if k not in ('LINK', '_LINK_')}
    return subprocess.run([str(paths.LINK), '@' + str(out / 't.rsp')], cwd=OUT, env=env, capture_output=True, text=True,
                          errors='replace').stdout


DOLBY = ((0x27E080, '?AC3SuperExec@@3QBKB'), (0x27E3A0, '?AC3Loader@@3QBKB'), (0x27E920, '?AC3Dolby1@@3QBKB'),
         (0x27F3F0, '?AC3Dolby2@@3QBKB'), (0x281500, '?AC3Dolby3@@3QBKB'), (0x282E48, '?AC3Dolby4@@3QBKB'),
         (0x284998, '?AC3Dolby5@@3QBKB'), (0x284B90, '?AC3Dolby6@@3QBKB'))
DOLBY_END = 0x284DB8  # the encoder's configuration table follows: epdsp.cpp defines it


def import_jumps(image=None):
    """The jumps through the import table that the original's linker wrote into .text: [(address, import name)]."""
    image = image or Image()
    text = next(s for s in image.sections if s['name'] == '.text')
    base = text['virtual_address']
    data = bytes(image.read(base, text['virtual_size']))
    imports = (paths.ROOT / 'config/kernel_imports.txt').read_text(encoding='utf-8').split()
    iat = next(s for s in image.sections if s['name'] == '.rdata')['virtual_address']
    out = []
    for m in re.finditer(rb'\xff\x25(....)', data):
        target = struct.unpack('<I', m.group(1))[0]
        k = (target - iat) // 4
        if not target % 4 and 0 <= k < len(imports):
            out.append((base + m.start(), imports[k]))
    return out


def kernel_thunks(claims_by_unit, units):
    """The jumps through the import table the linker writes for kernel functions called without dllimport.

    It writes them where it pulls each import out of xboxkrnl.lib, and the original link searched the libraries in
    passes between its own: the first pass came after DSOUND's objects and before MUSASHI's, the next (RtlUnwind, for
    the runtime) after XGRAPH's. Our objects are all on the command line, and the linker searches libraries only after
    every object, so each run of jumps the original holds is built here as an object of its own and linked in ahead of
    the object that follows it there. Returns [(index in units, object path)]."""
    image = Image()
    text = next(s for s in image.sections if s['name'] == '.text')
    base = text['virtual_address']
    runs = []
    for at, name in import_jumps(image):
        if runs and runs[-1][-1][0] + 6 == at:
            runs[-1].append((at, name))
        else:
            runs.append([(at, name)])
    end = base + text['virtual_size']
    lowest = {u: min(x for x in a if base <= x < end) for u, a in claims_by_unit.items() if any(base <= x < end for x in a)}
    out = []
    for n, run in enumerate(runs):
        lines = ['.586', "_TEXT SEGMENT WORD PUBLIC USE32 'CODE'"]
        for _, imp in run:
            lines += [f'EXTERN {imp}:DWORD', f'PUBLIC {imp[len("__imp_"):]}', f'{imp[len("__imp_"):]}:', ' db 0FFh, 025h', f' dd {imp}']
        lines += ['_TEXT ENDS', 'END']
        src = OUT / f'kthunks{n}.asm'
        src.write_text('\n'.join(lines) + '\n')
        obj = OUT / f'kthunks{n}.obj'
        r = subprocess.run([str(paths.ML), '/nologo', '/c', '/coff', f'/Fo{obj}', str(src)], cwd=OUT, capture_output=True, text=True,
                           errors='replace')
        if r.returncode:
            raise SystemExit('kernel thunks: ' + r.stdout[-400:])
        # ahead of the object whose code comes next in .text
        following = min((a, u) for u, a in lowest.items() if a > run[0][0])[1]
        index = units.index(following)
        out.append((index, obj))
    return out


def dolby_input():
    """The DSP firmware Microsoft ships as a binary: a build input read from the user's XBE, never in the repository."""
    image = Image()
    section = next(s for s in image.sections if s['name'] == 'DOLBY')
    base = section['virtual_address']
    raw = image.data[section['file_offset']:section['file_offset'] + DOLBY_END - base]
    # no .model: it adds empty .text and .data sections aligned to 16, which pad the objects around the firmware
    lines = ['.586', 'DOLBY SEGMENT DWORD PUBLIC READONLY USE32']
    names = dict(DOLBY)
    lines += [f'PUBLIC {n}' for _, n in DOLBY]
    for off in range(0, len(raw) - 3, 4):
        label = names.get(base + off, '')
        word = int.from_bytes(raw[off:off + 4], 'little')
        lines.append(f'{label} dd 0{word:x}h')
    lines += ['DOLBY ENDS', 'end']
    src = OUT / 'dolby.asm'
    src.write_text('\n'.join(lines) + '\n')
    r = subprocess.run([str(paths.ML), '/nologo', '/c', '/coff', f'/Fo{OUT / "dolby.obj"}', str(src)], cwd=OUT, capture_output=True, text=True, errors='replace')
    if r.returncode:
        raise SystemExit('dolby: ' + r.stdout[-400:])
    return OUT / 'dolby.obj'


def stub(names):
    """Whatever nothing defines yet, so that the link finishes."""
    # no .model and no code: the model's empty .text and .data are aligned to 16 and pad whatever follows the stub
    lines = ['.586']
    if names:
        lines.append("_DATA SEGMENT DWORD PUBLIC USE32 'DATA'")
        for n in names:
            lines += [f'PUBLIC {n}', f'{n} dd 0']
        lines.append('_DATA ENDS')
    lines.append('end')
    src = OUT / 'stub.asm'
    src.write_text('\n'.join(lines) + '\n')
    env = dict(os.environ)
    env.pop('ML', None)
    r = subprocess.run([str(paths.ML), '/nologo', '/c', '/coff', '/Cx', f'/Fo{OUT / "stub.obj"}', str(src)], cwd=OUT, env=env,
                       capture_output=True, text=True, errors='replace')
    if r.returncode:
        raise SystemExit('stub failed: ' + r.stdout[-400:])


def build(functions, data, every):
    """Links the tree's objects in the original's order; the image, its map and the linker's output land in OUT.
    functions, data, every: as for order(). Returns the names nothing defines."""
    OUT.mkdir(parents=True, exist_ok=True)
    units = order(functions, data, every)
    objs = [str(object_path(u)) for u in units]
    code_at = collections.defaultdict(list)
    for unit, a in functions:
        code_at[unit].append(a)
    for index, obj in sorted(kernel_thunks(code_at, units), reverse=True):
        objs.insert(index, str(obj))
    # the imagebuilder drops .tls (all zero fill), so it has to come after DOLBY: the firmware goes in before the first
    # object with thread local data, which is also ahead of epdsp.cpp, whose table closes DOLBY
    tls = next((i for i, o in enumerate(objs) if any(s.name.startswith('.tls') for s in coff.Coff(Path(o).read_bytes()).sections)), len(objs))
    objs.insert(tls, str(dolby_input()))
    # no function is forced into the image: what stays is what something references, as in the original
    first = link(objs)
    undefined = set()
    for line in first.stdout.splitlines():
        m = re.search(r'unresolved external symbol (?:"[^"]*" \((\S+?)\)|(\S+))(?: referenced|$)', line)
        if m:
            undefined.add(m.group(1) or m.group(2))
    undefined.discard('_zzz')
    # a stub object only while a name is left undefined
    extra = []
    if undefined:
        stub(sorted(undefined))
        extra = [str(OUT / 'stub.obj')]
    second = link(objs, extra)
    if second.returncode:
        raise SystemExit('link failed: ' + second.stdout[-800:])
    # the stub pads the headers to the page the XBE's own header takes up; what the linker adds after the stub is only
    # known from a link, and the PE header sits on a 16 byte boundary
    def headers_end():
        pe = (OUT / 't.exe').read_bytes()
        lfanew = int.from_bytes(pe[0x3C:0x40], 'little')
        return lfanew + 24 + int.from_bytes(pe[lfanew + 20:lfanew + 22], 'little') + 40 * int.from_bytes(pe[lfanew + 6:lfanew + 8], 'little')
    stub_size = (0x40 + 0x1000 - headers_end()) & ~0xF
    second = link(objs, extra, stub_size)
    if not second.returncode and headers_end() > 0x1000:
        stub_size -= (headers_end() - 0x1000 + 0xF) & ~0xF
        second = link(objs, extra, stub_size)
    if second.returncode:
        raise SystemExit('link failed: ' + second.stdout[-800:])
    rebase(OUT / 't.exe')
    (OUT / 'link.log').write_text(second.stdout)
    (OUT / 'unresolved.txt').write_text('\n'.join(sorted(undefined)))
    return undefined


class Map:
    """The link's map: every public symbol, and the statics it lists, with its address and object.

    at[address] lists (name, object, function) for the symbols there; address[name] the addresses of a name (more than
    one for a static of the same name in several objects); place[name], beside each address, the name of the first
    contribution of its output section and its offset in that section; code the address ranges of the sections of class CODE.
    Objects are named as match.py names its .obj files."""

    LINE = re.compile(r'^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(f\s+)?(?:i\s+)?(\S+)\s*$')
    SECTION = re.compile(r'^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+([0-9a-f]{8})H\s+(\S+)\s+(CODE|DATA)\s*$')

    def __init__(self, path=MAP):
        self.at = collections.defaultdict(list)
        self.address = collections.defaultdict(list)
        self.place = collections.defaultdict(list)
        sections, bases, names = [], {}, {}
        for line in (Path(path).read_text(errors='replace') if path else '').splitlines():
            s = self.SECTION.match(line)
            if s:
                sections.append((int(s.group(1), 16), int(s.group(2), 16), int(s.group(3), 16), s.group(5)))
                names.setdefault(int(s.group(1), 16), s.group(4))
                continue
            m = self.LINE.match(line)
            if not m or m.group(6) == '<absolute>':
                continue
            name, a, function, obj = m.group(3), int(m.group(4), 16), bool(m.group(5)), m.group(6).split(':')[-1]
            bases.setdefault(int(m.group(1), 16), a - int(m.group(2), 16))
            self.at[a].append((name, obj, function))
            if a not in self.address[name]:
                self.address[name].append(a)
                self.place[name].append((names.get(int(m.group(1), 16)), int(m.group(2), 16)))
        self.code = [(bases[n] + offset, bases[n] + offset + length - 1) for n, offset, length, cls in sections
                     if cls == 'CODE' and length and n in bases]

    def function_at(self, address):
        return any(function for _, _, function in self.at.get(address, ()))
