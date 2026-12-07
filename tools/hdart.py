"""hdart.py: the game's 2D art redrawn as outlines, for the hd folder (the text font has its own: hdglyphs.py).

A sheet (hdhud.py, ...) is a dumped texture and its elements. An element is a box of the texture, in its pixels, and
a function that draws what is in the box: layers, bottom first, each a paint (a colour, or a function of x and y) and
shapes, ('+' or '-', polygon), filled in order. The numbers an element is drawn with are variables, v('name', start):
fitting moves them, one at a time, while the drawing, shrunk to the original's size, gets nearer the original's
pixels, and the fitted values are kept in the sheet's .json beside it. A name starting with '/' is shared by every
element that uses it (a row of digits' top and bottom, the width of their outline), so they are fitted together and
stay the same. What has no element yet is the original, enlarged.

    python tools/hdhud.py --trace 0 0 26 28            the outlines of a part, as numbers to start a drawing from
    python tools/hdhud.py --fit big0 big1 --compare out.png
    python tools/hdhud.py --build hd
"""
import argparse
import json
import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from shapely.geometry import Polygon, LineString
from shapely.ops import unary_union

ROOT = Path(__file__).resolve().parent.parent


# ---- shapes: polygons as lists of (x, y) ---------------------------------------------------------------------------

