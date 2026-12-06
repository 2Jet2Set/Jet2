"""shots.py DIR [--full]: converts the host's shot*.bmp files to half-size PNGs beside them (--full: at full size)."""
import struct, sys, zlib
from pathlib import Path
step = 1 if '--full' in sys.argv else 2
for bmp in sorted(Path(sys.argv[1]).glob('shot*.bmp')):
    d = bmp.read_bytes()
    off = struct.unpack_from('<I', d, 10)[0]
    w, h = struct.unpack_from('<ii', d, 18)
    h = abs(h)
    rows = []
    for y in range(0, h, step):
        row = d[off + y * w * 4: off + (y + 1) * w * 4]
        out = bytearray(len(range(0, w, step)) * 3)
        out[0::3] = row[2::4 * step]; out[1::3] = row[1::4 * step]; out[2::3] = row[0::4 * step]
        rows.append(b'\0' + bytes(out))
    def chunk(t, b):
        return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
    png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', len(range(0, w, step)), len(rows), 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(b''.join(rows), 6)) + chunk(b'IEND', b'')
    bmp.with_suffix('.png').write_bytes(png)
    print(bmp.stem, len(png), len(set(d[off::4001])))
