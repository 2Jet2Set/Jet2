#!/usr/bin/env python3
"""Write an XBE from linked sections.

Everything in the header is generated from the section table and config/xbe.json. What source cannot
produce is read from the user's own default.xbe at build time, so the repository holds none of it: the RSA
signature, the title's keys, the logo bitmap and the two media sections ($$XTIMAGE, $$XSIMAGE).

    python tools/xbewrite.py --extract        write config/xbe.json from the pinned XBE (no signature, keys or art)
    python tools/xbewrite.py --check          rebuild the XBE from its own sections; it must be byte-identical
    python tools/xbewrite.py --from PE --out XBE   build from a linked image
"""
import argparse
import hashlib
import json
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import paths  # noqa: E402

CONFIG = paths.ROOT / 'config' / 'xbe.json'
BASE = 0x10000
ENTRY_XOR = 0xA8FC57AB      # retail
THUNK_XOR = 0x5B6D40B6      # retail
HEADER_SIZE = 0x178
CERT_SIZE = 0x1D0
SECTION_HEADER = 56
PAGE = 0x1000
INPUT_SECTIONS = ('$$XTIMAGE', '$$XSIMAGE')


def u32(d, o):
    return struct.unpack_from('<I', d, o)[0]


def extract(xbe):
    """The header's content that source and the section table do not give, leaving out the build inputs."""
    def cstr(a):
        o = a - BASE
        return xbe[o:xbe.index(b'\0', o)].decode('latin1')
    c = HEADER_SIZE
    sections = []
    for i in range(u32(xbe, 0x11C)):
        o = u32(xbe, 0x120) - BASE + i * SECTION_HEADER
        sections.append({'name': cstr(u32(xbe, o + 20)), 'flags': u32(xbe, o), 'virtual_address': u32(xbe, o + 4), 'virtual_size': u32(xbe, o + 8)})
    libs = []
    for i in range(u32(xbe, 0x160)):
        o = u32(xbe, 0x164) - BASE + i * 16
        libs.append({'name': xbe[o:o + 8].rstrip(b'\0').decode(), 'version': list(struct.unpack_from('<HHH', xbe, o + 8)), 'flags': struct.unpack_from('<H', xbe, o + 14)[0]})
    return {
        'time': u32(xbe, 0x114), 'init_flags': u32(xbe, 0x124), 'tls': u32(xbe, 0x12C),
        'stack': u32(xbe, 0x130), 'pe_heap_reserve': u32(xbe, 0x134), 'pe_heap_commit': u32(xbe, 0x138),
        'pe_base': u32(xbe, 0x13C), 'pe_size': u32(xbe, 0x140), 'pe_checksum': u32(xbe, 0x144), 'pe_time': u32(xbe, 0x148),
        'entry': u32(xbe, 0x128) ^ ENTRY_XOR, 'kernel_thunk': u32(xbe, 0x158) ^ THUNK_XOR, 'non_kernel_imports': u32(xbe, 0x15C),
        'debug_path': cstr(u32(xbe, 0x14C)),
        'kernel_library': next(i for i, l in enumerate(libs) if u32(xbe, 0x168) == u32(xbe, 0x164) + i * 16),
        'xapi_library': next(i for i, l in enumerate(libs) if u32(xbe, 0x16C) == u32(xbe, 0x164) + i * 16),
        'libraries': libs, 'sections': sections,
        'certificate': {'time': u32(xbe, c + 4), 'title_id': u32(xbe, c + 8), 'title': xbe[c + 12:c + 12 + 80].decode('utf-16le').rstrip('\0'),
                        'alternate_ids': xbe[c + 0x5C:c + 0x9C].hex(), 'media': u32(xbe, c + 0x9C), 'region': u32(xbe, c + 0xA0),
                        'ratings': u32(xbe, c + 0xA4), 'disc': u32(xbe, c + 0xA8), 'version': u32(xbe, c + 0xAC)},
    }


def build_inputs(xbe):
    """What only the user's XBE has."""
    c = HEADER_SIZE
    logo = xbe[u32(xbe, 0x170) - BASE:u32(xbe, 0x170) - BASE + u32(xbe, 0x174)]
    return {'signature': xbe[4:0x104], 'certificate_keys': xbe[c + 0xB0:c + CERT_SIZE], 'logo': logo,
            'sections': {n: section_bytes(xbe, n) for n in INPUT_SECTIONS}}


def section_bytes(xbe, name):
    for i in range(u32(xbe, 0x11C)):
        o = u32(xbe, 0x120) - BASE + i * SECTION_HEADER
        a = u32(xbe, o + 20) - BASE
        if xbe[a:xbe.index(b'\0', a)].decode() == name:
            return xbe[u32(xbe, o + 12):u32(xbe, o + 12) + u32(xbe, o + 16)]
    raise KeyError(name)


def raw_size(name, data):
    """What of a section goes in the file: its contents without trailing zeros, in whole words."""
    if name in INPUT_SECTIONS:
        return len(data)
    return (len(data.rstrip(b'\0')) + 3) & ~3


