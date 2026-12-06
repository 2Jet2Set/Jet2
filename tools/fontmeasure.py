"""fontmeasure.py PAGE ROW COL [...]: a glyph of the text font measured with its italic undone, to draw it from.

For each pixel row: the glyph's runs, each [left, right] in pixels with fractions (a partly covered pixel at a run's
end gives the fraction of it the run covers), the slant taken out (x + SLANT_X * (y - BASELINE), so upright stems
come out at the same x on every row), and the run's mean coverage (below 1 on a row a level edge crosses: that row's
fraction is how far the edge is into it).

    python tools/fontmeasure.py 0 2 8          A
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
PAGES = ('6fd1bba934f5c9ee', 'ba8795473a6be39d')
CELL_W, CELL_H = 21, 34
SLANT_X = 0.158     # how far right an upright stem's edge is one pixel higher
BASELINE = 32.0     # the y the slant is undone about: the bottom of the capitals


def load(page):
    path = next((ROOT / 'texdump').glob(f'{PAGES[page]}_*.png'))
    return np.asarray(Image.open(path).convert('RGBA'))[..., 3].astype(np.float32) / 255


def runs(row):
    out, x = [], 0
    while x < len(row):
        if row[x] < 0.06:
            x += 1
            continue
        start = x
        while x < len(row) and row[x] >= 0.06:
            x += 1
        end = x - 1
        left = start + (1 - row[start]) if row[start] < 0.94 and end > start else start
        right = end + row[end] if row[end] < 0.94 and end > start else end + 1
        if end == start:
            left, right = start + 0.5 - row[start] / 2, start + 0.5 + row[start] / 2
        inner = row[start + 1:end] if end - start > 1 else row[start:end + 1]
        part = inner[(inner > 0.06) & (inner < 0.94)]
        # a level edge crossing the row leaves its pixels partly covered: their coverage, not the full ones'
        out.append((left, right, float(np.median(part)) if len(part) >= max(1, len(inner) // 4) else float(inner.mean())))
    return out


def bands(alpha):
    """Rows grouped where the runs keep their number and each edge moves steadily; a row a level edge crosses
    (mean coverage under 0.9) on a line of its own with its coverage. Lines of: y range, then each run as
    left(first->last) right(first->last)."""
    lines, group = [], None
    def flush():
        if group:
            y0, y1, rs = group
            first, last = rs[0], rs[-1]
            text = '  '.join(f'[{a[0]:5.2f}>{b[0]:5.2f} {a[1]:5.2f}>{b[1]:5.2f}]' for a, b in zip(first, last))
            lines.append(f'  y{y0:2d}-{y1:2d}  {text}')
    for y in range(CELL_H):
        shift = SLANT_X * (y + 0.5 - BASELINE)
        found = [(l + shift, r + shift, m) for l, r, m in runs(alpha[y])]
        if not found:
            flush(); group = None
            continue
        partial = any(m < 0.9 for *_, m in found)
        edges = [(l, r) for l, r, _ in found]
        if partial:
            flush(); group = None
            lines.append(f'  y{y:2d}       ' + '  '.join(f'[{l:5.2f} {r:5.2f}]~{m:.2f}' for l, r, m in found))
            continue
        if group and len(group[2][-1]) == len(edges) and all(
                abs(a[0] - b[0]) < 0.6 and abs(a[1] - b[1]) < 0.6 for a, b in zip(group[2][-1], edges)):
            group = (group[0], y, group[2] + [edges])
        else:
            flush()
            group = (y, y, [edges])
    flush()
    return lines


def main():
    args = [int(a) for a in sys.argv[1:] if not a.startswith('--')]
    pages = {}
    for page, r, c in zip(args[0::3], args[1::3], args[2::3]):
        alpha = pages.setdefault(page, load(page))[r * CELL_H:(r + 1) * CELL_H, c * CELL_W:(c + 1) * CELL_W]
        print(f'page {page} row {r} col {c}')
        if '--rows' not in sys.argv:
            print(chr(10).join(bands(alpha)))
            continue
        for y in range(CELL_H):
            found = runs(alpha[y])
            if not found:
                continue
            shift = SLANT_X * (y + 0.5 - BASELINE)
            text = '  '.join(f'[{l + shift:5.2f} {rr + shift:5.2f}]' + (f'~{m:.2f}' if m < 0.9 else '     ')
                             for l, rr, m in found)
            print(f'  y{y:2d}  {text}')


if __name__ == '__main__':
    main()
