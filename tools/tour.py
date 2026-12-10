"""tour.py: tries everything the game has, many short games at once, and measures how much of the game's code they ran.

    python tools/tour.py                       every set below, then the report
    python tools/tour.py stages scenes         only those sets
    python tools/tour.py --list                the sets and how many runs each has
    python tools/tour.py report                the report of what the runs so far reached (no runs)
    python tools/tour.py stages --only 1,20    the runs whose names have that in them
    python tools/tour.py --fresh               forget the runs of earlier tours (otherwise a run done is kept)

What it tries, a set at a time (each run is a game of its own, at four times the real speed (--speed), muted, in the background, in its own folder of
build/tour):

  flow      every step of the game's main sequence: boot with its logos, the title and its demos, the title's menu,
            the tutorial, the test run, the stinger, the ending and its save menu, the garage's, graffiti and VS menus
  stages    every mission of the story (chapters 0 to 9) played by random presses for a while (JSRF_MONKEY), its scenes
            played through and its text boxes moved on (JSRF_AUTO=2); each run also lists the mission's blocking
            commands (its scenes, its ending, what it goes on to), which the next set uses
  scenes    every blocking command of every mission started at once (JSRF_BLOCKING): each scene played, each ending
            and the mission it leads to
  menus     the screens between stages (missions 94 to 99) and the pause screen, with random presses of the cross and
            the buttons, start among them
  people    every character in the Garage and in a stage, skating at random
  vs        the versus missions (chapters 20 to 34)
  monkey    longer random play with start and back allowed, a few seeds per chapter

How much was reached is measured by line: the game is run with JSRF_COVER (host/cover.cpp), which puts a breakpoint on
the first instruction of every line of the game's own source (from the executable's .pdb) and marks each the first time
it is reached. The report (build/tour/report.txt) gives the share reached of every source file and of the whole,
the functions never entered, and every run that crashed, stopped drawing or did not end by itself, with its log.

The game runs from --exe (default jsrf_wide.exe), which must have been linked with host/cover.cpp; the points are made
again whenever the executable changes.

On a Mac the game is built for it instead: python3 build.py --wide --target arm64-apple-macos14 --cover links
jsrf_cover (the default --exe there), the game's units with clang's line coverage. Each run's counters go to its own
cover.profraw (LLVM_PROFILE_FILE, in continuous mode: a run that crashes keeps them), and the report merges them
(llvm-profdata) and reads the lines and functions reached with llvm-cov, Homebrew's LLVM, the build's own. A run of a set already done by the same executable is not run again: its hits
are on disk (--fresh starts over).
"""
import argparse, json, os, re, shutil, struct, subprocess, sys, time, importlib.util, random
from argparse import Namespace
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MAC = sys.platform == 'darwin'
MAC_LLVM = Path('/opt/homebrew/opt/llvm/bin')
OUT = ROOT / 'build' / 'tour'
LLVM = None
for root in (ROOT / '.local' / 'llvm' / 'bin', ROOT.parent / 'llvm' / 'bin'):
    if (root / 'llvm-pdbutil.exe').exists():
        LLVM = root
        break

spec = importlib.util.spec_from_file_location('jsrftest', ROOT / 'tools' / 'test.py')
test = importlib.util.module_from_spec(spec)
spec.loader.exec_module(test)


# ---- the points: the first instruction of every line of the game's own source --------------------------------------

def pe_info(exe):
    """(link time, {section number: virtual address}) of a PE file."""
    data = exe.read_bytes()[:4096]
    pe = struct.unpack_from('<I', data, 0x3C)[0]
    sections, optional = struct.unpack_from('<H', data, pe + 6)[0], struct.unpack_from('<H', data, pe + 20)[0]
    stamp = struct.unpack_from('<I', data, pe + 8)[0]
    table = pe + 24 + optional
    va = {}
    for i in range(sections):
        va[i + 1] = struct.unpack_from('<I', data, table + 40 * i + 12)[0]
    return stamp, va


