"""Names the samples of profile.txt (JSRF_PROFILE=1, host/profile.cpp) by the functions of build/wide/jsrf.map.

    python tools/profile.py [profile.txt] [count]"""
import bisect
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
symbols = []
for line in (ROOT / 'build/wide/jsrf.map').read_text(errors='replace').splitlines():
    m = re.match(r'\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8,16})\s+[f ]?\s*(\S*)', line)
    if m and int(m.group(2), 16) >= 0x401000:
        symbols.append((int(m.group(2), 16), m.group(1), m.group(3)))
symbols.sort()
starts = [s[0] for s in symbols]
path = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / 'profile.txt'
lines = path.read_text().splitlines()
total = int(lines[0].split()[1])
by = Counter()
modules = [(int(l.split()[1], 16), int(l.split()[2], 16), l.split()[3]) for l in lines if l.startswith('module ')]
for line in lines[1:]:
    if line.startswith('module '):
        continue
    if line.startswith('caller '):
        a = int(line.split()[1], 16)
        i = bisect.bisect_right(starts, a) - 1
        by['  called from ' + symbols[i][1][:90]] += int(line.split()[2])
        continue
    parts = line.split()
    a = int(parts[0], 16)
    named = [m for m in modules if m[0] <= a < m[0] + m[1] and m[2].lower() not in ('jet2.exe', 'jsrf.exe')]
    if named:
        by[f'{named[0][2]}+{a - named[0][0]:x}' if len(sys.argv) > 3 else named[0][2]] += int(parts[1])
        continue
    address, count = parts[0], parts[1]
    a = int(address, 16)
    if len(parts) > 2:
        by[parts[2].split('+')[0]] += int(count)
        continue
    i = bisect.bisect_right(starts, a) - 1
    name = f'{symbols[i][1]} ({symbols[i][2]})' if i >= 0 and a - starts[i] < 0x100000 else f'?{address}'
    by[name] += int(count)
for name, count in by.most_common(int(sys.argv[2]) if len(sys.argv) > 2 else 50):
    print(f'{count * 100 / total:6.2f}%  {name}')
