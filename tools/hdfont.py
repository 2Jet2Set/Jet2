"""hdfont.py: HD pages of the game's text font, for the hd folder (host/textures.cpp).

The dialogue/menu font (Media/Font/jetfont.dat, the Latin sheet of CTextRenderer) is two 256x256 DXT3 pages of 12x7
cells of 21x34 pixels: white, the glyphs in 4-bit alpha. The glyphs are polygons, straight sides and sharp corners,
drawn into those pixels with anti-aliasing: a pixel's alpha is how much of it the polygon covers. So each side's line
can be read back from the pixels it crosses, to a fraction of a pixel:

1. a rough outline: the glyph cut at half coverage, its corners (potrace, no curves), the sides in a row merged and the
   short ones a corner's rounding left out;
2. each side's line fitted to the pixels along it (not near its ends), as the line that would cover them as they are
   covered; a side within a few degrees of level or of the font's slant keeps exactly that direction;
3. the corners where the fitted lines meet, the polygon filled SCALE times larger with anti-aliasing.

Nothing is smoothed: what comes out is straight lines and corners. The pages keep their layout, so the game's
coordinates land on the same glyphs. Takes the pages the game dumped (JSRF_TEXDUMP=1, texdump/) by hash:

    python tools/hdfont.py                    hd/<hash>_font<n>.png for both pages, 8x (2048x2048)
    python tools/hdfont.py --check out.png    also each page, original | rebuilt, as out-<n>.png

Needs Pillow, numpy and potracer (pip install pillow numpy potracer)."""
import argparse
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
import potrace
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
PAGES = ('6fd1bba934f5c9ee', 'ba8795473a6be39d')   # the Latin pages, as the game uploads them
CELL_W, CELL_H, COLS, ROWS = 21, 34, 12, 7
PAD = 2      # the margin around a cell while it is traced
UP = 8       # the rough outline's upsampling
SUPER = 4    # the fill's supersampling
DIRECTIONS = []   # level and the font's upright (its slant), set by main
# the glyphs drawn with curves, not straight sides: (page, row, column)
CURVED = {(0, 0, 1), (0, 0, 6), (0, 0, 7), (0, 0, 8), (0, 0, 11), (0, 2, 2), (0, 5, 0), (0, 5, 2)}
RINGED = {(1, 0, 8), (1, 1, 0)}   # (c) and (r): a ring, fitted as one, round a letter


def cross(a, b):
    a, b = np.asarray(a, float), np.asarray(b, float)
    return a[..., 0] * b[..., 1] - a[..., 1] * b[..., 0]


def bezier(p0, p1, p2, p3, steps=24):
    t = np.linspace(0, 1, steps + 1)[1:, None]
    p0, p1, p2, p3 = (np.array(p, float) for p in (p0, p1, p2, p3))
    return list((1 - t) ** 3 * p0 + 3 * (1 - t) ** 2 * t * p1 + 3 * (1 - t) * t ** 2 * p2 + t ** 3 * p3)


