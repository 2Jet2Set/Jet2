r"""Translates Smilebit's hand-written x86 assembly (Jet2's naked __asm functions and MASM procs) to C++ for the
x64 build, instruction by instruction.

The x64 build links with /LARGEADDRESSAWARE:NO, so every address is below 2 GB: the x86 registers are uint32_t
variables, a memory operand is the 32-bit address zero-extended, and the stack the code reads its arguments from
and pushes to is an array of its own. The translation does what the instructions do, in their order, with the SSE
instructions as their intrinsics: no meaning is read into the code. Flags are those of the instruction that set
them last before the condition in the text, which is how this code is written (a compare right before its jump).

    python tools/asm2c.py inline Jet2Decomp/src/MUSASHI/CollisionPlane.cpp x64/MUSASHI/CollisionPlane.cpp
    python tools/asm2c.py masm Jet2Decomp/src/MUSASHI/MatrixStack.asm src/MUSASHI/MatrixStack.cpp

inline: each naked function with an __asm body becomes a C++ function of its signature, for build.py to put in
place of Jet2's. masm: each proc becomes a C++ function of the signature its decorated name gives (undname), in a
unit of its own."""
import re
import subprocess
import sys
from pathlib import Path

REGS32 = ['eax', 'ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp', 'esp']
REGS16 = {'ax': 'eax', 'bx': 'ebx', 'cx': 'ecx', 'dx': 'edx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp'}
REGS8 = {'al': ('eax', 0), 'bl': ('ebx', 0), 'cl': ('ecx', 0), 'dl': ('edx', 0),
         'ah': ('eax', 8), 'bh': ('ebx', 8), 'ch': ('ecx', 8), 'dh': ('edx', 8)}
XMM = [f'xmm{i}' for i in range(8)]
SIZES = {'byte': 8, 'word': 16, 'dword': 32, 'qword': 64, 'xmmword': 128, 'real4': 32, 'oword': 128}
FLOATS = {'float', 'FLOAT'}


class Error(Exception):
    pass


# ---- the signature of a function, and where x86 puts its arguments

def split_params(text):
    text = text.strip()
    if text in ('', 'void'):
        return []
    out, depth, cur = [], 0, ''
    for ch in text:
        if ch == ',' and depth == 0:
            out.append(cur.strip())
            cur = ''
            continue
        depth += {'(': 1, ')': -1, '<': 1, '>': -1}.get(ch, 0)
        cur += ch
    out.append(cur.strip())
    return out


class Signature:
    """ret: the return type; cc: the calling convention; name; params: [(type, name)]; member: a class member."""
    def __init__(self, ret, cc, name, params, member, text):
        self.ret, self.cc, self.name, self.params, self.member, self.text = ret, cc, name, params, member, text

    def is_float(self, t):
        return t.strip() in FLOATS

    def placement(self):
        """Where each argument is at the entry: [(C expression, 'ecx' | 'edx' | stack slot index)]."""
        args = [(t, n) for t, n in self.params]
        regs = []
        stack = []
        if self.member:
            if self.cc in ('__stdcall', '__cdecl'):
                stack.append(('void *', 'this'))
            else:
                regs.append(('void *', 'this'))
        for t, n in args:
            if self.cc == '__fastcall' and len(regs) < 2 and not self.is_float(t) and 'double' not in t and '64' not in t:
                regs.append((t, n))
            else:
                if 'double' in t or 'LONGLONG' in t or '__int64' in t:
                    raise Error(f'{self.name}: 8-byte argument {t}')
                stack.append((t, n))
        return [(r, n, t) for r, (t, n) in zip(('ecx', 'edx'), regs)], [(t, n) for t, n in stack]

    def callee_pops(self):
        return self.cc in ('__stdcall', '__fastcall') or (self.member and self.cc not in ('__cdecl',))


SIG = re.compile(r'^(?P<pre>.*?)\b(?P<cc>__cdecl|__stdcall|__fastcall|__thiscall)?\s*(?P<name>[A-Za-z_~][\w:~]*)\s*\((?P<params>.*)\)\s*$', re.S)


def parse_signature(text, unnamed=False):
    text = re.sub(r'__declspec\(\w+\)', '', text).replace('{', '').strip()
    m = re.match(r'^(?P<ret>.*?)\s*\b(?P<cc>__cdecl|__stdcall|__fastcall|__thiscall)\s+(?P<name>[\w:~]+)\s*\((?P<params>.*)\)\s*$', text, re.S)
    if not m:
        m = re.match(r'^(?P<ret>.*?[\s\*])(?P<name>[\w:~]+)\s*\((?P<params>.*)\)\s*$', text, re.S)
        cc = None
    else:
        cc = m.group('cc')
    if not m:
        raise Error(f'signature: {text}')
    ret = re.sub(r'\b(static|inline|extern)\b', '', m.group('ret')).strip()
    name = m.group('name')
    member = '::' in name
    if cc is None:
        cc = '__thiscall' if member else '__cdecl'
    params = []
    for i, p in enumerate(split_params(m.group('params'))):
        pm = None if unnamed else re.match(r'^(.*?)([A-Za-z_]\w*)\s*$', p)
        if pm and pm.group(1).strip() and pm.group(2) not in ('int', 'float', 'void', 'DWORD', 'UINT'):
            params.append((pm.group(1).strip(), pm.group(2)))
        else:
            params.append((p, f'p{i}'))
    return Signature(ret, cc, name, params, member, text)


