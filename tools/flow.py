"""flow.py: plays the game through a script that steps on what the game shows, and says how far it got.

    python tools/flow.py newgame-save load     a new game saved in the Garage, then the game started again and that
                                               save loaded: the flows in order, each a run of the game, sharing one
                                               save folder
    python tools/flow.py load --save save      on a copy of a save folder
    python tools/flow.py --list                the flows there are

A flow is tools/flows/NAME.flow, the steps of host/script.cpp (JSRF_SCRIPT), which says what they are: wait for a
screen by its name and what it has under its cursor, press a button once, hold one until a screen, place the player.
No step waits a time: each is taken on the tick the game is ready for it, so a flow is as fast as the game is, and one
that stops says which screen it waited for and what was there instead. A line "env NAME=VALUE" in a flow is the run's
environment (JSRF_START=title to leave the logos out).

A line "server" in a flow gives the run an online world of its own: a server on this machine with a new world
(build/flow/NAME/world), which the game's Online connects to as the player Flow, who is an admin of it. "server kept"
is the world of the flows before it (build/flow/world), which the server has again as they left it. A line
"server joined" is the server of another flow run beside this one (the same --port, another --out). A line
"device NAME" gives the run another device's save folder (build/flow/save-NAME) in place of the one the flows share:
the same player, as a device linked to another is (host/sync.cpp); "player NAME" is that with a key of its own:
another player, called NAME (--player: another name, so that one flow is played by several players beside each other).
"file PATH NAME" puts tools/flows/NAME in the save folder as PATH.

Each run is in build/flow/NAME (its log is out.txt, its shots shotNNN.png), with its own settings and the save folder
build/flow/save, emptied before the first flow unless --keep. The exit status is 1 when a flow did not reach its end.
"""
import argparse, hashlib, os, shutil, subprocess, sys, time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FLOWS = ROOT / 'tools' / 'flows'
OUT = ROOT / 'build' / 'flow'
SERVER_PORT = 52291


def start_server(out, save, world=None, port=SERVER_PORT, who='flow'):
    """The online world of a run: jet2-server on this machine, with a new world whose one admin is the player of the
    save folder (their key is a hash of save/online.key, as host/netwire.h's PainterKey makes it). The process and
    its log."""
    exe = ROOT / 'jet2-server.exe'
    if os.name != 'nt':   # (build.py makes the server on Windows alone)
        exe = OUT / 'jet2-server'
        sources = [ROOT / 'server' / 'server.cpp', ROOT / 'host' / 'monocypher.cpp', ROOT / 'host' / 'netwire.h']
        if not exe.exists() or exe.stat().st_mtime < max(p.stat().st_mtime for p in sources):
            OUT.mkdir(parents=True, exist_ok=True)
            subprocess.run(['c++', '-O2', '-std=c++17', '-o', str(exe), str(sources[0]), str(sources[1]), '-lpthread'], check=True)
    secret = hashlib.sha256(who.encode()).digest()
    (save / 'online.key').write_bytes(secret)
    world = world or out / 'world'
    world.mkdir(exist_ok=True)
    (world / 'admins.txt').write_text(hashlib.blake2b(secret, digest_size=16, key=b'jet2 painter').hexdigest() + ' Flow\n')
    log = open(out / 'server.txt', 'w')
    return subprocess.Popen([str(exe), '--port', str(port), '--name', 'Flow world', '--data', str(world)],
                            stdin=subprocess.PIPE, stdout=log, stderr=subprocess.STDOUT), log


