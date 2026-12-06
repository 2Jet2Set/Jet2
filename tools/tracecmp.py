"""tracecmp.py A/trace.txt B/trace.txt [...]: compares JSRF_TRACE traces (host/device.cpp) frame by frame against the first:
the first frame where each field differs, and the largest distance between the positions in each second.

    python tools/test.py 4,70,0 --authentic --env JSRF_TRACE=1 --input ... --out build/test/au
    python tools/test.py 4,70,0 --logic 240 --env JSRF_TRACE=1 --input ... --out build/test/x240
    python tools/tracecmp.py build/test/au/trace.txt build/test/x240/trace.txt"""
import math
import sys

FIELDS = ['x', 'y', 'z', 'speed', 'speed2', 'angleX', 'angleY', 'angleZ', 'state', 'random']


def load(path):
    frames = {}
    for line in open(path):
        p = line.split()
        if len(p) == 11:
            frames[int(p[0])] = [float(v) for v in p[1:6]] + [int(v) for v in p[6:10]] + [int(p[10], 16)]
    return frames


def compare(a, b, name):
    common = sorted(set(a) & set(b))
    if not common:
        print(f'{name}: no frames in common')
        return
    first = {}
    for f in common:
        for k, (u, v) in enumerate(zip(a[f], b[f])):
            if u != v and FIELDS[k] not in first:
                first[FIELDS[k]] = (f, u, v)
    worst = {}
    for f in common:
        d = math.dist(a[f][:3], b[f][:3])
        s = f // 60
        worst[s] = max(worst.get(s, 0), d)
    print(f'{name}: {len(common)} frames in common')
    if not first:
        print('  identical in every field')
    for k in FIELDS:
        if k in first:
            f, u, v = first[k]
            print(f'  {k:7} first differs at frame {f}: {u} vs {v}')
    print('  largest position gap per second: ' + ' '.join(f'{worst[s]:.3g}' for s in sorted(worst)))


if __name__ == '__main__':
    base = load(sys.argv[1])
    for other in sys.argv[2:]:
        compare(base, load(other), other)
