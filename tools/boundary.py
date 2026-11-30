"""boundary.py: the names the game, MUSASHI and CRI objects of build/obj need from the Xbox libraries, which the host
layer stands in for, each with a unit that needs it."""
import collections, struct
from pathlib import Path
OBJ = Path(__file__).resolve().parent.parent / 'build/obj'

def symbols(path):
    d = path.read_bytes()
    _, nsec, _, symptr, nsym, _, _ = struct.unpack_from('<HHIIIHH', d, 0)
    strtab = symptr + 18 * nsym
    i = 0
    while i < nsym:
        raw, value, sec, typ, cls, aux = struct.unpack_from('<8sIhHBB', d, symptr + 18 * i)
        if raw[:4] == b'\0\0\0\0':
            o = strtab + struct.unpack_from('<I', raw, 4)[0]
            name = d[o:d.index(b'\0', o)].decode('latin1')
        else:
            name = raw.rstrip(b'\0').decode('latin1')
        if cls in (2, 105):
            yield name, value, sec, cls
        i += 1 + aux

ours = set()
need = collections.defaultdict(set)
for p in sorted(OBJ.glob('*.obj')):
    for name, value, sec, cls in symbols(p):
        if sec != 0 or (value and cls == 2):
            ours.add(name)
        else:
            need[name].add(p.name)
missing = {n: u for n, u in need.items() if n not in ours}
by = collections.defaultdict(list)
for n, units in missing.items():
    by[sorted(units)[0].split('__', 1)[0]].append(n)
for k in sorted(by):
    print('##', k, len(by[k]))
    for n in sorted(by[k]):
        print('  ', n, '<-', sorted(missing[n])[0])