def run(name, a, save):
    source = FLOWS / f'{name}.flow'
    if not source.exists():
        sys.exit(f'no flow {name}: {", ".join(sorted(p.stem for p in FLOWS.glob("*.flow")))}')
    out = a.out / name
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    w, h = a.size.split('x')
    (out / 'flow.ini').write_text(f'width={w}\nheight={h}\nfullscreen=0\nmouselook=0\nlogic={a.logic}\nmsaa=1\nmusicvolume=5\neffectvolume=5\n'
                                  + ''.join(line + '\n' for line in a.set))
    # (the sound is on, as a player has it: its threads are the game's too, and a flow without them did not see what
    # they do to the rest, as the rollback's keeping a stack of theirs from writes did)
    env = dict(os.environ, JSRF_INI=str(out / 'flow.ini'), JSRF_SAVE=str(save), JSRF_INPUTLOG='0')
    env.setdefault('JSRF_DATA', str(ROOT / 'game'))
    if not a.show:
        env['JSRF_BACKGROUND'] = '1'
    if a.trace:
        env['JSRF_SCRIPT_TRACE'] = '1'
    for stale in ('JSRF_START', 'JSRF_INPUT', 'JSRF_EXIT', 'JSRF_AUTO', 'JSRF_SHOT', 'JSRF_FAST'):
        env.pop(stale, None)
    steps = []
    server = None
    who = 'flow'
    for line in source.read_text().splitlines():
        words = line.split('#')[0].split()
        if words[:1] in (['device'], ['player']) and len(words) == 2:   # (before its server line: the server's admin is the save folder's player)
            if words[0] == 'player' and a.player:
                words[1] = a.player
            save = a.out / f'save-{words[1]}'
            save.mkdir(parents=True, exist_ok=True)
            env['JSRF_SAVE'] = str(save)
            if words[0] == 'player':
                who = words[1]
            steps.append('')
        elif words[:1] == ['file'] and len(words) == 3:
            (save / words[1]).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(FLOWS / words[2], save / words[1])
            steps.append('')
        elif words[:1] == ['env'] and len(words) == 2 and '=' in words[1]:
            key, _, value = words[1].partition('=')
            env[key] = value
            steps.append('')   # (the lines keep their numbers)
        elif words == ['server', 'joined']:   # the server of another flow that runs beside this one, at --port
            (save / 'online.key').write_bytes(hashlib.sha256(who.encode()).digest())
            with open(out / 'flow.ini', 'a') as ini:
                ini.write(f'server={a.host}:{a.port}\nname={who.capitalize()}\n')
            steps.append('')
        elif words in (['server'], ['server', 'kept']):
            server = server or start_server(out, save, a.out / 'world' if words[1:] else None, a.port, who)
            with open(out / 'flow.ini', 'a') as ini:
                ini.write(f'server=127.0.0.1:{a.port}\nname={who.capitalize()}\n')
            steps.append('')
        else:
            steps.append(line)
    (out / 'script.flow').write_text('\n'.join(steps) + '\n')
    env['JSRF_SCRIPT'] = str(out / 'script.flow')
    for pair in a.env:
        key, _, value = pair.partition('=')
        env[key] = value
    start = time.time()
    with open(out / 'out.txt', 'w') as log:
        p = subprocess.Popen([str(a.exe)], cwd=out, env=env, stdout=log, stderr=subprocess.STDOUT)
        try:
            code = p.wait(a.timeout)
        except subprocess.TimeoutExpired:
            p.kill()
            p.wait()
            code = 'timeout'
    if server:
        try:
            server[0].communicate(b'stop\n', 5)
        except subprocess.TimeoutExpired:
            server[0].kill()
        server[1].close()
    took = time.time() - start
    if list(out.glob('shot*.bmp')):
        subprocess.run([sys.executable, str(ROOT / 'tools' / 'shots.py'), str(out), '--full'], capture_output=True)
        for s in out.glob('shot*.bmp'):
            s.unlink()
    lines = (out / 'out.txt').read_text(errors='replace').splitlines()
    for l in lines:
        if l.startswith(('script', 'screens at', 'CRASH', 'no frame')) or (a.verbose and l.startswith(('where:', 'mission '))):
            print('  ' + l)
    good = code == 0 and any(l.startswith('script') and ': exit at ' in l for l in lines)
    shots = sorted(out.glob('shot*.png'))
    print(f'{name}: {"ok" if good else "FAILED"} (exit {code}, {took:.1f} s){"; " + str(shots[-1]) if shots else ""}')
    if not good:
        print(f'  the log: {out / "out.txt"}')
    return good


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('flows', nargs='*', help='the flows to play, in order')
    ap.add_argument('--list', action='store_true', help='the flows there are, with the first line of each')
    ap.add_argument('--save', help='a save folder to start with (copied), instead of an empty one')
    ap.add_argument('--keep', action='store_true', help='keep the save folder of the last time')
    ap.add_argument('--logic', type=int, default=60, help='the tick rate: 60, 120, 240 or 480')
    ap.add_argument('--size', default='640x480', help='the window, WIDTHxHEIGHT')
    ap.add_argument('--set', action='append', default=[], help='another name=value line of jsrf.ini')
    ap.add_argument('--env', action='append', default=[], help='another NAME=VALUE for the game')
    ap.add_argument('--show', action='store_true', help='the window in front, not behind the others')
    ap.add_argument('--trace', action='store_true', help='a line each time other screens are up: what to write a flow from')
    ap.add_argument('--verbose', action='store_true', help="the log's lines of where the game was, too")
    ap.add_argument('--timeout', type=float, default=300, help='wall seconds before a run is stopped (default 300)')
    ap.add_argument('--exe', type=Path, default=ROOT / ('Jet2.exe' if os.name == 'nt' else 'Jet2'), help='another build of the game')
    ap.add_argument('--out', type=Path, default=OUT, help='the folder of the runs (default build/flow)')
    ap.add_argument('--host', default='127.0.0.1', help="where the server of a 'server joined' flow is, when it is another machine's")
    ap.add_argument('--port', type=int, default=SERVER_PORT, help="the port of a flow's server (another, with --out, for flows run beside others)")
    ap.add_argument('--player', help="another name for a flow's 'player' line: the same flow played by another player")
    a = ap.parse_args()
    if a.list or not a.flows:
        for p in sorted(FLOWS.glob('*.flow')):
            first = p.read_text().splitlines()[0].lstrip('# ') if p.read_text().strip() else ''
            print(f'{p.stem:16} {first}')
        return
    a.exe = a.exe.resolve()
    a.out = a.out.resolve()
    save = a.out / 'save'
    if not a.keep or a.save:
        for old in [save, a.out / 'world', *a.out.glob('save-*')]:
            if old.exists():
                shutil.rmtree(old)
    if a.save:
        shutil.copytree(a.save, save)
    save.mkdir(parents=True, exist_ok=True)
    for name in a.flows:
        if not run(name, a, save):
            sys.exit(1)


if __name__ == '__main__':
    main()
