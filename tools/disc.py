#!/usr/bin/env python3
"""Take files off the user's own disc image (XDVDFS or ISO9660), reading it and never writing it.

    python tools/disc.py IMAGE                                      list the files on the disc
    python tools/disc.py IMAGE --output DIR --extract default.xbe   copy the files that match into DIR

Standard library only.
"""
import argparse
from fnmatch import fnmatch
from pathlib import Path
import struct

SECTOR = 2048


class Disc:
    def __init__(self, path):
        self.path = Path(path)
        self.size = self.path.stat().st_size
        self.file = self.path.open('rb')

    def read(self, offset, size):
        if offset < 0 or size < 0 or offset + size > self.size:
            raise ValueError(f'Disc extent out of bounds: {offset:#x} + {size:#x}')
        self.file.seek(offset)
        data = self.file.read(size)
        if len(data) != size:
            raise ValueError('Short disc read')
        return data

    def close(self):
        self.file.close()

    def inventory(self):
        magic = b'MICROSOFT*XBOX*MEDIA'
        for base in (0, 0x18300000, 0x0FD90000, 0x02080000):
            if base + 0x10800 <= self.size and self.read(base + 0x10000, 20) == magic:
                descriptor = self.read(base + 0x10000, SECTOR)
                if descriptor[-20:] != magic:
                    raise ValueError('XDVDFS descriptor end magic mismatch')
                sector, size = struct.unpack_from('<II', descriptor, 20)
                files = []
                self._xdvdfs(base, sector, size, '', files, set())
                return {'format': 'XDVDFS', 'files': sorted(files, key=lambda f: f['path'])}
        for sector in range(16, 64):
            pvd = self.read(sector * SECTOR, SECTOR)
            if pvd[1:6] != b'CD001':
                raise ValueError('Unsupported disc format')
            if pvd[0] == 1:
                extent = struct.unpack_from('<I', pvd, 158)[0]
                size = struct.unpack_from('<I', pvd, 166)[0]
                files = []
                self._iso9660(extent, size, '', files, set())
                return {'format': 'ISO9660', 'files': sorted(files, key=lambda f: f['path'])}
            if pvd[0] == 255:
                break
        raise ValueError('No primary volume descriptor')

    @staticmethod
    def _name(raw):
        name = raw.decode('ascii')
        if not name or name in ('.', '..') or any(c in name for c in ('/', '\\', '\x00')):
            raise ValueError(f'Invalid disc name: {name!r}')
        return name

    def _xdvdfs(self, base, sector, size, prefix, files, directories):
        key = (sector, size)
        if key in directories:
            raise ValueError('Repeated XDVDFS directory')
        directories.add(key)
        if not size:
            return
        table = self.read(base + sector * SECTOR, size)
        stack, visited = [0], set()
        while stack:
            offset = stack.pop()
            if offset in visited or offset + 14 > len(table):
                raise ValueError('Invalid XDVDFS directory tree')
            visited.add(offset)
            left, right, extent, length, attr, namelen = struct.unpack_from('<HHIIBB', table, offset)
            if namelen == 0 or offset + 14 + namelen > len(table):
                raise ValueError('Invalid XDVDFS directory name length')
            name = self._name(table[offset + 14:offset + 14 + namelen])
            path = prefix + name
            absolute = base + extent * SECTOR
            if absolute + length > self.size:
                raise ValueError(f'File extent out of bounds: {path}')
            if attr & 0x10:
                self._xdvdfs(base, extent, length, path + '/', files, directories)
            else:
                files.append({'path': path, 'offset': absolute, 'size': length})
            for child in (right, left):
                if child:
                    stack.append(child * 4)

    def _iso9660(self, sector, size, prefix, files, directories):
        key = (sector, size)
        if key in directories:
            raise ValueError('Repeated ISO9660 directory')
        directories.add(key)
        data = self.read(sector * SECTOR, size)
        offset = 0
        while offset < len(data):
            reclen = data[offset]
            if reclen == 0:
                offset = (offset // SECTOR + 1) * SECTOR
                continue
            if reclen < 34 or offset + reclen > len(data):
                raise ValueError('Invalid ISO9660 directory record')
            record = data[offset:offset + reclen]
            offset += reclen
            extent = struct.unpack_from('<I', record, 2)[0]
            length = struct.unpack_from('<I', record, 10)[0]
            attr, namelen = record[25], record[32]
            if 33 + namelen > reclen:
                raise ValueError('Invalid ISO9660 name length')
            raw = record[33:33 + namelen]
            if raw in (b'\x00', b'\x01'):
                continue
            if attr & 0x80 or record[26] or record[27]:
                raise ValueError('Multi-extent/interleaved ISO9660 file unsupported')
            name = self._name(raw.split(b';')[0])
            path = prefix + name
            if extent * SECTOR + length > self.size:
                raise ValueError(f'File extent out of bounds: {path}')
            if attr & 2:
                self._iso9660(extent, length, path + '/', files, directories)
            else:
                files.append({'path': path, 'offset': extent * SECTOR, 'size': length})

    def extract(self, entry, output):
        destination = (output / entry['path']).resolve()
        if not destination.is_relative_to(output.resolve()):
            raise ValueError('Extraction outside output directory')
        destination.parent.mkdir(parents=True, exist_ok=True)
        temp = destination.with_suffix(destination.suffix + '.partial')
        with temp.open('wb') as f:
            offset, remaining = entry['offset'], entry['size']
            while remaining:
                chunk = self.read(offset, min(1024 * 1024, remaining))
                f.write(chunk)
                offset += len(chunk)
                remaining -= len(chunk)
        temp.replace(destination)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('image', type=Path)
    parser.add_argument('--output', type=Path)
    parser.add_argument('--extract', action='append', default=[], metavar='PATTERN')
    args = parser.parse_args()
    if args.extract and not args.output:
        parser.error('--extract requires --output')
    disc = Disc(args.image)
    try:
        files = disc.inventory()
        for entry in files['files']:
            if not args.extract:
                print(f"{entry['size']:>12,} {entry['path']}")
            elif any(fnmatch(entry['path'].lower(), pattern.lower()) for pattern in args.extract):
                disc.extract(entry, args.output)
                print(f"Extracted {entry['path']}: {entry['size']:,} bytes")
        print(f"{files['format']}: {len(files['files'])} files")
    finally:
        disc.close()


if __name__ == '__main__':
    main()
