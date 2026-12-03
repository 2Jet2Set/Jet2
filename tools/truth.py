#!/usr/bin/env python3
"""How close is the real build to the original game?

Compares the image of the last real link (tools/link.py, which a whole-tree `match.py` runs) with the pinned XBE, and
reads that run's report.

The headline is the share of the XBE's nonzero section bytes that the build puts at the right address,
leaving out the two embedded images, which are build inputs. It reaches 100% only when the game comes
out whole: one wrong size, or one folded function kept in another place, moves everything after it.

The rows under it are steady: each moves only when the thing it counts is fixed or broken. commit.py refuses a commit
that makes a steady row worse. An object is finished when none of its functions is open, they come out of the compiler
in the original's order, every data definition with an address has the original's bytes, and its data comes out in
the original's order, by the gate and inside the link. Nothing of that depends on where the rest of the image put the
object.

    python tools/truth.py              the table; appends to <LOCAL>/build/truth/history.tsv
    python tools/truth.py --line       one line, for a commit message
    python tools/truth.py --history    every recorded run
    python tools/truth.py --standins   every stand-in marked in the source, with its file and line

A stand-in is a form the original programmers probably did not write: `// Quality: stand-in (why)` marks a function
that matches through an unlikely form, `// Layout: stand-in (why)` (`; Layout: stand-in (why)` in assembly) anything
else that only puts bytes where the original has them.

Every run leaves its numbers in <LOCAL>/build/truth/last.json.
"""
import argparse
import bisect
import collections
import json
import re
import struct
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import coff  # noqa: E402
import link  # noqa: E402
import paths  # noqa: E402
from binary import Image  # noqa: E402

OUT = link.OUT
REPORT = paths.BUILD / 'verify' / 'match' / 'report.json'
INPUTS = ('$$XTIMAGE', '$$XSIMAGE')
MAP_ROW = re.compile(r'^\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S+)', re.M)
STANDIN = re.compile(r'(?://|;)[ \t]*(Quality|Layout):[ \t]*stand-in\b(.*)')
PADDING = bytes((0xCC, 0x90))
WHAT = ('open', 'order', 'notes', 'data')   # what keeps an object from being finished


def standins(root):
    """Every stand-in mark under root: (kind, path, line, why)."""
    rows = []
    for path in sorted(Path(root).rglob('*')):
        if path.suffix.lower() in ('.cpp', '.c', '.h', '.hpp', '.inl', '.asm'):
            for i, line in enumerate(path.read_text(encoding='utf-8', errors='replace').splitlines(), 1):
                m = STANDIN.search(line)
                if m:
                    rows.append((m.group(1), path, i, m.group(2).strip(' ()')))
    return rows


def standin_counts(rows):
    """Stand-ins by kind: functions that match through a fake form, files that only steer which folded copy the linker
    keeps (fold_*, unwind_*), and other fake layout."""
    steering = {r[1] for r in rows if r[0] == 'Layout' and r[1].name.startswith(('fold_', 'unwind_'))}
    return {'faked': sum(r[0] == 'Quality' for r in rows), 'steering': len(steering),
            'fake_layout': sum(r[0] == 'Layout' and r[1] not in steering for r in rows)}


def doubled_globals(addresses):
    """Globals at more than one address: the same name declared with different types decorates differently, so each
    gets its own storage and "defined twice" cannot see it. addresses: decorated name to address."""
    by_name = collections.defaultdict(set)
    for name, a in addresses.items():
        m = re.match(r'^\?(\w+)@@[23]', name)
        if m:
            by_name[m.group(1)].add(a)
    return sum(1 for v in by_name.values() if len(v) > 1)


def duplicate_types():
    """How many types are defined in more than one place."""
    defs = collections.Counter()
    # the name follows an attribute such as __declspec(novtable), which is not a type
    pattern = re.compile(r'^(?:struct|class|union)\s+(?:__declspec\((?:[^()]|\([^()]*\))*\)\s*)?(\w+)\b[^;{]*\{', re.M)
    for root in ('JSRF', 'MUSASHI', 'XDK', 'CRI'):
        for ext in ('*.h', '*.hpp', '*.cpp', '*.c'):
            for p in (paths.ROOT / 'src' / root).rglob(ext):
                text = re.sub(r'/\*.*?\*/', '', p.read_bytes().decode('utf-8', 'replace'), flags=re.S)
                defs.update(set(pattern.findall(text)))
    return sum(1 for v in defs.values() if v > 1)


