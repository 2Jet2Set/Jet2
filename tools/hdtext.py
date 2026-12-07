"""hdtext.py: the text font's two pages for the hd folder, every glyph drawn as its own outline and fitted together.

The glyphs are in hdglyphs_data.py: each upright (the font's italic undone) in its cell's pixels, as outlines of
straight sides with hard corners, and curves only where the original has them. Here they are fitted to the original's
pixels with hdart's exact coverage, and as one font, not a glyph at a time:
  - within a glyph, each x and each y its outline uses is one number (stems stay upright, bars level);
  - across the glyphs, the lines the font is written on (LINES: the capitals' top, the baseline, the bars' edges...)
    are one number each for every glyph that has an edge there, so the letters stand on one line at one height;
  - the italic is put back as one shear for all.

    python tools/hdtext.py --fit                    fit everything (hdtext.json keeps the numbers)
    python tools/hdtext.py --fit 0,2,8 0,2,9        only these glyphs' own numbers
    python tools/hdtext.py --compare out.png 0,2,8  the original beside the new
    python tools/hdtext.py --sheet NAME             NAME_0.png, NAME_1.png: every glyph, original above new
    python tools/hdtext.py --build hd               the pages for the hd folder
    python tools/hdtext.py --lines                  the y values the glyphs use, to choose LINES from
"""
import argparse
import json
import sys
from collections import defaultdict
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parent))
import fontmeasure as fm  # noqa: E402
from hdart import arc, box, curve, ellipse, mask, sheared, stroke  # noqa: E402
from hdglyphs_data import GLYPHS  # noqa: E402

W, H = fm.CELL_W, fm.CELL_H
VALUES = Path(__file__).with_suffix('.json')

# The lines of the font: a glyph's y within REACH of one of these is that line (one number for all the glyphs).
try:
    from hdtext_lines import LINES, REACH
except ImportError:
    LINES, REACH = {}, 0.0


SPECIAL = {}   # glyphs drawn by a function of named numbers (v('name', start)) instead of an outline of points


def special(*key):
    def add(fn):
        SPECIAL[key] = fn
        return fn
    return add


def ring(v):
    cx, cy, r, w = v('cx', 7.9), v('cy', 16.3), v('r', 7.2), v('w', 1.1)
    return cx, cy, [('+', ellipse(cx, cy, r)), ('-', ellipse(cx, cy, r - w))]


@special(1, 0, 8)
def copyright_sign(v):
    """A ring, round before the italic leans it like everything else (fitted both ways: leaning matches the
    pixels, upright does not); in it a C: an arc of one width, its ends cut
    square."""
    cx, cy, out = ring(v)
    a = v('open', 42.0)
    return out + stroke(arc(cx + v('dx', 0.0), cy, v('rc', 3.6), a, 360 - a, 48), v('wc', 1.5), cap='flat')


@special(1, 1, 0)
def registered_sign(v):
    """A ring; in it an R of straight strokes of one width: stem, the bowl's three sides, the leg."""
    cx, cy, out = ring(v)
    l, t, w = v('l', 4.7), v('t', 11.8), v('ws', 1.4)
    r, m, b = v('rr', 11.2), v('m', 16.3), v('b', 22.0)
    lx = v('lx', 8.4)
    return out + [
        ('+', box(l, t, l + w, b)),
        ('+', box(l, t, r, t + w)), ('+', box(r - w, t, r, m + w)), ('+', box(l, m, r, m + w)),
        ('+', [(lx, m + w), (lx + w * 1.1, m + w), (v('fx', 11.0) + w * 1.1, b), (v('fx', 11.0), b)]),
    ]


def line_of(y):
    best = min(LINES.items(), key=lambda kv: abs(kv[1] - y), default=None)
    return best[0] if best and abs(best[1] - y) <= REACH else None


