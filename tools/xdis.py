#!/usr/bin/env python3
"""Disassemble the pinned XBE at a VA, with the link map's names for call/jump targets.

    python tools/xdis.py 0xVA [COUNT]       COUNT instructions (default 60)
    python tools/xdis.py 0xVA --to-ret      until the first ret
"""
import sys

import capstone

import link
from binary import Image


def names():
    return {a: link.coff.undecorate(rows[0][0])[0] for a, rows in link.Map().at.items() if any(f for _, _, f in rows)}


def main():
    va = int(sys.argv[1], 16)
    to_ret = '--to-ret' in sys.argv
    rest = [a for a in sys.argv[2:] if not a.startswith('--')]
    count = int(rest[0]) if rest else (100000 if to_ret else 60)
    image = Image()
    nm = names()
    section = next((s for s in image.sections if s['virtual_address'] <= va < s['virtual_address'] + s['file_size']), None)
    if section is None:
        sys.exit('VA not in a section')
    code = image.read(va, section['virtual_address'] + section['file_size'] - va)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    n = 0
    for ins in md.disasm(code, va):
        note = ''
        if ins.mnemonic in ('call', 'jmp') and ins.op_str.startswith('0x'):
            t = int(ins.op_str, 16)
            if t in nm:
                note = '  ; ' + nm[t]
        if ins.address in nm and ins.address != va:
            print(f'--- {nm[ins.address]}')
        print(f'{ins.address:08X}  {ins.bytes.hex():<20} {ins.mnemonic} {ins.op_str}{note}')
        n += 1
        if n >= count or (to_ret and ins.mnemonic == 'ret'):
            break


if __name__ == '__main__':
    main()