# ---- operands

TOKEN = re.compile(r'\s*(0x[0-9A-Fa-f]+|[0-9][0-9A-Fa-f]*[hH]\b|\d+|[A-Za-z_?@$][\w?@$]*|[-+*()\[\]])')


def number(tok):
    if re.fullmatch(r'0x[0-9A-Fa-f]+', tok):
        return int(tok, 16)
    if re.fullmatch(r'[0-9][0-9A-Fa-f]*[hH]', tok):
        return int(tok[:-1], 16)
    if tok.isdigit():
        return int(tok)
    return None


class Operand:
    """kind: reg (32), reg16, reg8, xmm, st, mem, imm. For mem: addr (a C uint32 expression) and size (bits or None).
    For imm: value (a C expression)."""
    def __init__(self, kind, **kw):
        self.kind = kind
        self.__dict__.update(kw)


class Translator:
    def __init__(self, symbol):
        self.symbol = symbol   # name in the source -> C expression of its address

    def expr(self, text):
        """An address or immediate expression: registers, numbers, symbols, + - * and parentheses."""
        out = []
        pos = 0
        text = text.strip()
        while pos < len(text):
            m = TOKEN.match(text, pos)
            if not m:
                raise Error(f'expression: {text!r}')
            tok = m.group(1)
            pos = m.end()
            low = tok.lower()
            n = number(tok)
            if n is not None:
                out.append(str(n) + 'u')
            elif low in REGS32:
                out.append(low)
            elif tok in '+-*()':
                out.append(tok)
            elif low == 'offset':
                continue
            else:
                out.append(self.symbol(tok))
        return '(' + ' '.join(out) + ')'

    def operand(self, text):
        text = text.strip()
        low = text.lower()
        if low in REGS32:
            return Operand('reg', name=low)
        if low in REGS16:
            return Operand('reg16', name=REGS16[low])
        if low in REGS8:
            r, shift = REGS8[low]
            return Operand('reg8', name=r, shift=shift)
        if low in XMM:
            return Operand('xmm', name=low)
        m = re.fullmatch(r'st(?:\((\d)\))?', low)
        if m:
            return Operand('st', index=int(m.group(1) or 0))
        size = None
        m = re.match(r'^(byte|word|dword|qword|xmmword|oword|real4)\s+ptr\s+(.*)$', text, re.I)
        if m:
            size = SIZES[m.group(1).lower()]
            text = m.group(2).strip()
        if text.lower().startswith('offset '):
            return Operand('imm', value=self.expr(text[7:]))
        if '[' in text:
            # sym[expr] or [expr] or [a][b]
            inner = re.sub(r'\]\s*\[', ' + ', text)
            inner = inner.replace('[', ' + (').replace(']', ')')
            inner = inner.strip()
            if inner.startswith('+'):
                inner = inner[1:]
            return Operand('mem', addr=self.expr(inner), size=size)
        if number(text.split()[0]) is not None and re.fullmatch(r'[-+*()\s\w]+', text) and not re.search(r'[A-Za-z_?@]{2,}', re.sub(r'0x[0-9A-Fa-f]+|[0-9][0-9A-Fa-f]*[hH]', '', text)):
            return Operand('imm', value=self.expr(text))
        if re.fullmatch(r'-?\s*(0x[0-9A-Fa-f]+|[0-9][0-9A-Fa-f]*[hH]|\d+)', text):
            return Operand('imm', value=self.expr(text))
        # a bare symbol is the memory at it (MSVC and MASM both read `mov eax, var` as a load)
        return Operand('mem', addr=self.expr(text), size=size)


def split_operands(text):
    out, depth, cur = [], 0, ''
    for ch in text:
        if ch == ',' and depth == 0:
            out.append(cur)
            cur = ''
            continue
        depth += {'[': 1, ']': -1, '(': 1, ')': -1}.get(ch, 0)
        cur += ch
    if cur.strip():
        out.append(cur)
    return [o.strip() for o in out]


# ---- the body

