"""test.py: runs the game for a short test, straight into play, and reports what happened.

    python tools/test.py                       'grind': the recorded run through Shibuya Terminal (tools/grind.pad)
    python tools/test.py 1,20,0                Shibuya Terminal as Beat, 5 s of play, no presses
    python tools/test.py 1,0,6 --for 5         the Garage as Yoyo (JSRF_START: chapter,mission,character)
    python tools/test.py title --for 20 --input "a@3,down@5"
    python tools/test.py 1,10,0 --input "up@p0+4,a@p2" --shots 1
    python tools/test.py sweep                 every stage of the story, 5 s of play each, 12 at a time
    python tools/test.py menu --hand           the title's menu (New Game, Load Game...) a few seconds after boot, to play
                                               by hand (--hand: no presses, no exit, close the window to end)
    python tools/test.py load                  Load Game on (a copy of) a save folder: the first save, Yes, character
                                               select, 5 s of play; --slot 2 loads the second, --hand stops at the menu

The game runs with its own settings (640x480 in a window, 60 Hz) and an empty save folder, in build/test, so neither
jsrf.ini nor the saves beside jsrf.exe are touched. By default it:

- runs at the real speed (--fast runs as fast as the machine does, JSRF_FAST: quicker, but the sound and the
  streams then fall behind the game, and ADX's errors are ignored);
- skips the logos, the event scenes and the text boxes that wait for a press (JSRF_START, JSRF_AUTO);
- exits by itself --for seconds after play begins (JSRF_EXIT=pN; for 'title' and 'boot', after N seconds), or at
  --limit seconds of the game's clock if play never begins.

Input times are of the game's clock too: "a@12" at 12 s, "a@p2" two seconds after play begins, "up@p0+4" held 4 s.
Buttons: a b x y black white lt rt start back, up down left right (left stick), dup ddown dleft dright,
lookleft lookright lookup lookdown. --shots N saves a screenshot every N seconds and one at the end, as PNGs.
The exit status is 1 when the game crashed, stopped presenting or did not exit by itself.
"""
import argparse, os, re, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'build' / 'test'
# what a sweep does in each mission: skates forward, jumps, tricks, turns the camera, grinds and sprays
SWEEP_INPUT = 'up@p0+8,a@p1,a@p2.5,lookleft@p3+1,x@p4,rt@p4.5+1,a@p5,right@p6+1,lt@p7+0.5'
# load: the presses of a real load from the Load Game menu ("m" times: after it came up; JSRF_START=load gets there
# from boot): the save (--slot moves down to it first), Yes (No is the default), the "Done loading." box, then on
# through character select into the stage. Loading sets every character to -1, which character select read 4 GB past
# its table on x64 (it crashed there).
# grind: a recording of the pad (JSRF_PADREC) through Shibuya Terminal as Gum, 9.3 s: skating, a boost, jumps, a grind.
# The test to run when no other is asked for.
GRIND_PAD = ROOT / 'tools' / 'grind.pad'
def load_input(slot):
    downs = ''.join(f'ddown@m{0.5 + 0.3 * i:g}+0.1,' for i in range(slot - 1))
    t = 0.3 * (slot - 1)
    return downs + ','.join(f'{b}@m{at + t:g}+0.12' for b, at in
                            (('a', 1), ('dleft', 1.5), ('a', 1.8), ('a', 3), ('a', 5.5), ('a', 6.7)))


def find_save():
    """A save folder with a game saved in it: this checkout's save/, else the main checkout's (from a worktree)."""
    roots = [ROOT]
    git = subprocess.run(['git', 'rev-parse', '--git-common-dir'], cwd=ROOT, capture_output=True, text=True)
    if git.returncode == 0:
        roots.append((ROOT / git.stdout.strip()).resolve().parent)
    for root in roots:
        if any((root / 'save').glob('U/*/JSRFDATA.SAV')):
            return str(root / 'save')
    sys.exit('load: no save/U/*/JSRFDATA.SAV here or in the main checkout; give a save folder with --save')


