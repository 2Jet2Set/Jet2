"""The pinned XBE: its bytes, its sections and its TLS directory, without third-party modules."""
import struct

import paths


def cstring(data, offset):
    end = data.find(b'\0', offset)
    if offset < 0 or end < offset:
        raise ValueError('Invalid string offset')
    return data[offset:end].decode('ascii', errors='replace')


def sections(data):
    """The section table: name, flags, virtual address and size, file offset and size of each."""
    def u32(offset):
        return struct.unpack_from('<I', data, offset)[0]
    base, headers = u32(0x104), u32(0x108)
    def header(va, size=1):
        offset = va - base
        if offset < 0 or offset + size > headers or offset + size > len(data):
            raise ValueError(f'Header VA out of bounds: {va:#x}')
        return offset
    count = u32(0x11c)
    start = header(u32(0x120), count * 56)
    out = []
    for i in range(count):
        flags, va, vs, raw, size, name = struct.unpack_from('<6I', data, start + i * 56)
        if raw + size > len(data):
            raise ValueError('XBE section exceeds file')
        out.append({'name': cstring(data, header(name)), 'flags': flags, 'virtual_address': va, 'virtual_size': vs,
                    'file_offset': raw, 'file_size': size})
    return out


class Image:
    """The pinned XBE, read by virtual address."""

    def __init__(self):
        self.data = paths.xbe_bytes()
        self.sections = sections(self.data)

    def offset(self, va):
        for s in self.sections:
            if s['virtual_address'] <= va < s['virtual_address'] + s['file_size']:
                return s['file_offset'] + va - s['virtual_address']
        return None

    def read(self, va, size):
        off = self.offset(va)
        if off is None:
            raise ValueError(f'unbacked original address {va:#x}')
        return self.data[off:off + size]

    def backed(self, va, size=1):
        return size >= 0 and self.offset(va) is not None and self.offset(va + max(size, 1) - 1) is not None

    def in_image(self, va):
        return any(s['virtual_address'] <= va < s['virtual_address'] + s['virtual_size'] for s in self.sections)

    def read_loaded_data(self, va, size):
        """Read one mapped data range, including the section's loader-zeroed tail."""
        for s in self.sections:
            start = s['virtual_address']
            if size >= 0 and start <= va and va + size <= start + s['virtual_size']:
                delta = va - start
                raw_size = max(0, min(size, s['file_size'] - delta))
                off = s['file_offset'] + delta
                return self.data[off:off + raw_size] + bytes(size - raw_size)
        raise ValueError(f'unmapped original data range {va:#x}+{size:#x}')

    def tls(self):
        """(raw data size, zero fill size) of the TLS directory, which header word 0x12C points at: six words, raw start
        and end, index address, callback array, zero fill, characteristics."""
        va = struct.unpack_from('<I', self.data, 0x12c)[0]
        if not va:
            return 0, 0
        off = self.offset(va)
        if off is None:
            raise ValueError(f'TLS directory outside the image: {va:#x}')
        raw_start, raw_end, _, _, zero_fill, _ = struct.unpack_from('<6I', self.data, off)
        return max(raw_end - raw_start, 0), zero_fill