def box(x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def curve(outline, steps=16):
    """TrueType's outline as a polygon: points (x, y) or (x, y, on); a point off the outline (on = 0) and the points
    on either side of it are a quadratic curve, and two off points in a row have an on point halfway between."""
    pts = [p if len(p) == 3 else (p[0], p[1], 1) for p in outline]
    full = []
    for i, a in enumerate(pts):
        full.append(a)
        b = pts[(i + 1) % len(pts)]
        if not a[2] and not b[2]:
            full.append(((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, 1))
    while not full[0][2]:
        full = full[1:] + full[:1]
    out, i, n = [], 0, len(full)
    while i < n:
        p, q = full[i], full[(i + 1) % n]
        if q[2]:
            out.append(p[:2])
            i += 1
            continue
        r = full[(i + 2) % n]
        for k in range(steps):
            t = k / steps
            out.append(((1 - t) ** 2 * p[0] + 2 * t * (1 - t) * q[0] + t * t * r[0],
                        (1 - t) ** 2 * p[1] + 2 * t * (1 - t) * q[1] + t * t * r[1]))
        i += 2
    return out


def rounded(points, r, steps=10, inner=None):
    """The polygon with each corner cut by an arc of radius r (a number, or one for each corner; 0 leaves it sharp).
    The radius is made smaller where the sides are too short for it. inner: the radius of the corners that point
    into the polygon, where it is not r (0: they stay sharp)."""
    n = len(points)
    radii = list(r) if isinstance(r, (list, tuple)) else [r] * n
    if inner is not None:
        area = sum(points[i - 1][0] * points[i][1] - points[i][0] * points[i - 1][1] for i in range(n))
        for i in range(n):
            p0, p, p1 = points[i - 1], points[i], points[(i + 1) % n]
            turn = (p[0] - p0[0]) * (p1[1] - p[1]) - (p[1] - p0[1]) * (p1[0] - p[0])
            if turn * area < 0:
                radii[i] = inner
    out = []
    for i in range(n):
        p0, p, p1 = points[i - 1], points[i], points[(i + 1) % n]
        rad = radii[i]
        a = (p0[0] - p[0], p0[1] - p[1])
        b = (p1[0] - p[0], p1[1] - p[1])
        la, lb = math.hypot(*a), math.hypot(*b)
        if rad <= 0 or la == 0 or lb == 0:
            out.append((p[0], p[1]))
            continue
        a, b = (a[0] / la, a[1] / la), (b[0] / lb, b[1] / lb)
        cos = max(-1.0, min(1.0, a[0] * b[0] + a[1] * b[1]))
        half = math.acos(cos) / 2
        if half < 1e-3 or abs(half - math.pi / 2) < 1e-4:
            out.append((p[0], p[1]))
            continue
        cut = rad / math.tan(half)
        limit = min(la, lb) / 2
        if cut > limit:
            cut, rad = limit, limit * math.tan(half)
        centre_d = rad / math.sin(half)
        bis = (a[0] + b[0], a[1] + b[1])
        lbis = math.hypot(*bis)
        c = (p[0] + bis[0] / lbis * centre_d, p[1] + bis[1] / lbis * centre_d)
        s = (p[0] + a[0] * cut, p[1] + a[1] * cut)
        e = (p[0] + b[0] * cut, p[1] + b[1] * cut)
        a0 = math.atan2(s[1] - c[1], s[0] - c[0])
        a1 = math.atan2(e[1] - c[1], e[0] - c[0])
        d = a1 - a0
        while d > math.pi:
            d -= 2 * math.pi
        while d < -math.pi:
            d += 2 * math.pi
        for k in range(steps + 1):
            t = a0 + d * k / steps
            out.append((c[0] + rad * math.cos(t), c[1] + rad * math.sin(t)))
    return out


def smooth(points, steps=8):
    """A closed curve through the points (Catmull-Rom). A point with a third value that is true is a corner: the
    curve stops and starts again there, so the sides next to it leave it as they come."""
    pts = [(p[0], p[1], len(p) > 2 and bool(p[2])) for p in points]
    n = len(pts)
    out = []
    for i in range(n):
        p0, p1, p2, p3 = pts[i - 1], pts[i], pts[(i + 1) % n], pts[(i + 2) % n]
        if p1[2]:
            p0 = (2 * p1[0] - p2[0], 2 * p1[1] - p2[1])
        if p2[2]:
            p3 = (2 * p2[0] - p1[0], 2 * p2[1] - p1[1])
        if p1[2] and p2[2]:
            out.append(p1[:2])
            continue
        for k in range(steps):
            t = k / steps
            out.append(tuple(0.5 * ((2 * p1[j]) + (-p0[j] + p2[j]) * t + (2 * p0[j] - 5 * p1[j] + 4 * p2[j] - p3[j]) * t * t
                                    + (-p0[j] + 3 * p1[j] - 3 * p2[j] + p3[j]) * t ** 3) for j in (0, 1)))
    return out


def fillet(points, r, steps=10):
    """An open path with each corner between its ends rounded: the corner cut r back along both sides (half a side
    at most) and a curve through it. Points (x, y) or (x, y, True) for a corner to leave hard."""
    out = [tuple(points[0][:2])]
    for i in range(1, len(points) - 1):
        a, b, c = points[i - 1], points[i], points[i + 1]
        if len(b) > 2 and b[2] or r <= 0:
            out.append(tuple(b[:2]))
            continue
        la, lc = math.hypot(a[0] - b[0], a[1] - b[1]), math.hypot(c[0] - b[0], c[1] - b[1])
        da, dc = min(r, la / 2) / la, min(r, lc / 2) / lc
        p, q = (b[0] + (a[0] - b[0]) * da, b[1] + (a[1] - b[1]) * da), (b[0] + (c[0] - b[0]) * dc, b[1] + (c[1] - b[1]) * dc)
        for k in range(steps + 1):
            t = k / steps
            out.append(((1 - t) ** 2 * p[0] + 2 * t * (1 - t) * b[0] + t * t * q[0],
                        (1 - t) ** 2 * p[1] + 2 * t * (1 - t) * b[1] + t * t * q[1]))
    out.append(tuple(points[-1][:2]))
    return out


def rbox(x0, y0, x1, y1, r):
    return rounded(box(x0, y0, x1, y1), r)


def ellipse(cx, cy, rx, ry=None, steps=64, turn=0.0):
    ry = rx if ry is None else ry
    c, s = math.cos(turn), math.sin(turn)
    out = []
    for k in range(steps):
        t = 2 * math.pi * k / steps
        x, y = rx * math.cos(t), ry * math.sin(t)
        out.append((cx + x * c - y * s, cy + x * s + y * c))
    return out


def arc(cx, cy, r, a0, a1, steps=24):
    """Points along a circle from angle a0 to a1, in degrees, clockwise on the screen as the angle grows."""
    return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * k / steps)),
             cy + r * math.sin(math.radians(a0 + (a1 - a0) * k / steps))) for k in range(steps + 1)]


def moved(points, dx=0.0, dy=0.0):
    return [(x + dx, y + dy) for x, y in points]


def sheared(points, k, y0):
    """Leaning right by k for each pixel above y0."""
    return [(x - k * (y - y0), y) for x, y in points]


def turned(points, degrees, cx, cy):
    c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
    return [(cx + (x - cx) * c - (y - cy) * s, cy + (x - cx) * s + (y - cy) * c) for x, y in points]


