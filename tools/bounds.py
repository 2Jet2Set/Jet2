"""bounds.py: plays the game with every index into a table checked, and fails if one goes past the table's end.

    python3 build.py --bounds                  links Jet2_bounds, the game with the checks (not for Windows)
    python3 tools/bounds.py                    the recorded grind as each of the first characters, with X and Y tricks on
                                               the rail (about a minute)
    python3 tools/bounds.py tour               every set of tools/tour.py (hours)
    python3 tools/bounds.py flow stages vs     those sets of it

Jet2's source has some of the Xbox's tables in two parts, or shorter than they are read: there the next table was
right behind, and the read was as good as any. Each linker puts something else there, so such a read goes wrong in one
build and not in another (a Y trick that was an X trick, the versus mode's crash). build.py --bounds has clang check
every index, host/bounds.cpp says which go past the end, and KNOWN has those that are right as they are.

The fix for one: give the table its true length, with the values that follow it on the Xbox (x64/edits.py has several).
The exit status is 1 when an overrun is not in KNOWN, or a game crashed or did not end by itself."""
import argparse, os, re, shutil, subprocess, sys
from argparse import Namespace
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import test

OUT = ROOT / 'build' / 'bounds'
SETS = ['flow', 'stages', 'scenes', 'menus', 'people', 'vs', 'monkey']
# (file, the table's type): the indexes past its end that are right, and why
KNOWN = {
    # g_inputs[4] is the active pad's, laid out right after the array (host/globals.asm, host/posix/globals.cpp)
    ('JSRF/Input/CPlayerInput.cpp', 'Inputs[4]'): range(4, 5),
    ('JSRF/Mission/CMission.cpp', 'Inputs[4]'): range(4, 5),
    # a table of tables read as one: the index is within the whole
    ('JSRF/Effect/SkinShaders.cpp', 'SGraphicsSetting[5]'): range(5, 95),
    # the fields after the array in the same structure
    ('JSRF/Hud/CounterWindow.cpp', 'int[4]'): range(4, 8),
    ('JSRF/Graffiti/CSpray.cpp', 'UINT[5]'): range(5, 6),
    # the value read is not used
    ('JSRF/Mission/CMissionGeometry.cpp', 'int[24]'): range(28, 29),
    ('JSRF/Stage/CStageObjectSet.cpp', 'eACTID[16]'): range(16, 17),
    ('CRI/svm.c', 'volatile Sint32[4]'): range(5, 6),
}
SAID = re.compile(r"BOUNDS (.+?):(\d+):\d+ index (-?\d+) of '([^']+)'")
RAIL = 6.17   # when tools/grind.pad is on its rail, seconds


def rail_pad(presses, path):
    """tools/grind.pad with X and Y (a string of them) pressed on the rail, 0.6 s apart."""
    rows = [l.split() for l in (ROOT / 'tools/grind.pad').read_text().splitlines()]
    at = [(RAIL + 0.1 + 0.6 * i, {'X': 4, 'Y': 5}[b]) for i, b in enumerate(presses)]
    out = []
    for t in sorted({float(r[0]) for r in rows} | {t + d for t, _ in at for d in (0, 0.1)}):
        row = [r for r in rows if float(r[0]) <= t + 1e-9][-1][:]
        for start, column in at:
            if start - 1e-9 <= t < start + 0.1 - 1e-9:
                row[column] = '255'
        row[0] = f'{t:.6f}'
        out.append(' '.join(row))
    path.write_text('\n'.join(out) + '\n')


def grinds(exe, jobs):
    """The recorded grind as each character of the start, X first and Y first; the names of the games that failed."""
    runs = []
    for presses in ('XXY', 'YXY'):
        pad = OUT / f'{presses}.pad'
        rail_pad(presses, pad)
        runs += [(f'{presses}-{c}', f'1,20,{c}', pad) for c in (0, 1, 2, 3, 5, 6)]

    def one(r):
        name, where, pad = r
        a = Namespace(exe=exe, size='640x480', logic=60, draw=5000, objects=500, nofreelook=False, novis=False, nofog=False,
                      dlaa=False, set=[], save=None, duration=10, limit=60, fast=False, no_auto=False,
                      sound=False, input='', shots=0, full_shots=False, at=None, hand=False, timeout=120,
                      env=[f'JSRF_PADPLAY={pad}', 'JSRF_CANS=20'])
        code, _, lines = test.run(where, OUT / 'grind' / name, a)
        return name if test.failed(code, lines) else None

    with ThreadPoolExecutor(jobs) as pool:
        return [n for n in pool.map(one, runs) if n]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('sets', nargs='*', default=['grind'], help="grind (the default), tour, or sets of the tour: " + ', '.join(SETS))
    ap.add_argument('--exe', type=Path, default=ROOT / 'Jet2_bounds')
    ap.add_argument('--jobs', type=int, default=4, help='games at a time (default 4)')
    a = ap.parse_args()
    sets = SETS if 'tour' in a.sets else a.sets
    if unknown := [s for s in sets if s not in SETS + ['grind']]:
        sys.exit(f'no set {unknown[0]!r}: grind, tour, {", ".join(SETS)}')
    exe = a.exe.resolve()
    if not exe.exists():
        sys.exit(f'{exe.name} is not built: python3 build.py --bounds')
    shutil.rmtree(OUT, ignore_errors=True)
    OUT.mkdir(parents=True)
    said = OUT / 'bounds.txt'
    said.touch()
    os.environ['JSRF_BOUNDS'] = str(said)
    crashed = grinds(exe, a.jobs) if 'grind' in sets else []
    if tour := [s for s in sets if s != 'grind']:
        subprocess.run([sys.executable, str(ROOT / 'tools/tour.py'), *tour, '--exe', str(exe), '--out', str(OUT / 'tour'), '--jobs', str(a.jobs)], check=True)
        import json
        for result in (OUT / 'tour').glob('*/*/result.json'):
            r = json.loads(result.read_text())
            if r['failed']:
                crashed.append(r['name'])
    found, known = {}, set()
    for file, line, index, table in SAID.findall(said.read_text()):
        if int(index) in KNOWN.get((file, table), ()):
            known.add((file, table))
        else:
            found.setdefault((file, int(line), table), set()).add(int(index))
    # nothing said at all is no pass: every game reads g_inputs[4]
    if not known:
        sys.exit(f'{exe.name} said nothing, not even the known ones: is it a build.py --bounds?')
    for (file, line, table), indexes in sorted(found.items()):
        print(f'PAST THE END {file}:{line}: {table} at {", ".join(map(str, sorted(indexes)))}')
    for name in crashed:
        print(f'FAILED {name}: its out.txt is under {OUT}')
    print(f'{len(found)} reads past a table\'s end, {len(known)} more known and right; {len(crashed)} games failed')
    sys.exit(1 if found or crashed else 0)


if __name__ == '__main__':
    main()
