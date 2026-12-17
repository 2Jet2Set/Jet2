"""Play back a session the game recorded (logs\\session-*.jsrfinput beside Jet2.exe, every run's; host/inputlog.cpp).

    python tools/replay.py path\\to\\session-20261206-201500.jsrfinput
    python tools/replay.py session.jsrfinput --exe jsrf_test.exe    another executable than the recording's

The recorded settings (jsrf.ini) and saves go into build/replay (jsrf.ini and save/ beside Jet2.exe are not touched),
the recorded JSRF_ variables (the launcher's start, ...) are set again, and the game reads the pads from the file by
tick, ignoring the real ones. jsrf.log says "replay: diverged at tick N" at the first checkpoint where the player is not
where the recording had them, or "matched throughout".
"""
import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# the recording machine's own folders, and the recording itself: not set again here
MACHINE = {'JSRF_DATA', 'JSRF_LOCAL', 'JSRF_INI', 'JSRF_SAVE', 'JSRF_INPUTLOG', 'JSRF_REPLAY', 'JSRF_RECORD', 'JSRF_PADREC',
           'JSRF_PADPLAY', 'JSRF_INPUT'}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('log', type=Path)
    ap.add_argument('--exe', help="the executable (default: the recording's)")
    ap.add_argument('--out', type=Path, default=ROOT / 'build' / 'replay')
    ap.add_argument('--muted', action='store_true')
    ap.add_argument('--fast', action='store_true', help='as fast as the machine goes, not in real time (JSRF_FAST)')
    ap.add_argument('--handover', type=int, help='at this tick of the game the replay ends and the player plays on from there, at the real pace (JSRF_REPLAY_HANDOVER; with --fast it gets there fast)')
    a = ap.parse_args()
    log = a.log.resolve()
    out = a.out.resolve()
    shutil.rmtree(out, ignore_errors=True)
    (out / 'save').mkdir(parents=True)
    ini, env_vars, exe, version = [], {}, 'Jet2.exe', '?'
    # a crash's log (jsrf-...-crashed.log) carries the run's recording between RECORDING lines (host/log.cpp): taken out
    with open(log, encoding='utf-8', errors='replace') as f:
        text = f.read()
    if not text.startswith(('JET2 INPUT LOG', 'JET2PC INPUT LOG')):
        start = text.find('\nRECORDING ')
        end = text.find('\nRECORDING END', start + 1)
        if start < 0 or end < 0:
            sys.exit(f'{log} is not an input log, and has no recording in it')
        body = text[text.index('\n', start + 1) + 1:end + 1]
        if '\n# ' in body:
            print('the recording is cut (its oldest presses were left out of the log): the replay will part from the run there')
        log = out / 'recording.jsrfinput'
        log.write_text(body, encoding='utf-8')
    with open(log, encoding='utf-8', errors='replace') as f:
        if not f.readline().startswith(('JET2 INPUT LOG', 'JET2PC INPUT LOG')):
            sys.exit(f'{log} is not an input log')
        for line in f:
            line = line.rstrip('\n')
            kind, _, rest = line.partition(' ')
            if kind == 'start':
                break
            if kind == 'version':
                version = rest
            elif kind == 'exe':
                exe = rest.split(' ')[0]
            elif kind == 'env':
                name, _, value = rest.partition('=')
                if name not in MACHINE:
                    env_vars[name] = value
            elif kind == 'ini':
                ini.append(rest)
            elif kind == 'file':
                path, size, data = rest.split(' ', 2)
                target = out / 'save' / Path(path)
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(bytes.fromhex(data))
    (out / 'jsrf.ini').write_text(''.join(l + '\n' for l in ini if not l.startswith('inputlog=')))
    ours = (ROOT / 'VERSION').read_text().strip()
    if version != ours:
        print(f'warning: recorded with {version}, this is {ours}: the replay may go its own way')
    env = {k: v for k, v in os.environ.items() if not k.startswith('JSRF_') or k in ('JSRF_DATA', 'JSRF_LOCAL')}
    env.update(env_vars)
    env.pop('JSRF_INPUTLOG', None)
    # the background mode: behind the other windows, taking no focus and no input (the replay plays the log's)
    env.update(JSRF_INI=str(out / 'jsrf.ini'), JSRF_SAVE=str(out / 'save'), JSRF_REPLAY=str(log), JSRF_BACKGROUND='1')
    if a.muted:
        env['JSRF_MUTE'] = '1'
    if a.handover:
        env['JSRF_REPLAY_HANDOVER'] = str(a.handover)
        env.pop('JSRF_BACKGROUND', None)   # the player takes over: the window in front, their pads and keys
    if a.fast:
        env['JSRF_FAST'] = '1'   # as fast as the machine goes: the game's ticks are the log's, the sound may fall behind
    exe = ROOT / (a.exe or exe)
    print(f'replaying {log.name} ({version}) with {exe.name}; settings and saves in {out}')
    subprocess.run([str(exe)], cwd=ROOT, env=env)
    lines = [l for l in (ROOT / 'jsrf.log').read_text(errors='replace').splitlines() if 'replay:' in l]
    print('\n'.join(lines))


if __name__ == '__main__':
    main()