def sharp(alpha, up=UP, snap=True):
    """The glyph UP times larger with no grey: each pixel the glyph covers part of is cut by a straight line across it,
    in the direction of the edge there (the alpha's gradient; the font's own directions when near them), placed so the
    pixel is covered as much as its alpha says. A straight edge comes out straight, a thin stroke stays a stroke."""
    h, w = alpha.shape
    padded = np.pad(alpha, 1)
    # Sobel: the gradient points into the glyph
    gx = (padded[:-2, 2:] + 2 * padded[1:-1, 2:] + padded[2:, 2:]) - (padded[:-2, :-2] + 2 * padded[1:-1, :-2] + padded[2:, :-2])
    gy = (padded[2:, :-2] + 2 * padded[2:, 1:-1] + padded[2:, 2:]) - (padded[:-2, :-2] + 2 * padded[:-2, 1:-1] + padded[:-2, 2:])
    sub = (np.arange(up) + 0.5) / up - 0.5
    sy, sx = np.meshgrid(sub, sub, indexing='ij')
    normals = [np.array([-v[1], v[0]]) for v in DIRECTIONS] if DIRECTIONS and snap else []
    out = np.zeros((h * up, w * up), bool)
    for y in range(h):
        for x in range(w):
            a = alpha[y, x]
            block = out[y * up:(y + 1) * up, x * up:(x + 1) * up]
            if a >= 0.97:
                block[:] = True
                continue
            if a <= 0.03:
                continue
            n = np.array([gx[y, x], gy[y, x]], float)
            length = np.hypot(*n)
            if length < 1e-6:
                block[:] = a >= 0.5
                continue
            n /= length
            for m in normals:
                if abs(float(np.dot(n, m))) > np.cos(np.radians(12)):
                    n = m if np.dot(n, m) > 0 else -m
                    break
            depth = sx * n[0] + sy * n[1]   # how far into the glyph each sub-pixel lies
            count = int(round(a * up * up))
            if count:
                cut = np.sort(depth.ravel())[::-1][count - 1]
                block[:] = depth >= cut
    return out


def rough(alpha, curves=False):
    """Closed outlines of the glyph (sharp), in the cell's pixels: polygons of corners only, or with curves=True
    potrace's curves too, as polygons of many short sides."""
    if curves:
        # a curve's pixels are cut each its own way, which leaves steps: a smooth upsampling, cut at half, instead
        image = Image.fromarray((alpha * 255).astype(np.uint8))
        big = np.asarray(image.resize((image.width * UP, image.height * UP), Image.BICUBIC)) >= 128
    else:
        big = sharp(alpha)
    path = potrace.Bitmap(~big).trace(turdsize=UP * UP // 2, turnpolicy=potrace.POTRACE_TURNPOLICY_MINORITY,
                                      alphamax=1.0 if curves else 0, opticurve=curves, opttolerance=0.4)
    if curves:
        out = []
        for curve in path:
            points = [np.array((curve.start_point.x, curve.start_point.y))]
            for segment in curve.segments:
                end = np.array((segment.end_point.x, segment.end_point.y))
                if segment.is_corner:
                    points += [np.array((segment.c.x, segment.c.y)), end]
                else:
                    points += bezier(points[-1], (segment.c1.x, segment.c1.y), (segment.c2.x, segment.c2.y), end)
            out.append(np.array(points[:-1], float) / UP)
        return out
    out = []
    for curve in path:
        points = [(curve.start_point.x, curve.start_point.y)]
        for segment in curve.segments:
            if segment.is_corner:
                points += [(segment.c.x, segment.c.y), (segment.end_point.x, segment.end_point.y)]
            else:
                points.append((segment.end_point.x, segment.end_point.y))
        poly = np.array(points[:-1], float) / UP
        if len(poly) >= 3 and abs(signed_area(poly)) >= 1.0:   # not a speck where strokes meet
            out.append(poly)
    return out


def simplify(points, tolerance):
    """Douglas-Peucker on a closed polygon: the fewest corners within tolerance of it."""
    n = len(points)

    def line(a, b):
        if b - a < 2:
            return [a]
        p, q = points[a % n], points[b % n]
        span = points[np.arange(a + 1, b) % n]
        d = q - p
        length = np.hypot(*d)
        dist = np.abs(cross(d, span - p)) / length if length else np.hypot(*(span - p).T)
        i = int(np.argmax(dist))
        if dist[i] <= tolerance:
            return [a]
        return line(a, a + 1 + i) + line(a + 1 + i, b)

    far = int(np.argmax(np.hypot(*(points - points[0]).T)))
    keep = line(0, far) + line(far, n)
    return points[sorted(set(k % n for k in keep))]


def snap_direction(u, directions, degrees):
    best = None
    for v in directions:
        c = float(np.dot(u, v))
        if abs(c) >= np.cos(np.radians(degrees)) and (best is None or abs(c) > abs(best[0])):
            best = (c, v if c > 0 else -v)
    return best[1] if best else None


