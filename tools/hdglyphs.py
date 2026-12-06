"""hdglyphs.py: the text font's glyphs drawn by hand, each as its own outline, for the hd folder.

Every glyph is written upright (the font's italic undone, see fontmeasure.py) in the cell's pixels: rectangles and
outlines of straight sides, with curves (TrueType's: a point off the outline bends the sides next to it) only where the
original has them. The italic is put back as one shear for every glyph, so its stems are all parallel and its bars
level. A glyph's numbers are then fitted to the original's pixels:
  - 'grid' glyphs: each x and each y the outline uses is one number, moved for every point that has it, so that stems
    stay upright and bars level while they are fitted;
  - 'fixed' glyphs: drawn as given, not fitted;
  - 'free' glyphs (the curved marks): each point moves on its own.

    python tools/hdglyphs.py --compare out.png 0,0,3 0,0,1
"""
import argparse
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parent))
import fontmeasure as fm  # noqa: E402

W, H = fm.CELL_W, fm.CELL_H


def box(x0, y0, x1, y1):
    return [(x0, y0, 1), (x1, y0, 1), (x1, y1, 1), (x0, y1, 1)]


def moved(outline, dx=0.0, dy=0.0):
    return [(x + dx, y + dy, on) for x, y, on in outline]


# A quote's mark, all straight sides: a square head, under it a narrower tail leaning down to the left, its end cut
# off at a slant.
MARK = [(3.13, 4.73, 1), (6.25, 4.73, 1), (6.25, 8.9, 1), (5.75, 11.6, 1), (5.1, 12.3, 1), (3.6, 12.3, 1),
        (4.05, 8.9, 1), (3.13, 8.9, 1)]

# page, row, column -> mode, shapes: each shape ('+', outline) or ('-', outline), drawn in order. The glyphs are
# in hdglyphs_data.py; these, drawn first by hand, are where its drafts started.
HAND = {
    (0, 0, 1): ('grid', [('+', MARK), ('+', moved(MARK, 4.0))]),          # "
    (0, 0, 3): ('grid', [                                                  # $
        ('+', box(7.78, 5.0, 9.85, 32.27)),       # the line through it
        ('+', box(3.04, 6.47, 14.57, 10.27)),     # top
        ('+', box(3.04, 6.47, 5.5, 20.53)),       # upper left
        ('+', box(3.04, 16.73, 14.57, 20.53)),    # middle
        ('+', box(12.07, 16.73, 14.57, 31.0)),    # lower right
        ('+', box(3.04, 27.27, 14.57, 31.0)),     # bottom
    ]),
}


try:
    from hdglyphs_data import GLYPHS
except ImportError:
    GLYPHS = HAND