def make_points(exe, where):
    """Reads the .pdb's line records and writes where/points.bin (for the game) and where/points.json (each point's
    file, line and function, for the report). Only the units of build/src: the game, MUSASHI, CRI and the XDK's
    libraries as the port compiles them, not the host or the C runtime."""
    stamp, va = pe_info(exe)
    pdb = exe.with_suffix('.pdb')
    dump = subprocess.run([str(LLVM / 'llvm-pdbutil.exe'), 'dump', '-l', str(pdb)], capture_output=True, text=True, errors='replace').stdout
    src = str(ROOT / 'build' / 'src').lower() + '\\'
    points = {}   # rva -> (file, line)
    current = None
    for line in dump.splitlines():
        if re.match(r'[A-Za-z]:\\', line):
            path = re.sub(r' \(SHA-?256.*$| \(MD5.*$| \(no checksum.*$', '', line).strip()
            current = path[len(src):].replace('\\', '/') if path.lower().startswith(src) else None
            continue
        if current is None:
            continue
        m = re.match(r'\s+(\w{4}):(\w{8})-\w{8}, line/addr entries', line)
        if m:
            section = int(m.group(1), 16)
            continue
        if re.match(r'\s+\d+ [0-9A-F]{8}', line):
            for number, offset in re.findall(r'(\d+) ([0-9A-F]{8})', line):
                if section in va:
                    rva = va[section] + int(offset, 16)
                    points.setdefault(rva, (current, int(number)))
    rvas = sorted(points)
    functions = function_names(exe, va, rvas)
    where.mkdir(parents=True, exist_ok=True)
    with open(where / 'points.bin', 'wb') as f:
        f.write(b'JCOV' + struct.pack('<II', stamp, len(rvas)) + struct.pack(f'<{len(rvas)}I', *rvas))
    files = sorted({points[r][0] for r in rvas})
    index = {name: i for i, name in enumerate(files)}
    names = sorted(set(functions))
    nindex = {name: i for i, name in enumerate(names)}
    (where / 'points.json').write_text(json.dumps({
        'stamp': stamp, 'files': files, 'functions': names,
        'points': [[index[points[r][0]], points[r][1], nindex[functions[i]]] for i, r in enumerate(rvas)]}))
    return stamp


def function_names(exe, va, rvas):
    """The function each point is in: the last symbol of the link map at or before it."""
    mapfile = None
    for candidate in (ROOT / 'build' / 'wide' / 'jsrf.map', ROOT / 'build' / 'jsrf.map'):
        if candidate.exists() and pe_info(exe)[0] == map_stamp(candidate):
            mapfile = candidate
    if not mapfile:
        return ['?'] * len(rvas)
    symbols = []
    for line in mapfile.read_text(errors='replace').splitlines():
        m = re.match(r'\s*(\w{4}):(\w{8})\s+(\S+)\s+\w+\s+f\s', line)
        if m and int(m.group(1), 16) in va:
            symbols.append((va[int(m.group(1), 16)] + int(m.group(2), 16), m.group(3)))
    symbols.sort()
    names = sorted({s for _, s in symbols})
    plain = undecorate(names)
    out, j = [], 0
    for r in rvas:
        while j + 1 < len(symbols) and symbols[j + 1][0] <= r:
            j += 1
        out.append(plain.get(symbols[j][1], symbols[j][1]) if symbols and symbols[j][0] <= r else '?')
    return out


def map_stamp(path):
    with open(path, errors='replace') as f:
        for line in f:
            m = re.search(r'Timestamp is ([0-9a-f]{8})', line)
            if m:
                return int(m.group(1), 16)
    return None


def undecorate(names):
    decorated = [n for n in names if n.startswith('?')]
    if not decorated:
        return {}
    r = subprocess.run([str(LLVM / 'llvm-undname.exe')], input='\n'.join(decorated), capture_output=True, text=True, errors='replace')
    plain, result = {}, r.stdout.splitlines()
    # llvm-undname answers each name with the name and its undecorated form, a blank line after
    pairs = [l for l in result if l.strip()]
    for i in range(0, len(pairs) - 1, 2):
        form = pairs[i + 1]
        form = re.sub(r'^(public|private|protected): ', '', form)
        form = re.sub(r'(virtual |static )?(\S+ )*?(__cdecl |__stdcall |__thiscall |__fastcall )', '', form, count=1)
        plain[pairs[i]] = form
    return plain


# ---- the runs -----------------------------------------------------------------------------------------------------

def stage_missions(lo=0, hi=10, menus=False):
    names = sorted(p.stem[4:] for p in (ROOT / 'game/Media/Mission').glob('mssn*.bin'))
    return [(int(n[:2]), int(n[2:])) for n in names if lo <= int(n[:2]) < hi and (menus or int(n[2:]) < 94)]