class Side:
    def __init__(self, a, b, directions, degrees):
        self.a, self.b = a, b
        d = b - a
        self.length = float(np.hypot(*d))
        self.u = d / self.length if self.length else np.array([1.0, 0.0])
        # a short side's direction is barely in its pixels: it takes the font's unless far from it
        self.fixed = snap_direction(self.u, directions, degrees if self.length >= 5 else max(degrees, 25))
        if self.fixed is not None:
            self.u = self.fixed
        self.p = (a + b) / 2   # a point on the line


def intersect(s, t):
    turn = cross(s.u, t.u)
    if abs(turn) < 1e-6:
        return None
    k = cross(t.p - s.p, t.u) / turn
    return s.p + k * s.u


def sides_of(poly, directions, degrees, short):
    """The polygon's sides, the ones in a row on the same line merged, short ones between two others dropped."""
    sides = [Side(poly[i], poly[(i + 1) % len(poly)], directions, degrees) for i in range(len(poly))]
    sides = [s for s in sides if s.length > 1e-6]
    changed = True
    while changed and len(sides) > 3:
        changed = False
        for i in range(len(sides)):
            s, t = sides[i], sides[(i + 1) % len(sides)]
            if abs(cross(s.u, t.u)) < 0.05 and np.dot(s.u, t.u) > 0:   # one after the other on one line
                j = (i + 1) % len(sides)
                sides[i] = Side(s.a, t.b, directions, degrees)
                del sides[j]
                changed = True
                break
        if changed:
            continue
        for i in range(len(sides)):
            s, prev, nxt = sides[i], sides[i - 1], sides[(i + 1) % len(sides)]
            # a short side between two that meet near it: a corner's rounding
            if s.length < short and abs(cross(prev.u, nxt.u)) > 0.15:
                meet = intersect(prev, nxt)
                if meet is not None and np.hypot(*(meet - (s.a + s.b) / 2)) < short * 1.5:
                    prev.b = meet
                    nxt.a = meet
                    del sides[i]
                    changed = True
                    break
    return sides


def covered(t, normal):
    """How much of a unit pixel lies inside a line at signed distance t from its centre (t > 0: the centre inside),
    the line's normal as given: exactly, a ramp with the corners of the square rounding its ends."""
    a, b = abs(normal[0]), abs(normal[1])
    lo, hi = min(a, b), max(a, b)
    half = (a + b) / 2
    x = np.clip(t, -half, half)
    linear = 0.5 + x / hi
    if lo < 1e-6:
        return np.clip(linear, 0, 1)
    r = half - np.abs(x)
    tri = r * r / (2 * lo * hi)
    corner = np.where(x > 0, 1 - tri, tri)
    return np.where(np.abs(x) <= (hi - lo) / 2, linear, corner)


def fit(side, centres, values, inside_left):
    """Moves the side's line to the pixels along it: the offset (and, if its direction is free, the direction) whose
    coverage best matches theirs. Pixels near the side's ends, which another side crosses too, are left out."""
    def inward(u):
        return np.array([-u[1], u[0]]) if inside_left else np.array([u[1], -u[0]])

    def error(u, p, keep=None):
        n = inward(u)
        rel = centres - p
        along, across = rel @ u, rel @ n
        if keep is None:
            keep = (np.abs(along - mid) <= side.length / 2 - 1.0) & (np.abs(across) <= 1.6)
        if keep.sum() < 2:
            return None, keep
        model = covered(across[keep], n)
        return float(((model - values[keep]) ** 2).sum()), keep

    mid = float((side.p - side.p) @ side.u)   # the side's middle along it, from side.p
    # the side's middle, along its own line
    mid = float(((side.a + side.b) / 2 - side.p) @ side.u)
    base, keep = error(side.u, side.p)
    if base is None:
        return
    n0 = inward(side.u)
    best = (base, side.u, side.p)
    angles = [0.0] if side.fixed is not None else np.radians(np.linspace(-5, 5, 21))
    for angle in angles:
        c, s = np.cos(angle), np.sin(angle)
        u = np.array([c * side.u[0] - s * side.u[1], s * side.u[0] + c * side.u[1]])
        for shift in np.linspace(-0.8, 0.8, 81):
            p = side.p + shift * n0
            e, _ = error(u, p, keep)
            if e is not None and e < best[0]:
                best = (e, u, p)
    _, u, p = best
    n = inward(u)
    for shift in np.linspace(-0.02, 0.02, 41):
        e, _ = error(u, p + shift * n, keep)
        if e is not None and e < best[0]:
            best = (e, u, p + shift * n)
    _, side.u, side.p = best


