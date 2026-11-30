#!/usr/bin/env python3
"""Minimal COFF (i386) object reader: sections, symbols, relocations, and MSVC name helpers."""
import re
import struct

IMAGE_SCN_CNT_CODE = 0x20
IMAGE_SCN_CNT_INITIALIZED_DATA = 0x40
IMAGE_SCN_CNT_UNINITIALIZED_DATA = 0x80
IMAGE_SCN_LNK_COMDAT = 0x1000
IMAGE_REL_I386_DIR32 = 6
IMAGE_REL_I386_SECREL = 11
IMAGE_REL_I386_REL32 = 20
SYM_FUNCTION = 0x20


class Section:
    __slots__ = ('index', 'name', 'data', 'flags', 'relocs', 'comdat', 'vsize')

    def __init__(self, index, name, data, flags, relocs, vsize):
        self.index, self.name, self.data, self.flags, self.relocs, self.vsize = index, name, data, flags, relocs, vsize
        self.comdat = bool(flags & IMAGE_SCN_LNK_COMDAT)

    @property
    def is_code(self):
        return bool(self.flags & IMAGE_SCN_CNT_CODE)

    @property
    def is_bss(self):
        return bool(self.flags & IMAGE_SCN_CNT_UNINITIALIZED_DATA)


class Symbol:
    __slots__ = ('index', 'name', 'value', 'section', 'type', 'storage', 'aux')

    def __init__(self, index, name, value, section, typ, storage, aux):
        self.index, self.name, self.value, self.section, self.type, self.storage, self.aux = \
            index, name, value, section, typ, storage, aux

    @property
    def is_function(self):
        return self.type == SYM_FUNCTION and self.section > 0

    @property
    def is_external(self):
        return self.storage == 2

    @property
    def is_weak_external(self):
        return self.storage == 105

    @property
    def weak_tag(self):
        return struct.unpack_from('<I', self.aux, 0)[0] if self.aux else None


class Coff:
    def __init__(self, data):
        self.data = data
        machine, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from('<HHIIIHH', data, 0)
        if machine != 0x14C:
            raise ValueError(f'not an i386 COFF object (machine {machine:#x})')
        strtab = data[symptr + 18 * nsym:]
        self.symbols = []
        self.by_index = {}
        i = 0
        while i < nsym:
            e = symptr + 18 * i
            raw = data[e:e + 8]
            if raw[:4] == b'\0\0\0\0':
                off = struct.unpack_from('<I', raw, 4)[0]
                name = strtab[off:strtab.index(b'\0', off)].decode('latin1', 'replace')
            else:
                name = raw.rstrip(b'\0').decode('latin1', 'replace')
            value, section, typ, storage, aux = struct.unpack_from('<IhHBB', data, e + 8)
            sym = Symbol(i, name, value, section, typ, storage, data[e + 18:e + 18 + 18 * aux])
            self.symbols.append(sym)
            self.by_index[i] = sym
            i += 1 + aux
        self.sections = []
        for s in range(nsec):
            h = 20 + s * 40
            name = data[h:h + 8].rstrip(b'\0').decode('latin1', 'replace')
            vsize, _, rawsz, rawptr, relptr, _, nrel, _, flags = struct.unpack_from('<IIIIIIHHI', data, h + 8)
            raw = b'' if flags & IMAGE_SCN_CNT_UNINITIALIZED_DATA else data[rawptr:rawptr + rawsz]
            relocs = [struct.unpack_from('<IIH', data, relptr + 10 * r) for r in range(nrel)]
            self.sections.append(Section(s + 1, name, raw, flags, relocs, vsize or rawsz))
        # A name can appear twice (an undefined reference, then the COMDAT definition, as
        # for ??_G scalar deleting destructors); the defined symbol wins.
        self.by_name = {}
        for sym in self.symbols:
            prev = self.by_name.get(sym.name)
            if prev is None or (prev.section <= 0 < sym.section):
                self.by_name[sym.name] = sym

    def section(self, index):
        return self.sections[index - 1]

    def function_symbols(self):
        return [s for s in self.symbols if s.is_function]

    def symbols_in(self, section_index):
        return sorted((s for s in self.symbols if s.section == section_index and s.storage in (2, 3, 6)),
                      key=lambda s: s.value)

    def next_symbol_offset(self, sym):
        """Offset of the next symbol after sym in its section, else the section size.

        Code labels (storage class 6: case labels, jump tables) lie inside a function and
        do not end it; only another label's extent stops at the next label."""
        sec = self.section(sym.section)
        later = [s.value for s in self.symbols_in(sym.section)
                 if s.value > sym.value and (sym.storage == 6 or s.storage != 6)]
        return min(later) if later else len(sec.data) if sec.data else sec.vsize


# --- MSVC decorated-name helpers -------------------------------------------------

SPECIAL = {'0': '{ctor}', '1': '{dtor}', '2': 'operator new', '3': 'operator delete', '4': 'operator=',
           '_G': "`scalar deleting destructor'", '_E': "`vector deleting destructor'", '_7': "`vftable'",
           '_R0': "`RTTI Type Descriptor'", 'R': 'operator()', 'H': 'operator++', 'F': 'operator--',
           'Y': 'operator+=', 'Z': 'operator-=', 'X': 'operator*=', '8': 'operator==', '9': 'operator!=',
           'M': 'operator<', 'O': 'operator>', 'D': 'operator*', 'E': 'operator++', 'C': 'operator->'}


def _scopes(text):
    """Split 'name@B@A@@...' into (name, [A, B]) qualifiers (outermost first)."""
    end = text.find('@@')
    if end < 0:
        return text, []
    parts = text[:end].split('@')
    return parts[0], list(reversed(parts[1:]))