# The main sequence's steps a test can start in (host/start.cpp SEQUENCE_STEPS, JSRF_START=step:N)
# (the tutorial's, the test run's and the unused step's need a mission chosen before them, which only the way the game
# itself goes there does: started from the logos they wait for a mission 0,0 that is not on the disc)
FLOW_STEPS = {'graffitimenu': 44, 'stinger': 49, 'ending': 52, 'vsmenu': 56, 'endingsave': 60, 'garagemenu': 20}


def run_sets(out, only=None):
    """Every run of every set: (set, name, where, settings) where settings are test.py's (for, limit, input, env)."""
    sets = {}
    flow = sets['flow'] = []
    flow.append(('boot', 'boot', dict(duration=40)))
    flow.append(('title-demos', 'title', dict(duration=150)))   # the title plays its demos when nobody presses
    for seed in range(4):
        flow.append((f'menu-{seed}', 'menu', dict(duration=60, env=[f'JSRF_MONKEY={seed},menu'])))
    for name, step in FLOW_STEPS.items():
        flow.append((f'step-{name}', f'step:{step}', dict(duration=60, env=[f'JSRF_MONKEY=1,menu'])))
        flow.append((f'step-{name}-still', f'step:{step}', dict(duration=60, env=[])))
    for page in range(4):
        for item in range(4):
            flow.append((f'roboy-{page}-{item}', '1,0,6', dict(duration=30, env=['JSRF_TEST_ROBOY=%d,%d' % (page, item), 'JSRF_MONKEY=%d,menu' % (page * 4 + item)], input='start@p1,dup@p2,a@p2.5')))
    flow.append(('graffiti', '1,0,6', dict(duration=40, env=['JSRF_TEST_GRAFFITI=1', 'JSRF_MONKEY=3,menu'], input='start@p1,dup@p2,a@p2.5')))
    if test_save():
        for slot in (1, 2, 3):
            flow.append((f'load-{slot}', 'load', dict(duration=30, input=test.load_input(slot), save=test_save())))

    stages = sets['stages'] = []
    for c, m in stage_missions():
        stages.append((f'stage-{c}-{m}', f'{c},{m},{(c + m) % 7}', dict(duration=60, env=['JSRF_MONKEY=%d' % (c * 100 + m), 'JSRF_BLOCKING=9999'])))

    scenes = sets['scenes'] = []
    for c, m in stage_missions():
        log = out / 'stages' / f'stage-{c}-{m}' / 'out.txt'
        listed = []
        if log.exists():   # (ffffffff ends a list; f6 and f9 are not started by JSRF_BLOCKING)
            listed = [int(k) for k, op in re.findall(r'^blocking command (\d+): opcode (\w+)', log.read_text(errors='replace'), re.M)
                      if op not in ('ffffffff', 'f6', 'f9')]
        asked = sorted(int(n.rsplit('-', 1)[1]) for n in only or () if n.startswith(f'scene-{c}-{m}-'))
        for k in listed or asked:   # (a scene named in --only @FILE runs without the stage's log)
            scenes.append((f'scene-{c}-{m}-{k}', f'{c},{m},{(c + m + k) % 7}', dict(duration=40, limit=150, env=[f'JSRF_BLOCKING={k}', 'JSRF_MONKEY=%d' % (c * 1000 + m * 10 + k)])))

    menus = sets['menus'] = []
    for c, m in stage_missions(menus=True):
        # (chapter 0's screen, 0,99, is not one the game goes to: nothing leads to chapter 0 there, and started cold, with
        # the first start point of a mission that has none, its player was spawned from a null list)
        if m >= 94 and c > 0:
            menus.append((f'between-{c}-{m}', f'{c},{m},0', dict(duration=40, limit=60, env=['JSRF_MONKEY=%d,menu' % (c * 100 + m)])))
    for c, m in stage_missions()[::4]:
        menus.append((f'pause-{c}-{m}', f'{c},{m},0', dict(duration=40, input='start@p2', env=['JSRF_MONKEY=%d,menu' % (c * 100 + m)])))

    people = sets['people'] = []
    for character in range(24):   # (g_PlayerSharedAnimsMap has 24: a higher id reads past it)
        people.append((f'garage-{character}', f'1,0,{character}', dict(duration=25, env=[f'JSRF_MONKEY={character}'])))
        people.append((f'shibuya-{character}', f'1,20,{character}', dict(duration=25, env=[f'JSRF_MONKEY={character + 100}'])))

    vs = sets['vs'] = []
    for c, m in stage_missions(20, 40, menus=True):
        vs.append((f'vs-{c}-{m}', f'{c},{m},0', dict(duration=40, limit=60, env=['JSRF_MONKEY=%d' % (c * 100 + m)])))

    monkey = sets['monkey'] = []
    for c, m in stage_missions():
        for seed in range(1):
            monkey.append((f'monkey-{c}-{m}-{seed}', f'{c},{m},{(c * 3 + m + seed) % 7}', dict(duration=120, limit=200, env=[f'JSRF_MONKEY={seed * 7919 + c * 100 + m},all'])))
    return sets