class Body:
    def __init__(self, sig, tr, callees, lines, where):
        self.sig, self.tr, self.callees, self.lines, self.where = sig, tr, callees, lines, where
        self.out = []
        self.flags = None   # what set the flags last: ('cmp', width) / ('res',) / ('comi',)
        self.labels = set()
        self.label_names = {re.match(r'^\s*([A-Za-z_@$][\w@$]*):', l).group(1) for l, _ in lines
                            if re.match(r'^\s*([A-Za-z_@$][\w@$]*):', l)}

    def err(self, msg):
        raise Error(f'{self.where}: {self.sig.name}: {msg}')

    # reading and writing operands as C

    def read(self, op, size=32):
        if op.kind == 'reg':
            return op.name
        if op.kind == 'reg16':
            return f'({op.name} & 0xFFFFu)'
        if op.kind == 'reg8':
            return f'(({op.name} >> {op.shift}) & 0xFFu)'
        if op.kind == 'imm':
            return f'(uint32_t){op.value}'
        if op.kind == 'mem':
            s = op.size or size
            return {32: f'M32({op.addr})', 16: f'(uint32_t)M16({op.addr})', 8: f'(uint32_t)M8({op.addr})'}[s]
        self.err(f'read {op.kind}')

    def write(self, op, value, size=32):
        if op.kind == 'reg':
            return f'{op.name} = {value};'
        if op.kind == 'reg16':
            return f'{op.name} = ({op.name} & 0xFFFF0000u) | (({value}) & 0xFFFFu);'
        if op.kind == 'reg8':
            mask = 0xFF << op.shift
            return f'{op.name} = ({op.name} & ~0x{mask:X}u) | ((({value}) & 0xFFu) << {op.shift});'
        if op.kind == 'mem':
            s = op.size or size
            return {32: f'M32({op.addr}) = {value};', 16: f'M16({op.addr}) = (uint16_t)({value});',
                    8: f'M8({op.addr}) = (uint8_t)({value});'}[s]
        self.err(f'write {op.kind}')

    def width(self, op):
        return {'reg': 32, 'reg16': 16, 'reg8': 8}.get(op.kind) or op.size or 32

    def xread(self, op, scalar):
        """An xmm operand as __m128: a register, or memory loaded (scalar: the low float)."""
        if op.kind == 'xmm':
            return op.name
        if op.kind == 'mem':
            return f'_mm_load_ss((const float *)P({op.addr}))' if scalar else f'_mm_loadu_ps((const float *)P({op.addr}))'
        self.err(f'xmm operand {op.kind}')

    def emit(self, line, src):
        self.out.append(f'\t{line:<70} // {src}')

    def cond(self, cc):
        if self.flags is None:
            self.err(f'condition {cc} without a flag-setting instruction before it')
        kind = self.flags[0]
        a, b = 'fa', 'fb'
        if kind == 'cmp':
            w = self.flags[1]
            sa, sb = (f'(int32_t){a}', f'(int32_t){b}') if w == 32 else (f'(int{w}_t){a}', f'(int{w}_t){b}')
            ua, ub = (a, b) if w == 32 else (f'(uint{w}_t){a}', f'(uint{w}_t){b}')
            table = {'e': f'{ua} == {ub}', 'z': f'{ua} == {ub}', 'ne': f'{ua} != {ub}', 'nz': f'{ua} != {ub}',
                     'l': f'{sa} < {sb}', 'nge': f'{sa} < {sb}', 'g': f'{sa} > {sb}', 'nle': f'{sa} > {sb}',
                     'le': f'{sa} <= {sb}', 'ng': f'{sa} <= {sb}', 'ge': f'{sa} >= {sb}', 'nl': f'{sa} >= {sb}',
                     'b': f'{ua} < {ub}', 'c': f'{ua} < {ub}', 'nae': f'{ua} < {ub}',
                     'a': f'{ua} > {ub}', 'nbe': f'{ua} > {ub}', 'be': f'{ua} <= {ub}', 'na': f'{ua} <= {ub}',
                     'ae': f'{ua} >= {ub}', 'nb': f'{ua} >= {ub}', 'nc': f'{ua} >= {ub}',
                     's': f'(int32_t)({ua} - {ub}) < 0', 'ns': f'(int32_t)({ua} - {ub}) >= 0'}
        elif kind == 'res':
            r = 'fa'
            table = {'e': f'{r} == 0', 'z': f'{r} == 0', 'ne': f'{r} != 0', 'nz': f'{r} != 0',
                     's': f'(int32_t){r} < 0', 'ns': f'(int32_t){r} >= 0',
                     'l': f'(int32_t){r} < 0', 'ge': f'(int32_t){r} >= 0', 'g': f'(int32_t){r} > 0',
                     'le': f'(int32_t){r} <= 0'}
        elif kind == 'comi':
            # comiss: ZF, PF, CF = 1, 1, 1 when unordered
            table = {'a': 'ffa > ffb', 'nbe': 'ffa > ffb', 'ae': 'ffa >= ffb', 'nb': 'ffa >= ffb', 'nc': 'ffa >= ffb',
                     'b': '!(ffa >= ffb)', 'c': '!(ffa >= ffb)', 'nae': '!(ffa >= ffb)',
                     'be': '!(ffa > ffb)', 'na': '!(ffa > ffb)',
                     'e': '!(ffa < ffb || ffa > ffb)', 'z': '!(ffa < ffb || ffa > ffb)',
                     'ne': '(ffa < ffb || ffa > ffb)', 'nz': '(ffa < ffb || ffa > ffb)'}
        if cc not in table:
            self.err(f'condition {cc} after {kind}')
        return table[cc]

    def set_cmp(self, a, b, width, src):
        self.emit(f'fa = {a}; fb = {b};', src)
        self.flags = ('cmp', width)

    def set_res(self, reg_expr, src):
        self.emit(f'fa = {reg_expr};', src)
        self.flags = ('res',)

    def call(self, name, src, tail=False):
        callee = self.callees.get(name)
        if callee is None:
            self.err(f'call of {name}, whose signature is not known')
        regs, stack = callee.placement()
        args = {}
        for r, n, t in regs:
            args[n] = (r, t)
        for i, (t, n) in enumerate(stack):
            args[n] = (f'M32(esp + {4 * i}u)', t)
        cargs = []
        names = [n for _, n in callee.params]
        if callee.member:
            self.err(f'call of member {name}')
        for (t, n) in callee.params:
            v, _ = args[n]
            cargs.append(self.cast_in(t, v))
        call = f'{callee.name}({", ".join(cargs)})'
        ret = callee.ret.strip()
        if tail:
            mine = self.sig.ret.strip()
            if mine == 'void':
                self.emit(f'{call}; return;', src)
            else:
                self.emit(f'return ({mine}){call};', src)
            return
        if ret == 'void':
            self.emit(f'{call};', src)
        elif ret in FLOATS:
            self.emit(f'FPUSH({call});', src)
        else:
            self.emit(f'eax = U32({call});', src)
        if callee.callee_pops() and stack:
            self.emit(f'esp += {4 * len(stack)}u;', '(the callee pops its arguments)')

    @staticmethod
    def cast_in(t, v):
        t = t.strip()
        if t in FLOATS:
            return f'BITF({v})'
        if '*' in t or '&' in t:
            return f'({t})P({v})'
        return f'({t})({v})'

    def translate(self):
        for raw, src in self.lines:
            self.line(raw.strip(), src)

    def line(self, text, src):
        if not text:
            return
        m = re.match(r'^([A-Za-z_@$][\w@$]*):\s*(.*)$', text)
        if m and m.group(1).lower() not in REGS32:
            label = m.group(1)
            self.labels.add(label)
            self.out.append(f'{self.lab(label)}:;')
            self.flags = None
            if m.group(2).strip():
                self.line(m.group(2), src)
            return
        parts = text.split(None, 1)
        op = parts[0].lower()
        rest = parts[1] if len(parts) > 1 else ''
        ops = [self.tr.operand(o) for o in split_operands(rest)] if op not in ('call', 'jmp') and not op.startswith('j') else []
        h = getattr(self, 'i_' + op, None)
        if op in ('align', 'fill', 'prefetchnta', 'prefetcht0', 'prefetcht1', 'prefetcht2', 'nop'):
            return
        rest = re.sub(r'^(short|near)\s+', '', rest.strip(), flags=re.I)
        if op.startswith('j') and op != 'jmp':
            self.emit(f'if ({self.cond(op[1:])}) goto {self.lab(rest.strip())};', src)
            return
        if op == 'jmp':
            target = rest.strip()
            if target in self.callees and target not in self.label_names:
                # a jump into another function: a tail call, its arguments where the caller's were
                self.emit('esp += 4u;', '(the return address stays the caller\'s)')
                self.call(target, src, tail=True)
                return
            self.emit(f'goto {self.lab(target)};', src)
            return
        if op.startswith('cmov'):
            d, s = ops
            self.emit(f'if ({self.cond(op[4:])}) {self.write(d, self.read(s))}', src)
            return
        if op.startswith('set') and op not in ('setcc',):
            self.emit(self.write(ops[0], f'({self.cond(op[3:])}) ? 1u : 0u', 8), src)
            return
        if h is None:
            self.err(f'instruction {text!r}')
        h(ops, rest, src)

    def lab(self, name):
        return 'L_' + re.sub(r'\W', '_', name)

    # general purpose

    def i_mov(self, ops, rest, src):
        d, s = ops
        w = self.width(d) if d.kind != 'mem' or d.size else self.width(s)
        self.emit(self.write(d, self.read(s, w), w), src)

    def i_movzx(self, ops, rest, src):
        d, s = ops
        self.emit(self.write(d, self.read(s, s.size or 8)), src)

    def i_movsx(self, ops, rest, src):
        d, s = ops
        w = self.width(s)
        self.emit(self.write(d, f'(uint32_t)(int32_t)(int{w}_t){self.read(s, w)}'), src)

    def i_lea(self, ops, rest, src):
        d, s = ops
        self.emit(self.write(d, s.addr), src)

    def arith(self, ops, src, opc, flags):
        d, s = ops
        w = self.width(d) if d.kind != 'mem' or d.size else (self.width(s) if s.kind != 'imm' else 32)
        a, b = self.read(d, w), self.read(s, w)
        if flags == 'cmp':
            self.emit(f'fa = {a}; fb = {b};', src)
            self.flags = ('cmp', w)
            self.emit(self.write(d, f'fa {opc} fb', w), '')
        else:
            self.emit(self.write(d, f'{a} {opc} {b}', w), src)
            self.set_res(self.read(d, w) if w == 32 else f'({self.read(d, w)})', '')

    def i_add(self, ops, rest, src):
        self.arith(ops, src, '+', 'res')

    def i_sub(self, ops, rest, src):
        self.arith(ops, src, '-', 'cmp')

    def i_and(self, ops, rest, src):
        self.arith(ops, src, '&', 'res')

    def i_or(self, ops, rest, src):
        self.arith(ops, src, '|', 'res')

    def i_xor(self, ops, rest, src):
        d, s = ops
        if d.kind == s.kind == 'reg' and d.name == s.name:
            self.emit(f'{d.name} = 0;', src)
            self.set_res(d.name, '')
            return
        self.arith(ops, src, '^', 'res')

    def i_inc(self, ops, rest, src):
        d = ops[0]
        self.emit(self.write(d, f'{self.read(d)} + 1u', self.width(d)), src)
        self.set_res(self.read(d, self.width(d)), '')

    def i_dec(self, ops, rest, src):
        d = ops[0]
        self.emit(self.write(d, f'{self.read(d)} - 1u', self.width(d)), src)
        self.set_res(self.read(d, self.width(d)), '')

    def i_neg(self, ops, rest, src):
        d = ops[0]
        self.emit(self.write(d, f'0u - {self.read(d)}'), src)
        self.set_res(self.read(d), '')

    def i_not(self, ops, rest, src):
        d = ops[0]
        self.emit(self.write(d, f'~{self.read(d)}'), src)

    def shift(self, ops, src, expr):
        d = ops[0]
        n = self.read(ops[1]) if len(ops) > 1 else '1u'
        if len(ops) > 1 and ops[1].kind == 'reg8':
            n = f'({n} & 31u)'
        self.emit(self.write(d, expr(self.read(d), n)), src)
        self.set_res(self.read(d), '')

    def i_shl(self, ops, rest, src):
        self.shift(ops, src, lambda a, n: f'{a} << {n}')

    def i_shr(self, ops, rest, src):
        self.shift(ops, src, lambda a, n: f'{a} >> {n}')

    def i_sar(self, ops, rest, src):
        self.shift(ops, src, lambda a, n: f'(uint32_t)((int32_t){a} >> {n})')

    def i_rol(self, ops, rest, src):
        self.shift(ops, src, lambda a, n: f'_rotl({a}, {n})')

    def i_ror(self, ops, rest, src):
        self.shift(ops, src, lambda a, n: f'_rotr({a}, {n})')

    def i_imul(self, ops, rest, src):
        if len(ops) == 3:
            d, s, c = ops
            self.emit(self.write(d, f'(uint32_t)((int32_t){self.read(s)} * (int32_t){self.read(c)})'), src)
        elif len(ops) == 2:
            d, s = ops
            self.emit(self.write(d, f'(uint32_t)((int32_t){self.read(d)} * (int32_t){self.read(s)})'), src)
        else:
            self.err('one-operand imul')
        self.flags = None

    def i_cmp(self, ops, rest, src):
        d, s = ops
        w = self.width(d) if d.kind != 'mem' or d.size else (self.width(s) if s.kind != 'imm' else 32)
        self.set_cmp(self.read(d, w), self.read(s, w), w, src)

    def i_test(self, ops, rest, src):
        d, s = ops
        w = self.width(d) if d.kind != 'mem' or d.size else self.width(s)
        self.set_res(f'({self.read(d, w)} & {self.read(s, w)})', src)

    def i_xchg(self, ops, rest, src):
        d, s = ops
        self.emit(f'{{ uint32_t t = {self.read(d)}; {self.write(d, self.read(s))} {self.write(s, "t")} }}', src)

    def i_push(self, ops, rest, src):
        self.emit(f'esp -= 4u; M32(esp) = {self.read(ops[0])};', src)

    def i_pop(self, ops, rest, src):
        self.emit(f'{self.write(ops[0], "M32(esp)")} esp += 4u;', src)

    def i_call(self, ops, rest, src):
        name = rest.strip()
        self.call(name, src)

    def i_ret(self, ops, rest, src):
        ret = self.sig.ret.strip()
        if ret == 'void':
            self.emit('return;', src)
        elif ret in FLOATS:
            self.emit('return (float)fpu[ft & 7];', src)
        elif '*' in ret:
            self.emit(f'return ({ret})P(eax);', src)
        else:
            self.emit(f'return ({ret})eax;', src)

    # x87: a stack of doubles, ft the index of st(0)

    def fmem(self, op):
        if op.kind == 'mem':
            if op.size == 64:
                return f'MD({op.addr})'
            return f'(double)MF({op.addr})'
        if op.kind == 'st':
            return f'fpu[(ft + {op.index}) & 7]'
        self.err('x87 operand')

    def i_fld(self, ops, rest, src):
        self.emit(f'{{ double t = {self.fmem(ops[0])}; FPUSH(t); }}', src)

    def i_fld1(self, ops, rest, src):
        self.emit('FPUSH(1.0);', src)

    def i_fldz(self, ops, rest, src):
        self.emit('FPUSH(0.0);', src)

    def fstore(self, op, src, pop):
        if op.kind == 'mem':
            line = f'MD({op.addr}) = fpu[ft & 7];' if op.size == 64 else f'MF({op.addr}) = (float)fpu[ft & 7];'
        else:
            line = f'fpu[(ft + {op.index}) & 7] = fpu[ft & 7];'
        self.emit(line + (' ft++;' if pop else ''), src)

    def i_fst(self, ops, rest, src):
        self.fstore(ops[0], src, False)

    def i_fstp(self, ops, rest, src):
        self.fstore(ops[0], src, True)

    def i_fabs(self, ops, rest, src):
        self.emit('fpu[ft & 7] = fabs(fpu[ft & 7]);', src)

    def i_fchs(self, ops, rest, src):
        self.emit('fpu[ft & 7] = -fpu[ft & 7];', src)

    def i_fxch(self, ops, rest, src):
        i = ops[0].index if ops else 1
        self.emit(f'{{ double t = fpu[ft & 7]; fpu[ft & 7] = fpu[(ft + {i}) & 7]; fpu[(ft + {i}) & 7] = t; }}', src)

    def farith(self, ops, src, opc, pop=False, reverse=False):
        if not ops:
            ops = [Operand('st', index=1), Operand('st', index=0)]
            pop = True
        if len(ops) == 1:
            d, s = 'fpu[ft & 7]', self.fmem(ops[0])
        else:
            d, s = self.fmem(ops[0]), self.fmem(ops[1])
        expr = f'{s} {opc} {d}' if reverse else f'{d} {opc} {s}'
        self.emit(f'{d} = {expr};' + (' ft++;' if pop else ''), src)

    def i_fmul(self, ops, rest, src):
        self.farith(ops, src, '*')

    def i_fmulp(self, ops, rest, src):
        self.farith(ops, src, '*', pop=True)

    def i_fadd(self, ops, rest, src):
        self.farith(ops, src, '+')

    def i_faddp(self, ops, rest, src):
        self.farith(ops, src, '+', pop=True)

    def i_fsub(self, ops, rest, src):
        self.farith(ops, src, '-')

    def i_fsubp(self, ops, rest, src):
        self.farith(ops, src, '-', pop=True)

    # SSE

    def i_movss(self, ops, rest, src):
        d, s = ops
        if d.kind == 'xmm' and s.kind == 'xmm':
            self.emit(f'{d.name} = _mm_move_ss({d.name}, {s.name});', src)
        elif d.kind == 'xmm':
            self.emit(f'{d.name} = _mm_load_ss((const float *)P({s.addr}));', src)
        else:
            self.emit(f'_mm_store_ss((float *)P({d.addr}), {s.name});', src)

    def move128(self, ops, src):
        d, s = ops
        if d.kind == 'xmm' and s.kind == 'xmm':
            self.emit(f'{d.name} = {s.name};', src)
        elif d.kind == 'xmm':
            self.emit(f'{d.name} = _mm_loadu_ps((const float *)P({s.addr}));', src)
        else:
            self.emit(f'_mm_storeu_ps((float *)P({d.addr}), {s.name});', src)

    def i_movaps(self, ops, rest, src):
        self.move128(ops, src)

    def i_movups(self, ops, rest, src):
        self.move128(ops, src)

    def i_movlps(self, ops, rest, src):
        d, s = ops
        if d.kind == 'xmm':
            self.emit(f'{d.name} = _mm_loadl_pi({d.name}, (const __m64 *)P({s.addr}));', src)
        else:
            self.emit(f'_mm_storel_pi((__m64 *)P({d.addr}), {s.name});', src)

    def i_movhps(self, ops, rest, src):
        d, s = ops
        if d.kind == 'xmm':
            self.emit(f'{d.name} = _mm_loadh_pi({d.name}, (const __m64 *)P({s.addr}));', src)
        else:
            self.emit(f'_mm_storeh_pi((__m64 *)P({d.addr}), {s.name});', src)

    def i_movhlps(self, ops, rest, src):
        d, s = ops
        self.emit(f'{d.name} = _mm_movehl_ps({d.name}, {s.name});', src)

    def i_movlhps(self, ops, rest, src):
        d, s = ops
        self.emit(f'{d.name} = _mm_movelh_ps({d.name}, {s.name});', src)

    def scalar(self, ops, src, fn):
        d, s = ops
        self.emit(f'{d.name} = {fn}({d.name}, {self.xread(s, True)});', src)

    def scalar_unary(self, ops, src, fn):
        d, s = ops
        self.emit(f'{d.name} = _mm_move_ss({d.name}, {fn}({self.xread(s, True)}));', src)

    def packed(self, ops, src, fn):
        d, s = ops
        self.emit(f'{d.name} = {fn}({d.name}, {self.xread(s, False)});', src)

    def i_addss(self, o, r, s): self.scalar(o, s, '_mm_add_ss')
    def i_subss(self, o, r, s): self.scalar(o, s, '_mm_sub_ss')
    def i_mulss(self, o, r, s): self.scalar(o, s, '_mm_mul_ss')
    def i_divss(self, o, r, s): self.scalar(o, s, '_mm_div_ss')
    def i_maxss(self, o, r, s): self.scalar(o, s, '_mm_max_ss')
    def i_minss(self, o, r, s): self.scalar(o, s, '_mm_min_ss')
    def i_sqrtss(self, o, r, s): self.scalar_unary(o, s, '_mm_sqrt_ss')
    def i_rsqrtss(self, o, r, s): self.scalar_unary(o, s, 'PiiiRsqrtSS')   # the Pentium III's (x64/include/piii.h)
    def i_rcpss(self, o, r, s): self.scalar_unary(o, s, 'PiiiRcpSS')
    def i_addps(self, o, r, s): self.packed(o, s, '_mm_add_ps')
    def i_subps(self, o, r, s): self.packed(o, s, '_mm_sub_ps')
    def i_mulps(self, o, r, s): self.packed(o, s, '_mm_mul_ps')
    def i_divps(self, o, r, s): self.packed(o, s, '_mm_div_ps')
    def i_maxps(self, o, r, s): self.packed(o, s, '_mm_max_ps')
    def i_minps(self, o, r, s): self.packed(o, s, '_mm_min_ps')
    def i_andps(self, o, r, s): self.packed(o, s, '_mm_and_ps')
    def i_andnps(self, o, r, s): self.packed(o, s, '_mm_andnot_ps')
    def i_orps(self, o, r, s): self.packed(o, s, '_mm_or_ps')
    def i_unpcklps(self, o, r, s): self.packed(o, s, '_mm_unpacklo_ps')
    def i_unpckhps(self, o, r, s): self.packed(o, s, '_mm_unpackhi_ps')

    def i_xorps(self, ops, rest, src):
        d, s = ops
        if s.kind == 'xmm' and s.name == d.name:
            self.emit(f'{d.name} = _mm_setzero_ps();', src)
        else:
            self.packed(ops, src, '_mm_xor_ps')

    def i_rsqrtps(self, ops, rest, src):
        d, s = ops
        self.emit(f'{d.name} = _mm_rsqrt_ps({self.xread(s, False)});', src)

    def i_rcpps(self, ops, rest, src):
        d, s = ops
        self.emit(f'{d.name} = _mm_rcp_ps({self.xread(s, False)});', src)

    def i_sqrtps(self, ops, rest, src):
        d, s = ops
        self.emit(f'{d.name} = _mm_sqrt_ps({self.xread(s, False)});', src)

    def i_shufps(self, ops, rest, src):
        d, s, imm = ops
        self.emit(f'{d.name} = _mm_shuffle_ps({d.name}, {self.xread(s, False)}, {imm.value});', src)

    def i_comiss(self, ops, rest, src):
        a, b = ops
        bb = f'_mm_cvtss_f32({b.name})' if b.kind == 'xmm' else f'MF({b.addr})'
        self.emit(f'ffa = _mm_cvtss_f32({a.name}); ffb = {bb};', src)
        self.flags = ('comi',)

    i_ucomiss = i_comiss

    def i_cvtsi2ss(self, ops, rest, src):
        d, s = ops
        self.emit(f'{d.name} = _mm_cvtsi32_ss({d.name}, (int32_t){self.read(s)});', src)

    def i_cvttss2si(self, ops, rest, src):
        d, s = ops
        self.emit(self.write(d, f'(uint32_t)_mm_cvtt_ss2si({self.xread(s, True)})'), src)

    def i_cvtss2si(self, ops, rest, src):
        d, s = ops
        self.emit(self.write(d, f'(uint32_t)_mm_cvt_ss2si({self.xread(s, True)})'), src)


