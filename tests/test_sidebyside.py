#!/usr/bin/env python3
"""tools/match.py --diff: the `*` marker follows operand bytes, not only mnemonics.

Synthetic original and ours share every mnemonic. Ours differs in one stack slot and
carries an unrelocated call and absolute push (relocation fields, addend 0). Only the
stack-slot line may be marked; a length difference and a missing line are marked too.

Context: the marker once compared mnemonics only, so 0x585E0 showed no `*` despite 13
differing stack slots."""
import sys
from pathlib import Path

from capstone import Cs, CS_ARCH_X86, CS_MODE_32

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import match  # noqa: E402

BASE = 0x585E0
# push imm32; mov esi, [esp+disp8]; call rel32; ret
THEIRS = bytes.fromhex('68 81 74 18 00' '8B 74 24 30' 'E8 5B 17 FE FF' 'C3')
OURS = bytes.fromhex('68 00 00 00 00' '8B 74 24 34' 'E8 00 00 00 00' 'C3')
SITES = {1, 10}


def marks(text):
    return [line[0] for line in text.splitlines()[1:]]


def main():
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    failures = []
    got = marks(match.side_by_side_text(md, THEIRS, OURS, BASE, SITES))
    if got != [' ', '*', ' ', ' ']:
        failures.append(f'operand difference: marks {got}, want [" ", "*", " ", " "]')
    got = marks(match.side_by_side_text(md, THEIRS, THEIRS, BASE, set()))
    if '*' in got:
        failures.append(f'identical code marked: {got}')
    # ours lacks the final ret: the unpaired line is marked
    got = marks(match.side_by_side_text(md, THEIRS, OURS[:-1], BASE, SITES))
    if got[-1] != '*':
        failures.append(f'unpaired line not marked: {got}')
    # a short-form encoding (mov esi, [esp+0x30] via disp32) differs in length
    longer = THEIRS[:5] + bytes.fromhex('8B B4 24 30 00 00 00') + THEIRS[9:]
    got = marks(match.side_by_side_text(md, THEIRS, longer, BASE, set()))
    if got[1] != '*':
        failures.append(f'length difference not marked: {got}')
    for f in failures:
        print('FAIL', f)
    print('test_sidebyside:', 'ok' if not failures else f'{len(failures)} failure(s)')
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