def test_save():
    try:
        return test.find_save()
    except SystemExit:
        return None


def args_for(exe, settings, folder, speed):
    a = Namespace(size='640x480', logic=60, nofreelook=False, draw=5000, objects=500, novis=False, nofog=False,
                  vulkan=False, d3d12=True, dlaa=False, set=[], save=settings.get('save'), duration=settings.get('duration', 30),
                  limit=settings.get('limit', 120), fast=False, no_auto=True, sound=False, input=settings.get('input', ''),
                  shots=0, full_shots=False, at=None, hand=False, exe=exe, timeout=settings.get('timeout', 240))
    cover = [f'LLVM_PROFILE_FILE={folder / "cover%c.profraw"}'] if MAC else \
            [f'JSRF_COVER={folder.parent.parent / "points.bin"}', f'JSRF_COVER_OUT={folder / "cover.hits"}']
    a.env = ['JSRF_AUTO=2', f'JSRF_FAST={speed}', *cover] + settings.get('env', [])
    return a


def run_one(exe, out, group, name, where, settings, keep, speed):
    folder = out / group / name
    done = folder / 'result.json'
    if keep and done.exists():
        return json.loads(done.read_text())
    a = args_for(exe, settings, folder, speed)
    start_env = where
    if where.startswith('step:'):
        a.env.append(f'JSRF_START={where}')
        start_env = 'boot'
    code, took, lines = test.run(start_env, folder, a)
    bad = [l for l in lines if l.startswith(('CRASH', 'no frame', 'exception ')) or 'stack overflow' in l]
    ended = any('JSRF_EXIT' in l for l in lines)
    result = dict(group=group, name=name, where=where, code=str(code), took=round(took, 1), failed=bool(bad) or code not in (0,),
                  why=bad[:3] or ([] if ended else ['did not end by itself']), played=any(l.startswith('play at') for l in lines))
    done.write_text(json.dumps(result))
    return result


# ---- the report --------------------------------------------------------------------------------------------------

def mac_reached(out):
    """On a Mac: (lines_of, entered, first) as reached() gives them, from the runs' profiles, merged."""
    meta = json.loads((out / 'points.json').read_text())
    raws = sorted(str(p) for p in out.glob('*/*/*.profraw') if p.stat().st_size)
    lines_of, entered, first = {}, {}, {}
    if not raws:
        return lines_of, entered, first
    (out / 'profraws.txt').write_text(''.join(r + '\n' for r in raws))
    merged = out / 'merged.profdata'
    # (a profile cut short by a run killed as it began is left out, and the rest merged)
    subprocess.run([str(MAC_LLVM / 'llvm-profdata'), 'merge', '-sparse', '--failure-mode=all', '-f', str(out / 'profraws.txt'), '-o', str(merged)],
                   capture_output=True, text=True, check=True)
    lcov = subprocess.run([str(MAC_LLVM / 'llvm-cov'), 'export', '-format=lcov', '-skip-branches', meta['exe'], f'-instr-profile={merged}'],
                          capture_output=True, text=True, errors='replace', check=True).stdout
    src = str(ROOT / 'build' / 'src') + '/'
    current, names = None, {}
    for line in lcov.splitlines():
        if line.startswith('SF:'):
            path = line[3:]
            current = path[len(src):] if path.startswith(src) else None
        elif current is None:
            continue
        elif line.startswith('DA:'):
            number, count = line[3:].split(',')[:2]
            key = (current, int(number))
            lines_of[key] = lines_of.get(key, False) or int(count) > 0
        elif line.startswith('FN:'):
            number, name = line[3:].split(',', 1)
            first.setdefault(name, (current, int(number)))
            entered.setdefault(name, False)
        elif line.startswith('FNDA:'):
            count, name = line[5:].split(',', 1)
            entered[name] = entered.get(name, False) or int(count) > 0
    # the names as C++ has them (a function of internal linkage is "file:name")
    mangled = sorted(entered)
    plain = subprocess.run([str(MAC_LLVM / 'llvm-cxxfilt')], input='\n'.join(n.rsplit(':', 1)[-1] for n in mangled),
                           capture_output=True, text=True, errors='replace').stdout.splitlines()
    rename = dict(zip(mangled, plain)) if len(plain) == len(mangled) else {}
    entered = {rename.get(n, n): e for n, e in entered.items()}
    first = {rename.get(n, n): f for n, f in first.items()}
    return lines_of, entered, first


