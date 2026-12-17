"""Names the addresses of a Windows crash log: every Jet2.exe+0x... of its frames and every image+0x... of its blocks'
makers gets the function it is in, from the link's map of that version (dist/Jet2-vV-windows.map, which
tools/package.py keeps beside each release; build/wide/jsrf.map is the last build's).

    python3 tools/symbolize.py jsrf-2026-12-17_18-06-02-crashed.log [--map dist/Jet2-v0.9.4-windows.map]

Without --map the log's version picks the one in dist. The log's lines that have an address are printed, each with
its names; --all prints the log's every line up to the recording.
"""
import argparse, bisect, re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BASE = 0x140000000


def names(path):
    out = []
    for line in open(path, errors='replace'):
        m = re.match(r'\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{16})\s+(?:f\s+)?(?:i\s+)?(\S+)', line)
        if m and int(m.group(2), 16) >= BASE:
            out.append((int(m.group(2), 16) - BASE, m.group(1), m.group(3)))
    out.sort()
    return out


def plain(name):
    # ?IdleSub@CActMan@@QEAAXXZ -> CActMan::IdleSub
    m = re.match(r'\?([^@?]+)@((?:[^@]+@)*)@', name)
    if not m:
        return name
    return '::'.join(reversed([m.group(1)] + [s for s in m.group(2).split('@') if s]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('log', type=Path)
    ap.add_argument('--map', type=Path)
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    text = a.log.read_text(errors='replace')
    if not a.map:
        version = re.match(r'Jet2 (\S+),', text)
        a.map = ROOT / 'dist' / f'Jet2-v{version.group(1) if version else "?"}-windows.map'
    if not a.map.exists():
        sys.exit(f'no {a.map}: give the map of the build the log is of with --map')
    table = names(a.map)
    starts = [t[0] for t in table]

    def name(m):
        offset = int(m.group(2), 16)
        i = bisect.bisect_right(starts, offset) - 1
        if i < 0:
            return m.group(0)
        return f'{m.group(0)} [{plain(table[i][1])}+0x{offset - table[i][0]:x}, {table[i][2]}]'

    for line in text.split('\nRECORDING ')[0].splitlines():
        named = re.sub(r'\b(Jet2\.exe|image)\+0x([0-9a-fA-F]+)', name, line)
        if a.all or named != line:
            print(named)


if __name__ == '__main__':
    main()