def signed_area(poly):
    return 0.5 * float(cross(poly, np.roll(poly, -1, axis=0)).sum())


def ellipse(cx, cy, rx, ry, points=144):
    t = np.linspace(0, 2 * np.pi, points, endpoint=False)
    return np.stack([cx + rx * np.cos(t), cy + ry * np.sin(t)], 1)


def ringed(alpha):
    """A letter in a ring ((c), (r)): the ring as two ellipses, its centre, radii and thickness those whose coverage
    best matches the pixels near it, then the letter inside, the ring's pixels taken out, traced with curves."""
    h, w = alpha.shape
    ys, xs = np.mgrid[0:h, 0:w] + 0.5
    weight = alpha.sum()
    cx, cy = (alpha * xs).sum() / weight, (alpha * ys).sum() / weight
    on = alpha > 0.1
    rx = float(np.abs(xs[on] - cx).max()) - 0.3
    ry = float(np.abs(ys[on] - cy).max()) - 0.3
    params = np.array([cx, cy, rx, ry, 1.2])

    def rings(p):
        cx, cy, rx, ry, t = p
        return [ellipse(cx, cy, rx, ry), ellipse(cx, cy, rx - t, ry - t)]

    def near(p):
        cx, cy, rx, ry, t = p
        r = np.hypot((xs - cx) / rx, (ys - cy) / ry)
        return r > 1 - (t + 1.2) / min(rx, ry)

    band = near(params + np.array([0, 0, 0.5, 0.5, 1.0]))   # the pixels the ring may cover, fixed while it is fitted

    def error(p):
        drawn = render(rings(p), w, h, 1, 16).astype(np.float32) / 255
        return float((((drawn - alpha) * band) ** 2).sum())

    best = error(params)
    for step in (0.3, 0.1, 0.04):
        improved = True
        while improved:
            improved = False
            for i in range(5):
                for sign in (1, -1):
                    params[i] += sign * step
                    e = error(params)
                    if e < best - 1e-6:
                        best, improved = e, True
                    else:
                        params[i] -= sign * step
    inside = np.where(near(params), 0, alpha)
    return rings(params) + rough(inside, curves=True)


def rebuild(alpha, directions, degrees, curved=False, direct=False, ring=False):
    """The glyph's polygons, fitted: each an array of corners in the cell's pixels. A curved glyph (CURVED) is its
    sharp outline traced with curves."""
    padded = np.pad(alpha, PAD)
    if ring:
        return [poly - PAD for poly in ringed(padded)]
    if curved:
        return [poly - PAD for poly in rough(padded, curves=True)]
    if direct:
        polys = [simplify(poly, 0.3) for poly in rough(padded)]
        polish(polys, padded, force=True)
        return [poly - PAD for poly in polys]
    h, w = padded.shape
    ys, xs = np.mgrid[0:h, 0:w]
    centres = np.stack([xs.ravel() + 0.5, ys.ravel() + 0.5], 1)
    values = padded.ravel()
    outlines = []
    for poly in rough(padded):
        poly = simplify(poly, 0.45)
        sides = sides_of(poly, directions, degrees, short=0.6)
        if len(sides) < 3:
            continue
        # outlines and holes turn opposite ways, so the inside is on one side of travel: which one, from the area
        inside_left = signed_area(poly) > 0   # y runs down
        for side in sides:
            fit(side, centres, values, inside_left)
        outlines.append(sides)
    refine(outlines, padded)
    polys = [corners(sides) for sides in outlines]
    polish(polys, padded)
    return [poly - PAD for poly in polys]