def _template_scopes(text):
    """Read qualified names containing simple MSVC type-template arguments.

    Return None for unsupported encodings rather than guessing a scope. Type
    arguments consume their own @ terminators, which cannot split outer names.
    """
    primitives = {'D': 'char', 'E': 'unsigned char', 'F': 'short',
                  'G': 'unsigned short', 'H': 'int', 'I': 'unsigned int',
                  'J': 'long', 'K': 'unsigned long', 'M': 'float', 'N': 'double'}

    def qualified(pos):
        parts = []
        while pos < len(text) and text[pos] != '@':
            part, pos = component(pos)
            parts.append(part)
        if pos >= len(text) or not parts:
            raise ValueError
        return '::'.join(reversed(parts)), pos + 1

    def typ(pos):
        code = text[pos:pos + 1]
        if code in primitives:
            return primitives[code], pos + 1
        if text.startswith('_N', pos):
            return 'bool', pos + 2
        if code in ('U', 'V'):
            return qualified(pos + 1)
        if code == 'P' and text[pos + 1:pos + 2] in ('A', 'B'):
            value, end = typ(pos + 2)
            return ('const ' if text[pos + 1] == 'B' else '') + value + ' *', end
        raise ValueError

    def component(pos):
        if text.startswith('?$', pos):
            end = text.index('@', pos + 2)
            name = text[pos + 2:end]
            args, pos = [], end + 1
            while text[pos:pos + 1] != '@':
                value, pos = typ(pos)
                args.append(value)
            if not args:
                raise ValueError
            return name + '<' + ', '.join(args) + '>', pos + 1
        end = text.index('@', pos)
        value = text[pos:end]
        if not value or value.isdigit() or '?' in value:
            raise ValueError
        return value, end + 1

    try:
        parts, pos = [], 0
        while text[pos:pos + 1] != '@':
            value, pos = component(pos)
            parts.append(value)
        return parts[0], list(reversed(parts[1:]))
    except (ValueError, IndexError):
        return None


_DEFAULT_ALLOCATOR = re.compile(r'<(.+), std::allocator<\1>>')


def undecorate(symbol):
    """Qualified C++ name (A::B::name) or plain C name from an MSVC decorated symbol.

    Returns (qualified_name, kind) where kind is one of 'cxx', 'c', 'literal_float',
    'literal_string', 'other'. Overload parameters are not represented, and a defaulted
    allocator argument is dropped: vector<X, allocator<X>> is written vector<X>."""
    name, kind = _undecorate(symbol)
    if kind == 'cxx' and ', std::allocator<' in name:
        name = _DEFAULT_ALLOCATOR.sub(r'<\1>', name)
    return name, kind


def _undecorate(symbol):
    if symbol.startswith('__real@'):
        return symbol, 'literal_float'
    if symbol.startswith('??_C@'):
        return symbol, 'literal_string'
    if symbol.startswith('?'):
        body = symbol[1:]
        if body.startswith('?'):   # special member: ??0Class@@..., ??_GClass@@..., ??3@YAXPAX@Z
            body = body[1:]
            code = None
            for key in sorted(SPECIAL, key=len, reverse=True):
                if body.startswith(key):
                    code = key
                    body = body[len(key):]
                    break
            if code is None:
                return symbol, 'other'
            if body.startswith('@'):
                qual = []          # global operator (operator new/delete)
            else:
                parsed = _template_scopes(body) if '?$' in body else None
                if parsed:
                    first, outer = parsed
                    qual = outer + [first]
                else:
                    name_part = body[:body.find('@@')] if '@@' in body else body
                    qual = list(reversed(name_part.split('@')))
            cls = qual[-1] if qual else ''
            special = SPECIAL[code]
            if special == '{ctor}':
                special = cls
            elif special == '{dtor}':
                special = '~' + cls
            return '::'.join(qual + [special]) if qual else special, 'cxx'
        name, scopes = (_template_scopes(body) if '?$' in body else None) or _scopes(body)
        return '::'.join(scopes + [name]), 'cxx'
    m = re.match(r'^[_@]([A-Za-z_$][\w$]*)(?:@\d+)?$', symbol)
    if m:
        return m.group(1), 'c'
    return symbol, 'other'


class PeImage:
    """The sections of the linker's output: (name, address, virtual size, raw bytes) each."""

    def __init__(self, data):
        if len(data) < 64 or data[:2] != b'MZ':
            raise ValueError('linker output is not a PE image')
        pe = struct.unpack_from('<I', data, 0x3c)[0]
        if pe + 24 > len(data) or data[pe:pe + 4] != b'PE\0\0':
            raise ValueError('invalid PE header')
        machine, count, _, _, _, optsize, _ = struct.unpack_from('<HHIIIHH', data, pe + 4)
        optional = pe + 24
        end = optional + optsize + 40 * count
        if machine != 0x14c or optsize < 96 or end > len(data):
            raise ValueError('invalid i386 PE section table')
        if struct.unpack_from('<H', data, optional)[0] != 0x10b:
            raise ValueError('expected PE32')
        self.base = struct.unpack_from('<I', data, optional + 28)[0]
        self.sections = []
        for i in range(count):
            offset = optional + optsize + i * 40
            name, virtual, rva, size, raw = struct.unpack_from('<8sIIII', data, offset)
            if raw + size > len(data):
                raise ValueError('PE section outside file')
            self.sections.append((name.rstrip(b'\0').decode('ascii'),
                                  self.base + rva, virtual, data[raw:raw + size]))