def mirrored(points, cx):
    return [(2 * cx - x, y) for x, y in points][::-1]


def geom(shapes):
    """Shapes, filled in order, as one shapely geometry."""
    g = Polygon()
    for sign, pts in shapes:
        p = Polygon(pts)
        if not p.is_valid:
            p = p.buffer(0)
        g = g.union(p) if sign == '+' else g.difference(p)
    return g


def shapes_of(g):
    out = []
    for p in getattr(g, 'geoms', [g]):
        if p.is_empty or p.geom_type != 'Polygon':
            continue
        out.append(('+', list(p.exterior.coords)[:-1]))
        out += [('-', list(i.coords)[:-1]) for i in p.interiors]
    return out


def outset(shapes, d, join='round'):
    """The shapes grown by d all round (shrunk if d is negative); join: 'round', 'mitre' or 'bevel' corners."""
    return shapes_of(geom(shapes).buffer(d, join_style=join, quad_segs=8, mitre_limit=5.0))


def stroke(points, width, closed=False, join='round', cap='round'):
    """A line of the given width along the points."""
    line = LineString(list(points) + ([points[0]] if closed else []))
    return shapes_of(line.buffer(width / 2, join_style=join, cap_style='flat' if closed else cap, quad_segs=8))


def plus(*polygons):
    return [('+', p) for p in polygons]


def minus(*polygons):
    return [('-', p) for p in polygons]


# ---- drawing --------------------------------------------------------------------------------------------------------

def coverage(pts, x0, y0, w, h, k, ss):
    """How much of each pixel a polygon covers: (h * k, w * k), 0..1. Exact along each line, ss lines to a pixel
    (the lines through the middles of the pixel's ss slices), so that no side gains or loses anything."""
    p = (np.asarray(pts, np.float64) - (x0, y0)) * k
    a, b = p, np.roll(p, -1, 0)
    W, H = w * k, h * k
    ys = (np.arange(H * ss) + 0.5) / ss
    lo, hi = np.minimum(a[:, 1], b[:, 1]), np.maximum(a[:, 1], b[:, 1])
    rows, edges = np.nonzero((ys[:, None] >= lo[None, :]) & (ys[:, None] < hi[None, :]))
    if not len(rows):
        return np.zeros((H, W), np.float32)
    ea, eb = a[edges], b[edges]
    x = ea[:, 0] + (ys[rows] - ea[:, 1]) / (eb[:, 1] - ea[:, 1]) * (eb[:, 0] - ea[:, 0])
    way = np.sign(eb[:, 1] - ea[:, 1])
    x = np.clip(x, 0, W)
    left = np.floor(x).astype(np.int64)
    part = x - left
    d = np.zeros((H * ss, W + 2))
    np.add.at(d, (rows, left), way * (1 - part))       # what is to the right of x is inside (or outside): the pixel x is in, its part
    np.add.at(d, (rows, left + 1), way * part)         # and every pixel after it, whole
    return np.abs(np.cumsum(d, 1)[:, :W]).clip(0, 1).reshape(H, ss, W).mean(1).astype(np.float32)


def mask(shapes, bx, scale, ss):
    """The shapes' coverage, 0..1, of the box bx at scale pixels to the texture's one. The shapes are made one
    outline first, so that where two meet or overlap there is neither a seam nor an edge counted twice."""
    x0, y0, x1, y1 = bx
    out = np.zeros(((y1 - y0) * scale, (x1 - x0) * scale), np.float32)
    g = geom(shapes)
    for poly in getattr(g, 'geoms', [g]):
        if poly.is_empty or poly.geom_type != 'Polygon':
            continue
        out += coverage(list(poly.exterior.coords)[:-1], x0, y0, x1 - x0, y1 - y0, scale, ss)
        for hole in poly.interiors:
            out -= coverage(list(hole.coords)[:-1], x0, y0, x1 - x0, y1 - y0, scale, ss)
    return out.clip(0, 1)


