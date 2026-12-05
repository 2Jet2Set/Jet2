"""Predict which copy of a folded function the linker keeps, without linking.

The linker keeps one array per section name, appending a COMDAT as its object is read. It sorts each array with msvcr70's qsort
by (relocation count, size) alone, nulls last, and in every run of equal keys folds later twins into the earliest. qsort is
unstable, so the survivor is decided by every COMDAT of that section and where it stood, not by the twins: one COMDAT more or
fewer anywhere can move it. docs/layout.md has the evidence.

    icfsim.py              relink the last link with /verbose and compare the prediction with its fold listing
    icfsim.py --list       the same, naming each group whose keeper the model gets wrong

The objects are read in the order the linker read them: the command line's, then each library member as the search
loaded it (link.objects()). The fold solvers import comdats, buckets, crt_qsort and compare from here.
"""
import argparse
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import coff  # noqa: E402
import link  # noqa: E402

CUTOFF = 8
COMDAT = 0x1000


def crt_qsort(a, compare):
    """qsort of msvcr70 on a list, in place: first, middle and last put in order, the middle the pivot, equal runs skipped."""
    if len(a) < 2:
        return

    def swap(i, j):
        a[i], a[j] = a[j], a[i]

    def shortsort(lo, hi):
        while hi > lo:
            top = lo
            for p in range(lo + 1, hi + 1):
                if compare(a[p], a[top]) > 0:
                    top = p
            swap(top, hi)
            hi -= 1

    stack = []
    lo, hi = 0, len(a) - 1
    while True:
        size = hi - lo + 1
        if size <= CUTOFF:
            shortsort(lo, hi)
        else:
            mid = lo + size // 2
            if compare(a[lo], a[mid]) > 0:
                swap(lo, mid)
            if compare(a[lo], a[hi]) > 0:
                swap(lo, hi)
            if compare(a[mid], a[hi]) > 0:
                swap(mid, hi)
            loguy, higuy = lo, hi
            while True:
                if mid > loguy:
                    loguy += 1
                    while loguy < mid and compare(a[loguy], a[mid]) <= 0:
                        loguy += 1
                if mid <= loguy:
                    loguy += 1
                    while loguy <= hi and compare(a[loguy], a[mid]) <= 0:
                        loguy += 1
                higuy -= 1
                while higuy > mid and compare(a[higuy], a[mid]) > 0:
                    higuy -= 1
                if higuy < loguy:
                    break
                swap(loguy, higuy)
                if mid == higuy:
                    mid = loguy
            higuy += 1
            if mid < higuy:
                higuy -= 1
                while higuy > mid and compare(a[higuy], a[mid]) == 0:
                    higuy -= 1
            if mid >= higuy:
                higuy -= 1
                while higuy > lo and compare(a[higuy], a[mid]) == 0:
                    higuy -= 1
            if higuy - lo >= hi - loguy:
                if lo < higuy:
                    stack.append((lo, higuy))
                if loguy < hi:
                    lo = loguy
                    continue
            else:
                if loguy < hi:
                    stack.append((loguy, hi))
                if lo < higuy:
                    hi = higuy
                    continue
        if not stack:
            return
        lo, hi = stack.pop()


def compare(x, y):
    """The linker's comparison of two array slots: (relocations, size), a null after everything."""
    if x is None:
        return 0 if y is None else 1
    if y is None:
        return -1
    return (x.nrel - y.nrel) or (x.size - y.size)


class Item:
    __slots__ = ('name', 'names', 'obj', 'nrel', 'size', 'group', 'data', 'order', 'public')

    def __init__(self, name, obj, nrel, size, group, data, order):
        self.name, self.obj, self.nrel, self.size, self.group, self.data, self.order = name, obj, nrel, size, group, data, order

    def __repr__(self):
        return f'{self.name} from {self.obj}'


def comdats(path):
    """The COMDAT sections of an object in the order its symbol table introduces them, with every name defined in each."""
    c = coff.Coff(Path(path).read_bytes())
    sections = {}
    names = {}
    order = []
    for s in c.symbols:
        if s is None or s.section <= 0:
            continue
        if s.storage == 3 and s.value == 0 and s.aux:
            sec = c.section(s.section)
            if sec.flags & COMDAT and s.section not in sections:
                size, nrel, _, _, _, sel = struct.unpack_from('<IHHIHB', s.aux, 0)
                sections[s.section] = (size, nrel, sec.name, bytes(sec.data), sel)
                names[s.section] = []
                order.append(s.section)
        elif s.section in sections and s.storage in (2, 3):
            names[s.section].append((s.name, s.storage == 2))
    return [(names[n], *sections[n]) for n in order]


def buckets(objects):
    """Section name -> list of slots, in the order the objects are read. A public COMDAT an earlier object defined stays out."""
    seen = set()
    b = {}
    for path in objects:
        base = Path(path).name
        for names, size, nrel, group, data, sel in comdats(path):
            slot = b.setdefault(group, [])
            public = [n for n, p in names if p]
            if public and public[0] in seen:
                continue
            seen.update(public)
            if not size or (names and names[0][0].startswith('_$E')):
                continue
            first = names[0][0] if names else ''
            it = Item(first, base, nrel, size, group, data, len(slot))
            it.names = [n for n, _ in names]
            it.public = bool(public)
            slot.append(it)
    return b


def parse_verbose(text):
    """[(selected name, selected object, [(name, object)...])] in the linker's order."""
    groups = []
    current = None
    mode = None
    for line in text.splitlines():
        if 'Selected symbol' in line:
            current = {'sel': None, 'rep': []}
            groups.append(current)
            mode = 'sel'
        elif 'Replaced symbol' in line:
            mode = 'rep'
        elif current is not None and line.startswith('        '):
            m = re.search(r'\((\S+)\)\s+from (\S+)$', line) or re.search(r'^\s+(\S+) from (\S+)$', line)
            if m and mode == 'sel':
                current['sel'] = (m.group(1), m.group(2))
            elif m:
                current['rep'].append((m.group(1), m.group(2)))
        elif 'ICF total' in line:
            current = None
    return groups


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--list', action='store_true', help='name each wrong prediction')
    args = ap.parse_args()
    groups = parse_verbose(link.fold_listing())
    b = buckets(link.objects())
    where = {}
    for group, slots in b.items():
        crt_qsort(slots, compare)
        for i, it in enumerate(slots):
            if it is not None:
                for n in it.names:
                    where[(n, it.obj)] = (group, i)
    right = wrong = absent = 0
    for g in groups:
        members = [g['sel']] + g['rep']
        pos = [where.get(m) for m in members]
        if pos[0] is None:
            absent += 1
            continue
        first = min((k for k in range(len(members)) if pos[k]), key=lambda k: pos[k])
        if first == 0:
            right += 1
        else:
            wrong += 1
            if args.list:
                print('wrong', g['sel'], 'predicted', members[first], pos[0], pos[first])
    print(f'groups {len(groups)}: keeper predicted {right}, wrong {wrong}, not resolved {absent} (anonymous funclets and aliases)')


if __name__ == '__main__':
    main()