# --- objects -------------------------------------------------------------------------

def inner_steps(rows):
    """How often the shift changes inside one object: rows of (original address, our address) in one section."""
    steps, last = 0, None
    for a, b in sorted(rows):
        if last is not None and b - a != last:
            steps += 1
        last = b - a
    return steps


def room(extent, align, packed):
    """The room a function takes in the image. One in a section of its own, or the last of its section, is padded to the
    section's alignment by the linker; one packed against the next function of its section takes its extent as it is."""
    return extent if packed else (extent + align - 1) // align * align


def is_finished(row):
    return not any(row[k] for k in WHAT)


def our_function(obj, name):
    """The room a function of an object takes in the image, or None."""
    sym = next((s for s in obj.symbols if s.name == name and s.section > 0), None)
    if sym is None:
        return None
    sec = obj.section(sym.section)
    bits = (sec.flags >> 20) & 0xF
    # up to the next function, not the next symbol: a jump table behind the code has a symbol of its own
    later = [s.value for s in obj.symbols_in(sym.section) if s.is_function and s.value > sym.value]
    extent = min(later) - sym.value if later else len(sec.data[sym.value:].rstrip(PADDING))
    return room(extent, (1 << (bits - 1)) if bits else 1, bool(later))


def objects(rep, image, placed):
    """One row per object: its open functions, those of them of the wrong size (which move everything behind them in
    the link), its functions out of order, its data definitions wrong or absent and its data out of order. placed:
    (symbol, object) to address in the link."""
    starts = sorted({int(f['address'], 16) for f in rep['functions'] if f.get('verified_extent')})
    bounds = sorted((s['virtual_address'], s['virtual_address'] + s['virtual_size'], s['name']) for s in image.sections)
    # a section's zero tail is the objects' .bss: a run of its own, whose shift is not that of the initialized data
    zero_from = {s['name']: s['virtual_address'] + s['file_size'] for s in image.sections}
    lows = [b[0] for b in bounds]

    def section_of(a):
        k = bisect.bisect_right(lows, a) - 1
        return bounds[k] if k >= 0 and a < bounds[k][1] else None

    rows = {u['unit']: {'open': 0, 'resize': 0, 'order': u.get('layout_functions_disordered', 0), 'notes': 0,
                        'data': u.get('data_sections_disordered', 0)} for u in rep['units']}
    loaded = {}
    for f in rep['functions']:
        if f['status'] == 'match':
            continue
        row = rows[f['unit']]
        row['open'] += 1
        a = int(f['address'], 16)
        path = link.object_path(f['unit'])
        section = section_of(a)
        if not f.get('symbol') or not path.exists() or section is None:
            continue
        if f['unit'] not in loaded:
            loaded[f['unit']] = coff.Coff(path.read_bytes())
        ours = our_function(loaded[f['unit']], f['symbol'])
        # the original's room: up to the next function, or to the end of its section
        k = bisect.bisect_right(starts, a)
        if ours is not None and ours != min(starts[k] if k < len(starts) else section[1], section[1]) - a:
            row['resize'] += 1
    in_link = collections.defaultdict(list)
    for d in rep.get('data', []):
        a = int(d['address'], 16)
        if d['status'] not in ('match', 'common'):
            rows[d['unit']]['notes'] += 1
            continue
        top = next((c['symbol'] for c in d.get('coverage', []) if int(c['address'], 16) == a), None)
        b = placed.get((top, link.object_path(d['unit']).name))
        section = section_of(a)
        if b is not None and section is not None:
            in_link[(d['unit'], section[2], a >= zero_from[section[2]])].append((a, b))
    for (unit, _section, _zero), pairs in in_link.items():
        rows[unit]['data'] += inner_steps(pairs)
    return list(rows.values())