def paint(layers, bx, scale, ss):
    """The layers over nothing: (h, w, 4) with the colour multiplied by alpha, 0..1."""
    x0, y0, x1, y1 = bx
    h, w = (y1 - y0) * scale, (x1 - x0) * scale
    out = np.zeros((h, w, 4), np.float32)
    grid = None
    for colour, shapes in layers:
        m = mask(shapes, bx, scale, ss)[..., None]
        if callable(colour):
            if grid is None:
                ys, xs = np.mgrid[0:h, 0:w]
                grid = (x0 + (xs + 0.5) / scale, y0 + (ys + 0.5) / scale)
            c = np.asarray(colour(*grid), np.float32)
        else:
            c = np.asarray(colour, np.float32) / 255
        if c.shape[-1] == 3:
            c = np.concatenate([c, np.ones(c.shape[:-1] + (1,), np.float32)], -1)
        a = c[..., 3:4] * m
        out = out * (1 - a) + np.concatenate([np.broadcast_to(c[..., :3], a.shape[:-1] + (3,)) * a, a], -1)
    return out


def premultiplied(pixels):
    p = pixels.astype(np.float32) / 255
    p[..., :3] *= p[..., 3:4]
    return p


def straight(p):
    """Premultiplied 0..1 to RGBA bytes."""
    a = p[..., 3:4]
    rgb = np.where(a > 1e-6, p[..., :3] / np.maximum(a, 1e-6), 0)
    return (np.concatenate([rgb, a], -1).clip(0, 1) * 255 + 0.5).astype(np.uint8)


def spread(rgba, rounds=48):
    """Clear pixels given the colour of the nearest drawn ones, so that an edge blends with its own colour."""
    rgb = rgba[..., :3].astype(np.float32)
    known = rgba[..., 3] > 0
    for _ in range(rounds):
        if known.all():
            break
        total = np.zeros_like(rgb)
        count = np.zeros(known.shape, np.float32)
        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0)):
            total += np.roll(rgb * known[..., None], (dy, dx), (0, 1))
            count += np.roll(known, (dy, dx), (0, 1))
        new = ~known & (count > 0)
        rgb[new] = total[new] / count[new][:, None]
        known = known | new
    out = rgba.copy()
    out[..., :3] = (rgb + 0.5).clip(0, 255).astype(np.uint8)
    return out


# ---- variables ------------------------------------------------------------------------------------------------------

class Vars:
    """v('name', start): the fitted value of the element's variable, or start. '/name' is shared between elements."""

    def __init__(self, values, element):
        self.values, self.element, self.used = values, element, {}

    def __call__(self, name, start):
        key = name if name.startswith('/') else f'{self.element}.{name}'
        self.used[key] = start
        return self.values.get(key, start)