PRELUDE = '''\tuint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
\tuint32_t fa = 0, fb = 0; float ffa = 0, ffb = 0;
\t__m128 xmm0 = _mm_setzero_ps(), xmm1 = xmm0, xmm2 = xmm0, xmm3 = xmm0, xmm4 = xmm0, xmm5 = xmm0, xmm6 = xmm0, xmm7 = xmm0;
\tdouble fpu[8] = { 0 }; unsigned ft = 0;
\tuint32_t stk[64]; uint32_t esp = U32(&stk[56]);'''

HELPERS = '''// asm2c: the x86 state as C. Every address is below 2 GB (/LARGEADDRESSAWARE:NO), so a register holds one.
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <intrin.h>
#ifndef ASM2C_HELPERS
#define ASM2C_HELPERS
#define U32(x) ((uint32_t)(uintptr_t)(x))
#define P(a) ((void *)(uintptr_t)(uint32_t)(a))
#define M32(a) (*(uint32_t *)P(a))
#define M16(a) (*(uint16_t *)P(a))
#define M8(a) (*(uint8_t *)P(a))
#define MF(a) (*(float *)P(a))
#define MD(a) (*(double *)P(a))
#define FPUSH(v) (ft = (ft - 1) & 7, fpu[ft] = (v))
static inline uint32_t FBITS(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static inline float BITF(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
#endif
'''