def drawn_error(polys, alpha):
    drawn = render(polys, alpha.shape[1], alpha.shape[0], 1, 16).astype(np.float32) / 255
    return float(((drawn - alpha) ** 2).sum())


def spiky(poly, i):
    """Whether the corners at and beside i make a spike: a sharp angle (under 35 degrees) with a short side."""
    n = len(poly)
    for j in (i - 1, i, i + 1):
        a, b, c = poly[(j - 1) % n], poly[j % n], poly[(j + 1) % n]
        u, v = a - b, c - b
        lu, lv = np.hypot(*u), np.hypot(*v)
        if lu < 1e-6 or lv < 1e-6:
            return True
        if float(np.dot(u, v)) / (lu * lv) > np.cos(np.radians(35)) and min(lu, lv) < 2:
            return True
    return False


def resnap(polys, alpha, best, degrees=8):
    """Each side near level or the slant laid exactly on it again (moving corners leaves them a little off), through
    its middle, the corners where the sides now meet; a polygon at a time, where that matches the pixels as well."""
    for k, poly in enumerate(polys):
        n = len(poly)
        sides = []
        for i in range(n):
            s = Side(poly[i], poly[(i + 1) % n], DIRECTIONS, degrees)
            if s.fixed is None:
                s.u = (poly[(i + 1) % n] - poly[i]) / (s.length or 1)
            sides.append(s)
        if any(s.length < 1e-6 for s in sides):
            continue
        snapped = corners(sides)
        trial = [p.copy() for p in polys]
        trial[k] = snapped
        e = drawn_error(trial, alpha)
        if e <= best + NOISE:
            polys[k] = snapped
            best = e
    return best


def canonical(d):
    """Whether a side (its vector) runs level or with the slant, within a few degrees."""
    u = d / (np.hypot(*d) or 1)
    return any(abs(float(np.dot(u, v))) > np.cos(np.radians(6)) for v in DIRECTIONS)


def debevel(polys, alpha, best, longest=2.6, allowance=0.3):
    """A short side neither level nor with the slant, between two longer ones, is the rounding of a corner: the two
    sides beside it carried on to where they meet, while that costs little against the pixels."""
    changed = True
    while changed:
        changed = False
        for k, poly in enumerate(polys):
            n = len(poly)
            if n <= 3:
                continue
            for i in range(n):
                a, b = poly[i], poly[(i + 1) % n]
                d = b - a
                if np.hypot(*d) >= longest or canonical(d):
                    continue
                p0, p1 = poly[i - 1], a          # the side before
                q0, q1 = b, poly[(i + 2) % n]    # the side after
                u, v = p1 - p0, q1 - q0
                turn = cross(u, v)
                if abs(turn) < 1e-6:
                    continue
                t = cross(q0 - p0, v) / turn
                meet = p0 + t * u
                if np.hypot(*(meet - (a + b) / 2)) > longest * 1.5:
                    continue
                candidate = np.delete(poly, (i + 1) % n, axis=0)
                candidate[i if (i + 1) % n else i - 1] = meet
                trial = [p.copy() for p in polys]
                trial[k] = candidate
                e = drawn_error(trial, alpha)
                if e <= best + allowance:
                    polys[k] = candidate
                    best = e
                    changed = True
                    break
            if changed:
                break
    return best


NOISE = 0.12   # what a change must win (in squared coverage) to count: the 4-bit alpha's steps are 1/15


