"""An AppImage of the Linux release (tools/package.py): one file that runs by itself. It is AppImage's own runtime (a
static program, so that nothing has to be installed for it) with a squashfs image of a folder behind it, written here,
since the system that makes the releases has no mksquashfs."""
import os
import struct
import zlib
from pathlib import Path

import fetch

RUNTIME = 'https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64'
RUNTIME_SHA256 = '2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d'
BLOCK = 1 << 17
PROGRAMS = ('AppRun', 'Jet2/Jet2', 'Jet2/launcher')

# The game keeps its disc, saves, settings and mods beside itself and updates itself there, none of which it can inside
# an AppImage: it is put in the player's own folder, unless what is there is as new, and played from it
APPRUN = '''#!/bin/sh
here="$(dirname "$(readlink -f "$0")")/Jet2"
home="${XDG_DATA_HOME:-$HOME/.local/share}/Jet2"
new="$(cat "$here/VERSION")"
old="$(cat "$home/VERSION" 2>/dev/null)"
if [ ! -x "$home/launcher" ] || { [ "$new" != "$old" ] && [ "$(printf '%s\\n%s\\n' "$old" "$new" | sort -V | tail -n 1)" = "$new" ]; }; then
	mkdir -p "$home" && rm -rf "$home/.appimage" && cp -R "$here" "$home/.appimage" && cd "$home/.appimage" || exit 1
	find . -type d -exec mkdir -p "$home/{}" ';'
	find . -type f ! -path ./VERSION -exec mv -f {} "$home/{}" ';' && mv -f VERSION "$home/VERSION" || exit 1
	rm -rf "$home/.appimage"
fi
cd "$home" && exec ./launcher "$@"
'''
DESKTOP = '''[Desktop Entry]
Type=Application
Name=Jet2
Comment=Jet Set Radio Future
Exec=launcher
Icon=jet2
Categories=Game;
'''


class Table:
    """A squashfs table of metadata: blocks of 8 KB, each with its length before it, compressed."""

    def __init__(self):
        self.done, self.block = bytearray(), bytearray()

    def add(self, data):
        """data put at the end; where it begins: its block's place in the table, and its place in the block"""
        at = len(self.done), len(self.block)
        self.block += data
        while len(self.block) >= 8192:
            self.flush(8192)
        return at

    def flush(self, size):
        part = bytes(self.block[:size])
        del self.block[:size]
        packed = zlib.compress(part, 9)
        plain = len(packed) >= len(part)
        self.done += struct.pack('<H', len(part) | 0x8000 if plain else len(packed)) + (part if plain else packed)

    def end(self):
        if self.block:
            self.flush(len(self.block))
        return bytes(self.done)


def squashfs(folder, when):
    """The folder as a squashfs 4.0 image (zlib, no fragments), every file root's."""
    paths = sorted(p for p in folder.rglob('*'))
    number = {p: i for i, p in enumerate([*paths, folder], 1)}
    image = bytearray(96)   # the superblock comes last
    inodes, lists = Table(), Table()

    def inode(path, kind, mode, body):
        return inodes.add(struct.pack('<4H2I', kind, mode, 0, 0, when, number[path]) + body)

    def file(path):
        start, sizes = len(image), []
        with open(path, 'rb') as f:
            while part := f.read(BLOCK):
                packed = zlib.compress(part, 9)
                plain = len(packed) >= len(part)
                image.extend(part if plain else packed)
                sizes.append(len(part) | 1 << 24 if plain else len(packed))
        mode = 0o755 if path.relative_to(folder).as_posix() in PROGRAMS else 0o644
        return inode(path, 2, mode, struct.pack('<4I', start, 0xFFFFFFFF, 0, path.stat().st_size) + struct.pack(f'<{len(sizes)}I', *sizes))

    def directory(path, parent):
        entries, folders = [], 0
        for p in sorted(path.iterdir(), key=lambda p: os.fsencode(p.name)):
            folders += p.is_dir()
            entries.append((p, *(directory(p, number[path]) if p.is_dir() else file(p))))
        listing = b''
        while entries:   # (a run of entries is of inodes of one block)
            block, first = entries[0][1], number[entries[0][0]]
            run = 1
            while run < min(256, len(entries)) and entries[run][1] == block:
                run += 1
            listing += struct.pack('<3I', run - 1, block, first)
            for p, _, offset in entries[:run]:
                name = os.fsencode(p.name)
                listing += struct.pack('<HhHH', offset, number[p] - first, 1 if p.is_dir() else 2, len(name) - 1) + name
            entries = entries[run:]
        block, offset = lists.add(listing)
        return inode(path, 1, 0o755, struct.pack('<IIHHI', block, folders + 2, len(listing) + 3, offset, parent))

    root = directory(folder, len(number) + 1)
    inode_table = len(image)
    image += inodes.end()
    list_table = len(image)
    image += lists.end()
    ids = Table()
    ids.add(struct.pack('<I', 0))   # root
    id_block = len(image)
    image += ids.end()
    id_table = len(image)
    image += struct.pack('<Q', id_block)
    none = 0xFFFFFFFFFFFFFFFF
    struct.pack_into('<5I6H8Q', image, 0, 0x73717368, len(number), when, BLOCK, 0, 1, 17, 0x210, 1, 4, 0,
                     root[0] << 16 | root[1], len(image), id_table, none, inode_table, list_table, none, none)
    image += bytes(-len(image) % 4096)
    return image


def icon(ico):
    """The largest picture of an .ico, a PNG."""
    data = ico.read_bytes()
    pictures = [struct.unpack_from('<BBBBHHII', data, 6 + 16 * i) for i in range(struct.unpack_from('<H', data, 4)[0])]
    size, at = max((p[6:] for p in pictures if data[p[7]:].startswith(b'\x89PNG')))
    return data[at:at + size]


def make(release, ico, out):
    """out: the AppImage of the release, the folder of the .tar.gz, in a folder of its own that is made ready here."""
    folder = release.parent
    (folder / 'AppRun').write_text(APPRUN, newline='\n')
    (folder / 'Jet2.desktop').write_text(DESKTOP, newline='\n')
    for name in ('jet2.png', '.DirIcon'):
        (folder / name).write_bytes(icon(ico))
    runtime = fetch.archive(RUNTIME, RUNTIME_SHA256).read_bytes()
    out.write_bytes(runtime + squashfs(folder, int((release / 'VERSION').stat().st_mtime)))
    out.chmod(0o755)
    return out