def function(sig, body, callees, tr, where):
    b = Body(sig, tr, callees, body, where)
    b.translate()
    regs, stack = sig.placement()
    entry = []
    entry.append('\tM32(esp) = 0;   // the return address')
    for i, (t, n) in enumerate(stack):
        v = f'FBITS({n})' if t.strip() in FLOATS else f'U32({n})'
        entry.append(f'\tM32(esp + {4 * (i + 1)}u) = {v};')
    for r, n, t in regs:
        entry.append(f'\t{r} = U32({n});')
    params = ', '.join(f'{t} {n}' if not t.endswith('*') else f'{t}{n}' for t, n in sig.params)
    head = f'{sig.ret} {sig.cc} {sig.name}({params}) {{'
    tail = []
    if b.out and not b.out[-1].lstrip().startswith(('return', 'goto')):
        if sig.ret.strip() != 'void':
            tail.append('\treturn 0;   // not reached')
    return '\n'.join([head, PRELUDE, *entry, *b.out, *tail, '}']) + '\n'


# ---- the two sources

def inline_functions(path):
    """(signature text, [(asm line, source text)], line number) of each naked __asm function of a C++ file."""
    text = Path(path).read_text(encoding='latin-1')
    out = []
    for m in re.finditer(r'^(?P<sig>[^\n;{}]*__declspec\(naked\)[^\n{]*)\{\s*\n\s*__asm\s*\{(?P<body>.*?)\n\s*\}\s*\n\}', text, re.M | re.S):
        lines = []
        for l in m.group('body').split('\n'):
            code = re.split(r'//|;', l)[0].rstrip()
            if code.strip():
                lines.append((code, l.strip()))
        out.append((m.group('sig'), lines, text[:m.start()].count('\n') + 1))
    return out