class Sheet:
    def __init__(self, texture, values_path, scale=8):
        self.texture, self.scale = texture, scale
        self.values_path = Path(values_path)
        self.values = json.loads(self.values_path.read_text()) if self.values_path.exists() else {}
        self.elements = {}          # name -> (box, function)
        self.pixels = np.asarray(Image.open(next((ROOT / 'texdump').glob(f'{texture}*.png'))).convert('RGBA'))
        self.target = premultiplied(self.pixels)

    def element(self, *bx):
        def add(fn):
            self.elements[fn.__name__] = (bx, fn)
            return fn
        return add

    def layers(self, name, values=None):
        bx, fn = self.elements[name]
        v = Vars(self.values if values is None else values, name)
        return fn(v), v.used

    def asis(self, name, *bx):
        """An element that is the original's pixels, each a square: for what is made of level and upright edges
        (bars, boxes, dotted lines), where that is the drawing."""
        self.elements[name] = (bx, lambda v: 'pixels')

    def draw(self, name, scale, ss, values=None):
        layers = self.layers(name, values)[0]
        if isinstance(layers, str):
            x0, y0, x1, y1 = self.elements[name][0]
            return self.target[y0:y1, x0:x1].repeat(scale, 0).repeat(scale, 1)
        return paint(layers, self.elements[name][0], scale, ss)

    def error(self, name, values=None):
        x0, y0, x1, y1 = self.elements[name][0]
        d = self.draw(name, 1, 8, values) - self.target[y0:y1, x0:x1]
        return float((d[..., 3] ** 2).sum() + 0.5 * (d[..., :3] ** 2).sum() / 3)

    def fit(self, names, only=None, steps=(0.25, 0.1, 0.04, 0.015), log=True):
        """Each variable of the named elements moved a step at a time while the elements it draws get nearer the
        original. only: the variables to move, by the start of their names."""
        values = dict(self.values)
        users = {}
        for n in names:
            for key, start in self.layers(n, values)[1].items():
                values.setdefault(key, start)
                users.setdefault(key, []).append(n)
        keys = [k for k in users if only is None or any(k.startswith(o) or k.split('.', 1)[-1].startswith(o) for o in only)]
        errors = {n: self.error(n, values) for n in names}
        before = sum(errors.values())
        for step in steps:
            improved = True
            while improved:
                improved = False
                for key in keys:
                    for sign in (1, -1):
                        old = values[key]
                        values[key] = old + sign * step
                        try:
                            new = {n: self.error(n, values) for n in users[key]}
                        except Exception:
                            new = None
                        if new and sum(new.values()) < sum(errors[n] for n in users[key]) - 1e-7:
                            errors.update(new)
                            improved = True
                            break
                        values[key] = old
        for key in keys:
            self.values[key] = round(values[key], 3)
        self.values_path.write_text(json.dumps(dict(sorted(self.values.items())), indent=0))
        if log:
            for n in names:
                x0, y0, x1, y1 = self.elements[n][0]
                print(f'{n}: error {errors[n] / ((x1 - x0) * (y1 - y0)):.5f} per pixel')
            print(f'total {before:.3f} -> {sum(errors.values()):.3f}')
        return errors

    # ---- pictures ----

    def compare(self, names, path, k=16, ground=(30, 90, 30)):
        """For each element: the original, the drawing shrunk to the original's size, and the drawing."""
        rows = []
        g = np.array(ground, np.float32) / 255
        def over(p):
            return Image.fromarray(((p[..., :3] + g * (1 - p[..., 3:4])).clip(0, 1) * 255).astype(np.uint8))
        for n in names:
            x0, y0, x1, y1 = self.elements[n][0]
            size = ((x1 - x0) * k, (y1 - y0) * k)
            rows.append([over(self.target[y0:y1, x0:x1]).resize(size, Image.NEAREST),
                         over(self.draw(n, 1, 8)).resize(size, Image.NEAREST),
                         over(self.draw(n, k, 3))])
        gap = 8
        width = max(sum(t.size[0] + gap for t in r) for r in rows) + gap
        out = Image.new('RGB', (width, sum(r[0].size[1] + gap for r in rows) + gap), (70, 0, 0))
        y = gap
        for r in rows:
            x = gap
            for t in r:
                out.paste(t, (x, y))
                x += t.size[0] + gap
            y += r[0].size[1] + gap
        out.save(path)

    def build(self, out_dir=None, scale=None, only=None):
        """The whole texture at scale times its size: the original enlarged, each element drawn over its box."""
        scale = scale or self.scale
        h, w = self.pixels.shape[:2]
        big = Image.fromarray(self.pixels).resize((w * scale, h * scale), Image.BILINEAR)
        out = np.asarray(big).copy()
        for n, (bx, _) in self.elements.items():
            if only and n not in only:
                continue
            x0, y0, x1, y1 = bx
            out[y0 * scale:y1 * scale, x0 * scale:x1 * scale] = straight(self.draw(n, scale, 4))
        out = spread(out)
        if out_dir:
            path = Path(out_dir) / f'{self.texture}.png'
            Image.fromarray(out).save(path)
            print(path)
        return out

    # ---- tracing: where to start a drawing from ----

    def trace(self, bx, between=None, tolerance=0.3, level=0.5):
        """The outlines in a box as polygons of few points. The alpha's, or with between=(colour a, colour b), the
        edge between two colours."""
        x0, y0, x1, y1 = bx
        part = self.pixels[y0:y1, x0:x1].astype(np.float32)
        if between:
            a, b = (np.array(c, np.float32) for c in between)
            field = ((part[..., :3] - a) @ (b - a) / ((b - a) @ (b - a))).clip(0, 1) * (part[..., 3] / 255)
        else:
            field = part[..., 3] / 255
        for loop in contours(field, level):
            loop = simplify(loop, tolerance)
            if len(loop) >= 3:
                print('[' + ', '.join(f'({x + x0:.1f}, {y + y0:.1f})' for x, y in loop) + '],')

    def main(self):
        ap = argparse.ArgumentParser()
        ap.add_argument('--trace', nargs=4, type=int, metavar=('X0', 'Y0', 'X1', 'Y1'))
        ap.add_argument('--between', nargs=6, type=int, help='with --trace: two colours, the edge between them')
        ap.add_argument('--tolerance', type=float, default=0.3)
        ap.add_argument('--fit', nargs='*', help='fit these elements (all, if none are named); a name ending in * is every element starting so')
        ap.add_argument('--only', nargs='*', help='with --fit: move only the variables starting so')
        ap.add_argument('--together', action='store_true', help='with --fit: fit the elements as one (for shared variables)')
        ap.add_argument('--compare', help='a picture of the elements: original, drawing at its size, drawing')
        ap.add_argument('--k', type=int, default=16)
        ap.add_argument('--build', help='write the texture into this folder')
        ap.add_argument('--scale', type=int)
        ap.add_argument('names', nargs='*')
        a = ap.parse_args()
        def expand(names):
            out = []
            for n in names:
                out += [e for e in self.elements if e.startswith(n[:-1])] if n.endswith('*') else [n]
            return out
        if a.trace:
            self.trace(a.trace, (a.between[:3], a.between[3:]) if a.between else None, a.tolerance)
        if a.fit is not None:
            names = expand(a.fit) or list(self.elements)
            if a.together:
                self.fit(names, a.only)
            else:
                from concurrent.futures import ProcessPoolExecutor
                shared = any(k.startswith('/') for n in names for k in self.layers(n)[1])
                if shared or len(names) < 3:
                    self.fit(names, a.only)
                else:
                    for n in names:
                        self.fit([n], a.only)
        names = expand(a.names or a.fit or []) or list(self.elements)
        if a.compare:
            self.compare(names, a.compare, a.k)
        if a.build:
            self.build(a.build, a.scale)