def totals(rows):
    t = {'objects': len(rows), 'finished': sum(is_finished(r) for r in rows)}
    for k in WHAT + ('resize',):
        t[k] = sum(r[k] for r in rows)
        t['objects_' + k] = sum(1 for r in rows if r[k])
    return t


# --- the fold ------------------------------------------------------------------------
# The linker keeps one array per section name, appending a COMDAT as its object is read. It sorts each array with
# msvcr70's qsort by (relocation count, size) alone and in every run of equal keys folds later twins into the earliest.
# qsort is unstable, so the copy kept is decided by every COMDAT of the section and where it stood, not by the twins.

class Comdat:
    __slots__ = ('names', 'obj', 'nrel', 'size', 'data', 'order', 'public')

    def __init__(self, names, obj, nrel, size, data, order, public):
        self.names, self.obj, self.nrel, self.size, self.data, self.order, self.public = names, obj, nrel, size, data, order, public


def comdats(path):
    """The COMDAT sections of an object in the order its symbol table introduces them: (names defined in it with
    whether each is public, size, relocations, section name, contents)."""
    c = coff.Coff(Path(path).read_bytes())
    sections, names, order = {}, {}, []
    for s in c.symbols:
        if s is None or s.section <= 0:
            continue
        if s.storage == 3 and s.value == 0 and s.aux:
            sec = c.section(s.section)
            if sec.comdat and s.section not in sections:
                size, nrel = struct.unpack_from('<IH', s.aux, 0)
                sections[s.section] = (size, nrel, sec.name, bytes(sec.data))
                names[s.section] = []
                order.append(s.section)
        elif s.section in sections and s.storage in (2, 3):
            names[s.section].append((s.name, s.storage == 2))
    return [(names[n], *sections[n]) for n in order]


def text_array(objects):
    """The linker's array of .text COMDATs, in the order the objects are read. A public COMDAT an earlier object
    defined, under any section name, stays out."""
    seen, out = set(), []
    for path in objects:
        for names, size, nrel, group, data in comdats(path):
            public = [n for n, p in names if p]
            if public and public[0] in seen:
                continue
            seen.update(public)
            if not size or (names and names[0][0].startswith('_$E')) or group != '.text':
                continue
            out.append(Comdat([n for n, _ in names], Path(path).name, nrel, size, data, len(out), bool(public)))
    return out


def qsort_order(a):
    """The indices of the keys in a in the order msvcr70's qsort leaves them."""
    a, p = list(a), list(range(len(a)))
    stack = []
    lo, hi = 0, len(a) - 1
    while True:
        size = hi - lo + 1
        if size <= 8:
            h = hi
            while h > lo:
                top = lo
                for q in range(lo + 1, h + 1):
                    if a[q] > a[top]:
                        top = q
                a[top], a[h] = a[h], a[top]
                p[top], p[h] = p[h], p[top]
                h -= 1
        else:
            mid = lo + size // 2
            for x, y in ((lo, mid), (lo, hi), (mid, hi)):
                if a[x] > a[y]:
                    a[x], a[y] = a[y], a[x]
                    p[x], p[y] = p[y], p[x]
            loguy, higuy = lo, hi
            while True:
                if mid > loguy:
                    loguy += 1
                    while loguy < mid and a[loguy] <= a[mid]:
                        loguy += 1
                if mid <= loguy:
                    loguy += 1
                    while loguy <= hi and a[loguy] <= a[mid]:
                        loguy += 1
                higuy -= 1
                while higuy > mid and a[higuy] > a[mid]:
                    higuy -= 1
                if higuy < loguy:
                    break
                a[loguy], a[higuy] = a[higuy], a[loguy]
                p[loguy], p[higuy] = p[higuy], p[loguy]
                if mid == higuy:
                    mid = loguy
            higuy += 1
            if mid < higuy:
                higuy -= 1
                while higuy > mid and a[higuy] == a[mid]:
                    higuy -= 1
            if mid >= higuy:
                higuy -= 1
                while higuy > lo and a[higuy] == a[mid]:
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
            return p
        lo, hi = stack.pop()


