r"""Proposes the line edits the x64 build's 32-bit pointer members need, from the compiler's errors.

tools/x64rewrite.py makes the pointer members of the game's structures `T * __ptr32`. Code that takes a pointer
to such a member, or allocates the array of them, then has to say so: a local `T ** p = &s->member` becomes
`T * __ptr32 * p`, and a cast `(T **)operator new(n * 4)` stored in a member becomes `(T * __ptr32 *)`. This
reads build/errors.txt, finds the line in Jet2's source (or the port's src/), and adds the edit to
x64/ptr32_fixes.py, where build.py applies them as it does x64/edits.py. Errors it has no rule for are printed.

    python tools/ptr32fix.py          # adds what it can, prints the rest"""
import re
import sys
from pathlib import Path

PORT = Path(__file__).resolve().parents[1]
JET2 = PORT / 'Jet2Decomp/src'
OVERLAY = PORT / 'src'
SHADOW = PORT / 'build/src'
FIXES = PORT / 'x64/ptr32_fixes.py'

ERR = re.compile(r'(C:\\[^\n(]+?\.(?:h|hpp|cpp|c))\((\d+)\): error (C\d+): ([^\n]*)')


def load():
    if not FIXES.exists():
        return {}
    scope = {}
    exec(FIXES.read_text(encoding='utf-8'), scope)
    return scope['FIXES']


def save(fixes):
    lines = ['"""Line edits for the 32-bit pointer members of the x64 build (tools/x64rewrite.py), by file: each old line',
             'must be in the file once. Proposed by tools/ptr32fix.py from the compiler\'s errors, and reviewed."""', '',
             'FIXES = {']
    for rel in sorted(fixes):
        lines.append(f'    {rel!r}: [')
        for old, new in fixes[rel]:
            lines.append(f'        ({old!r},\n         {new!r}),')
        lines.append('    ],')
    lines.append('}')
    FIXES.write_text('\n'.join(lines) + '\n', encoding='utf-8')


def source(rel):
    for base in (OVERLAY, JET2):
        p = base / rel
        if p.exists():
            return p.read_text(encoding='latin-1')
    return None


def strip_ptr32(s):
    return re.sub(r'\s*__ptr32\s*', ' ', s)


def star_type(t):
    """'X * *' / 'X **' -> regex for the type in source text."""
    t = t.strip()
    m = re.match(r'^(.*?)((?:\s*\*)+)$', t)
    base, stars = m.group(1).strip(), m.group(2).count('*')
    return base, stars


def retype_decl(line, base, stars, name=None):
    """In a declaration of `base` with `stars` stars, the innermost pointer made 32-bit: X ** -> X * __ptr32 *."""
    follow = (r'(?=\s*' + re.escape(name) + r'\b)') if name else r'(?=\s*\w)'
    m = re.search(r'\b' + re.escape(base) + r'(?:\s*\*){' + str(stars) + r'}' + follow, line)
    if not m:
        return None
    inner = ' *' * (stars - 1)
    return line[:m.start()] + f'{base} * __ptr32{inner}' + line[m.end():]


def main():
    text = (PORT / 'build/errors.txt').read_text(encoding='utf-8', errors='replace')
    fixes = load()
    unhandled = []
    seen = set()
    for m in ERR.finditer(text):
        path, ln, code, msg = m.group(1), int(m.group(2)), m.group(3), m.group(4)
        rel = path.split('build\\src\\')[-1].replace('\\', '/')
        if (rel, ln) in seen:
            continue
        seen.add((rel, ln))
        shadow_lines = Path(path).read_text(encoding='latin-1').split('\n')
        src = source(rel)
        if src is None:
            unhandled.append(f'{rel}:{ln} {code} {msg}')
            continue
        lines = src.split('\n')
        target = strip_ptr32(shadow_lines[ln - 1]).strip()
        # the line in the source: the same number if it matches, else the one line that does
        cand = [i for i, l in enumerate(lines) if strip_ptr32(l).strip() == target]
        if ln - 1 < len(lines) and strip_ptr32(lines[ln - 1]).strip() == target:
            idx = ln - 1
        elif len(cand) == 1:
            idx = cand[0]
        else:
            idx = None
        new = None
        mm = re.search(r"cannot convert from '(.+?)' to '(.+?)'", msg)
        if code in ('C2440', 'C2446') and mm and idx is not None:
            frm, to = mm.group(1), mm.group(2)
            line = lines[idx]
            if '__ptr32' in frm and '__ptr32' not in to and re.search(r'\*\s*\*', to):
                # a native T ** receiving a 32-bit pointer's address: the declaration of the local takes __ptr32
                base, stars = star_type(to)
                d = re.match(r"^\s*(?:case [^:]+:\s*)?(\w+)\s*=", line)
                if re.search(re.escape(base) + r'(\s*\*){' + str(stars) + r'}\s*\w', line):
                    new = retype_decl(line, base, stars)
                elif d:
                    name = d.group(1)
                    for j in range(idx, -1, -1):
                        if not lines[j][:1].isspace():
                            break   # a local's declaration is indented; a global is the source's to change
                        if re.search(re.escape(base) + r'(\s*\*){' + str(stars) + r'}\s*' + re.escape(name) + r'\b', lines[j]):
                            fixed = retype_decl(lines[j], base, stars, name)
                            if fixed:
                                idx, line, new = j, lines[j], fixed
                            break
            elif '__ptr32' in to and '__ptr32' not in frm:
                base, stars = star_type(frm)
                c = re.search(r'\(\s*' + re.escape(base) + r'(\s*\*){' + str(stars) + r'}\s*\)', line)
                if c:
                    inner = ' *' * (stars - 1)
                    new = line[:c.start()] + f'({base} * __ptr32{inner})' + line[c.end():]
        if new and (OVERLAY / rel).exists():
            # the port's own file: changed there, by hand
            unhandled.append(f'{rel}:{idx + 1} (src/) {lines[idx].strip()}\n    -> {new.strip()}')
        elif new and new != lines[idx]:
            # with the lines before it until it is the only one of its text in the file
            old, rep, k = lines[idx], new, idx
            while src.count(old) > 1 and k > 0:
                k -= 1
                old, rep = lines[k] + '\n' + old, lines[k] + '\n' + rep
            entry = (old, rep)
            fl = fixes.setdefault(rel, [])
            if entry not in fl and not any(o == old for o, _ in fl):
                fl.append(entry)
                print(f'{rel}:{idx + 1}\n  - {lines[idx].strip()}\n  + {new.strip()}')
        else:
            unhandled.append(f'{rel}:{ln} {code} {msg[:140]}\n    {target[:160]}')
    save(fixes)
    print(f'\n{len(unhandled)} not handled:')
    print('\n'.join(unhandled))


if __name__ == '__main__':
    main()