# ---- contours -------------------------------------------------------------------------------------------------------

def contours(field, level=0.5):
    """Marching squares: the closed lines where the field, a value at each pixel's centre, crosses the level."""
    f = np.pad(field, 1) - level
    h, w = f.shape
    def cross(p, q, fp, fq):
        t = fp / (fp - fq)
        return (p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t)
    segments = {}
    for y in range(h - 1):
        for x in range(w - 1):
            v = (f[y, x], f[y, x + 1], f[y + 1, x + 1], f[y + 1, x])
            code = sum(1 << i for i in range(4) if v[i] > 0)
            if code in (0, 15):
                continue
            c = ((x, y), (x + 1, y), (x + 1, y + 1), (x, y + 1))
            def edge(i):   # the crossing on the side from corner i to corner i + 1, and a key for it
                j = (i + 1) % 4
                key = (min(c[i], c[j]), max(c[i], c[j]))
                return key, cross(c[i], c[j], v[i], v[j])
            # pairs of sides (from, to) with the inside on the left
            table = {1: [(3, 0)], 2: [(0, 1)], 3: [(3, 1)], 4: [(1, 2)], 5: [(3, 0), (1, 2)], 6: [(0, 2)],
                     7: [(3, 2)], 8: [(2, 3)], 9: [(2, 0)], 10: [(0, 1), (2, 3)], 11: [(2, 1)], 12: [(1, 3)],
                     13: [(1, 0)], 14: [(0, 3)]}
            for a, b in table[code]:
                (ka, pa), (kb, pb) = edge(a), edge(b)
                segments[ka] = (kb, pa)
    loops = []
    while segments:
        start = next(iter(segments))
        key, loop = start, []
        while key in segments:
            nxt, p = segments.pop(key)
            loop.append((p[0] - 0.5, p[1] - 0.5))   # the padding's pixel and the centre's half
            key = nxt
        loops.append(loop)
    return loops


def simplify(loop, tolerance):
    """Douglas-Peucker on a closed line."""
    pts = np.array(loop)
    if len(pts) < 4:
        return loop
    i0 = 0
    i1 = int(np.argmax(((pts - pts[i0]) ** 2).sum(1)))
    def dp(seg):
        if len(seg) < 3:
            return list(seg[:-1])
        a, b = seg[0], seg[-1]
        d = b - a
        n = np.hypot(*d)
        dist = np.abs(d[0] * (seg[:, 1] - a[1]) - d[1] * (seg[:, 0] - a[0])) / n if n else np.hypot(*(seg - a).T)
        i = int(np.argmax(dist))
        if dist[i] <= tolerance:
            return [a]
        return dp(seg[:i + 1]) + dp(seg[i:])
    out = dp(pts[i0:i1 + 1]) + dp(np.vstack([pts[i1:], pts[:1]]))
    return [(float(x), float(y)) for x, y in out]
