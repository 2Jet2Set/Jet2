#!/usr/bin/env python3
"""Compile several forms of one function and say how each compares.

    tryv.py UNIT ADDR FILE [--show N]

UNIT is the path under src/ (JSRF/Effect/ClothGrid_MAYBE.cpp), ADDR the function's address. FILE holds the variants, separated
by lines of `====`; each replaces the function's text from its signature to the next `// Address:`. Prints, per
variant, MATCH, the compile error, or the first difference and the number of differing lines; --show N also prints
variant N's listing.

For testing one hypothesis in a few forms at once, not for sweeping. The unit in src/ is rewritten for each variant
and put back at the end, also when interrupted: do not edit that file while this runs.
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def span(src, address):
    """(start, end) of the function's text: after its comment lines, up to the next `// Address:`."""
    m = re.search(r'// Address: 0x%08X\n' % address, src, re.I)
    if not m:
        raise SystemExit(f'no // Address: 0x{address:08X} in the unit')
    start = m.end()
    for line in src[start:].split('\n'):
        if not line.startswith('//'):
            break
        start += len(line) + 1
    n = re.search(r'\n// Address: ', src[start:])
    return start, start + n.start() + 1 if n else len(src)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('unit')
    p.add_argument('address')
    p.add_argument('file')
    p.add_argument('--show', type=int)
    args = p.parse_args()
    address = int(args.address, 16)
    path = ROOT / 'src' / args.unit
    raw = path.read_bytes()
    crlf = b'\r\n' in raw
    src = raw.decode('utf-8').replace('\r\n', '\n')
    start, end = span(src, address)
    variants = [v.strip('\n') for v in Path(args.file).read_text(encoding='utf-8').split('\n====\n')]
    try:
        for k, v in enumerate(variants):
            text = src[:start] + v + '\n\n' + src[end:]
            path.write_bytes((text.replace('\n', '\r\n') if crlf else text).encode('utf-8'))
            out = subprocess.run([sys.executable, str(ROOT / 'tools/match.py'), args.unit, '--diff'], cwd=ROOT,
                                 capture_output=True, text=True, errors='replace').stdout
            error = re.search(r'error C\d+[^\n]*', out)
            if error:
                print(k, 'COMPILE', error.group(0)[:100])
                continue
            probe = re.search(r'^PROBE\s+0x%08x[^\n]*\n' % address, out, re.M)
            if not probe:
                nonmatch = re.search(r'^NONMATCH\s+0x%08x[^\n]*' % address, out, re.M)
                match = re.search(r'^MATCH\s+0x%08x\s' % address, out, re.M)
                if nonmatch:
                    print(k, 'NONMATCH ' + nonmatch.group(0).split(': ', 1)[-1][:120])
                elif match:
                    print(k, 'MATCH')
                else:
                    failed = re.search(r'^(ERROR|error)[^\n]*', out, re.M)
                    print(k, 'FAILED', (failed.group(0) if failed else (out.strip().splitlines() or ['no output'])[-1])[:120])
                continue
            rest = out[probe.end():]
            e = re.search(r'^(MATCH|PROBE|NONMATCH|\{)', rest, re.M)
            block = rest[:e.start()] if e else rest
            print(k, probe.group(0).split(': ', 1)[-1].strip()[:64], 'differing lines', len(re.findall(r'^\* ', block, re.M)))
            if args.show == k:
                print(block[:40000])
    finally:
        path.write_bytes(raw)
    return 0


if __name__ == '__main__':
    sys.exit(main())
