"""nettest.py: a network session on this machine, to test multiplayer (host/net.cpp): two to four copies of the game,
each a player of one session over the loopback address, each with its own scripted presses, and a comparison of the
state every one of them had at each 60 Hz frame (JSRF_HASHLOG).

    python tools/nettest.py --for 30 --input0 "a@8,a@9,a@10,a@13" --input1 "a@11.5"
    python tools/nettest.py --players 3 --logic 240 --size1 1280x720

The session starts in the versus menu, as a real one does. Times are of the game's clock, which is the same on every
copy. --lag and --loss make the loopback a worse network (each copy delays and drops what it receives). The exit
status is 1 when a copy crashed or did not end, or when their states differ.
"""
import argparse, os, shutil, subprocess, sys, time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'build' / 'nettest'
SECRET = '0123456789abcdef'


def roam_presses(host, public, join_at):
    """The presses of a copy of an online game (JSRF_INPUT): past the title's "press start", up from New Game to Online,
    then the Online menu's rows, then A again and again (the choice of a character, then jumps)."""
    press = ['start@10.5', 'start@11.6', 'dup@12.4', 'a@13']          # Online is open
    if host:
        at = 14.0
        press += ['ddown@13.6', 'ddown@14'] * public + [f'a@{at + public:g}']   # Host, or Host a public game
        press += ['ddown@16.5', 'a@17', 'dup@17.6', 'a@18.2']         # Copy the code, then Start
        spam = 20
    else:
        t = join_at
        if public:   # Find a public game, then the first of the list
            press += [f'ddown@{t - 1.5:g}', f'ddown@{t - 1:g}', f'ddown@{t - 0.5:g}', f'a@{t:g}', f'a@{t + 3:g}']
            spam = t + 5
        else:        # Join: the code is there as copied, and A joins
            press += [f'ddown@{t - 0.5:g}', f'a@{t:g}', f'a@{t + 1:g}']
            spam = t + 3
    return ','.join(press + [f'a@{spam + n / 2:g}' for n in range(200)])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--players', type=int, default=2)
    ap.add_argument('--for', dest='duration', type=float, default=20, help="seconds of the game's clock")
    ap.add_argument('--logic', type=int, default=60)
    ap.add_argument('--delay', type=int, default=0, help='the input delay in ticks (default: two frames)')
    for i in range(4):
        ap.add_argument(f'--input{i}', default='', help=f"player {i + 1}'s presses (JSRF_INPUT)")
        ap.add_argument(f'--size{i}', default='640x480', help=f"player {i + 1}'s window")
        ap.add_argument(f'--set{i}', action='append', default=[], help=f"a line of player {i + 1}'s jsrf.ini")
        ap.add_argument(f'--data{i}', default='', help=f"player {i + 1}'s unpacked disc (another region's), instead of game/")
    ap.add_argument('--roam', default='', help="an online game, begun as players begin one, by presses in the title's Online "
                    "menu and nothing else: the first copy hosts (Online, Host, Copy the code, Start), the others join "
                    "(Online, Join, the code as copied, A), and each chooses a character. The value is the mission of "
                    "chapter 9 the host's game begins in (20 Shibuya Terminal; 0 the Garage, as a player's does); "
                    "--for is then seconds of the joiners' play")
    ap.add_argument('--late', type=float, default=0, help="with --roam: the joiners join at this second of the game's clock "
                    '(at least 20), when the host is in play')
    ap.add_argument('--public', action='store_true', help='with --roam: through a list of public games (tools/lobbylist.py), '
                    'started here for the run: the first hosts a public game, the others find it in the list')
    ap.add_argument('--shots', type=float, default=0, help='a screenshot every N seconds on every copy')
    ap.add_argument('--lag', type=float, default=0, help='milliseconds every packet is late by')
    ap.add_argument('--jitter', type=float, default=0, help='milliseconds more, at random')
    ap.add_argument('--loss', type=float, default=0, help='percent of the packets lost')
    ap.add_argument('--timeout', type=float, default=120)
    ap.add_argument('--sound', action='store_true')
    ap.add_argument('--env', action='append', default=[], help='another NAME=VALUE for every copy')
    ap.add_argument('--exe', type=Path, default=ROOT / 'jsrf.exe')
    a = ap.parse_args()

    for i in range(4):   # the copies' folders of the last run (not OUT itself: a shell may stand in it)
        shutil.rmtree(OUT / f'p{i}', ignore_errors=True)
    (OUT / 'code.txt').unlink(missing_ok=True)
    ports = [52301 + i for i in range(a.players)]
    listing = None
    if a.public:
        listing = subprocess.Popen([sys.executable, str(ROOT / 'tools' / 'lobbylist.py'), '--port', '52281', '--bind', '127.0.0.1',
                                    '--anyone', '--unhurried'], stdout=subprocess.DEVNULL)
    delay = a.delay or 2 * a.logic // 60
    procs = []
    for i in range(a.players):
        out = OUT / f'p{i}'
        (out / 'save').mkdir(parents=True)
        w, h = getattr(a, f'size{i}').split('x')
        (out / 'test.ini').write_text(f'width={w}\nheight={h}\nfullscreen=0\nmouselook=0\nlogic={a.logic}\nmsaa=1\nrenderer=d3d11\n'
                                      + ('lobby=http://127.0.0.1:52281\nlobbyname=Test game\n' if a.public else '')
                                      + ''.join(l + '\n' for l in getattr(a, f'set{i}')))
        env = dict(os.environ, JSRF_INI=str(out / 'test.ini'), JSRF_SAVE=str(out / 'save'),
                   JSRF_DATA=getattr(a, f'data{i}') or str(ROOT / 'game'),
                   JSRF_NET=f'{i},{a.players},{a.logic},{delay},{ports[i]},1,5000,500,1,1,{SECRET}',
                   JSRF_NET_PEERS=','.join(f'127.0.0.1:{p}' for p in ports[1:]) if i == 0 else f'127.0.0.1:{ports[0]}',
                   JSRF_NET_NORELAUNCH='1', JSRF_HASHLOG=str(out / 'hash.txt'), JSRF_EXIT=f'{a.duration:g}')
        for name in ('JSRF_START', 'JSRF_INPUT', 'JSRF_SHOT', 'JSRF_FAST', 'JSRF_AUTO', 'JSRF_MUTE'):
            env.pop(name, None)
        if a.roam:
            for name in ('JSRF_NET', 'JSRF_NET_PEERS', 'JSRF_HASHLOG'):
                del env[name]
            # (the code file is the copies' clipboard; no STUN: the code is of this machine's own address)
            env.update(JSRF_START='title', JSRF_NET_CODEFILE=str(OUT / 'code.txt'), JSRF_NET_NOSTUN='1',
                       JSRF_EXIT=f'p{a.duration:g}' if i else str(max(a.late, 20) + 40 + a.duration),
                       JSRF_INPUT=roam_presses(i == 0, a.public, max(a.late, 20)))
            mission = a.roam.split(',')[-1]
            if i == 0 and int(mission):
                env['JSRF_NET_MISSION'] = mission
        if not a.sound:
            env['JSRF_MUTE'] = '1'
        if getattr(a, f'input{i}'):
            env['JSRF_INPUT'] = getattr(a, f'input{i}')
        if a.shots:
            env['JSRF_SHOT'] = f'{a.shots:g}'
        if a.lag or a.jitter or a.loss:
            env['JSRF_NET_BAD'] = f'{a.lag:g},{a.jitter:g},{a.loss:g}'
        for pair in a.env:
            name, _, value = pair.partition('=')
            env[name] = value
        log = open(out / 'out.txt', 'w')
        procs.append((subprocess.Popen([str(a.exe)], cwd=out, env=env, stdout=log, stderr=subprocess.STDOUT), log, out))

    start = time.time()
    bad = False
    for p, log, out in procs:
        try:
            code = p.wait(max(1, a.timeout - (time.time() - start)))
        except subprocess.TimeoutExpired:
            p.kill()
            p.wait()
            code = 'timeout'
        log.close()
        lines = (out / 'out.txt').read_text(errors='replace').splitlines()
        crashed = [l for l in lines if l.startswith(('CRASH', 'no frame'))]
        bad |= code != 0 or bool(crashed)
        print(f'{out.name}: exit {code}')
        for l in lines:
            if l.startswith(('net:', 'CRASH', 'no frame', 'exit at')):
                print('   ', l)
        shots = sorted(out.glob('shot*.bmp'))
        if shots:
            subprocess.run([sys.executable, str(ROOT / 'tools' / 'shots.py'), str(out)], capture_output=True)
            for s in shots:
                s.unlink()
    print(f'{time.time() - start:.1f} s (wall)')
    if listing:
        listing.kill()

    if a.roam:
        sys.exit(1 if bad else 0)
    # the states: every copy's lines, compared with the first's
    logs = [(out / 'hash.txt').read_text().splitlines() if (out / 'hash.txt').exists() else [] for _, _, out in procs]
    for i in range(1, len(logs)):
        n = min(len(logs[0]), len(logs[i]))
        differ = next((j for j in range(n) if logs[0][j] != logs[i][j]), None)
        if differ is None:
            print(f'p0 and p{i}: the same state at all {n} frames compared')
            bad |= n == 0
        else:
            bad = True
            print(f'p0 and p{i}: DIFFERENT from frame {differ} of {n}:')
            for j in range(max(0, differ - 1), min(n, differ + 3)):
                print('    p0', logs[0][j])
                print(f'    p{i}', logs[i][j])
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