def write(cfg, inputs, contents):
    """contents: section name -> its bytes (the linked image's, as long as its virtual size at most)."""
    secs = cfg['sections']
    n = len(secs)
    sec_at = HEADER_SIZE + CERT_SIZE
    pages_at = sec_at + n * SECTION_HEADER
    names_at = pages_at + 2 * (n + 1)
    names = bytearray()
    name_of = {}
    for s in secs:
        name_of[s['name']] = names_at + len(names)
        names += s['name'].encode() + b'\0'
    libs_at = (names_at + len(names) + 3) & ~3
    libs = bytearray()
    for l in cfg['libraries']:
        libs += l['name'].encode().ljust(8, b'\0') + struct.pack('<HHHH', *l['version'], l['flags'])
    path = cfg['debug_path']
    file_name = path.rsplit('\\', 1)[-1]
    unicode_at = libs_at + len(libs)
    uni = file_name.encode('utf-16le') + b'\0\0'
    path_at = unicode_at + len(uni)
    path_bytes = path.encode('latin1') + b'\0'
    file_at = path_at + len(path_bytes) - len(file_name) - 1
    logo_at = path_at + len(path_bytes)
    logo = inputs['logo']
    size_of_headers = (logo_at + len(logo) + 3) & ~3

    head = bytearray(size_of_headers)
    head[0:4] = b'XBEH'
    head[4:0x104] = inputs['signature']
    last = secs[-1]
    fields = {
        0x104: BASE, 0x108: size_of_headers, 0x10C: last['virtual_address'] + last['virtual_size'] - BASE, 0x110: HEADER_SIZE,
        0x114: cfg['time'], 0x118: BASE + HEADER_SIZE, 0x11C: n, 0x120: BASE + sec_at, 0x124: cfg['init_flags'],
        0x128: cfg['entry'] ^ ENTRY_XOR, 0x12C: cfg['tls'], 0x130: cfg['stack'], 0x134: cfg['pe_heap_reserve'], 0x138: cfg['pe_heap_commit'],
        0x13C: cfg['pe_base'], 0x140: cfg['pe_size'], 0x144: cfg['pe_checksum'], 0x148: cfg['pe_time'],
        0x14C: BASE + path_at, 0x150: BASE + file_at, 0x154: BASE + unicode_at, 0x158: cfg['kernel_thunk'] ^ THUNK_XOR, 0x15C: cfg['non_kernel_imports'],
        0x160: len(cfg['libraries']), 0x164: BASE + libs_at, 0x168: BASE + libs_at + cfg['kernel_library'] * 16, 0x16C: BASE + libs_at + cfg['xapi_library'] * 16,
        0x170: BASE + logo_at, 0x174: len(logo),
    }
    for o, v in fields.items():
        struct.pack_into('<I', head, o, v)

    c = cfg['certificate']
    cert = bytearray(CERT_SIZE)
    struct.pack_into('<III', cert, 0, CERT_SIZE, c['time'], c['title_id'])
    cert[12:12 + 80] = c['title'].encode('utf-16le').ljust(80, b'\0')
    cert[0x5C:0x9C] = bytes.fromhex(c['alternate_ids'])
    struct.pack_into('<IIIII', cert, 0x9C, c['media'], c['region'], c['ratings'], c['disc'], c['version'])
    cert[0xB0:] = inputs['certificate_keys']
    head[HEADER_SIZE:HEADER_SIZE + CERT_SIZE] = cert

    head[names_at:names_at + len(names)] = names
    head[libs_at:libs_at + len(libs)] = libs
    head[unicode_at:unicode_at + len(uni)] = uni
    head[path_at:path_at + len(path_bytes)] = path_bytes
    head[logo_at:logo_at + len(logo)] = logo

    body = bytearray()
    at = (size_of_headers + PAGE - 1) & ~(PAGE - 1)
    for i, s in enumerate(secs):
        data = inputs['sections'][s['name']] if s['name'] in INPUT_SECTIONS else contents[s['name']]
        size = raw_size(s['name'], data)
        raw = (bytes(data[:size]) + bytes(size))[:size]
        o = sec_at + i * SECTION_HEADER
        struct.pack_into('<9I', head, o, s['flags'], s['virtual_address'], s['virtual_size'], at, size, BASE + name_of[s['name']], 0,
                         BASE + pages_at + i * 2, BASE + pages_at + (i + 1) * 2)
        head[o + 36:o + 56] = hashlib.sha1(struct.pack('<I', size) + raw).digest()
        body += raw
        pad = -len(body) % PAGE
        # the file always ends past its last byte: a last section that fills its page gets another one
        body += bytes(pad if pad or i + 1 < len(secs) else PAGE)
        at += size + (-size % PAGE)
    return bytes(head) + bytes(-len(head) % PAGE) + bytes(body)


def own_sections(xbe, cfg):
    return {s['name']: section_bytes(xbe, s['name']) for s in cfg['sections']}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--extract', action='store_true')
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--from', dest='source')
    ap.add_argument('--out')
    args = ap.parse_args()
    xbe = paths.xbe_bytes()
    if args.extract:
        CONFIG.write_text(json.dumps(extract(xbe), indent=1) + '\n', encoding='utf-8')
        print('wrote', CONFIG.relative_to(paths.ROOT))
        return 0
    cfg = json.loads(CONFIG.read_text(encoding='utf-8'))
    inputs = build_inputs(xbe)
    if args.check:
        built = write(cfg, inputs, own_sections(xbe, cfg))
        same = built == xbe
        print('xbewrite:', 'byte-identical' if same else 'DIFFERS', len(built), len(xbe))
        if not same:
            for i, (a, b) in enumerate(zip(built, xbe)):
                if a != b:
                    print(f'  first difference at {i:#x}: {a:#04x} original {b:#04x}')
                    break
        return 0 if same else 1
    import coff
    pe = coff.PeImage(Path(args.source).read_bytes())
    contents = {n: r for n, _, _, r in pe.sections}
    Path(args.out).write_bytes(write(cfg, inputs, contents))
    return 0


if __name__ == '__main__':
    sys.exit(main())