def fold_groups(text):
    """The /verbose listing's folds: {'sel': (name, object), 'rep': [(name, object)...]} in the linker's order. A
    library's member is listed as library(member): the object is the member."""
    def member(m):
        return m.group(1), m.group(2).rstrip(')').split('(')[-1]
    groups, current, mode = [], None, None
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
                current['sel'] = member(m)
            elif m:
                current['rep'].append(member(m))
        elif 'ICF total' in line:
            current = None
    return groups


def fold_classes(slots, orig, groups, live):
    """The classes of folded functions with an address in the original: sets of identical live COMDATs that the image
    shows as one function, each with the members whose object and neighbours fit the address its class has there. Dead
    twins hold places in the sort and do not compete; members with nothing that has an address between them cannot be
    told apart and all fit. Another class's twin is a neighbour only where it is the copy that class keeps. No
    relocations: twins from the bytes, since the listing leaves them out; otherwise from the listing."""
    where = {}
    byobj = collections.defaultdict(list)
    for it in slots:
        byobj[it.obj].append(it)
        for n in it.names:
            where[(n, it.obj)] = it
            if n.startswith('??_G'):
                # /verbose names a folded scalar deleting destructor by its vector deleting one, a weak alias of it
                where[('??_E' + n[4:], it.obj)] = it
    bodies = collections.defaultdict(dict)
    for it in slots:
        if it.nrel == 0 and it.order in live:
            bodies[(it.size, it.data)][it.order] = it
    sets = [v for v in bodies.values() if len(v) > 1]
    for g in groups:
        items = {where[m].order: where[m] for m in [g['sel']] + g['rep'] if m in where and where[m].order in live}
        if len(items) >= 2 and next(iter(items.values())).nrel > 0:
            sets.append(items)
    out = []
    objects = list(dict.fromkeys(it.obj for it in slots))
    sets = [items for items in sets if any(n in orig for it in items.values() for n in it.names)]
    addresses = [min(((orig[n], it) for it in items.values() for n in it.names if n in orig), key=lambda x: x[1].order)[0] for items in sets]
    class_of = {m: i for i, items in enumerate(sets) for m in items}
    for items, address in zip(sets, addresses):
        named = [(orig[n], it) for it in items.values() for n in it.names if n in orig]
        twins = set(items)
        fits, joint, ends = set(), {}, {}
        for o in objects:
            span = [orig[n] for r in byobj[o] for n in r.names if n in orig and r.order not in twins]
            if span:
                ends[o] = (min(span), max(span))
        for t in items.values():
            row = byobj[t.obj]
            pos = row.index(t)

            def neighbour(rng, side):
                """The next function with an address. Another class's twin is in the image only when it is the copy that class
                keeps, at that class's address: it is passed over here and checked once the kept copies are known."""
                for q in rng:
                    o = row[q].order
                    if o in twins:
                        continue
                    if o in class_of:
                        passed.append((o, addresses[class_of[o]], side))
                        continue
                    found = [orig[n] for n in row[q].names if n in orig]
                    if found:
                        return found[0]
                return None

            passed = []
            before = neighbour(range(pos - 1, -1, -1), -1)
            after = neighbour(range(pos + 1, len(row)), 1)
            # a twin ahead of (or behind) every function of its object stands against the neighbouring object's end
            at = objects.index(t.obj)
            if before is None:
                before = next((ends[o][1] for o in reversed(objects[:at]) if o in ends), None)
            if after is None:
                after = next((ends[o][0] for o in objects[at + 1:] if o in ends), None)
            span = sorted(orig[n] for r in row for n in r.names if n in orig and r.order not in twins)
            if not span or not span[0] - 0x800 <= address <= span[-1] + 0x800:
                continue
            # a class whose every copy stands on the wrong side keeps one there whatever the sort does
            wrong = collections.Counter(class_of[m] for m, at, side in passed if (at - address) * side <= 0)
            if any(n == len(sets[j]) for j, n in wrong.items()):
                continue
            if (before is None or before < address) and (after is None or address < after) and (before is not None or after is not None):
                fits.add(t.order)
                if passed:
                    joint[t.order] = passed
        if not fits:
            for t in items.values():
                span = sorted(orig[n] for r in byobj[t.obj] for n in r.names if n in orig and r.order not in twins)
                if span and span[0] - 0x100 <= address <= span[-1] + 0x100:
                    fits.add(t.order)
        if not fits:
            fits = {min(named, key=lambda x: x[1].order)[1].order}
        out.append({'address': address, 'members': sorted(items), 'fits': fits, 'joint': joint})
    return out