def run(where, out, a):
    """Runs the game once in the folder out: (exit code, wall seconds, lines of its output)."""
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    w, h = a.size.split('x')
    (out / 'test.ini').write_text(f'width={w}\nheight={h}\nfullscreen=0\nmouselook=0\nlogic={a.logic}\nfreelook={int(not a.nofreelook)}\nfarplane={a.draw}\nobjectdistance={a.objects}\nvisibilitylist={int(not a.novis)}\nnofog={int(a.nofog)}\nmsaa=1\nrenderer=d3d11\n'
                                  + ('authentic=1\n' if a.authentic else '') + ('renderer=vulkan\n' if a.vulkan else '') + ('renderer=d3d12\n' if a.d3d12 else '') + ('dlaa=1\n' if a.dlaa else '')
                                  + ''.join(line + '\n' for line in a.set))
    if a.save:
        shutil.copytree(a.save, out / 'save')
    else:
        (out / 'save').mkdir()

    # no input log: the game writes one beside the exe for every run, which tests would fill
    env = dict(os.environ, JSRF_INI=str(out / 'test.ini'), JSRF_SAVE=str(out / 'save'), JSRF_INPUTLOG='0')
    env.setdefault('JSRF_DATA', str(ROOT / 'game'))
    for name in ('JSRF_START', 'JSRF_INPUT', 'JSRF_SHOT', 'JSRF_EXIT', 'JSRF_FAST', 'JSRF_AUTO', 'JSRF_MUTE'):
        env.pop(name, None)
    if where in ('title', 'menu'):
        env['JSRF_START'] = where
        env['JSRF_EXIT'] = f'{a.duration:g}'
    elif where == 'load':
        env['JSRF_START'] = 'load'
        env['JSRF_EXIT'] = f'p{a.duration:g},{a.limit:g}'
    elif where == 'boot':
        env['JSRF_EXIT'] = f'{a.duration:g}'
    else:
        env['JSRF_START'] = where
        env['JSRF_EXIT'] = f'p{a.duration:g},{a.limit:g}'
    if a.fast:
        env['JSRF_FAST'] = '1'
    if not a.no_auto:
        env['JSRF_AUTO'] = '1'
    if not a.sound:
        env['JSRF_MUTE'] = '1'
    if a.input:
        env['JSRF_INPUT'] = a.input
    if a.shots:
        env['JSRF_SHOT'] = f'{a.shots:g}'
    if a.at:
        env['JSRF_AT'] = a.at
    if a.hand:   # played by hand: until the window is closed
        env.pop('JSRF_EXIT', None)
        env.pop('JSRF_INPUT', None)
        env.pop('JSRF_AUTO', None)
    for pair in a.env:
        name, _, value = pair.partition('=')
        env[name] = value

    start = time.time()
    with open(out / 'out.txt', 'w') as log:
        p = subprocess.Popen([str(a.exe)], cwd=out, env=env, stdout=log, stderr=subprocess.STDOUT)
        try:
            code = p.wait(None if a.hand else a.timeout)
        except subprocess.TimeoutExpired:
            p.kill()   # TerminateProcess: no thread is started in it, as a console's Ctrl+C would
            p.wait()
            code = 'timeout'
    took = time.time() - start
    shots = sorted(out.glob('shot*.bmp'))
    if shots:
        subprocess.run([sys.executable, str(ROOT / 'tools' / 'shots.py'), str(out)] + (['--full'] if a.full_shots else []), capture_output=True)
        for s in shots:
            s.unlink()
    return code, took, (out / 'out.txt').read_text(errors='replace').splitlines()


def failed(code, lines):
    return code != 0 or any(l.startswith(('CRASH', 'no frame')) for l in lines)