class Font:
    def __init__(self):
        self.values = json.loads(VALUES.read_text()) if VALUES.exists() else {}
        self.pages = [fm.load(0), fm.load(1)]
        self.users = defaultdict(set)     # variable -> glyphs
        self.glyphs = {}                  # key -> [(sign, [(xname, yname, on, x, y)])], or a SPECIAL's function
        for key, fn in SPECIAL.items():
            self.glyphs[key] = fn
            fn(self.getter(key, register=True))
        for key, (mode, shapes) in GLYPHS.items():
            if key in SPECIAL:
                continue
            out = []
            for sign, outline in shapes:
                fixed = mode == 'fixed' or sign.endswith('f')
                pts = []
                for p in outline:
                    x, y, on = (p[0], p[1], p[2] if len(p) == 3 else 1)
                    if fixed:
                        pts.append((None, None, on, x, y))
                        continue
                    tag = '%d.%d.%d' % key
                    xn = f'{tag}.x{round(x, 4)}'
                    # which line: by where the glyph's own fit put this y, when it has been fitted
                    line = line_of(self.values.get(f'{tag}.y{round(y, 4)}', y)) if not sign.endswith('o') else None
                    yn = f'/{line}' if line else f'{tag}.y{round(y, 4)}'
                    self.values.setdefault(xn, x)
                    self.values.setdefault(yn, LINES[line] if line else y)
                    self.users[xn].add(key)
                    self.users[yn].add(key)
                    pts.append((xn, yn, on, x, y))
                out.append((sign[0], pts))
            self.glyphs[key] = out
        self.cache = {}

    def getter(self, key, values=None, register=False):
        tag = '%d.%d.%d' % key

        def v(name, start):
            n = f'{tag}.{name}'
            if register:
                self.values.setdefault(n, start)
                self.users[n].add(key)
            return (values or self.values)[n]
        return v

    def target(self, key):
        page, row, col = key
        return self.pages[page][row * H:(row + 1) * H, col * W:(col + 1) * W]

    def shapes(self, key, values=None):
        v = values or self.values
        if callable(self.glyphs[key]):
            return [(sign, sheared(pts, fm.SLANT_X, fm.BASELINE)) for sign, pts in self.glyphs[key](self.getter(key, values))]
        out = []
        for sign, pts in self.glyphs[key]:
            o = [(v[xn] if xn else x, v[yn] if yn else y, on) for xn, yn, on, x, y in pts]
            out.append((sign, sheared(curve(o, 24), fm.SLANT_X, fm.BASELINE)))
        return out

    def draw(self, key, scale, ss, values=None):
        return mask(self.shapes(key, values), (0, 0, W, H), scale, ss)

    def error(self, key, values=None):
        return float(((self.draw(key, 1, 8, values) - self.target(key)) ** 2).sum())

    def fit(self, keys, shared=True, steps=(0.1, 0.04, 0.015), log=True):
        keys = set(keys)
        names = sorted(n for n, used in self.users.items() if used & keys and (shared or not n.startswith('/')))
        err = {k: self.error(k) for k in set().union(*(self.users[n] for n in names)) | keys}
        start = sum(err.values())
        for step in steps:
            improved = True
            while improved:
                improved = False
                for n in names:
                    used = self.users[n]
                    before = sum(err[k] for k in used)
                    old = self.values[n]
                    for sign in (1, -1):
                        self.values[n] = old + sign * step
                        new = {k: self.error(k) for k in used}
                        if sum(new.values()) < before - 1e-6:
                            err.update(new)
                            improved = True
                            break
                        self.values[n] = old
            if log:
                print(f'step {step}: {sum(err.values()):.3f}', flush=True)
        VALUES.write_text(json.dumps({k: round(v, 4) for k, v in sorted(self.values.items())}, indent=0))
        if log:
            print(f'total {start:.3f} -> {sum(err.values()):.3f}')
        return err

    def tile(self, key, scale, new):
        a = self.draw(key, scale, 4) if new else np.asarray(
            Image.fromarray((self.target(key) * 255).astype(np.uint8)).resize((W * scale, H * scale), Image.NEAREST),
            np.float32) / 255
        bg = np.array([20, 20, 90], np.float32)
        return Image.fromarray((bg + (255 - bg) * a[..., None]).astype(np.uint8))

    def compare(self, keys, path, scale=14, per_row=6):
        gap = 8
        rows = [keys[i:i + per_row] for i in range(0, len(keys), per_row)]
        out = Image.new('RGB', (min(per_row, len(keys)) * 2 * (W * scale + gap) + gap, len(rows) * (H * scale + gap + 14) + gap), (60, 0, 0))
        draw = ImageDraw.Draw(out)
        for r, row in enumerate(rows):
            for i, key in enumerate(row):
                for j in (0, 1):
                    x, y = gap + (2 * i + j) * (W * scale + gap), gap + 14 + r * (H * scale + gap + 14)
                    out.paste(self.tile(key, scale, j), (x, y))
                draw.text((gap + 2 * i * (W * scale + gap), y - 13),
                          '%d,%d,%d  %.4f' % (*key, self.error(key) / (W * H)), fill=(255, 255, 0))
        out.save(path)

    def sheet(self, name, scale=8):
        for page in (0, 1):
            cw, ch = W * scale, H * scale
            out = Image.new('RGB', (12 * (cw + 6) + 6, 7 * (2 * ch + 18) + 6), (60, 0, 0))
            draw = ImageDraw.Draw(out)
            for row in range(7):
                for col in range(12):
                    key = (page, row, col)
                    x, y = 6 + col * (cw + 6), 6 + row * (2 * ch + 18)
                    if key in self.glyphs:
                        out.paste(self.tile(key, scale, 0), (x, y))
                        out.paste(self.tile(key, scale, 1), (x, y + ch + 4))
                    draw.text((x + 2, y + 2), f'{row},{col}', fill=(255, 255, 0))
            out.save(f'{name}_{page}.png')

    def build(self, out_dir, scale=8):
        for page in (0, 1):
            full = np.zeros((256 * scale, 256 * scale, 4), np.uint8)
            full[..., :3] = 255
            for key in self.glyphs:
                if key[0] == page:
                    _, row, col = key
                    full[row * H * scale:(row + 1) * H * scale, col * W * scale:(col + 1) * W * scale, 3] = \
                        (self.draw(key, scale, 4) * 255 + 0.5).astype(np.uint8)
            path = Path(out_dir) / f'{fm.PAGES[page]}_font{page}.png'
            Image.fromarray(full).save(path)
            print(path)

    def lines(self):
        """Every y the glyphs use, grouped where they are close: value, how many glyphs."""
        ys = sorted((v, n) for n, v in self.values.items() if '.y' in n and n in self.users)
        groups, group = [], [ys[0]]
        for y in ys[1:]:
            if y[0] - group[-1][0] > 0.12:
                groups.append(group)
                group = []
            group.append(y)
        groups.append(group)
        for g in groups:
            if len(g) >= 4:
                vals = [v for v, _ in g]
                print(f'{np.median(vals):7.2f}  {min(vals):6.2f}..{max(vals):6.2f}  {len(g)}')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--fit', action='store_true')
    ap.add_argument('--compare')
    ap.add_argument('--sheet')
    ap.add_argument('--build')
    ap.add_argument('--lines', action='store_true')
    ap.add_argument('--worst', type=int, default=0)
    ap.add_argument('glyphs', nargs='*', help='page,row,column')
    a = ap.parse_args()
    f = Font()
    keys = [tuple(int(v) for v in g.split(',')) for g in a.glyphs] or sorted(f.glyphs)
    if a.fit:
        err = f.fit(keys, shared=not a.glyphs)
        worst = sorted(((e / (W * H), k) for k, e in err.items()), reverse=True)[:12]
        print('worst:', ', '.join('%d,%d,%d %.4f' % (*k, e) for e, k in worst))
    if a.worst:
        worst = sorted(((f.error(k) / (W * H), k) for k in f.glyphs), reverse=True)[:a.worst]
        print(' '.join('%d,%d,%d' % k for _, k in worst))
        print(', '.join('%.4f' % e for e, _ in worst))
    if a.lines:
        f.lines()
    if a.compare:
        f.compare(keys, a.compare)
    if a.sheet:
        f.sheet(a.sheet)
    if a.build:
        f.build(a.build)


if __name__ == '__main__':
    main()