def folded_right(rep, placed):
    """(classes of folded functions whose kept copy the original could have kept, classes), from the objects of the
    last link and its /verbose listing; None, with the reason on stderr, when the fold cannot be read. A copy that fits
    by its own object's functions must also stand on the right side of every other class's kept copy between it and
    those functions: two classes made one after the other (??_G, destructor, ??_G, destructor) give the original's bytes
    only in one order. placed: (symbol, object) to address in the link."""
    try:
        groups = fold_groups(link.fold_listing())
        slots = text_array(link.objects())
        orig = {f['symbol']: int(f['address'], 16) for f in rep['functions'] if f.get('symbol')}
        # the entries that survive /OPT:REF: those the map names, under any of their symbols. A static function folded
        # into a twin is named under the object of the copy kept, so a static entry counts when the map has its name
        # at all (CRI's empty table entries)
        anywhere = {n for n, _ in placed}
        live = {it.order for it in slots if any((n, it.obj) in placed for n in it.names)
                or (not it.public and any(n in anywhere for n in it.names))}
        classes = fold_classes(slots, orig, groups, live)
        rank = {entry: i for i, entry in enumerate(qsort_order([(it.nrel << 24) | it.size for it in slots]))}
        kept = [min(c['members'], key=lambda m: rank[m]) for c in classes]
        alive = set(kept)
        right = sum(k in c['fits'] and all((at - c['address']) * side > 0 for m, at, side in c['joint'].get(k, ()) if m in alive)
                    for k, c in zip(kept, classes))
        return right, len(classes)
    except (OSError, ValueError, KeyError, IndexError) as e:
        print(f'truth: the fold was not scored: {e!r}', file=sys.stderr)
        return None


# --- the measure ---------------------------------------------------------------------

def measure():
    rep = json.loads(REPORT.read_text(encoding='utf-8'))
    undefined = set((OUT / 'unresolved.txt').read_text().split())
    duplicates = sum('LNK4006' in line for line in (OUT / 'link.log').read_text().splitlines())
    # byte for byte, at the right address
    image = Image()
    pe = coff.PeImage((OUT / 't.exe').read_bytes())
    spans = sorted((base, base + len(raw), raw) for _, base, _, raw in pe.sections)
    starts = [s[0] for s in spans]
    right = total = 0
    per = {}
    for s in image.sections:
        if s['name'] in INPUTS:
            continue
        blob = image.data[s['file_offset']:s['file_offset'] + s['file_size']]
        good = count = 0
        for i, b in enumerate(blob):
            if b == 0:
                continue
            count += 1
            va = s['virtual_address'] + i
            k = bisect.bisect_right(starts, va) - 1
            if k >= 0 and va < spans[k][1] and spans[k][2][va - spans[k][0]] == b:
                good += 1
        per[s['name']] = (good, count)
        right += good
        total += count

    placed, addr, linked = {}, {}, collections.defaultdict(set)
    for m in MAP_ROW.finditer((OUT / 't.map').read_text(errors='replace')):
        a = int(m.group(2), 16)
        placed.setdefault((m.group(1), m.group(3).split(':')[-1]), a)
        addr.setdefault(m.group(1), a)
        linked[a].add(re.sub(r'^_|@\d+$', '', m.group(1)))
    # every function the link puts in code, once per address, from its entry to the next one
    linkmap = link.Map(OUT / 't.map')
    entries = sorted(a for a, rows in linkmap.at.items() if any(f for _, _, f in rows) and any(lo <= a < hi for lo, hi in linkmap.code))
    functions = matched = 0
    for i, a in enumerate(entries):
        hi = next(h for lo, h in linkmap.code if lo <= a < h)
        end = min(entries[i + 1], hi) if i + 1 < len(entries) else hi
        k = bisect.bisect_right(starts, a) - 1
        ours = spans[k][2][a - spans[k][0]:end - spans[k][0]] if k >= 0 and end <= spans[k][1] else b''
        functions += 1
        matched += ours == image.read(a, end - a)
    counts = rep['counts']
    # the import jumps the linker writes: at the original's address in our link, under the import's name
    thunks = link.import_jumps(image)
    thunks_placed = sum(1 for a, name in thunks if re.sub(r'^_|@\d+$', '', name[len('__imp_'):]) in linked.get(a, ()))
    return {
        'right': right, 'total': total, 'per': per,
        'matched': matched, 'functions': functions,
        'open': counts['skipped'],
        'disordered': counts.get('functions_disordered', 0),
        'unresolved_code': sum(1 for n in undefined if not n.startswith(('__imp_', '_imp_')) and not re.match(r'\?.*@@[23]', n) and not n.startswith('_DAT_')),
        'unresolved_data': sum(1 for n in undefined if re.match(r'\?.*@@[23]', n) or n.startswith('_DAT_')),
        'duplicates': duplicates, 'types': duplicate_types(),
        'doubled': doubled_globals(addr), **standin_counts(standins(paths.ROOT / 'src')),
        'objects': totals(objects(rep, image, placed)),
        'thunks': (thunks_placed, len(thunks)), 'fold': folded_right(rep, placed),
    }