def polish(polys, alpha, force=False):
    """For a glyph its lines alone do not match (thin strokes, crossings: $ & §), the corners themselves: each moved
    while that matches the pixels better, a corner added in a side where that wins clearly, one taken out where it
    does not lose. The sides stay straight and the corners sharp."""
    best = drawn_error(polys, alpha)
    if best / alpha.size < 0.004 and not force:
        debevel(polys, alpha, best)
        return
    def descend(steps, only=None):
        nonlocal best
        for step in steps:
            improved = True
            while improved:
                improved = False
                for k, poly in enumerate(polys):
                    for i in (range(len(poly)) if only is None or only[0] != k else [only[1]]):
                        if only is not None and only[0] != k:
                            continue
                        for d in ((step, 0), (-step, 0), (0, step), (0, -step)):
                            poly[i] += d
                            if spiky(poly, i):
                                poly[i] -= d
                                continue
                            e = drawn_error(polys, alpha)
                            if e < best - 1e-5:
                                best = e
                                improved = True
                            else:
                                poly[i] -= d
    descend((0.3, 0.1, 0.04))
    for _ in range(12):
        # the best corner to add: in the middle of a side, pushed out or in
        trial = None
        for k, poly in enumerate(polys):
            for i in range(len(poly)):
                a, b = poly[i], poly[(i + 1) % len(poly)]
                d = b - a
                length = float(np.hypot(*d))
                if length < 2:
                    continue
                normal = np.array([-d[1], d[0]]) / length
                for t in (0.3, 0.5, 0.7):
                    for push in (-1.2, -0.7, -0.35, 0.35, 0.7, 1.2):
                        candidate = [p.copy() for p in polys]
                        candidate[k] = np.insert(poly, i + 1, a + t * d + push * normal, axis=0)
                        e = drawn_error(candidate, alpha)
                        if trial is None or e < trial[0]:
                            trial = (e, k, i + 1, candidate)
        if trial is None or trial[0] > best - NOISE * 3:
            break
        best, k, i, candidate = trial
        polys[:] = candidate
        descend((0.15, 0.05), only=(k, i))
        descend((0.1, 0.04))
    best = min(best, debevel(polys, alpha, best))
    best = resnap(polys, alpha, best)
    for k in range(len(polys)):
        i = 0
        while i < len(polys[k]) and len(polys[k]) > 3:
            if spiky(polys[k], i) and not spiky(np.delete(polys[k], i, axis=0), max(i - 1, 0)):
                polys[k] = np.delete(polys[k], i, axis=0)
            else:
                i += 1
    best = drawn_error(polys, alpha)
    # corners that do nothing
    for k in range(len(polys)):
        i = 0
        while i < len(polys[k]) and len(polys[k]) > 3:
            removed = polys[k][i].copy()
            polys[k] = np.delete(polys[k], i, axis=0)
            e = drawn_error(polys, alpha)
            if e <= best + NOISE / 3:
                best = min(best, e)
            else:
                polys[k] = np.insert(polys[k], i, removed, axis=0)
                i += 1


def corners(sides):
    out = []
    for i in range(len(sides)):
        meet = intersect(sides[i - 1], sides[i])
        fallback = (sides[i - 1].b + sides[i].a) / 2
        out.append(meet if meet is not None and np.hypot(*(meet - fallback)) < 3 else fallback)
    return np.array(out)


def misfit(outlines, alpha):
    """How far the outlines, drawn at the original size, are from the original: the sum of squared differences."""
    polys = [corners(sides) for sides in outlines]
    drawn = render(polys, alpha.shape[1], alpha.shape[0], 1, 16).astype(np.float32) / 255
    return float(((drawn - alpha) ** 2).sum())


