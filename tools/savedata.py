"""savedata.py: reads and writes JSRFDATA.SAV (three slots of CSaveData::m_SaveData, src SaveData.cpp Encode/Decode).

    python tools/savedata.py show save/U/A7DA1B43/JSRFDATA.SAV
"""
import random, struct, sys
from pathlib import Path

KEY = 80                   # SSaveKey: 8 checksums, 32 rotations, 8 lanes, 8 bits
DATA = 13576               # sizeof(sdData)
SLOT = KEY + DATA + 8
HEADER = 0x4C              # SaveFile: "JSRF", 6 dwords, 3 SaveSlot (used, chapter, seconds, unused)
SIZE = 20 + HEADER + 3 * SLOT


def decode(blob):
    """One slot's bytes -> sdData bytes (+8), or None when its checksums do not match."""
    sums = struct.unpack_from('<8I', blob)
    rot = blob[32:64]
    lane = blob[64:72]
    bit = blob[72:80]
    out = bytearray(DATA + 8)
    count = [0] * 8
    for i in range(DATA + 8):
        b = blob[KEY + i]
        count[i & 7] += bin(b).count('1')
        dest = lane[i & 7] + (i >> 3) * 8
        c = rot[dest & 31]
        c = c - 256 if c > 127 else c
        n = abs(c) & 7
        r = ((b >> (8 - n)) | (b << n) & 0xFF) if c < 0 else (((b << (8 - n)) & 0xFF) | (b >> n))
        v = 0
        for k in range(8):
            v = (v << 1) | (r >> bit[7 - k] & 1)
        if dest < DATA + 8:
            out[dest] = v
    return bytes(out) if list(sums) == count else None


def encode(data):
    rot = bytes(random.randrange(256) for _ in range(32))
    lane, bit = list(range(8)), list(range(8))
    for p in (lane, bit):
        for i in range(8):
            j = random.randrange(8)
            p[i], p[j] = p[j], p[i]
    out = bytearray(DATA + 8)
    count = [0] * 8
    for i in range(DATA + 8):
        src = lane[i & 7] + (i >> 3) * 8
        b = data[src] if src < DATA + 8 else 0
        p = 0
        for k in range(8):
            p |= (b >> k & 1) << bit[k]
        c = rot[src & 31]
        c = c - 256 if c > 127 else c
        n = abs(c) & 7
        r = (((p << (8 - n)) & 0xFF) | (p >> n)) if c < 0 else ((p >> (8 - n)) | ((p << n) & 0xFF))
        count[i & 7] += bin(r).count('1')
        out[i] = r
    return struct.pack('<8I', *count) + rot + bytes(lane) + bytes(bit) + bytes(out)


def sign(body):
    """host/files.cpp's XCalculateSignature: FNV-1a, spread over five dwords."""
    h = 2166136261
    for b in body:
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    return struct.pack('<5I', *(((h ^ i) * 16777619) & 0xFFFFFFFF for i in range(5)))


def load(path):
    raw = Path(path).read_bytes()
    assert len(raw) == SIZE, len(raw)
    header = bytearray(raw[20:20 + HEADER])
    slots = [raw[20 + HEADER + i * SLOT: 20 + HEADER + (i + 1) * SLOT] for i in range(3)]
    return header, slots


def save(path, header, slots):
    body = bytes(header) + b''.join(slots)
    Path(path).write_bytes(sign(body) + body)


FIELDS = ['returnChapter', 'returnMission', 'spawnPos', 'playtimeFrames', 'unlockedChars']


def fields(d):
    v = struct.unpack_from('<5I', d)
    chapter = struct.unpack_from('<16I', d, 20)
    glob = struct.unpack_from('<16I', d, 84)
    special = struct.unpack_from('<16I', d, 148)
    return dict(zip(FIELDS, v)), chapter, glob, special


if __name__ == '__main__':
    header, slots = load(sys.argv[2])
    for i in range(3):
        used, chap, secs, _ = struct.unpack_from('<4I', header, 0x1C + i * 16)
        d = decode(slots[i]) if used else None
        print(f'slot {i}: used {used} chapter {chap} {secs // 60} min', 'ok' if d else '')
        if d:
            f, c, g, s = fields(d)
            print(' ', f, f"chars {f['unlockedChars']:032b}")
            print('  chapter flags', ' '.join(f'{x:08x}' for x in c))
            print('  global flags ', ' '.join(f'{x:08x}' for x in g))
            print('  special flags', ' '.join(f'{x:08x}' for x in s))


def rewind(path, slot_from, slot_to, chapter, mission, lock=()):
    """Copies a slot into another with its return chapter and mission set (spawn 0, the chapter's flags cleared, as
    a new chapter has them) and the characters in lock locked again."""
    header, slots = load(path)
    d = bytearray(decode(slots[slot_from]))
    chars = struct.unpack_from('<I', d, 16)[0]
    for c in lock:
        chars &= ~(1 << c)
    struct.pack_into('<4I', d, 0, chapter, mission, 0, struct.unpack_from('<I', d, 12)[0])
    struct.pack_into('<I', d, 16, chars)
    struct.pack_into('<16I', d, 20, *([0] * 16))
    slots = list(slots)
    slots[slot_to] = encode(bytes(d))
    seconds = struct.unpack_from('<I', d, 12)[0] // 60
    struct.pack_into('<4I', header, 0x1C + slot_to * 16, 1, chapter, seconds, 0)
    save(path, header, slots)