def measure(out):
    """What the runs reached: {(file, line): reached}, {function: entered}, {function: (file, its first line)}."""
    if MAC:
        return mac_reached(out)
    meta = json.loads((out / 'points.json').read_text())
    points = meta['points']
    hit = bytearray(len(points))
    for hits in out.glob('*/*/cover.hits'):
        data = hits.read_bytes()
        if len(data) != len(points):
            continue
        hit = bytearray(a | b for a, b in zip(hit, data)) if any(data) else hit
    files, functions = meta['files'], meta['functions']
    lines_of = {}   # (file, line) -> reached
    for (f, line, fn), h in zip(points, hit):
        key = (files[f], line)
        lines_of[key] = lines_of.get(key, False) or bool(h)
    entered, first = {}, {}
    for (f, line, fn), h in zip(points, hit):
        name = functions[fn]
        if name not in first:
            first[name] = (files[f], line)
        entered[name] = entered.get(name, False) or bool(h)
    return lines_of, entered, first


def report(out, quiet=False):
    lines_of, entered, first = measure(out)
    runs = [json.loads(r.read_text()) for r in out.glob('*/*/result.json')]
    per_file = {}
    for (f, line), h in lines_of.items():
        t = per_file.setdefault(f, [0, 0])
        t[0] += h
        t[1] += 1
    total = sum(t[1] for t in per_file.values())
    reached = sum(t[0] for t in per_file.values())
    fn_total = len(entered)
    fn_reached = sum(entered.values())
    text = []
    text.append(f'{reached} of {total} lines of the game reached ({100 * reached / max(total, 1):.1f}%), '
                f'{fn_reached} of {fn_total} functions entered ({100 * fn_reached / max(fn_total, 1):.1f}%), by {len(runs)} runs')
    bad = [r for r in runs if r['failed']]
    text.append(f'{len(bad)} runs failed')
    for r in sorted(bad, key=lambda r: (r['group'], r['name'])):
        text.append(f'  {r["group"]}/{r["name"]} ({r["where"]}): exit {r["code"]}; {" | ".join(r["why"])}  {out / r["group"] / r["name"] / "out.txt"}')
    groups = {}
    for r in runs:
        g = groups.setdefault(r['group'], [0, 0, 0])
        g[0] += 1
        g[1] += r['failed']
        g[2] += r['took']
    for g, (n, f, took) in sorted(groups.items()):
        text.append(f'  set {g}: {n} runs, {f} failed, {took / 60:.0f} game-minutes of wall time')
    text.append('')
    text.append('By folder (lines reached / lines):')
    folders = {}
    for name, (h, t) in per_file.items():
        d = folders.setdefault(name.rsplit('/', 1)[0], [0, 0])
        d[0] += h
        d[1] += t
    for d, (h, t) in sorted(folders.items(), key=lambda x: -(x[1][1] - x[1][0])):
        text.append(f'  {100 * h / t:5.1f}%  {h:6} / {t:6}  {d}')
    text.append('')
    text.append('By file, the most lines never reached first:')
    for name, (h, t) in sorted(per_file.items(), key=lambda x: -(x[1][1] - x[1][0])):
        text.append(f'  {100 * h / t:5.1f}%  {h:5} / {t:5}  {name}')
    text.append('')
    text.append('Functions never entered, by file:')
    by_file = {}
    for fn, e in entered.items():
        if not e:
            f, line = first[fn]
            by_file.setdefault(f, []).append((line, fn))
    for f in sorted(by_file):
        text.append(f'  {f}')
        for line, name in sorted(by_file[f]):
            text.append(f'    {line:6}  {name}')
    (out / 'report.txt').write_text('\n'.join(text) + '\n')
    by_name = {}
    for (f, line), h in lines_of.items():
        if h:
            by_name.setdefault(f, []).append(line)
    (out / 'reached.json').write_text(json.dumps({f: sorted(l) for f, l in sorted(by_name.items())}))
    if not quiet:
        print('\n'.join(text[:3 + len(bad) + len(groups)]))
        print(f'report: {out / "report.txt"}')
    return reached, total


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('sets', nargs='*', help='flow, stages, scenes, menus, people, vs, monkey; report (no runs); none: all')
    ap.add_argument('--exe', type=Path, default=ROOT / ('jsrf_cover' if MAC else 'jsrf_wide.exe'))
    ap.add_argument('--out', type=Path, default=OUT)
    ap.add_argument('--jobs', type=int, default=4, help='games at a time (default 4: four at four times the speed hold it; eight do not)')
    ap.add_argument('--speed', type=int, default=4, help='times the real speed each game runs at (JSRF_FAST=N; default 4: '
                    'eight games as fast as each can go fight over the graphics card and get nowhere)')
    ap.add_argument('--only', help='only the runs whose names contain this; @FILE: only the runs named in FILE, a name a line '
                    '(such as the failed runs of an earlier tour: --failed writes them)')
    ap.add_argument('--failed', action='store_true', help='write the names of the failed runs to OUT/failed.txt, nothing run')
    ap.add_argument('--fresh', action='store_true', help='forget earlier runs')
    ap.add_argument('--list', action='store_true', help='the sets and their runs, nothing run')
    a = ap.parse_args()
    exe, out = a.exe.resolve(), a.out.resolve()
    order = ['flow', 'stages', 'scenes', 'menus', 'people', 'vs', 'monkey']
    wanted = a.sets or order
    if a.fresh and out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True, exist_ok=True)
    if a.failed:
        names = sorted(json.loads(p.read_text())['name'] for p in out.glob('*/*/result.json') if json.loads(p.read_text())['failed'])
        (out / 'failed.txt').write_text(''.join(n + '\n' for n in names))
        print(f'{len(names)} failed runs: {out / "failed.txt"}')
        return
    # which build the points are of: the PE header's link time; on a Mac, when the executable was written
    stamp = int(exe.stat().st_mtime) if MAC else pe_info(exe)[0]
    if wanted != ['report'] and not a.list and (not (out / 'points.json').exists() or json.loads((out / 'points.json').read_text())['stamp'] != stamp):
        print('points: reading the line records of', exe.name if MAC else exe.with_suffix('.pdb').name)
        if (out / 'points.json').exists():   # another build: the earlier runs' hits are of other points; kept aside
            old = out / f'before-{json.loads((out / "points.json").read_text())["stamp"]:08x}'
            for g in order + ['points.json', 'points.bin', 'report.txt', 'reached.json', 'merged.profdata', 'profraws.txt']:
                if (out / g).exists():
                    old.mkdir(exist_ok=True)
                    shutil.move(str(out / g), str(old / g))
            print('points: the earlier runs are in', old)
        if MAC:   # (the executable has its own: llvm-cov reads them in the report)
            (out / 'points.json').write_text(json.dumps({'stamp': stamp, 'exe': str(exe)}))
        else:
            make_points(exe, out)
            print(f'points: {len(json.loads((out / "points.json").read_text())["points"])}')
    only = set(Path(a.only[1:]).read_text().split()) if a.only and a.only.startswith('@') else None
    if wanted == ['report']:
        report(out)
        return
    for group in [g for g in order if g in wanted]:
        runs = run_sets(out, only)[group]
        if only is not None:
            runs = [r for r in runs if r[0] in only]
        elif a.only:
            runs = [r for r in runs if a.only in r[0]]
        if a.list:
            print(f'{group}: {len(runs)} runs')
            continue
        print(f'{group}: {len(runs)} runs, {a.jobs} at a time', flush=True)
        t0 = time.time()

        def one(r):
            name, where, settings = r
            result = run_one(exe, out, group, name, where, settings, keep=True, speed=a.speed)
            if result['failed']:
                print(f'  {name}: FAILED {" | ".join(result["why"])}', flush=True)
            return result

        with ThreadPoolExecutor(a.jobs) as pool:
            results = list(pool.map(one, runs))
        failed = sum(r['failed'] for r in results)
        reached, total = report(out, quiet=True)
        print(f'{group}: done in {(time.time() - t0) / 60:.1f} min, {failed} failed; the game\'s lines reached so far {reached}/{total} '
              f'({100 * reached / max(total, 1):.1f}%)', flush=True)
    if not a.list:
        report(out)


if __name__ == '__main__':
    main()
