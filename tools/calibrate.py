"""calibrate.py: how many test runs at once the machine keeps at a locked 60 frames a second.

    python tools/calibrate.py 4 8 12 16        N runs of one busy stage at once, for each N given
    python tools/calibrate.py 2 4 6 --size 1920x1080 --logic 240

Each run plays Shibuya Terminal (1,20) for 10 s at the real speed, as tools/test.py runs it; the frame rates the game
logs every two seconds once play has begun are read back. A count passes when every sample of every run is within
one frame a second of the update rate (59 at 60 Hz). Prints the slowest sample of each count."""
import re, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
INPUT = 'up@p0+10,a@p1,a@p3,lookleft@p4+2,right@p6+2,a@p8'


def one(n, i, exe, extra):
    out = ROOT / 'build' / 'calibrate' / f'{n}_{i}'
    subprocess.run([sys.executable, str(ROOT / 'tools' / 'test.py'), '1,20,0', '--for', '10', '--input', INPUT,
                    '--out', str(out), '--exe', exe, '--timeout', '90', *extra], capture_output=True)
    lines = (out / 'out.txt').read_text(errors='replace').splitlines()
    played = False
    samples = []
    for l in lines:
        if l.startswith('play at'):
            played = True
            continue
        m = re.match(r'([\d.]+) fps, work', l)
        if played and m:
            samples.append(float(m.group(1)))
    # the first sample after play holds the last of the load
    return samples[1:] if len(samples) > 1 else samples


def main():
    exe = str(ROOT / 'jsrf.exe')
    counts = [int(a) for a in sys.argv[1:] if a.isdigit()] or [4, 8, 12, 16]
    if '--authentic' in sys.argv:
        exe = str(ROOT / 'jsrf_x86.exe')
    extra, rate = [], 60
    for k, a in enumerate(sys.argv):
        if a in ('--size', '--logic') and k + 1 < len(sys.argv):
            extra += [a, sys.argv[k + 1]]
            if a == '--logic':
                rate = int(sys.argv[k + 1])
    counts = [n for n in counts if str(n) not in extra]
    for n in counts:
        start = time.time()
        with ThreadPoolExecutor(n) as pool:
            runs = list(pool.map(lambda i: one(n, i, exe, extra), range(n)))
        samples = [s for r in runs for s in r]
        worst = min(samples) if samples else 0
        empty = sum(1 for r in runs if not r)
        print(f'{n:3} at once: slowest {worst:5.1f} fps, {sum(1 for s in samples if s < rate - 1)} of {len(samples)} samples '
              f'under {rate - 1}, {empty} runs without a sample, {time.time() - start:.0f} s', flush=True)


if __name__ == '__main__':
    main()
