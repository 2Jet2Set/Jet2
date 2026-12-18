"""nettest.py: multiplayer on this machine. Two to four copies of the game, each with its own scripted presses.

A versus session (host/net.cpp): the copies are the players of one session over the loopback address, and the state
every one of them had at each 60 Hz frame (JSRF_HASHLOG) is compared.

    python tools/nettest.py --for 30 --input0 "a@8,a@9,a@10,a@13" --input1 "a@11.5"
    python tools/nettest.py --players 3 --logic 240 --size1 1280x720

The online world (host/online.cpp, --roam): a server of its own for the run (jet2-server.exe, built by build.py, with
a new world in build/nettest/world), and the copies connect to it from the title's Online as a player does.

    python tools/nettest.py --roam 20 --late 20 --for 10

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
EXE = '.exe' if sys.platform == 'win32' else ''


def roam_presses(spray=False):
    """The presses of a copy of the online world (JSRF_INPUT): past the title's "press start", up from New Game to
    Online (the name is in its jsrf.ini, so Online connects at once), then A three times as the server answers: the
    gang of a new character, which goes straight into the world. Nothing is pressed after that."""
    press = ['start@10.5', 'start@11.6', 'dup@12.4', 'a@13', 'a@15', 'a@17', 'a@19']
    spam = 20
    if spray:   # the spray button, between the presses of A
        press += [f'rt@{spam + n / 2 + 0.25:g}' for n in range(200)]
    return ','.join(press)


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
        ap.add_argument(f'--env{i}', action='append', default=[], help=f"another NAME=VALUE for player {i + 1}'s copy")
    ap.add_argument('--roam', default='', help="the online world, begun as players begin it: each copy chooses Online on the "
                    "title and a character, and nothing else. The value is the mission of chapter 9 the first copy's "
                    "game begins in (20 Shibuya Terminal; 0 the Garage); the others begin where the server says, the "
                    "stage with the most players. --for is then seconds of the others' play")
    ap.add_argument('--late', type=float, default=0, help="with --roam: the copies after the first are started this many "
                    "seconds after it, so that it is in play when they choose Online (13 seconds into theirs)")
    ap.add_argument('--spray', default='', help="with --roam: the graffiti. A number for each copy, with commas: the seconds "
                    "between the marks its player is put at and sprays (JSRF_NET_SPRAY; 0: the player watches, put at "
                    "the mark another sprayed last; empty: neither). --envN JSRF_NET_TAGS=n,n,n,n,n gives a copy's "
                    "player other graffiti than a new game's, and so a gang (24,52,77,90,124 Poison Jam, 13,32,65,88,117 "
                    "the Immortals, 19,47,74,89,119 the Noise Tanks), and JSRF_NET_CUSTOM=1 sends it as a drawing is sent")
    ap.add_argument('--shots', type=float, default=0, help='a screenshot every N seconds on every copy')
    ap.add_argument('--lag', type=float, default=0, help='milliseconds every packet is late by')
    ap.add_argument('--jitter', type=float, default=0, help='milliseconds more, at random')
    ap.add_argument('--loss', type=float, default=0, help='percent of the packets lost')
    ap.add_argument('--timeout', type=float, default=120)
    ap.add_argument('--sound', action='store_true')
    ap.add_argument('--env', action='append', default=[], help='another NAME=VALUE for every copy')
    ap.add_argument('--exe', type=Path, default=ROOT / f'Jet2{EXE}')
    a = ap.parse_args()

    for i in range(4):   # the copies' folders of the last run (not OUT itself: a shell may stand in it)
        shutil.rmtree(OUT / f'p{i}', ignore_errors=True)
    ports = [52301 + i for i in range(a.players)]
    server = None
    if a.roam:
        shutil.rmtree(OUT / 'world', ignore_errors=True)
        OUT.mkdir(parents=True, exist_ok=True)
        server_exe = ROOT / 'jet2-server.exe'
        if not EXE:   # (build.py makes the server on Windows alone)
            server_exe = OUT / 'jet2-server'
            subprocess.run(['c++', '-O2', '-std=c++17', '-o', str(server_exe), str(ROOT / 'server' / 'server.cpp'),
                            str(ROOT / 'host' / 'monocypher.cpp'), '-lpthread'], check=True)
        server_log = open(OUT / 'server.txt', 'w')
        server = subprocess.Popen([str(server_exe), '--port', '52290', '--name', 'Test world', '--data', str(OUT / 'world')],
                                  stdin=subprocess.PIPE, stdout=server_log, stderr=subprocess.STDOUT)
    delay = a.delay or 2 * a.logic // 60
    procs = []
    for i in range(a.players):
        out = OUT / f'p{i}'
        (out / 'save').mkdir(parents=True)
        w, h = getattr(a, f'size{i}').split('x')
        (out / 'test.ini').write_text(f'width={w}\nheight={h}\nfullscreen=0\nmouselook=0\nlogic={a.logic}\nmsaa=1\n'
                                      + (f'server=127.0.0.1:52290\nname=Player {i + 1}\n' if a.roam else '')
                                      + ''.join(l + '\n' for l in getattr(a, f'set{i}')))
        env = dict(os.environ, JSRF_INI=str(out / 'test.ini'), JSRF_SAVE=str(out / 'save'),
                   JSRF_DATA=getattr(a, f'data{i}') or str(ROOT / 'game'),
                   JSRF_NET=f'{i},{a.players},{a.logic},{delay},{ports[i]},1,5000,500,1,{SECRET}',
                   JSRF_NET_PEERS=','.join(f'127.0.0.1:{p}' for p in ports[1:]) if i == 0 else f'127.0.0.1:{ports[0]}',
                   JSRF_NET_NORELAUNCH='1', JSRF_HASHLOG=str(out / 'hash.txt'), JSRF_EXIT=f'{a.duration:g}',
                   JSRF_BACKGROUND='1')   # behind the other windows, taking no focus and no input
        for name in ('JSRF_START', 'JSRF_INPUT', 'JSRF_SHOT', 'JSRF_FAST', 'JSRF_AUTO', 'JSRF_MUTE'):
            env.pop(name, None)
        spray = (a.spray.split(',') + [''] * 4)[i]
        if a.roam:
            for name in ('JSRF_NET', 'JSRF_NET_PEERS', 'JSRF_HASHLOG'):
                del env[name]
            env.update(JSRF_START='title', JSRF_EXIT=f'p{a.duration:g}' if i else str(a.late + 60 + a.duration),
                       JSRF_INPUT=roam_presses(spray not in ('', '0')))
            if spray:
                env['JSRF_NET_SPRAY'] = spray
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
        for pair in a.env + getattr(a, f'env{i}'):
            name, _, value = pair.partition('=')
            env[name] = value
        log = open(out / 'out.txt', 'w')
        if a.roam and i == 1:
            time.sleep(a.late)
        procs.append((subprocess.Popen([str(a.exe)], cwd=out, env=env, stdout=log, stderr=subprocess.STDOUT), log, out))

    start = time.time()
    bad = False
    # (an online game's host has nothing left to do once the joiners have gone: it is ended then, not waited for)
    for n, (p, log, out) in sorted(enumerate(procs), key=lambda e: e[0] == 0 if a.roam else e[0]):
        try:
            code = p.wait(2 if a.roam and n == 0 else max(1, a.timeout - (time.time() - start)))
        except subprocess.TimeoutExpired:
            p.kill()
            p.wait()
            code = 0 if a.roam and n == 0 else 'timeout'
        log.close()
        lines = (out / 'out.txt').read_text(errors='replace').splitlines()
        crashed = [l for l in lines if l.startswith(('CRASH', 'no frame'))]
        bad |= code != 0 or bool(crashed)
        print(f'{out.name}: exit {code}')
        for l in lines:
            if l.startswith(('net:', 'online:', 'CRASH', 'no frame', 'exit at', 'test:', 'player ', 'painter ')):
                print('   ', l)
        shots = sorted(out.glob('shot*.bmp'))
        if shots:
            subprocess.run([sys.executable, str(ROOT / 'tools' / 'shots.py'), str(out)], capture_output=True)
            for s in shots:
                s.unlink()
    print(f'{time.time() - start:.1f} s (wall)')
    if server:
        server.stdin.write(b'stop\n')
        server.stdin.flush()
        try:
            server.wait(5)
        except subprocess.TimeoutExpired:
            server.kill()
        server_log.close()
        print('server:')
        for l in (OUT / 'server.txt').read_text(errors='replace').splitlines():
            print('   ', l)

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