def flatten(outline, steps=24):
    """The outline as a polygon: an off point and the points on either side of it are a quadratic curve; two off
    points in a row have an on point halfway between them. A point of two numbers is on the outline."""
    pts = [p if len(p) == 3 else (p[0], p[1], 1) for p in outline]
    n = len(pts)
    full = []
    for i in range(n):
        full.append(pts[i])
        a, b = pts[i], pts[(i + 1) % n]
        if not a[2] and not b[2]:
            full.append(((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, 1))
    while not full[0][2]:
        full = full[1:] + full[:1]
    out, i, n = [], 0, len(full)
    while i < n:
        p = full[i]
        q = full[(i + 1) % n]
        if q[2]:
            out.append(p[:2])
            i += 1
            continue
        r = full[(i + 2) % n]
        for t in np.linspace(0, 1, steps, endpoint=False):
            out.append(((1 - t) ** 2 * p[0] + 2 * t * (1 - t) * q[0] + t * t * r[0],
                        (1 - t) ** 2 * p[1] + 2 * t * (1 - t) * q[1] + t * t * r[1]))
        i += 2
    return out


def slanted(points):
    return [(x - fm.SLANT_X * (y - fm.BASELINE), y) for x, y in points]


def render(shapes, scale, supersample, cell=(W, H)):
    """The shapes slanted and filled, as coverage 0..255 at cell * scale."""
    k = scale * supersample
    image = Image.new('L', (cell[0] * k, cell[1] * k), 0)
    draw = ImageDraw.Draw(image)
    for sign, outline in shapes:
        draw.polygon([(x * k, y * k) for x, y in slanted(flatten(outline))], fill=255 if sign[0] == '+' else 0)
    if supersample > 1:
        image = image.resize((cell[0] * scale, cell[1] * scale), Image.BOX)
    return np.asarray(image, dtype=np.float32)


def error(shapes, alpha):
    return float(((render(shapes, 1, 16) / 255 - alpha) ** 2).sum())


def fit(mode, shapes, alpha):
    """The shapes' numbers moved, a step at a time, while that matches the pixels better."""
    shapes = [(s, [list(p) if len(p) == 3 else [p[0], p[1], 1] for p in o]) for s, o in shapes]
    if mode == 'fixed':   # placed by hand, not fitted
        frozen = [(s, [tuple(p) for p in o]) for s, o in shapes]
        return frozen, error(frozen, alpha)
    if mode == 'grid':
        groups = {}
        for sg, o in shapes:
            if sg.endswith('f'):   # a shape drawn as given ('+f', '-f'): not fitted
                continue
            for p in o:
                for axis in (0, 1):
                    groups.setdefault((axis, round(p[axis], 4)), []).append((p, axis))
        params = list(groups.values())
    else:
        params = [[(p, axis)] for sg, o in shapes if not sg.endswith('f') for p in o for axis in (0, 1)]
    frozen = lambda: [(s, [tuple(p) for p in o]) for s, o in shapes]
    best = error(frozen(), alpha)
    for step in (0.25, 0.1, 0.04, 0.015):
        improved = True
        while improved:
            improved = False
            for group in params:
                for sign in (1, -1):
                    for p, axis in group:
                        p[axis] += sign * step
                    e = error(frozen(), alpha)
                    if e < best - 1e-6:
                        best, improved = e, True
                        break
                    for p, axis in group:
                        p[axis] -= sign * step
    return frozen(), best


def cell(page, row, col):
    return fm.load(page)[row * H:(row + 1) * H, col * W:(col + 1) * W]


def compare(keys, path, scale=12):
    tiles = []
    for key in keys:
        alpha = cell(*key)
        mode, shapes = GLYPHS[key]
        fitted, e = fit(mode, shapes, alpha)
        print(f'{key}: error {e / alpha.size:.4f} per pixel')
        old = Image.fromarray((alpha * 255).astype(np.uint8)).resize((W * scale, H * scale), Image.NEAREST)
        new = Image.fromarray(render(fitted, scale, 4).astype(np.uint8))
        tiles += [old, new]
    gap = 16
    out = Image.new('RGB', (len(tiles) * (W * scale + gap) + gap, H * scale + 2 * gap + 20), (60, 0, 0))
    draw = ImageDraw.Draw(out)
    for i, tile in enumerate(tiles):
        x = gap + i * (W * scale + gap)
        bg = Image.new('RGB', tile.size, (20, 20, 90))
        bg.paste(Image.new('RGB', tile.size, (255, 255, 255)), (0, 0), tile)
        out.paste(bg, (x, gap + 20))
        draw.text((x, 6), 'ORIGINAL' if i % 2 == 0 else 'NEW', fill=(255, 255, 0), font_size=18)
    out.save(path)


def fitted_glyph(key):
    alpha = cell(*key)
    shapes, e = fit(*GLYPHS[key], alpha)
    return key, shapes, e / alpha.size


def fit_all(keys):
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor() as pool:
        return {key: (shapes, e) for key, shapes, e in pool.map(fitted_glyph, keys)}


def build(fits, out_dir, scale=8):
    """The hd folder's pages: each glyph's outline at scale times the original's size, white, coverage in alpha."""
    for page in (0, 1):
        alpha = np.zeros((7 * H * scale, 12 * W * scale), np.float32)
        for (pg, row, col), (shapes, _) in fits.items():
            if pg == page:
                alpha[row * H * scale:(row + 1) * H * scale, col * W * scale:(col + 1) * W * scale] =                     render(shapes, scale, 4)
        full = np.zeros((256 * scale, 256 * scale, 4), np.uint8)
        full[..., :3] = 255
        full[:alpha.shape[0], :alpha.shape[1], 3] = alpha.astype(np.uint8)
        path = Path(out_dir) / f'{fm.PAGES[page]}_font{page}.png'
        Image.fromarray(full).save(path)
        print(path)


def sheet(fits, path, page, scale=8):
    """Every glyph of a page: the original's pixels above, the new outline below."""
    a = fm.load(page)
    cw, ch = W * scale, H * scale
    out = Image.new('RGB', (12 * (cw + 6) + 6, 7 * (2 * ch + 18) + 6), (60, 0, 0))
    draw = ImageDraw.Draw(out)
    for row in range(7):
        for col in range(12):
            key = (page, row, col)
            x, y = 6 + col * (cw + 6), 6 + row * (2 * ch + 18)
            old = Image.fromarray((a[row * H:(row + 1) * H, col * W:(col + 1) * W] * 255).astype(np.uint8))
            tiles = [old.resize((cw, ch), Image.NEAREST)]
            if key in fits:
                tiles.append(Image.fromarray(render(fits[key][0], scale, 4).astype(np.uint8)))
            for j, tile in enumerate(tiles):
                bg = Image.new('RGB', (cw, ch), (20, 20, 90))
                bg.paste(Image.new('RGB', (cw, ch), (255, 255, 255)), (0, 0), tile)
                out.paste(bg, (x, y + j * (ch + 4)))
            draw.text((x + 2, y + 2), f'{row},{col}', fill=(255, 255, 0))
    out.save(path)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--build', help='write the fitted pages into this folder (the hd folder)')
    ap.add_argument('--sheet', help='with --build: also a sheet of each page, original above new: NAME_0.png, NAME_1.png')
    ap.add_argument('--compare', help='a picture of the given glyphs: the original pixels beside the new outline')
    ap.add_argument('glyphs', nargs='*', help='page,row,column')
    a = ap.parse_args()
    keys = [tuple(int(v) for v in g.split(',')) for g in a.glyphs] or sorted(GLYPHS)
    if a.compare:
        compare(keys, a.compare)
    if a.build:
        fits = fit_all(keys)
        worst = sorted(fits.items(), key=lambda kv: -kv[1][1])[:8]
        print('worst:', ', '.join(f'{k} {e:.4f}' for k, (_, e) in worst))
        build(fits, a.build)
        if a.sheet:
            for page in (0, 1):
                sheet(fits, f'{a.sheet}_{page}.png', page)


if __name__ == '__main__':
    main()