def undname(names):
    exe = Path(r'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Tools\MSVC')
    exe = next(exe.glob('*/bin/Hostx64/x64/undname.exe'))
    out = {}
    for n in names:
        r = subprocess.run([str(exe), n], capture_output=True, text=True)
        m = re.search(r'is :- "(.*)"', r.stdout)
        out[n] = m.group(1) if m else None
    return out


def masm_procs(path):
    text = Path(path).read_text(encoding='latin-1')
    procs = []
    for m in re.finditer(r'^(\S+)\s+proc\b.*?\n(.*?)^\1\s+endp', text, re.M | re.S):
        lines = []
        for l in m.group(2).split('\n'):
            code = l.split(';')[0].rstrip()
            if code.strip():
                lines.append((code, l.strip()))
        procs.append((m.group(1), lines))
    externs = re.findall(r'^\s*extern\s+(\S+?):', text, re.M)
    return procs, externs


def c_name(mangled):
    """The C++ name of a decorated name: ?name@scope@@... -> scope::name."""
    m = re.match(r'^\?([^@]+)@((?:[^@]+@)*)@', mangled)
    if not m:
        return mangled.lstrip('_')
    scopes = [s for s in m.group(2).split('@') if s]
    return '::'.join(reversed(scopes)) + ('::' if scopes else '') + m.group(1)


