"""races.py: makes the runs that the bots of the online world race (tools/netbots.cpp --races).

The game's own racer, the one a versus race puts beside too few players, skates each track of the online races alone from
each place on the line, in a world of its own on this machine, and what it does is kept (JSRF_TEST_RACER and JSRF_NET_RACE,
src/JSRF/Mission/NetRace.cpp and host/online.cpp).

    python3 tools/races.py [--out build/races] [--times 1] [--at-once 4]

The runs are joined in the file `races` there, which goes to the server beside the bots. A run takes about as long as
the race does.
"""
import argparse, os, shutil, struct, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from nettest import ROOT, EXE, roam_presses

# host/netwire.h's RACES, in its order: the word, the places on the line, and whether the game has a racer of its own
# there (a route in the track's file) for the bots' runs
TRACKS = ['expo', 'sewage', 'stadium', 'chuo', 'bottom', 'highway', 'dogenzaka', 'dogenzakadash', 'kibogaoka', 'dino', 'highwaydash']
GRID = [4, 4, 4, 4, 4, 4, 4, 2, 1, 1, 2]
RACER = [True, True, True, True, True, True, True, False, False, False, False]


def run(a, server, n, track, place):
    out = a.out / f'{TRACKS[track]}-{place}-{n}'
    shutil.rmtree(out, ignore_errors=True)
    (out / 'save').mkdir(parents=True)
    port = 52310 + n
    kept = out / 'run'
    (out / 'test.ini').write_text(f'width=640\nheight=480\nfullscreen=0\nmouselook=0\nlogic=60\nmsaa=1\n'
                                  f'server=127.0.0.1:{port}\nname=Racer\n')
    env = {k: v for k, v in os.environ.items() if not k.startswith('JSRF_')}
    env.update(JSRF_INI=str(out / 'test.ini'), JSRF_SAVE=str(out / 'save'), JSRF_DATA=str(ROOT / 'game'), JSRF_START='title',
               JSRF_BACKGROUND='1', JSRF_MUTE='1', JSRF_INPUT=roam_presses(), JSRF_EXIT='600', JSRF_NET_RACE=str(kept),
               JSRF_NET_SAY=f'45:/race {TRACKS[track]}{a.racers}', JSRF_TEST_GRID=str(place))
    # --check: no racer, the player is put past a section of the track every few ticks, to see that the race is run at all
    env.update({'JSRF_TEST_RACE': str(a.check)} if a.check else {'JSRF_TEST_RACER': '1'})
    env.update(e.split('=', 1) for e in a.env)
    with open(out / 'server.txt', 'w') as server_log, open(out / 'out.txt', 'w') as log:
        host = subprocess.Popen([str(server), '--port', str(port), '--name', 'Races', '--data', str(out / 'world')],
                                stdin=subprocess.PIPE, stdout=server_log, stderr=subprocess.STDOUT, env=dict(os.environ, JET2_GATHER='2'))
        game = subprocess.Popen([str(ROOT / f'Jet2{EXE}')], cwd=out, env=env, stdout=log, stderr=subprocess.STDOUT)
        until = time.time() + 600
        while game.poll() is None and time.time() < until and not kept.exists():
            time.sleep(1)
        time.sleep(1)
        for process in (game, host):
            process.kill()
            process.wait()
    if not kept.exists():
        print(f'{out.name}: no run (see {out}/out.txt)', flush=True)
        return b''
    data = kept.read_bytes()
    print(f'{out.name}: {struct.unpack_from("<I", data, 16)[0] / 1000:.2f} s, {len(data) >> 10} KB', flush=True)
    return data


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out', type=Path, default=ROOT / 'build' / 'races')
    ap.add_argument('--times', type=int, default=1, help='the runs from each place of each track')
    ap.add_argument('--at-once', type=int, default=4)
    ap.add_argument('--only', default='', help='one run alone: the track and the place, as expo,0')
    ap.add_argument('--tracks', default='', help='these tracks alone, with commas (default: all that the game has a racer for)')
    ap.add_argument('--check', type=int, default=0, help='a test of the tracks, not runs for the bots: the player is put past the next section every N ticks; nothing is joined')
    ap.add_argument('--env', action='append', default=[], help='another NAME=VALUE for every copy')
    ap.add_argument('--racers', default='', type=lambda v: ' ' + v, help='how many are to race (/race TRACK N)')
    ap.add_argument('--add', type=Path, help='a races file whose runs are kept in front of the new ones')
    a = ap.parse_args()
    a.out = a.out.resolve()
    a.out.mkdir(parents=True, exist_ok=True)
    server = a.out / f'jet2-server{EXE}'
    subprocess.run(['c++', '-O2', '-std=c++17', '-o', str(server), str(ROOT / 'server' / 'server.cpp'),
                    str(ROOT / 'host' / 'monocypher.cpp'), '-lpthread'], check=True)
    tracks = [TRACKS.index(t) for t in a.tracks.split(',')] if a.tracks else [t for t in range(len(TRACKS)) if RACER[t] or a.check]
    jobs = [(track, place) for _ in range(a.times) for track in tracks for place in range(1 if a.check else GRID[track])]
    if a.only:
        track, place = a.only.split(',')
        jobs = [(TRACKS.index(track), int(place))]
    with ThreadPoolExecutor(a.at_once) as pool:
        runs = list(pool.map(lambda job: run(a, server, job[0], *job[1]), enumerate(jobs)))
    if all(runs) and not a.check:
        (a.out / 'races').write_bytes((a.add.read_bytes() if a.add else b'') + b''.join(runs))
        print(f'{len(runs)} runs in {a.out / "races"}')
    return 0 if all(runs) else 1


if __name__ == '__main__':
    sys.exit(main())