def refine(outlines, alpha):
    """Against the pixels drawn whole, corners and all: each short side left out where the glyph does as well without
    it (the rounding of a corner, not a side of the glyph), then each side's line nudged while that helps."""
    best = misfit(outlines, alpha)
    changed = True
    while changed:
        changed = False
        for sides in outlines:
            if len(sides) <= 3:
                continue
            pts = corners(sides)
            for i in range(len(sides)):
                length = float(np.hypot(*(pts[(i + 1) % len(sides)] - pts[i])))
                if length >= 2.2:
                    continue
                removed = sides.pop(i)
                e = misfit(outlines, alpha)
                if e <= best + 0.1:
                    best = min(best, e)
                    changed = True
                    break
                sides.insert(i, removed)
            if changed:
                break
    # a free side the pixels allow to be level or upright (with the slant) is: the font's sides are, but where diagonal
    for sides in outlines:
        for side in sides:
            length = float(np.hypot(*(side.b - side.a)))
            if side.fixed is not None or length >= 6:   # a long diagonal is one
                continue
            old = (side.p.copy(), side.u.copy())
            trials = []
            for v in DIRECTIONS:
                v = v if np.dot(v, side.u) > 0 else -v
                side.u = v
                normal = np.array([-v[1], v[0]])
                for shift in np.linspace(-0.6, 0.6, 13):
                    side.p = old[0] + shift * normal
                    trials.append((misfit(outlines, alpha), side.p.copy(), v))
            e, p, v = min(trials, key=lambda t: t[0])
            if e <= best + 0.15 * max(length, 1):
                side.p, side.u, side.fixed = p, v, v
                best = min(best, e)
            else:
                side.p, side.u = old
    for step in (0.2, 0.08, 0.03, 0.01):
        improved = True
        while improved:
            improved = False
            for sides in outlines:
                for side in sides:
                    normal = np.array([-side.u[1], side.u[0]])
                    moves = [('p', normal * step), ('p', -normal * step)]
                    if side.fixed is None:
                        moves += [('u', step * 0.05), ('u', -step * 0.05)]
                    for kind, delta in moves:
                        old = (side.p.copy(), side.u.copy())
                        if kind == 'p':
                            side.p = side.p + delta
                        else:
                            c, s = np.cos(delta), np.sin(delta)
                            side.u = np.array([c * side.u[0] - s * side.u[1], s * side.u[0] + c * side.u[1]])
                        e = misfit(outlines, alpha)
                        if e < best - 1e-6:
                            best = e
                            improved = True
                        else:
                            side.p, side.u = old


def render(polys, width, height, scale, supersample=SUPER):
    """The polygons filled (even-odd, so holes are holes) with anti-aliasing at scale: coverage 0..255."""
    k = scale * supersample
    big = np.zeros((height * k, width * k), bool)
    for poly in polys:
        layer = Image.new('1', (big.shape[1], big.shape[0]), 0)
        ImageDraw.Draw(layer).polygon([(x * k, y * k) for x, y in poly], fill=1)
        big ^= np.asarray(layer, bool)
    return np.asarray(Image.fromarray(big.astype(np.uint8) * 255).resize((width * scale, height * scale), Image.BOX))


def cells(alpha):
    for row in range(ROWS):
        for col in range(COLS):
            x0, y0 = col * CELL_W, row * CELL_H
            cell = alpha[y0:y0 + CELL_H, x0:x0 + CELL_W]
            if cell.max() > 0:
                yield row, col, x0, y0, cell


def slant(alphas):
    """The font's italic, dx/dy of its upright sides: the length-weighted median over every glyph."""
    ratios, weights = [], []
    for alpha in alphas:
        for *_, cell in cells(alpha):
            for poly in rough(np.pad(cell, PAD)):
                poly = simplify(poly, 0.45)
                for dx, dy in np.roll(poly, -1, axis=0) - poly:
                    if abs(dy) > 4 and abs(dx) < abs(dy) * 0.4:
                        ratios.append(dx / dy)
                        weights.append(abs(dy))
    order = np.argsort(ratios)
    total = np.cumsum(np.array(weights)[order])
    return float(np.array(ratios)[order][np.searchsorted(total, total[-1] / 2)])