def declaration(root, name):
    """An extern declaration of a global as Jet2 defines or declares it (the decorated name says pointer for an
    array, so the type comes from the source)."""
    pat = re.compile(r'^[ \t]*(?:extern[ \t]+)?(?:__declspec\((?:[^()\n]|\([^()\n]*\))*\)[ \t]*)?([A-Za-z_][^;=(){}\n/#]*?)\b' +
                     re.escape(name) + r'[ \t]*((?:\[[^\]\n]*\])*)[ \t]*(?:=|;)', re.M)
    for path in sorted(root.rglob('*.[ch]pp')):
        m = pat.search(path.read_text(encoding='latin-1'))
        if m and m.group(1).strip():
            t = re.sub(r'__declspec\((?:[^()]|\([^()]*\))*\)|\bextern\b', '', m.group(1)).strip()
            return f'extern {t} {name}{m.group(2)};   // {path.relative_to(root).as_posix()}'
    raise Error(f'no declaration of {name} in {root}')


def main():
    mode, src, dst = sys.argv[1:4]
    if mode == 'inline':
        funcs = inline_functions(src)
        sigs = [(parse_signature(s), lines, ln) for s, lines, ln in funcs]
        callees = {sig.name: sig for sig, _, _ in sigs}
        tr = Translator(lambda tok: f'U32(&{tok})')
        parts = [f'/* x64 versions of the functions of Jet2\'s {Path(src).as_posix().split("src/", 1)[-1]} written in x86 assembly,\n'
                 f'   generated by tools/asm2c.py from Jet2\'s: each instruction of the original, in order (see that file).\n'
                 f'   build.py puts each in place of Jet2\'s function of the same name. */\n', HELPERS]
        for sig, lines, ln in sigs:
            parts.append(f'// Jet2: line {ln}\n' + function(sig, lines, callees, tr, f'{src}:{ln}'))
        Path(dst).parent.mkdir(parents=True, exist_ok=True)
        Path(dst).write_text('\n'.join(parts), encoding='latin-1')
        print(f'{len(sigs)} functions')
    elif mode == 'masm':
        procs, externs = masm_procs(src)
        names = undname([p for p, _ in procs] + externs)
        sigs = []
        for p, lines in procs:
            sig = parse_signature(names[p], unnamed=True)
            sigs.append((sig, lines, p))
        callees = {p: sig for sig, _, p in sigs}
        tr = Translator(lambda tok: f'U32(&{c_name(tok)})')
        parts = [f'/* JSRF Decompilation: {Path(src).as_posix().split("src/", 1)[-1]}, for x64: Smilebit\'s matrix code, written in x86\n'
                 f'   assembly, generated as C++ by tools/asm2c.py: each instruction of the original, in order (see that file). */\n',
                 '#include <xtl.h>\n#include "MMatrix.hpp"\n#include "MMath.hpp"\n', HELPERS]
        jet2 = Path(src).resolve().parents[1]
        for e in externs:
            parts.append(declaration(jet2, c_name(e)))
        for sig, lines, p in sigs:
            parts.append(f'// Jet2: {p}\n' + function(sig, lines, callees, tr, f'{src}:{p}'))
        Path(dst).parent.mkdir(parents=True, exist_ok=True)
        Path(dst).write_text('\n'.join(parts), encoding='latin-1')
        print(f'{len(sigs)} functions')


if __name__ == '__main__':
    try:
        main()
    except Error as e:
        sys.exit(str(e))