def missions(menus=False):
    """The story's missions, chapter,mission of each Media/Mission/mssnCCMM.bin of chapters 0 to 9. Missions 94 to 99
    of a chapter are its screens between stages (character select and the like), where play never begins: left out
    unless menus."""
    names = sorted(p.stem[4:] for p in (ROOT / 'game/Media/Mission').glob('mssn*.bin'))
    return [f'{int(n[:2])},{int(n[2:])}' for n in names if int(n[:2]) < 10 and (menus or int(n[2:]) < 94)]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('where', nargs='?', default='grind',
                    help="chapter,mission,character to start in, 'title' (past the logos), 'boot' (from the start), "
                         "'sweep' (every mission of the story), 'menu' (the title's menu), 'load' (Load Game on a save folder) or 'grind' (the default: "
                         "the recorded run of tools/grind.pad through Shibuya Terminal, 10 s)")
    ap.add_argument('--for', dest='duration', type=float, help='seconds of play (default 5)')
    ap.add_argument('--limit', type=float, help="seconds of the game's clock at most (default 120, 30 in a sweep)")
    ap.add_argument('--menus', action='store_true', help='a sweep plays the screens between stages too (missions 94-99)')
    ap.add_argument('--input', help='scripted presses (JSRF_INPUT)')
    ap.add_argument('--shots', type=float, default=0, help='a screenshot every N seconds, and one at the end')
    ap.add_argument('--full-shots', action='store_true', help='screenshots at the full size of the window, not half')
    ap.add_argument('--fast', action='store_true', help='as fast as the machine goes (the game clock decides the times)')
    ap.add_argument('--classic', '--authentic', dest='authentic', action='store_true',
                    help="the launcher's Classic mode: jsrf_x86.exe (unless --exe), 640x480, 4:3, 60 Hz")
    ap.add_argument('--sound', action='store_true', help='with sound (muted by default)')
    ap.add_argument('--no-auto', action='store_true', help='do not skip event scenes and text boxes')
    ap.add_argument('--logic', type=int, default=60, help='the tick rate: 60, 120, 240 or 480')
    ap.add_argument('--draw', type=int, default=5000, help='the draw distance (the far plane) in units: 5000 (the original) to 22000')
    ap.add_argument('--objects', type=int, default=500, help='the object draw distance in units: 500 (the original) to 22000')
    ap.add_argument('--nofreelook', action='store_true', help="the launcher's Freelook off (the right stick does not turn the camera)")
    ap.add_argument('--novis', action='store_true', help="the launcher's Use visibility list off")
    ap.add_argument('--nofog', action='store_true', help="the launcher's No fog")
    ap.add_argument('--vulkan', action='store_true', help="the launcher's Renderer: Vulkan")
    ap.add_argument('--d3d12', action='store_true', help="the launcher's Renderer: D3D12")
    ap.add_argument('--dlaa', action='store_true', help="anti-aliasing by DLAA (with --d3d12)")
    ap.add_argument('--set', action='append', default=[], help='another name=value line of jsrf.ini (msaa=4, renderscale=200, vsync=1, language=2)')
    ap.add_argument('--size', default='640x480', help='the window, WIDTHxHEIGHT')
    ap.add_argument('--save', help='a save folder to start with (copied), instead of none')
    ap.add_argument('--timeout', type=float, default=60, help='wall seconds before a run is stopped (default 60)')
    ap.add_argument('--jobs', type=int, help='runs at a time in a sweep (default 12 at 60 Hz, 2 above: what this machine keeps at a locked rate, 14 at 640x480 60 Hz and 2 at 1920x1080 240 Hz, tools/calibrate.py)')
    ap.add_argument('--character', type=int, default=0, help='the character of a sweep (0 Beat .. 6 Yoyo)')
    ap.add_argument('--exe', type=Path, default=ROOT / 'jsrf.exe', help='another build of the game to run (the game files stay these)')
    ap.add_argument('--out', type=Path, default=OUT, help='the folder of the runs (default build/test)')
    ap.add_argument('--at', help='x,y,z,angle: the first player put there when play begins (the "player" line of a report)')
    ap.add_argument('--slot', type=int, default=1, help='load: the save to load, 1 the first in the menu')
    ap.add_argument('--hand', action='store_true', help='no scripted presses and no exit: play it by hand, close the window to end')
    ap.add_argument('--env', action='append', default=[], help='another NAME=VALUE for the game (JSRF_DUMP=...)')
    a = ap.parse_args()
    if a.authentic and a.exe == ROOT / 'jsrf.exe':
        a.exe = ROOT / 'jsrf_x86.exe'
    a.exe = a.exe.resolve()
    a.out = a.out.resolve()   # the game runs in it: its settings and saves are named from there

    if a.where == 'sweep':
        a.duration = a.duration or 5
        a.limit = a.limit or 30
        a.jobs = a.jobs or (12 if a.logic <= 60 else 2)
        a.input = SWEEP_INPUT if a.input is None else a.input
        sweep(a)
        return
    if a.where in ('load', 'loadsave'):
        a.where = 'load'
        a.save = a.save or find_save()
        a.input = load_input(a.slot) if a.input is None else a.input
        a.limit = a.limit or 40
    if a.where == 'menu':
        a.duration = a.duration or 10
    if a.where == 'grind':
        a.where = '1,20,2'
        a.duration = a.duration or 10
        if not a.input:
            a.env = [f'JSRF_PADPLAY={GRIND_PAD}', 'JSRF_CANS=20'] + a.env
    a.duration = a.duration or 5
    a.limit = a.limit or 120
    a.input = a.input or ''
    if a.where not in ('title', 'boot', 'menu', 'load') and not re.fullmatch(r'\d+,\d+,\d+', a.where):
        sys.exit(f"where: chapter,mission,character, 'title', 'boot', 'menu', 'load' or 'sweep', not {a.where!r}")
    code, took, lines = run(a.where, a.out, a)
    fps = [l for l in lines if ' fps, work ' in l]
    shown = [l for l in lines if l not in fps and 'missing file' not in l and not l.startswith('wide: lowest address')]
    print(f'exit {code} after {took:.1f} s (wall)')
    for l in shown[:60]:
        print(l)
    if len(shown) > 60:
        print(f'... {len(shown) - 60} more lines: {a.out / "out.txt"}')
    if fps:
        print(fps[-1])
    shots = sorted(a.out.glob('shot*.png'))
    if shots:
        print(f'{len(shots)} shots: {shots[0]} .. {shots[-1].name}')
    bad = failed(code, lines)
    if a.where == 'load' and not a.hand:
        # how far the load got: the menu, the save read (character select is mission 97), play
        steps = (('Load Game menu', 'the Load Game menu is up'), ('character select', ' mission 97 '), ('play', 'play at'))
        reached = [name for name, mark in steps if any(mark in l for l in lines)]
        print('load reached: ' + (', '.join(reached) or 'nothing') + ('' if len(reached) == len(steps) else ' (not play)'))
        bad = bad or len(reached) < len(steps)
    sys.exit(1 if bad else 0)


def sweep(a):
    wanted = missions(a.menus)
    print(f'{len(wanted)} missions, {a.duration:g} s of play each, {a.jobs} at a time')

    def one(m):
        out = a.out / m.replace(',', '_')
        code, took, lines = run(f'{m},{a.character}', out, a)
        played = next((l for l in lines if l.startswith('play at')), None)
        bad = failed(code, lines)
        note = 'FAILED' if bad else ('ok' if played else 'no play')
        crash = next((l for l in lines if l.startswith(('CRASH', 'no frame'))), '')
        print(f'{m:>6}  {note:8} {took:5.1f} s  {crash}', flush=True)
        return m, bad, played, out

    with ThreadPoolExecutor(a.jobs) as pool:
        results = list(pool.map(one, wanted))
    bad = [r for r in results if r[1]]
    unplayed = [r for r in results if not r[1] and not r[2]]
    print(f'\n{len(results) - len(bad)} of {len(results)} without a failure; {len(unplayed)} never reached play')
    for m, _, _, out in bad:
        print(f'  {m}: {out / "out.txt"}')
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
