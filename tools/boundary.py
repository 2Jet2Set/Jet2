"""The names the game, MUSASHI and CRI objects need from the Xbox libraries."""
import sys, collections, struct
from pathlib import Path
sys.path.insert(0, 'tools')
OBJ = Path('.local/build/verify/match/obj')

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

ours, libs = {}, {}
need = collections.defaultdict(set)
linked = [Path(l.strip().strip('"')) for l in open('.local/build/truth/t.rsp') if l.strip().strip('"').endswith('.obj')]
for p in linked:
    mine = p.name.startswith(('JSRF__', 'MUSASHI__', 'CRI__', 'fold'))
    for name, value, sec, cls in symbols(p):
        if sec != 0 or (value and cls == 2):
            (ours if mine else libs).setdefault(name, p.name)
        elif mine:
            need[name].add(p.name)
missing = {n: u for n, u in need.items() if n not in ours}
by = collections.defaultdict(list)
for n in missing:
    src = libs.get(n)
    by[src.rsplit('__', 1)[0] if src else '(none)'].append(n)
for k in sorted(by):
    print('##', k, len(by[k]))
    for n in sorted(by[k]):
        print('  ', n, '<-', sorted(missing[n])[0])