# The rows a commit may not make worse, with the direction that is better. Each depends only on what it counts: none
# moves because something elsewhere in the image did.
STEADY = (('right', 1, 'bytes at their address'), ('fold_wrong', -1, 'folded functions kept elsewhere than the original'),
          ('finished', 1, 'objects finished'), ('matched', 1, 'functions that match'), ('open', -1, 'open functions'),
          ('resize', -1, 'open functions of the wrong size'), ('disordered', -1, 'functions out of order'),
          ('faked', -1, 'fakematched functions'), ('steering', -1, 'fake files steering the linker'),
          ('fake_layout', -1, 'other fake layout'), ('types', -1, 'types defined more than once'),
          ('duplicates', -1, 'symbols defined twice'), ('doubled', -1, 'globals stored at several addresses'))


def numbers(r):
    """The measure as flat numbers: what last.json, the history and the committed baseline hold."""
    o = r['objects']
    return {
        'right': r['right'], 'total': r['total'], 'finished': o['finished'], 'objects': o['objects'], 'matched': r['matched'],
        'functions': r['functions'], 'open': r['open'], 'resize': o['resize'], 'disordered': r['disordered'], 'notes': o['notes'],
        'data': o['objects_data'], 'fold': r['fold'][0] if r['fold'] else None,
        'fold_classes': r['fold'][1] if r['fold'] else None, 'fold_wrong': r['fold'][1] - r['fold'][0] if r['fold'] else None,
        'faked': r['faked'], 'steering': r['steering'], 'fake_layout': r['fake_layout'],
        'undefined': r['unresolved_code'] + r['unresolved_data'], 'duplicates': r['duplicates'], 'doubled': r['doubled'],
        'types': r['types'],
    }


def worse(before, after):
    """The steady rows that after makes worse than before: (label, was, now)."""
    out = []
    for key, better, label in STEADY:
        if before.get(key) is not None and after.get(key) is not None and (after[key] - before[key]) * better < 0:
            out.append((label, before[key], after[key]))
    return out


def pct(a, b):
    return f'{100 * a / b:.1f}%' if b else '-'


