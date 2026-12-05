#!/usr/bin/env python3
"""Assembler and disassembler for the DSP56300, the core of the MCPX audio processor's two signal processors.

The syntax is Motorola's: one instruction per line, a label in the first column, `;` comments, parallel moves
after the data ALU operation (`mac x0,y0,a  x:(r0)+,x0  y:(r4)+,y0`). Operands take the forcing prefixes of
Motorola's assembler: `<` a short form, `>` a long one, `<<` an I/O short address. Without one, the assembler
takes the shortest form the value fits, so the source writes `>` wherever the program has a long form that a
short one could have encoded. Directives: `org S:addr` (S is p, x or y: the location counter and memory space of
the labels that follow; words are emitted in the order of the source), `dc` (words), `NAME equ expr` and `end`.
Labels that start with `_` are local to the label before them.

    python tools/dsp56k.py asm FILE.asm [--out FILE.h]      assemble; writes the words as C array items
    python tools/dsp56k.py dis ADDRESS COUNT [--org ADDR]   disassemble words of the pinned XBE
"""
import argparse
import re
import struct
import sys
from pathlib import Path

CC = ['cc', 'ge', 'ne', 'pl', 'nn', 'ec', 'lc', 'gt', 'cs', 'lt', 'eq', 'mi', 'nr', 'es', 'ls', 'le']
CC_IN = {name: i for i, name in enumerate(CC)} | {'hs': 0, 'lo': 8}

REG6 = {4: 'x0', 5: 'x1', 6: 'y0', 7: 'y1', 8: 'a0', 9: 'b0', 10: 'a2', 11: 'b2', 12: 'a1', 13: 'b1', 14: 'a', 15: 'b'}
for _i in range(8):
    REG6[0x10 + _i] = f'r{_i}'
    REG6[0x18 + _i] = f'n{_i}'
    REG6[0x20 + _i] = f'm{_i}'
REG6.update({0x2A: 'ep', 0x30: 'vba', 0x31: 'sc', 0x38: 'sz', 0x39: 'sr', 0x3A: 'omr', 0x3B: 'sp', 0x3C: 'ssh',
             0x3D: 'ssl', 0x3E: 'la', 0x3F: 'lc'})
REG6_IN = {name: v for v, name in REG6.items()}

TABLES = {
    'acc': ['a', 'b'],
    'xd': ['x0', 'x1', 'a', 'b'],          # X register of an XY or X:R move
    'yd': ['y0', 'y1', 'a', 'b'],          # Y register of an XY or R:Y move
    'x01': ['x0', 'x1'],
    'y01': ['y0', 'y1'],
    'jj': ['x0', 'y0', 'x1', 'y1'],        # DIV
    'lll': ['a10', 'b10', 'x', 'y', 'a', 'b', 'ab', 'ba'],
    'ee': ['mr', 'ccr', 'com', 'eom'],
    'xy': ['x', 'y'],
    'qqq': ['a0', 'b0', 'a1', 'b1', 'x0', 'y0', 'x1', 'y1'],   # INSERT
    'sss': [None, None, 'a1', 'b1', 'x0', 'y0', 'x1', 'y1'],   # shift counts and bit-field controls
}

# The data ALU operation of a parallel instruction, by its low byte.
ALU = [None] * 256


def _alu_table():
    sources = {2: 'x', 3: 'y', 4: 'x0', 5: 'y0', 6: 'x1', 7: 'y1'}
    for b in range(128):
        jjj, d, k = b >> 4 & 7, b >> 3 & 1, b & 7
        acc, other = 'ab'[d], 'ba'[d]
        if jjj == 0:
            ALU[b] = [None if d else 'move', f'tfr {other},{acc}', f'addr {other},{acc}', f'tst {acc}', None,
                      f'cmp {other},{acc}', f'subr {other},{acc}', f'cmpm {other},{acc}'][k]
        elif jjj == 1:
            ALU[b] = [f'add {other},{acc}', f'rnd {acc}', f'addl {other},{acc}', f'clr {acc}', f'sub {other},{acc}',
                      'max a,b' if d else 'maxm a,b', f'subl {other},{acc}', f'not {acc}'][k]
        elif jjj < 4:
            s = sources[jjj]
            left = jjj == 3
            ALU[b] = [f'add {s},{acc}', f'adc {s},{acc}', f'{"asl" if left else "asr"} {acc}',
                      f'{"lsl" if left else "lsr"} {acc}', f'sub {s},{acc}', f'sbc {s},{acc}',
                      f'{"neg" if left else "abs"} {acc}', f'{"rol" if left else "ror"} {acc}'][k]
        else:
            s = sources[jjj]
            ALU[b] = ['add', 'tfr', 'or', 'eor', 'sub', 'cmp', 'and', 'cmpm'][k] + f' {s},{acc}'
    pairs = ['x0,x0', 'y0,y0', 'x1,x0', 'y1,y0', 'x0,y1', 'y0,x0', 'x1,y0', 'y1,x1']
    for b in range(128, 256):
        qqq, d, k = b >> 4 & 7, b >> 3 & 1, b & 7
        ALU[b] = ['mpy', 'mpyr', 'mac', 'macr'][k & 3] + ' ' + ('-' if k & 4 else '') + f'{pairs[qqq]},{"ab"[d]}'


_alu_table()
ALU_IN = {text: b for b, text in enumerate(ALU) if text}
ALU_IN.update({text.replace(' ', ' +', 1): b for b, text in enumerate(ALU) if text and b >= 128 and ' -' not in text})


class AsmError(Exception):
    pass


# ---------------------------------------------------------------- expressions

TOKEN = re.compile(r'\s*(?:(\$[0-9a-fA-F]+)|(%[01]+)|(\d+)|([A-Za-z_][A-Za-z0-9_.]*)|(<<|>>|[-+*/&|^~()]))')