def glyph(job):
    """One glyph rebuilt (in a worker): its polygons, drawn SCALE times larger, and its error against the original."""
    number, row, col, cell, scale, directions, degrees = job
    DIRECTIONS[:] = directions
    curved = (number, row, col) in CURVED
    ring = (number, row, col) in RINGED
    polys = rebuild(cell, directions, degrees, curved, ring=ring)
    if not curved and not ring:
        # thin strokes and crossings ($ & @ #) come out better from the sharp outline itself: that, where it is
        # clearly nearer the pixels
        direct = rebuild(cell, directions, degrees, direct=True)
        fitted_error = drawn_error([q + PAD for q in polys], np.pad(cell, PAD))
        if fitted_error / cell.size > 0.0025 and drawn_error([q + PAD for q in direct], np.pad(cell, PAD)) < fitted_error * 0.7:
            polys = direct
    small = render(polys, CELL_W, CELL_H, 1, 16).astype(np.float32) / 255
    return render(polys, CELL_W, CELL_H, scale), float(np.abs(small - cell).mean())


def page(alpha, scale, directions, degrees, number=0, pool=None):
    """The HD page, and each glyph's error: the rebuilt glyph drawn at the original size against the original."""
    out = np.zeros((alpha.shape[0] * scale, alpha.shape[1] * scale), np.uint8)
    found = list(cells(alpha))
    jobs = [(number, row, col, cell, scale, directions, degrees) for row, col, _, _, cell in found]
    results = pool.map(glyph, jobs) if pool else map(glyph, jobs)
    errors = []
    for (row, col, x0, y0, _), (drawn, error) in zip(found, results):
        out[y0 * scale:(y0 + CELL_H) * scale, x0 * scale:(x0 + CELL_W) * scale] = drawn
        errors.append((error, row, col))
    rgba = np.zeros(out.shape + (4,), np.uint8)
    rgba[..., :3] = 255
    rgba[..., 3] = out
    return Image.fromarray(rgba, 'RGBA'), errors


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('--scale', type=int, default=8)
    a.add_argument('--snap', type=float, default=8, help="degrees within which a side keeps the font's directions")
    a.add_argument('--dump', default=str(ROOT / 'texdump'))
    a.add_argument('--out', default=str(ROOT / 'hd'))
    a.add_argument('--check', help='also save each page, original | rebuilt, as <name>-<n>.png')
    args = a.parse_args()
    out = Path(args.out)
    out.mkdir(exist_ok=True)
    sources = []
    for hash in PAGES:
        source = next(Path(args.dump).glob(f'{hash}_*.png'), None)
        if not source:
            raise SystemExit(f'{hash} is not in {args.dump}: run the game with JSRF_TEXDUMP=1 where text shows')
        sources.append(source)
    alphas = [np.asarray(Image.open(s).convert('RGBA'))[..., 3].astype(np.float32) / 255 for s in sources]
    italic = slant(alphas)
    upright = np.array([italic, 1.0]) / np.hypot(italic, 1.0)
    directions = [np.array([1.0, 0.0]), upright]
    DIRECTIONS[:] = directions
    print(f'slant {italic:.4f} ({np.degrees(np.arctan(italic)):.2f} degrees)')
    pool = ProcessPoolExecutor()
    for i, (hash, source, alpha) in enumerate(zip(PAGES, sources, alphas)):
        hd, errors = page(alpha, args.scale, directions, args.snap, i, pool)
        hd.save(out / f'{hash}_font{i}.png')
        errors.sort(reverse=True)
        print(f'{out / f"{hash}_font{i}.png"}: {hd.width}x{hd.height}, mean error {np.mean([e[0] for e in errors]):.4f}, '
              'worst ' + ', '.join(f'r{r}c{c} {e:.3f}' for e, r, c in errors[:5]))
        if args.check:
            original = Image.open(source).convert('RGBA').resize(hd.size, Image.NEAREST)
            side = Image.new('RGB', (hd.width * 2, hd.height), (20, 20, 90))
            side.paste(original, (0, 0), original)
            side.paste(hd, (hd.width, 0), hd)
            path = Path(args.check)
            side.save(path.with_name(f'{path.stem}-{i}{path.suffix}'))


if __name__ == '__main__':
    main()