def table(r):
    o = r['objects']
    print(f"The game, byte for byte:  {r['right']:,} of {r['total']:,} bytes right  ({pct(r['right'], r['total'])})")
    print()
    rows = [
        ('Objects finished', f"{o['finished']:,} of {o['objects']:,}", pct(o['finished'], o['objects']), '100%'),
        ('  functions still open', f"{r['open']:,}", '', '0'),
        ('  open functions of the wrong size', f"{o['resize']:,}", '', '0'),
        ('  functions emitted out of order', f"{r['disordered']:,}", '', '0'),
        ('  data definitions wrong or absent', f"{o['notes']:,}", '', '0'),
        ('  objects with data out of order', f"{o['objects_data']:,}", '', '0'),
        ('Functions matched', f"{r['matched']:,} of {r['functions']:,}", pct(r['matched'], r['functions']), '100%'),
        ('Import jumps the linker writes, in place', f"{r['thunks'][0]:,} of {r['thunks'][1]:,}", pct(*r['thunks']), '100%'),
        ('Folded functions kept where the original', f"{r['fold'][0]:,} of {r['fold'][1]:,}" if r['fold'] else 'not read',
         pct(*r['fold']) if r['fold'] else '', '100%'),
        ('Globals stored at several addresses', f"{r['doubled']:,}", '', '0'),
        ('Fakematched functions', f"{r['faked']:,}", '', '0'),
        ('Fake files steering the linker', f"{r['steering']:,}", '', '0'),
        ('Other fake layout', f"{r['fake_layout']:,}", '', '0'),
        ('Code names nothing defines', f"{r['unresolved_code']:,}", '', '0'),
        ('Data names nothing defines', f"{r['unresolved_data']:,}", '', '0'),
        ('Symbols defined twice', f"{r['duplicates']:,}", '', '0'),
        ('Types defined more than once', f"{r['types']:,}", '', '0'),
    ]
    print(f"{'What is left':40s} {'Now':>26s} {'':>7s} {'Target':>7s}")
    for name, now, share, target in rows:
        print(f'{name:40s} {now:>26s} {share:>7s} {target:>7s}')
    print()
    print('Bytes right by section:', '  '.join(f'{k} {pct(*v)}' for k, v in r['per'].items()))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--line', action='store_true')
    p.add_argument('--both', action='store_true', help='the table, then the line for a commit message')
    p.add_argument('--history', action='store_true')
    p.add_argument('--standins', action='store_true', help='every stand-in, with its file and line')
    args = p.parse_args()
    if args.standins:
        rows = standins(paths.ROOT / 'src')
        for kind, path, line, why in rows:
            print(f'{kind:8} {path.relative_to(paths.ROOT).as_posix()}:{line} {why[:90]}')
        print(', '.join(f'{kind} {sum(r[0] == kind for r in rows)}' for kind in ('Quality', 'Layout')))
        return 0
    OUT.mkdir(parents=True, exist_ok=True)
    log = OUT / 'history.tsv'
    if args.history:
        print(log.read_text() if log.exists() else 'no runs yet')
        return 0
    r = measure()
    flat = numbers(r)
    (OUT / 'last.json').write_text(json.dumps(flat, indent=1) + '\n', encoding='utf-8')
    head = subprocess.run(['git', 'rev-parse', '--short', 'HEAD'], capture_output=True, text=True, cwd=paths.ROOT).stdout.strip()
    header = 'time\tcommit\tright\ttotal\tmatched\tdisordered\tcode\tdata\ttypes\tfinished\topen\tresize\tfold\tfaked\tsteering\tfake_layout\n'
    if log.exists():
        # earlier rows stay as they are; only the header is brought up to date
        old = log.read_text().split('\n', 1)
        if old[0] + '\n' != header:
            log.write_text(header + (old[1] if len(old) > 1 else ''))
    else:
        log.write_text(header)
    with log.open('a') as f:
        f.write('\t'.join(str(x) for x in (time.strftime('%Y-%m-%d %H:%M'), head, r['right'], r['total'], r['matched'],
                                           r['disordered'], r['unresolved_code'], r['unresolved_data'], r['types'],
                                           flat['finished'], flat['open'], flat['resize'], flat['fold'], flat['faked'], flat['steering'], flat['fake_layout'])) + '\n')
    if args.both:
        table(r)
        print()
    if args.line or args.both:
        print(f"Objects finished {flat['finished']} of {flat['objects']}; {flat['open']} functions open ({flat['resize']} of the wrong size), "
              f"{flat['disordered']} out of order; built image {r['right']:,} of {r['total']:,} bytes right ({pct(r['right'], r['total'])})")
    else:
        table(r)
    return 0


if __name__ == '__main__':
    sys.exit(main())