def evaluate(text, lookup):
    """Evaluates an expression. lookup(name) gives a symbol's value or None while it is unknown; the result is then
    None too."""
    tokens = []
    pos = 0
    text = text.strip()
    while pos < len(text):
        m = TOKEN.match(text, pos)
        if not m or m.end() == pos:
            raise AsmError(f'bad expression {text!r}')
        pos = m.end()
        if m.group(1):
            tokens.append(int(m.group(1)[1:], 16))
        elif m.group(2):
            tokens.append(int(m.group(2)[1:], 2))
        elif m.group(3):
            tokens.append(int(m.group(3)))
        elif m.group(4):
            tokens.append(('sym', m.group(4)))
        else:
            tokens.append(m.group(5))
    unknown = [False]
    at = [0]

    def peek():
        return tokens[at[0]] if at[0] < len(tokens) else None

    def take():
        at[0] += 1
        return tokens[at[0] - 1]

    def unary():
        t = take() if peek() is not None else None
        if t == '-':
            return -unary()
        if t == '+':
            return unary()
        if t == '~':
            return ~unary()
        if t == '(':
            v = binary(0)
            if take() != ')':
                raise AsmError(f'bad expression {text!r}')
            return v
        if isinstance(t, int):
            return t
        if isinstance(t, tuple):
            v = lookup(t[1])
            if v is None:
                unknown[0] = True
                return 0
            return v
        raise AsmError(f'bad expression {text!r}')

    levels = [('|',), ('^',), ('&',), ('<<', '>>'), ('+', '-'), ('*', '/')]

    def binary(level):
        if level == len(levels):
            return unary()
        v = binary(level + 1)
        while peek() in levels[level]:
            op = take()
            w = binary(level + 1)
            v = {'|': v | w, '^': v ^ w, '&': v & w, '<<': v << w, '>>': v >> w, '+': v + w, '-': v - w,
                 '*': v * w, '/': v // w if w else 0}[op]
        return v

    v = binary(0)
    if at[0] != len(tokens):
        raise AsmError(f'bad expression {text!r}')
    return None if unknown[0] else v


def hexval(v, digits=0):
    return f'${v:0{digits}X}'


# ---------------------------------------------------------------- operand fields
#
# A field turns some letters of an instruction pattern into operand text and back. dec(f, ctx) returns the text or
# None when the bits are no valid operand; enc(f, text, ctx) returns {letter: value} or None when the text does not
# fit. f gives the letters' values (f.get('MR') is M and R concatenated) and the field's argument.

OPERAND = r'[^,\s]+'


class Field:
    def __init__(self, kind, letters, arg, template):
        self.kind, self.letters, self.arg, self.t = kind, letters, arg, template
        self.vals = None

    def width(self, letters=None):
        return sum(len(self.t.bits[c]) for c in (letters or self.letters))

    def get(self, letters=None):
        v = 0
        for c in letters or self.letters:
            v = v << len(self.t.bits[c]) | self.vals[c]
        return v

    def put(self, value, letters=None):
        out = {}
        for c in reversed(letters or self.letters):
            n = len(self.t.bits[c])
            out[c] = value & ((1 << n) - 1)
            value >>= n
        return out if value == 0 else None

    def space(self):
        if self.arg in ('x', 'y', 'p'):
            return self.arg
        return 'xy'[self.vals[self.arg]]


def strip_force(text):
    """Returns the text without a forcing prefix and the prefix ('', '<', '<<' or '>')."""
    for p in ('<<', '<', '>'):
        if text.startswith(p):
            return text[len(p):], p
    return text, ''


class NoMatch(Exception):
    """The operand text is not of the kind a field wants."""


NOT_EXPR = re.compile(r'^(#|\(r[0-7]|-\(|[xyl]:)', re.IGNORECASE)


def value_of(text, ctx):
    if text.lower() in REG6_IN or NOT_EXPR.match(text):
        raise NoMatch
    v = evaluate(text, ctx.lookup)
    if v is None:
        ctx.unknown = True
    return v


def fits_signed(v, bits):
    return -(1 << (bits - 1)) <= v < (1 << (bits - 1))


EA_RN = ['(r{0})-n{0}', '(r{0})+n{0}', '(r{0})-', '(r{0})+', '(r{0})', '(r{0}+n{0})', None, '-(r{0})']
EA_RN_IN = [re.compile('^' + re.escape(f).replace(r'\{0\}', r'r?([0-7])').replace('r?', '') + '$') if f else None
            for f in EA_RN]


def rn_text(mode, r):
    return EA_RN[mode].format(r)


def rn_parse(text):
    for mode, rx in enumerate(EA_RN_IN):
        if rx:
            m = rx.match(text)
            if m and len(set(m.groups())) == 1:
                return mode, int(m.group(1))
    return None


def dec_reg6(f, ctx):
    return REG6.get(f.get())


def enc_reg6(f, text, ctx):
    v = REG6_IN.get(text.lower())
    return f.put(v) if v is not None and v < (1 << f.width()) else None


def dec_reg5(f, ctx):
    v = f.get()
    return REG6.get(v) if v >= 4 else None


def enc_reg5(f, text, ctx):
    v = REG6_IN.get(text.lower())
    return f.put(v) if v is not None and 4 <= v < 0x20 else None


def dec_ctl(f, ctx):
    return REG6.get(0x20 | f.get())


def enc_ctl(f, text, ctx):
    v = REG6_IN.get(text.lower())
    return f.put(v & 0x1F) if v is not None and v >= 0x20 else None


def dec_tab(f, ctx):
    table = TABLES[f.arg]
    v = f.get()
    return table[v] if v < len(table) else None


def enc_tab(f, text, ctx):
    table = TABLES[f.arg]
    return f.put(table.index(text.lower())) if text.lower() in table else None


def dec_cc(f, ctx):
    return CC[f.get()]


def enc_cc(f, text, ctx):
    v = CC_IN.get(text.lower())
    return None if v is None else f.put(v)


def dec_num(f, ctx):
    return str(f.get())


def enc_num(f, text, ctx):
    if not re.fullmatch(r'\d+', text):
        return None
    return f.put(int(text))


def dec_ea(f, ctx):
    """MMMRRR: the register modes, and with the argument's space the absolute address of a word after it."""
    mode, r = f.get('M'), f.get('R')
    if mode != 6:
        return rn_text(mode, r)
    if r != 0 or ctx.ext is None or f.kind == 'ear':
        return None
    ctx.used_ext = True
    return ctx.address(f.space(), ctx.ext, '>' if ctx.force else '')


def enc_ea(f, text, ctx):
    rn = rn_parse(text.lower())
    if rn:
        return f.put(rn[0], 'M') | f.put(rn[1], 'R')
    if f.kind == 'ear':
        return None
    body, force = strip_force(text)
    if force.startswith('<') or body.startswith(('#', '(', '-(')):
        return None
    v = value_of(body, ctx)
    ctx.ext = (v or 0) & 0xFFFFFF
    return {'M': 6, 'R': 0}


def dec_eal(f, ctx):
    """MMRRR, the update modes of LUA and the parallel update."""
    return rn_text(f.get('M'), f.get('R'))


def enc_eal(f, text, ctx):
    rn = rn_parse(text.lower())
    if rn and rn[0] < 4:
        return f.put(rn[0], 'M') | f.put(rn[1], 'R')
    return None


XY_MODE = [4, 1, 2, 3]


def dec_eax(f, ctx):
    return rn_text(XY_MODE[f.get('M')], f.get('R'))


def enc_eax(f, text, ctx):
    rn = rn_parse(text.lower())
    if rn and rn[0] in XY_MODE:
        return f.put(XY_MODE.index(rn[0]), 'M') | f.put(rn[1], 'R')
    return None


def dec_eay(f, ctx):
    """The Y address of an XY move: its register is in the other bank from the X one."""
    r = f.get('r') | (0 if f.get('R') & 4 else 4)
    return rn_text(XY_MODE[f.get('m')], r)


def enc_eay(f, text, ctx):
    rn = rn_parse(text.lower())
    if not rn or rn[0] not in XY_MODE or (rn[1] & 4) == (f.vals['R'] & 4):
        return None
    return f.put(XY_MODE.index(rn[0]), 'm') | f.put(rn[1] & 3, 'r')


def dec_imm(f, ctx):
    """#xxxx in the word after the instruction."""
    if ctx.ext is None:
        return None
    ctx.used_ext = True
    return '#' + ('>' if ctx.force else '') + ctx.immediate(ctx.ext)


def enc_imm(f, text, ctx):
    if not text.startswith('#'):
        return None
    body, force = strip_force(text[1:])
    if force.startswith('<'):
        return None
    v = value_of(body, ctx)
    if v is not None and not -(1 << 23) <= v < (1 << 24):
        return None
    ctx.ext = (v or 0) & 0xFFFFFF
    return {}


def dec_short(f, ctx):
    """#xx, an unsigned short immediate."""
    return '#' + ctx.immediate(f.get())


def enc_short(f, text, ctx):
    if not text.startswith('#'):
        return None
    body, force = strip_force(text[1:])
    if force == '>':
        return None
    v = value_of(body, ctx)
    if v is None:
        return f.put(0)
    return f.put(v) if 0 <= v < (1 << f.width()) else None


def imm8_left(f):
    # The short immediate of a parallel move fills the top byte of a data ALU register and the low byte of the rest.
    return f.vals[f.arg] in (4, 5, 6, 7, 14, 15)


def dec_imm8(f, ctx):
    v = f.get()
    if imm8_left(f):
        return '#' + ctx.immediate(v << 16)
    return '#' + ctx.immediate(v)


def enc_imm8(f, text, ctx):
    if not text.startswith('#'):
        return None
    body, force = strip_force(text[1:])
    if force == '>':
        return None
    v = value_of(body, ctx)
    if v is None:
        return f.put(0)
    v &= 0xFFFFFF if v < 0 else -1
    if imm8_left(f):
        return f.put(v >> 16) if v & 0xFFFF == 0 and 0 <= v < (1 << 24) else None
    return f.put(v) if 0 <= v < 256 else None


def dec_aa(f, ctx):
    """An absolute short address, 0 to $3F."""
    return ctx.address(f.space(), f.get(), '')


def enc_aa(f, text, ctx):
    body, force = strip_force(text)
    if force in ('>', '<<') or body.startswith(('#', '(', '-(')):
        return None
    v = value_of(body, ctx)
    if v is None:
        return f.put(0)
    return f.put(v) if 0 <= v < 64 else None


def dec_io(f, ctx):
    """An I/O short address: $FFFFC0 on (pp) or $FFFF80 on (qq)."""
    return ctx.address(f.space(), int(f.kind == 'pp' and 0xFFFFC0 or 0xFFFF80) + f.get(), '')


def enc_io(f, text, ctx):
    body, force = strip_force(text)
    if force in ('>', '<') or body.startswith(('#', '(', '-(')):
        return None
    base = 0xFFFFC0 if f.kind == 'pp' else 0xFFFF80
    v = value_of(body, ctx)
    if v is None:
        return f.put(0)
    return f.put(v - base) if base <= v < base + 64 else None


def dec_pshort(f, ctx):
    """A 12-bit program address of JMP, JSR, Jcc and JScc."""
    return ctx.address('p', f.get(), '')


def enc_pshort(f, text, ctx):
    body, force = strip_force(text)
    if force in ('>', '<<'):
        return None
    v = value_of(body, ctx)
    if v is None:
        return f.put(0)
    return f.put(v) if 0 <= v < 4096 else None


def dec_plong(f, ctx):
    if ctx.ext is None:
        return None
    ctx.used_ext = True
    return ctx.address('p', ctx.ext, '>' if ctx.force else '')


def enc_plong(f, text, ctx):
    body, force = strip_force(text)
    if force.startswith('<'):
        return None
    ctx.ext = (value_of(body, ctx) or 0) & 0xFFFFFF
    return {}


def dec_rel(f, ctx):
    """A branch displacement from the instruction: 9 bits in the word, or the word after it."""
    if f.kind == 'rel9':
        disp = f.get()
        disp -= (disp & 0x100) << 1
        force = ''
    else:
        if ctx.ext is None:
            return None
        ctx.used_ext = True
        disp = ctx.ext - ((ctx.ext & 0x800000) << 1)
        force = '>' if ctx.force else ''
    return ctx.address('p', (ctx.pc + disp) & 0xFFFFFF, force)


def enc_rel(f, text, ctx):
    body, force = strip_force(text)
    if force == '<<' or (force == '>' and f.kind == 'rel9') or (force == '<' and f.kind != 'rel9'):
        return None
    v = value_of(body, ctx)
    disp = 0 if v is None else v - ctx.pc
    if f.kind == 'rel9':
        return f.put(disp & 0x1FF) if fits_signed(disp, 9) else None
    ctx.ext = disp & 0xFFFFFF
    return {}


def dec_la(f, ctx):
    """The loop address of DO: the word after it holds the address of the loop's last instruction, and the source
    names the address behind it. DOR holds it as a displacement."""
    if ctx.ext is None:
        return None
    ctx.used_ext = True
    end = ctx.ext + 1 if f.kind == 'la' else ctx.pc + ctx.ext - ((ctx.ext & 0x800000) << 1) + 1
    return ctx.address('p', end & 0xFFFFFF, '')


def enc_la(f, text, ctx):
    v = value_of(text, ctx)
    v = ctx.pc + 1 if v is None else v
    ctx.ext = (v - 1 if f.kind == 'la' else v - 1 - ctx.pc) & 0xFFFFFF
    return {}


def dec_count(f, ctx):
    return '#' + ctx.immediate(f.get())


def dec_bit(f, ctx):
    v = f.get()
    return f'#{v}' if v < 24 else None


def enc_bit(f, text, ctx):
    if not text.startswith('#'):
        return None
    v = value_of(text[1:], ctx)
    return f.put(v or 0) if v is None or 0 <= v < 24 else None


def dec_rnd(f, ctx):
    """(Rn+aa): a register and a signed 7-bit displacement."""
    disp = f.get('a')
    disp -= (disp & 0x40) << 1
    return f'(r{f.get("R")}{disp:+d})'


def enc_rnd(f, text, ctx):
    m = re.fullmatch(r'\(r([0-7])\s*([-+])(.+)\)', text, re.IGNORECASE)
    if not m or m.group(3).lower() in REG6_IN or m.group(3).startswith('>'):
        return None
    v = value_of(m.group(2) + m.group(3), ctx) or 0
    if not fits_signed(v, 7):
        return None
    return f.put(int(m.group(1)), 'R') | f.put(v & 0x7F, 'a')


def dec_rnl(f, ctx):
    """(Rn+xxxx): a register and a displacement in the word after the instruction."""
    if ctx.ext is None:
        return None
    ctx.used_ext = True
    disp = ctx.ext - ((ctx.ext & 0x800000) << 1)
    return f'(r{f.get("R")}' + ('+>' if ctx.force else '+' if disp >= 0 else '') + f'{disp})'


def enc_rnl(f, text, ctx):
    m = re.fullmatch(r'\(r([0-7])\s*([-+])(>?)(.+)\)', text, re.IGNORECASE)
    if not m or m.group(4).lower() in REG6_IN:
        return None
    v = value_of(m.group(2) + m.group(4), ctx) or 0
    ctx.ext = v & 0xFFFFFF
    return f.put(int(m.group(1)), 'R')


def dec_rn4(f, ctx):
    v = f.get()
    return f'{"rn"[v >> 3]}{v & 7}'


def enc_rn4(f, text, ctx):
    m = re.fullmatch(r'([rn])([0-7])', text.lower())
    return f.put('rn'.index(m.group(1)) << 3 | int(m.group(2))) if m else None


def dec_rn5(f, ctx):
    v = f.get()
    return f'{"rn"[v >> 3 & 1]}{v & 7}' if v >> 4 else None


def enc_rn5(f, text, ctx):
    m = re.fullmatch(r'([rn])([0-7])', text.lower())
    return f.put(0x10 | 'rn'.index(m.group(1)) << 3 | int(m.group(2))) if m else None


def dec_tsrc(f, ctx):
    """The first source of Tcc: X0, Y0, X1, Y1 or the other accumulator."""
    v = f.get()
    if v == 0:
        return 'ba'[f.vals[f.arg]]
    return {4: 'x0', 5: 'y0', 6: 'x1', 7: 'y1'}.get(v)


def enc_tsrc(f, text, ctx):
    t = text.lower()
    if t in ('a', 'b'):
        return f.put(0) if t == 'ba'[f.vals[f.arg]] else None
    v = {'x0': 4, 'y0': 5, 'x1': 6, 'y1': 7}.get(t)
    return None if v is None else f.put(v)


def dec_reg(f, ctx):
    return f'r{f.get()}'


def enc_reg(f, text, ctx):
    m = re.fullmatch(r'r([0-7])', text.lower())
    return f.put(int(m.group(1))) if m else None


FIELDS = {
    # kind: (decode, encode, needs another field's value first)
    'r6': (dec_reg6, enc_reg6, False), 'r5': (dec_reg5, enc_reg5, False), 'ctl': (dec_ctl, enc_ctl, False),
    't': (dec_tab, enc_tab, False), 'cc': (dec_cc, enc_cc, False), 'ea': (dec_ea, enc_ea, False),
    'ear': (dec_ea, enc_ea, False), 'eal': (dec_eal, enc_eal, False), 'eax': (dec_eax, enc_eax, False),
    'eay': (dec_eay, enc_eay, True), 'imm': (dec_imm, enc_imm, False), 'short': (dec_short, enc_short, False),
    'imm8': (dec_imm8, enc_imm8, True), 'aa': (dec_aa, enc_aa, False), 'pp': (dec_io, enc_io, False),
    'qq': (dec_io, enc_io, False), 'pshort': (dec_pshort, enc_pshort, False), 'plong': (dec_plong, enc_plong, False),
    'rel9': (dec_rel, enc_rel, False), 'rel': (dec_rel, enc_rel, False), 'la': (dec_la, enc_la, False),
    'dorla': (dec_la, enc_la, False), 'count': (dec_count, enc_short, False), 'bit': (dec_bit, enc_bit, False),
    'rnd': (dec_rnd, enc_rnd, False), 'rnl': (dec_rnl, enc_rnl, False), 'rn4': (dec_rn4, enc_rn4, False),
    'rn5': (dec_rn5, enc_rn5, False), 'tsrc': (dec_tsrc, enc_tsrc, True), 'reg': (dec_reg, enc_reg, False),
    'num': (dec_num, enc_num, False),
}
DEFAULT_LETTERS = {'r6': 'D', 'r5': 'd', 'ctl': 'd', 'cc': 'C', 'ea': 'MR', 'ear': 'MR', 'eal': 'MR', 'eax': 'MR',
                   'eay': 'mrR', 'imm': '', 'short': 'i', 'imm8': 'i', 'aa': 'a', 'pp': 'p', 'qq': 'q',
                   'pshort': 'a', 'plong': '', 'rel9': 'a', 'rel': '', 'la': '', 'dorla': '', 'count': 'hi',
                   'bit': 'b', 'rnd': 'Ra', 'rnl': 'R', 'rn4': 'd', 'rn5': 'd', 'reg': 'R'}


class Template:
    """One instruction form: a pattern of 24 bits ('0', '1' or a field letter; '+' after it for an extension word)
    and its text, whose {kind:letters:arg} placeholders are fields."""

    def __init__(self, pattern, text):
        pattern = pattern.replace(' ', '')
        self.ext = pattern.endswith('+')
        pattern = pattern.rstrip('+')
        assert len(pattern) == 24, pattern
        self.mask = self.value = 0
        self.bits = {}
        for i, c in enumerate(pattern):
            pos = 23 - i
            if c in '01':
                self.mask |= 1 << pos
                self.value |= int(c) << pos
            else:
                self.bits.setdefault(c, []).append(pos)
        self.text = text
        self.fields = []
        rx = ''
        last = 0
        for m in re.finditer(r'\{(\w+)(?::(\w*))?(?::(\w+))?\}', text):
            rx += self._literal(text[last:m.start()])
            kind = m.group(1)
            letters = m.group(2) if m.group(2) is not None else DEFAULT_LETTERS.get(kind, '')
            f = Field(kind, letters, m.group(3), self)
            self.fields.append(f)
            rx += f'({OPERAND})' if kind != 'cc' else r'([a-z]{2})'
            last = m.end()
        rx += self._literal(text[last:])
        self.regex = re.compile('^' + rx + '$', re.IGNORECASE)
        self.mnemonic = re.match(r'[a-z]*', text).group(0)

    @staticmethod
    def _literal(s):
        out = ''
        for part in re.split(r'(\s+)', s):
            out += r'\s+' if part.isspace() else re.escape(part)
        return out

    def decode(self, word, ctx):
        if word & self.mask != self.value:
            return None
        vals = {c: sum(((word >> pos) & 1) << (len(positions) - 1 - i) for i, pos in enumerate(positions))
                for c, positions in self.bits.items()}
        ctx.used_ext = False
        pieces = []
        for f in self.fields:
            f.vals = vals
            s = FIELDS[f.kind][0](f, ctx)
            if s is None:
                return None
            pieces.append(s)
        it = iter(pieces)
        return re.sub(r'\{[^}]*\}', lambda m: next(it), self.text)

    def encode(self, text, ctx):
        m = self.regex.match(text)
        if not m:
            return None
        vals = {}
        ctx.ext = None
        groups = list(zip(self.fields, m.groups()))
        for late in (False, True):
            for f, s in groups:
                if FIELDS[f.kind][2] != late:
                    continue
                f.vals = vals
                try:
                    got = FIELDS[f.kind][1](f, s, ctx)
                except NoMatch:
                    return None
                if got is None:
                    return None
                for c, v in got.items():
                    if vals.get(c, v) != v:
                        return None
                    vals[c] = v
        word = self.value
        for c, positions in self.bits.items():
            v = vals.get(c, 0 if c == 'o' else None)
            if v is None:
                return None
            for i, pos in enumerate(positions):
                word |= ((v >> (len(positions) - 1 - i)) & 1) << pos
        return [word] if ctx.ext is None else [word, ctx.ext]


def bit_ops():
    """BCLR, BSET, BCHG, BTST and the jumps and branches on a bit, in their addressing forms."""
    out = []
    for name, hi, low, jump in [('bclr', '00001010', '0S0', False), ('bset', '00001010', '0S1', False),
                                ('bchg', '00001011', '0S0', False), ('btst', '00001011', '0S1', False),
                                ('jclr', '00001010', '1S0', True), ('jset', '00001010', '1S1', True),
                                ('jsclr', '00001011', '1S0', True), ('jsset', '00001011', '1S1', True)]:
        target = ',{plong}' if jump else ''
        plus = '+' if jump else ''
        qq = {'bclr': '0000000100', 'bset': '0000000100', 'bchg': '0000000101', 'btst': '0000000101',
              'jclr': '0000000110', 'jset': '0000000110', 'jsclr': '0000000111', 'jsset': '0000000111'}[name]
        reg = {'jclr': '000', 'jset': '001', 'bclr': '010', 'bset': '011',
               'jsclr': '000', 'jsset': '001', 'bchg': '010', 'btst': '011'}[name]
        out += [(hi + '01MMMRRR' + low + 'bbbbb' + plus, f'{name} {{bit}},{{t:S:xy}}:{{ear:MR:S}}{target}'),
                (hi + '00aaaaaa' + low + 'bbbbb' + plus, f'{name} {{bit}},{{t:S:xy}}:{{aa:a:S}}{target}'),
                (hi + '10pppppp' + low + 'bbbbb' + plus, f'{name} {{bit}},{{t:S:xy}}:{{pp:p:S}}{target}'),
                (qq + 'qqqqqq' + low + 'bbbbb' + plus, f'{name} {{bit}},{{t:S:xy}}:{{qq:q:S}}{target}')]
        if not jump:
            out.append((hi + '01110000' + low + 'bbbbb+', f'{name} {{bit}},{{t:S:xy}}:{{ea:MR:S}}'))
        out.append((hi + '11DDDDDD' + reg + 'bbbbb' + plus, f'{name} {{bit}},{{r6}}{target}'))
    for name, base, qs, s in [('brclr', '00001100', '0', '0'), ('brset', '00001100', '0', '1'),
                              ('bsclr', '00001101', '1', '0'), ('bsset', '00001101', '1', '1')]:
        out.append((base + '10MMMRRR0S' + s + 'bbbbb+', f'{name} {{bit}},{{t:S:xy}}:{{ear:MR:S}},{{rel}}'))
        out.append((base + '10aaaaaa1S' + s + 'bbbbb+', f'{name} {{bit}},{{t:S:xy}}:{{aa:a:S}},{{rel}}'))
        out.append((base + '11pppppp0S' + s + 'bbbbb+', f'{name} {{bit}},{{t:S:xy}}:{{pp:p:S}},{{rel}}'))
        out.append(('0000010010qqqqqq' + qs + 'S' + s + 'bbbbb+', f'{name} {{bit}},{{t:S:xy}}:{{qq:q:S}},{{rel}}'))
        out.append((base + '11DDDDDD10' + s + 'bbbbb+', f'{name} {{bit}},{{r6}},{{rel}}'))
    return out


# The instructions without a parallel move, the first that fits a word or a line wins: short forms come first.
NONPARALLEL = [
    ('000000000000000000000000', 'nop'),
    ('000000000000000000000001', 'pflushun'),
    ('000000000000000000000010', 'pfree'),
    ('000000000000000000000011', 'pflush'),
    ('000000000000000000000100', 'rti'),
    ('000000000000000000000101', 'illegal'),
    ('000000000000000000000110', 'trap'),
    ('00000000000000000000100d', 'inc {t:d:acc}'),
    ('00000000000000000000101d', 'dec {t:d:acc}'),
    ('000000000000000000001100', 'rts'),
    ('00000000000000000001CCCC', 'trap{cc}'),
    ('000000000000000010000100', 'reset'),
    ('000000000000000010000110', 'wait'),
    ('000000000000000010000111', 'stop'),
    ('000000000000000010001100', 'enddo'),
    ('000000000000001000000000', 'debug'),
    ('000000000000001000000010+', 'dor forever,{dorla}'),
    ('000000000000001000000011+', 'do forever,{la}'),
    ('00000000000000100001CCCC', 'brk{cc}'),
    ('00000000000000110000CCCC', 'debug{cc}'),
    ('00000000iiiiiiii101110EE', 'andi {short},{t:E:ee}'),
    ('00000000iiiiiiii111110EE', 'ori {short},{t:E:ee}'),
    ('000000011000000001JJd000', 'div {t:J:jj},{t:d:acc}'),
    ('0000000111011RRR0001d101', 'norm {reg},{t:d:acc}'),
    ('0000000101iiiiii1000d000', 'add {short},{t:d:acc}'),
    ('00000001010000001100d000+', 'add {imm},{t:d:acc}'),
    ('0000000101iiiiii1000d100', 'sub {short},{t:d:acc}'),
    ('00000001010000001100d100+', 'sub {imm},{t:d:acc}'),
    ('0000000101iiiiii1000d101', 'cmp {short},{t:d:acc}'),
    ('00000001010000001100d101+', 'cmp {imm},{t:d:acc}'),
    ('0000000101iiiiii1000d110', 'and {short},{t:d:acc}'),
    ('00000001010000001100d110+', 'and {imm},{t:d:acc}'),
    ('0000000101iiiiii1000d010', 'or {short},{t:d:acc}'),
    ('00000001010000001100d010+', 'or {imm},{t:d:acc}'),
    ('0000000101iiiiii1000d011', 'eor {short},{t:d:acc}'),
    ('00000001010000001100d011+', 'eor {imm},{t:d:acc}'),
    ('000000010100000111qqd000+', 'mpyi {imm},{t:q:jj},{t:d:acc}'),
    ('000000010100000111qqd100+', 'mpyi -{imm},{t:q:jj},{t:d:acc}'),
    ('00000010CCCC00000JJJd000', 't{cc} {tsrc:J:d},{t:d:acc}'),
    ('00000011CCCC0ttt0JJJdTTT', 't{cc} {tsrc:J:d},{t:d:acc} {reg:t},{reg:T}'),
    ('00000010CCCC1ttt00000TTT', 't{cc} {reg:t},{reg:T}'),
    ('00000100010MMRRR000ddddd', 'lua {eal},{rn5}'),
    ('0000010000aaaRRRaaaadddd', 'lua {rnd},{rn4}'),
    ('00000101iiiiiiii101ddddd', 'movec {short},{ctl}'),
    ('0000010111110100001ddddd+', 'movec {imm},{ctl}'),
    ('0000010110aaaaaa0s1ddddd', 'movec {t:s:xy}:{aa:a:s},{ctl}'),
    ('0000010100aaaaaa0s1ddddd', 'movec {ctl},{t:s:xy}:{aa:a:s}'),
    ('0000010111MMMRRR0s1ddddd+', 'movec {t:s:xy}:{ea:MR:s},{ctl}'),
    ('0000010101MMMRRR0s1ddddd+', 'movec {ctl},{t:s:xy}:{ea:MR:s}'),
    ('0000010001eeeeee101ddddd', 'movec {ctl},{r6:e}'),
    ('0000010011eeeeee101ddddd', 'movec {r6:e},{ctl}'),
    ('0000011110aaaaaa00dddddd', 'movem p:{aa:a:p},{r6:d}'),
    ('0000011100aaaaaa00dddddd', 'movem {r6:d},p:{aa:a:p}'),
    ('0000011111MMMRRR10dddddd+', 'movem p:{ea:MR:p},{r6:d}'),
    ('0000011101MMMRRR10dddddd+', 'movem {r6:d},p:{ea:MR:p}'),
    ('0000100s11dddddd00pppppp', 'movep {r6:d},{t:s:xy}:{pp:p:s}'),
    ('0000100s01dddddd00pppppp', 'movep {t:s:xy}:{pp:p:s},{r6:d}'),
    ('0000100s1111010010pppppp+', 'movep {imm},{t:s:xy}:{pp:p:s}'),
    ('0000100s11MMMRRR1Spppppp+', 'movep {t:S:xy}:{ea:MR:S},{t:s:xy}:{pp:p:s}'),
    ('0000100s01MMMRRR1Spppppp+', 'movep {t:s:xy}:{pp:p:s},{t:S:xy}:{ea:MR:S}'),
    ('0000100s11MMMRRR01pppppp+', 'movep p:{ea:MR:p},{t:s:xy}:{pp:p:s}'),
    ('0000100s01MMMRRR01pppppp+', 'movep {t:s:xy}:{pp:p:s},p:{ea:MR:p}'),
    ('0000011111110100 00qqqqqq+', 'movep {imm},x:{qq:q:x}'),
    ('0000011111MMMRRR0Sqqqqqq+', 'movep {t:S:xy}:{ea:MR:S},x:{qq:q:x}'),
    ('0000011101MMMRRR0Sqqqqqq+', 'movep x:{qq:q:x},{t:S:xy}:{ea:MR:S}'),
    ('0000011110110100 10qqqqqq+', 'movep {imm},y:{qq:q:y}'),
    ('0000011110MMMRRR1Sqqqqqq+', 'movep {t:S:xy}:{ea:MR:S},y:{qq:q:y}'),
    ('0000011100MMMRRR1Sqqqqqq+', 'movep y:{qq:q:y},{t:S:xy}:{ea:MR:S}'),
    ('0000010011dddddd1q0qqqqq', 'movep {r6:d},x:{qq:q:x}'),
    ('0000010001dddddd1q0qqqqq', 'movep x:{qq:q:x},{r6:d}'),
    ('0000010011dddddd0q1qqqqq', 'movep {r6:d},y:{qq:q:y}'),
    ('0000010001dddddd0q1qqqqq', 'movep y:{qq:q:y},{r6:d}'),
    ('0000000011MMMRRR0sqqqqqq+', 'movep p:{ea:MR:p},{t:s:xy}:{qq:q:s}'),
    ('0000000010MMMRRR0sqqqqqq+', 'movep {t:s:xy}:{qq:q:s},p:{ea:MR:p}'),
    ('00001100000111111111gggd', 'cmpu {tsrc:g:d},{t:d:acc}'),
    ('0000110000011010000sSSSD', 'extract {t:S:sss},{t:s:acc},{t:D:acc}'),
    ('0000110000011000000s000D+', 'extract {imm},{t:s:acc},{t:D:acc}'),
    ('0000110000011010100sSSSD', 'extractu {t:S:sss},{t:s:acc},{t:D:acc}'),
    ('0000110000011000100s000D+', 'extractu {imm},{t:s:acc},{t:D:acc}'),
    ('00001100000110110qqqSSSD', 'insert {t:S:sss},{t:q:qqq},{t:D:acc}'),
    ('00001100000110010qqq000D+', 'insert {imm},{t:q:qqq},{t:D:acc}'),
    ('0000110000011101SiiiiiiD', 'asl #{num:i},{t:S:acc},{t:D:acc}'),
    ('0000110000011100SiiiiiiD', 'asr #{num:i},{t:S:acc},{t:D:acc}'),
    ('0000110000011110010SsssD', 'asl {t:s:sss},{t:S:acc},{t:D:acc}'),
    ('0000110000011110011SsssD', 'asr {t:s:sss},{t:S:acc},{t:D:acc}'),
    ('000011000001111010iiiiiD', 'lsl #{num:i},{t:D:acc}'),
    ('000011000001111011iiiiiD', 'lsr #{num:i},{t:D:acc}'),
    ('00001100000111100001sssD', 'lsl {t:s:sss},{t:D:acc}'),
    ('00001100000111100011sssD', 'lsr {t:s:sss},{t:D:acc}'),
    ('00001100000111100010sssD', 'normf {t:s:sss},{t:D:acc}'),
    ('0000110000011110000000SD', 'clb {t:S:acc},{t:D:acc}'),
    ('00001100000110111000sssD', 'merge {t:s:sss},{t:D:acc}'),
    ('0000011000aaaaaa0S000000+', 'do {t:S:xy}:{aa:a:S},{la}'),
    ('0000011001MMMRRR0S000000+', 'do {t:S:xy}:{ear:MR:S},{la}'),
    ('00000110iiiiiiii1000hhhh+', 'do {count},{la}'),
    ('0000011011DDDDDD00000000+', 'do {r6},{la}'),
    ('0000011000aaaaaa0S010000+', 'dor {t:S:xy}:{aa:a:S},{dorla}'),
    ('0000011001MMMRRR0S010000+', 'dor {t:S:xy}:{ear:MR:S},{dorla}'),
    ('00000110iiiiiiii1001hhhh+', 'dor {count},{dorla}'),
    ('0000011011DDDDDD00010000+', 'dor {r6},{dorla}'),
    ('0000011000aaaaaa0S100000', 'rep {t:S:xy}:{aa:a:S}'),
    ('0000011001MMMRRR0S100000', 'rep {t:S:xy}:{ear:MR:S}'),
    ('00000110iiiiiiii1010hhhh', 'rep {count}'),
    ('0000011011DDDDDD00100000', 'rep {r6}'),
    ('000011000000aaaaaaaaaaaa', 'jmp {pshort}'),
    ('000010101111000010000000+', 'jmp {plong}'),
    ('0000101011MMMRRR10000000', 'jmp {ear}'),
    ('000011010000aaaaaaaaaaaa', 'jsr {pshort}'),
    ('000010111111000010000000+', 'jsr {plong}'),
    ('0000101111MMMRRR10000000', 'jsr {ear}'),
    ('00001110CCCCaaaaaaaaaaaa', 'j{cc} {pshort}'),
    ('0000101011110000 1010CCCC+', 'j{cc} {plong}'),
    ('0000101011MMMRRR1010CCCC', 'j{cc} {ear}'),
    ('00001111CCCCaaaaaaaaaaaa', 'js{cc} {pshort}'),
    ('0000101111110000 1010CCCC+', 'js{cc} {plong}'),
    ('0000101111MMMRRR1010CCCC', 'js{cc} {ear}'),
    ('00000101000011aaaa0aaaaa', 'bra {rel9}'),
    ('000011010001000011000000+', 'bra {rel}'),
    ('0000110100011RRR11000000', 'bra {reg}'),
    ('00000101000010aaaa0aaaaa', 'bsr {rel9}'),
    ('000011010001000010000000+', 'bsr {rel}'),
    ('0000110100011RRR10000000', 'bsr {reg}'),
    ('00000101CCCC01aaaa0aaaaa', 'b{cc} {rel9}'),
    ('00001101000100000100CCCC+', 'b{cc} {rel}'),
    ('0000110100011RRR0100CCCC', 'b{cc} {reg}'),
    ('00000101CCCC00aaaa0aaaaa', 'bs{cc} {rel9}'),
    ('00001101000100000000CCCC+', 'bs{cc} {rel}'),
    ('0000110100011RRR0000CCCC', 'bs{cc} {reg}'),
    ('0000001aaaaaaRRR1a01DDDD', 'move x:{rnd},{r6}'),
    ('0000001aaaaaaRRR1a00DDDD', 'move {r6},x:{rnd}'),
    ('0000001aaaaaaRRR1a11DDDD', 'move y:{rnd},{r6}'),
    ('0000001aaaaaaRRR1a10DDDD', 'move {r6},y:{rnd}'),
    ('0000101001110RRR11DDDDDD+', 'move x:{rnl},{r6}'),
    ('0000101001110RRR10DDDDDD+', 'move {r6},x:{rnl}'),
    ('0000101101110RRR11DDDDDD+', 'move y:{rnl},{r6}'),
    ('0000101101110RRR10DDDDDD+', 'move {r6},y:{rnl}'),
] + bit_ops()

# The parallel moves: the top 16 bits of a word whose low byte is the data ALU operation.
MOVES = [
    ('0010000000000000oooooooo', ''),
    ('00100000010MMRRRoooooooo', '{eal}'),
    ('001000000010CCCCoooooooo', 'if{cc}'),
    ('001000000011CCCCoooooooo', 'if{cc}.u'),
    ('001000eeeeeddddd oooooooo', '{r5:e},{r5:d}'),
    ('001dddddiiiiiiii oooooooo', '{imm8:i:d},{r5:d}'),
    ('01dd0ddd11110100 oooooooo+', '{imm},{r5:d}'),
    ('01dd0ddd10aaaaaa oooooooo', 'x:{aa:a:x},{r5:d}'),
    ('01dd0ddd00aaaaaa oooooooo', '{r5:d},x:{aa:a:x}'),
    ('01dd0ddd11MMMRRR oooooooo+', 'x:{ea:MR:x},{r5:d}'),
    ('01dd0ddd01MMMRRR oooooooo+', '{r5:d},x:{ea:MR:x}'),
    ('01dd1ddd10aaaaaa oooooooo', 'y:{aa:a:y},{r5:d}'),
    ('01dd1ddd00aaaaaa oooooooo', '{r5:d},y:{aa:a:y}'),
    ('01dd1ddd11MMMRRR oooooooo+', 'y:{ea:MR:y},{r5:d}'),
    ('01dd1ddd01MMMRRR oooooooo+', '{r5:d},y:{ea:MR:y}'),
    ('0100L0LL10aaaaaa oooooooo', 'l:{aa:a:x},{t:L:lll}'),
    ('0100L0LL00aaaaaa oooooooo', '{t:L:lll},l:{aa:a:x}'),
    ('0100L0LL11MMMRRR oooooooo+', 'l:{ea:MR:x},{t:L:lll}'),
    ('0100L0LL01MMMRRR oooooooo+', '{t:L:lll},l:{ea:MR:x}'),
    ('0001ffdF10110100 oooooooo+', '{imm},{t:f:xd} {t:d:acc},{t:F:y01}'),
    ('0001ffdF10MMMRRR oooooooo+', 'x:{ea:MR:x},{t:f:xd} {t:d:acc},{t:F:y01}'),
    ('0001ffdF00MMMRRR oooooooo+', '{t:f:xd},x:{ea:MR:x} {t:d:acc},{t:F:y01}'),
    ('0001deff11110100 oooooooo+', '{t:d:acc},{t:e:x01} {imm},{t:f:yd}'),
    ('0001deff11MMMRRR oooooooo+', '{t:d:acc},{t:e:x01} y:{ea:MR:y},{t:f:yd}'),
    ('0001deff01MMMRRR oooooooo+', '{t:d:acc},{t:e:x01} {t:f:yd},y:{ea:MR:y}'),
    ('0000100d00MMMRRR oooooooo+', '{t:d:acc},x:{ea:MR:x} x0,{t:d:acc}'),
    ('0000100d10MMMRRR oooooooo+', '{t:d:acc},y:{ea:MR:y} y0,{t:d:acc}'),
    ('11mmeeff1rrMMRRR oooooooo', 'x:{eax},{t:e:xd} y:{eay},{t:f:yd}'),
    ('10mmeeff1rrMMRRR oooooooo', 'x:{eax},{t:e:xd} {t:f:yd},y:{eay}'),
    ('11mmeeff0rrMMRRR oooooooo', '{t:e:xd},x:{eax} y:{eay},{t:f:yd}'),
    ('10mmeeff0rrMMRRR oooooooo', '{t:e:xd},x:{eax} {t:f:yd},y:{eay}'),
]

NONPARALLEL_T = [Template(p, t) for p, t in NONPARALLEL]
MOVES_T = [Template(p, t) for p, t in MOVES]


class Context:
    """What an operand needs besides its bits: the address of the instruction, the word after it, and how to name
    an address or an immediate."""

    def __init__(self, pc=0, ext=None, lookup=None, names=None, force=False):
        self.pc, self.ext, self.force = pc, ext, force
        self.lookup = lookup or (lambda name: None)
        self.names = names or {}
        self.unknown = False
        self.used_ext = False

    def address(self, space, value, force):
        name = self.names.get((space, value))
        return force + (name if name else hexval(value))

    def immediate(self, value):
        return hexval(value)


def disassemble(word, ext=None, pc=0, names=None, force=False):
    """Returns (text, words used) for the instruction at pc, or (None, 1) for a word that is none."""
    ctx = Context(pc, ext, names=names, force=force)
    if word >> 20 == 0 and not (word >> 17 == 0b0000100 and word & 0x4000 == 0):
        for t in NONPARALLEL_T:
            text = t.decode(word, ctx)
            if text is not None:
                return text, 1 + ctx.used_ext
        return None, 1
    alu = ALU[word & 0xFF]
    if alu is None:
        return None, 1
    for t in MOVES_T:
        moves = t.decode(word, ctx)
        if moves is not None:
            if alu == 'move' and not moves:
                break
            mnemonic, _, operands = alu.partition(' ')
            if alu == 'move':
                return f'move {moves}', 1 + ctx.used_ext
            return ' '.join(p for p in (mnemonic, operands, moves) if p), 1 + ctx.used_ext
    return None, 1


def assemble(text, pc=0, lookup=None):
    """Assembles one instruction. Returns (words, whether a symbol in it is not yet known)."""
    ctx = Context(pc, lookup=lookup)
    parts = text.split()
    line = ' '.join(parts)
    for t in NONPARALLEL_T:
        words = t.encode(line, ctx)
        if words is not None:
            return words, ctx.unknown
    mnemonic = parts[0].lower()
    if mnemonic == 'move':
        alu, moves = 0, ' '.join(parts[1:])
    else:
        alu = ALU_IN.get(f'{mnemonic} {parts[1].lower()}' if len(parts) > 1 else mnemonic)
        moves = ' '.join(parts[2:])
        if alu is None:
            raise AsmError(f'unknown instruction {line!r}')
    for t in MOVES_T:
        words = t.encode(moves, ctx)
        if words is not None:
            words[0] |= alu
            return words, ctx.unknown
    raise AsmError(f'bad parallel move {moves!r} in {line!r}')


# ---------------------------------------------------------------- the assembler

LINE = re.compile(r'^(?P<label>[A-Za-z_][A-Za-z0-9_]*:?)?(?P<rest>\s.*)?$')


class Program:
    """A source file and the files it includes."""

    def __init__(self, path):
        self.path = Path(path)
        self.lines = []
        self.files = []
        self._read(self.path)

    def _read(self, path):
        self.files.append(path)
        for number, raw in enumerate(path.read_text(encoding='utf-8').splitlines(), 1):
            code = raw.split(';', 1)[0].rstrip()
            if not code.strip():
                continue
            m = LINE.match(code)
            if not m:
                raise AsmError(f'{path.name}:{number}: cannot read {raw!r}')
            label = (m.group('label') or '').rstrip(':') or None
            rest = (m.group('rest') or '').strip()
            inc = re.fullmatch(r'include\s+([\'"])(.+)\1', rest, re.IGNORECASE)
            if inc and not label:
                self._read(path.parent / inc.group(2))
            else:
                self.lines.append((f'{path.name}:{number}', label, rest))

    def assemble(self):
        """Returns the words, assembling until every label holds still. An instruction takes its short form while a
        label in it is not yet known, and its long form once the label's value needs it."""
        symbols = {}
        for _ in range(20):
            words, new, missing = self._pass(symbols)
            if new == symbols:
                if missing:
                    raise AsmError(f'{self.path.name}: undefined: {", ".join(sorted(missing))}')
                return words
            symbols = new
        raise AsmError(f'{self.path.name}: the labels do not settle')

    def _pass(self, symbols):
        words = []
        new = {}
        pc = 0
        scope = ''
        missing = set()

        def full(name):
            return scope + name if name.startswith('_') else name

        def lookup(name):
            v = symbols.get(full(name))
            if v is None:
                missing.add(full(name))
            return v

        for where, label, rest in self.lines:
            mnemonic, operands = (rest.split(None, 1) + [''])[:2] if rest else ('', '')
            mnemonic = mnemonic.lower()
            operands = operands.strip()
            try:
                if mnemonic == 'equ':
                    if not label:
                        raise AsmError('equ without a name')
                    new[full(label)] = evaluate(operands, lookup)
                    continue
                if label:
                    if not label.startswith('_'):
                        scope = label
                    if full(label) in new:
                        raise AsmError(f'{label} defined twice')
                    new[full(label)] = pc
                if not mnemonic:
                    continue
                if mnemonic == 'org':
                    m = re.fullmatch(r'[pxy]:(.+)', operands, re.IGNORECASE)
                    pc = evaluate(m.group(1), lookup) if m else None
                    if pc is None:
                        raise AsmError(f'org needs a space and a known address: {operands!r}')
                elif mnemonic == 'end':
                    break
                elif mnemonic == 'dc':
                    for item in operands.split(','):
                        words.append((evaluate(item, lookup) or 0) & 0xFFFFFF)
                        pc += 1
                else:
                    got, _ = assemble(rest, pc, lookup)
                    words += got
                    pc += len(got)
            except AsmError as e:
                raise AsmError(f'{where}: {e}') from None
        return words, new, missing


def listing(words, org=0):
    """Disassembles words that start at program address org, one instruction or one `dc` per entry: (address, the
    words, text). An operand takes its forcing prefix where the program has the long form of a value that fits a
    short one, so that assembling the text gives the words again."""
    out = []
    i = 0
    while i < len(words):
        pc = org + i
        ext = words[i + 1] if i + 1 < len(words) else None
        text, n = disassemble(words[i], ext, pc)
        if text is not None:
            try:
                same = assemble(text, pc)[0] == words[i:i + n]
            except AsmError:
                same = False
            if not same:
                text, n = disassemble(words[i], ext, pc, force=True)
        if text is None:
            text, n = f'dc {hexval(words[i], 6)}', 1
        out.append((pc, words[i:i + n], text))
        i += n
    return out


def c_items(words):
    return ''.join(' '.join(f'0x{w:08X},' for w in words[i:i + 8]) + '\n' for i in range(0, len(words), 8))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    sub = ap.add_subparsers(dest='cmd', required=True)
    a = sub.add_parser('asm', help='assemble a source file')
    a.add_argument('source')
    a.add_argument('--out', help='write the words here as C array items')
    d = sub.add_parser('dis', help='disassemble words of the pinned XBE')
    d.add_argument('address', type=lambda s: int(s, 0), help='virtual address of the first word')
    d.add_argument('count', type=lambda s: int(s, 0), help='number of words')
    d.add_argument('--org', type=lambda s: int(s, 0), default=0, help='program address of the first word')
    args = ap.parse_args()
    if args.cmd == 'asm':
        try:
            words = Program(args.source).assemble()
        except AsmError as e:
            sys.exit(f'error: {e}')
        text = c_items(words)
        if args.out:
            Path(args.out).write_text(text, encoding='ascii', newline='\n')
        else:
            sys.stdout.write(text)
    else:
        from binary import Image
        data = bytes(Image().read(args.address, 4 * args.count))
        words = [w & 0xFFFFFF for w in struct.unpack(f'<{args.count}I', data)]
        for pc, got, text in listing(words, args.org):
            print(f'{pc:04X}  ' + ' '.join(f'{w:06X}' for w in got).ljust(14) + text)


if __name__ == '__main__':
    main()
