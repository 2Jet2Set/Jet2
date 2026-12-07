"""hdmenu.py: the menu sheet (e49049ae7d050019, 512x512) redrawn for the hd folder; see hdart.py and hdhud.py.

    python tools/hdmenu.py --fit bubble
    python tools/hdmenu.py --compare out.png bubble
    python tools/hdmenu.py --build hd
"""
import math
import sys

import numpy as np
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from hdart import Sheet, box, plus, minus, stroke, ellipse, rbox, rounded, curve, fillet, sheared, smooth, mirrored  # noqa: E402,F401

S = Sheet('e49049ae7d050019', Path(__file__).with_suffix('.json'), scale=4)
element = S.element
WHITE, BLACK = (255, 255, 255), (0, 0, 0)


def free(v, points):
    """The points, each x and each y its own number to fit: for outlines of a few long straight sides."""
    return [(v(f'x{i}', x), v(f'y{i}', y)) for i, (x, y) in enumerate(points)]


# ---- the speech bubble: a white shape of straight sides, a black line round it drawn by hand (its width varies), a
# tail like a bolt ----
@element(0, 0, 512, 112)
def bubble(v):
    black = [(24, 21), (228, 3), (487, 21.5), (492.5, 79), (437, 83.5), (447.5, 87.5), (378, 109.8), (415.5, 89.5),
             (396, 84), (60, 90), (17.5, 76.5)]
    white = [(25.5, 22.5), (228, 5.5), (485, 23.5), (489, 76.5), (433, 81.5), (440, 87), (388, 105.5), (420, 88.3),
             (399, 82.3), (62, 87), (21, 74.5)]
    vb = lambda n, s: v('b' + n, s)
    vw = lambda n, s: v('w' + n, s)
    return [(BLACK, plus(free(vb, black))), (WHITE, plus(free(vw, white)))]


# ---- flat things and pixel art, kept as their pixels (squares): colour swatches, boxes, frames drawn on the grid ----
S.asis('blackbox', 0, 152, 50, 174)
S.asis('greybox', 88, 152, 162, 210)
S.asis('swatches', 90, 212, 162, 270)
S.asis('yesno', 4, 404, 66, 460)           # the two frames (their corners are steps); the letters are drawn below
S.asis('start_red', 40, 380, 108, 394)     # white blocks on red, on the grid
S.asis('boltbox', 40, 348, 66, 378)        # the yellow box; the bolt is drawn below

BLUE = (0, 93, 148)


# ---- SS S m L xL: blue strokes of one width with round turns, on a white box ----
def strokes(v, paths, group):
    """Each x a path uses is one number, each y one number for the whole group: level strokes stay level, upright
    ones upright, and the letters keep one top, middle and bottom."""
    r, w = v(f'/{group}.r', 1.6), v(f'/{group}.w', 2.3)
    out = []
    for path in paths:
        pts = [(v(f'x{x}', x), v(f'/{group}.y{y}', y)) + tuple(q) for x, y, *q in path]
        out += stroke(fillet(pts, r), w, join='round', cap='flat')
    return out


def size(name, x0, x1, paths):
    @element(x0, 153, x1, 186)
    def draw(v):
        return [(WHITE, plus(box(x0, 153, x1, 186))), (BLUE, strokes(v, paths, 'size'))]
    draw.__name__ = name
    S.elements[name] = S.elements.pop('draw')
    return draw


def s_path(dx):
    return [(177 + dx, 161.5), (170.8 + dx, 161.5), (170.8 + dx, 167.6), (181.5 + dx, 167.6), (181.5 + dx, 176.8), (166.5 + dx, 176.8)]


S.asis('sizebox', 161, 152, 324, 187)
size('size_ss', 162, 202, [s_path(0), s_path(12)])
size('size_s', 202, 226, [s_path(36)])
size('size_m', 226, 262, [[(232.5, 178), (235.6, 163.6), (243.8, 163.6), (241.2, 178)],
                          [(243.8, 163.6, True), (254.0, 163.6), (251.3, 178)]])
size('size_l', 264, 288, [[(273, 162.3), (270.5, 176.8), (281.5, 176.8)]])
size('size_xl', 290, 323, [[(296.5, 163.6), (300.5, 163.6, True), (306.5, 176.8, True), (320.5, 176.8)],
                           [(313, 163.6), (307.5, 163.6, True), (300.6, 176.8, True), (296, 176.8)],
                           [(312.5, 163.6), (310.3, 176.8)]])


# ---- the bar that fades: teal, a blue line round it, round at the left; its alpha falls evenly to nothing at the
# right (the original has sixteen levels of it, in bands: here it is smooth) ----
@element(162, 188, 340, 238)
def fadebar(v):
    x0, x1 = v('fade0', 203.0), v('fade1', 341.0)

    def fading(rgb):
        def colour(x, y):
            a = ((x1 - x) / (x1 - x0)).clip(0, 1)
            return np.stack([np.full_like(a, c / 255) for c in rgb] + [a], -1)
        return colour
    t, b, l, r = v('t', 191.0), v('b', 235.0), v('l', 164.0), v('rad', 5.0)
    w = 1.0     # the line is one pixel in the original
    outer = rounded([(l, t), (345, t), (345, b), (l, b)], r)
    inner = rounded([(l + w, t + w), (345, t + w), (345, b - w), (l + w, b - w)], max(r - w, 0.1))
    return [(fading((0, 93, 140)), plus(outer)), (fading((107, 195, 198)), plus(inner))]


# ---- L and R: a black letter on a dark grey square ----
GREY = (57, 60, 57)


@element(202, 239, 234, 271)
def button_l(v):
    l, t, b, w = v('l', 214.0), v('t', 247.0), v('b', 262.0), v('w', 2.6)
    return [(GREY, plus(box(203, 240, 233, 270))),
            (BLACK, plus([(l, t), (l + w, t), (l + w, b - w), (v('r', 223.0), b - w), (v('r', 223.0), b), (l, b)]))]


@element(241, 239, 273, 271)
def button_r(v):
    l, t, b, w = v('l', 251.0), v('t', 247.0), v('b', 262.0), v('w', 2.6)
    r, m = v('r', 261.5), v('m', 254.5)
    leg = [(v('lx', 256.5), m), (v('lx', 256.5) + w * 1.1, m), (v('fx', 259.5) + w * 1.1, b), (v('fx', 259.5), b)]
    return [(GREY, plus(box(242, 240, 272, 270))),
            (BLACK, plus(box(l, t, l + w, b), rounded([(l, t), (r, t), (r, m + w * 0.5), (l, m + w * 0.5)], v('rr', 1.5)), leg)
             + minus(box(l + w, t + w * 0.8, r - w, m - w * 0.3)))]


# ---- YES and NO: white letters on the black of their frames ----
INK = (8, 8, 8)


def letters(v, outlines, holes=()):
    """White letters: each x and each y an outline uses is one number (so a slit stays a level slit)."""
    r = v('r', 0.5)
    g = lambda o: [(v(f'x{x}', x), v(f'y{y}', y)) for x, y in o]
    return [sh for o in outlines for sh in plus(rounded(g(o), r, inner=0))] + [sh for o in holes for sh in minus(g(o))]


@element(10, 410, 60, 428)
def yes(v):
    y = [(12.2, 412.6), (16.2, 412.6), (19.2, 416.2), (22.3, 412.6), (26.2, 412.6), (21.2, 419), (21.2, 425.4), (17.3, 425.4), (17.3, 419)]
    e = [(30.6, 412.6), (39.7, 412.6), (39.7, 425.4), (26.0, 425.4), (26.0, 420.5)]
    s = [(47.6, 412.6), (56.6, 412.6), (56.6, 420.5), (52.3, 425.4), (42.6, 425.4), (42.6, 417.6)]
    slits = [box(33.5, 416.9, 40.5, 417.7), box(30.0, 421.4, 40.5, 422.2), box(49.5, 416.9, 57.5, 417.7), box(41.5, 421.4, 49.0, 422.2)]
    return [(INK, plus(box(10, 410, 60, 428))), (WHITE, letters(v, [y, e, s], slits))]


@element(10, 437, 60, 455)
def no(v):
    n = [(19, 439.4), (22.6, 439.4), (28.3, 446.8), (28.3, 439.4), (31.7, 439.4), (31.7, 452.6), (28.3, 452.6), (22.4, 445), (22.4, 452.6), (19, 452.6)]
    o = [(35.2, 439.4), (49.5, 439.4), (49.5, 452.6), (41, 452.6), (35.2, 446)]
    hole = [(39.5, 443.3), (45.6, 443.3), (45.6, 448.6), (43.5, 448.6)]
    return [(INK, plus(box(10, 437, 60, 455))), (WHITE, letters(v, [n, o], [hole]))]


# ---- START, black: level and upright strokes of one width, the R's leg a slope ----
@element(188, 492, 252, 508)
def start_dark(v):
    t, b, w = v('t', 494.7), v('b', 505.3), v('w', 2.3)
    m = v('m', 499.2)
    out = []

    def bx(x0, y0, x1, y1):
        out.extend(plus(box(x0, y0, x1, y1)))
    l, r = v('s.l', 191.0), v('s.r', 201.0)
    bx(l, t, r, t + w); bx(l, t, l + w, m + w); bx(l, m, r, m + w); bx(r - w, m, r, b); bx(l, b - w, r, b)
    l, r = v('t1.l', 202.5), v('t1.r', 212.5)
    bx(l, t, r, t + w); bx((l + r - w) / 2, t, (l + r + w) / 2, b)
    l, r = v('a.l', 214.5), v('a.r', 224.5)
    bx(l, t, r, t + w); bx(l, t, l + w, b); bx(r - w, t, r, b); bx(l, m, r, m + w)
    l, r = v('r.l', 227.0), v('r.r', 237.0)
    bx(l, t, r, t + w); bx(l, t, l + w, b); bx(r - w, t, r, m + w); bx(l, m, r, m + w)
    out.extend(plus([(v('r.lx', 230.5), m + w), (v('r.lx', 230.5) + w * 1.2, m + w), (r, b), (r - w * 1.2, b)]))
    l, r = v('t2.l', 239.0), v('t2.r', 249.0)
    bx(l, t, r, t + w); bx((l + r - w) / 2, t, (l + r + w) / 2, b)
    return [(BLACK, out)]


# ---- the no entry sign: a white disc, a red one in it, a white bar ----
@element(94, 284, 160, 348)
def noentry(v):
    cx, cy = v('cx', 127.0), v('cy', 316.0)
    return [(WHITE, plus(ellipse(cx, cy, v('ro', 31.0), steps=128))),
            ((189, 0, 0), plus(ellipse(cx, cy, v('ri', 27.0), steps=128))),
            (WHITE, plus(box(v('bl', 106.0), v('bt', 311.0), v('br', 148.0), v('bb', 319.0))))]


# ---- EXIT: letters of thin white strokes in a white frame, green turning to blue behind; placed on the pixels ----
def exit_ground(x, y):
    t = ((x - 40.0) / 39.0).clip(0, 1)
    return np.stack([np.full_like(t, 4 / 255), (166 + 8 * t) / 255, (48 + 138 * t) / 255], -1)


@element(38, 332, 82, 349)
def exit_sign(v):
    w = v('w', 1.5)
    t, b = 335.0, 346.0
    lines = plus(
        box(42, t, 42 + w, b), box(42, t, 50, t + w), box(42, 340.5 - w / 2, 50, 340.5 + w / 2), box(42, b - w, 50, b),   # E
        [(50.7, t), (50.7 + w * 1.3, t), (62.3, b), (62.3 - w * 1.3, b)], [(62.3 - w * 1.3, t), (62.3, t), (50.7 + w * 1.3, b), (50.7, b)],  # X
        box(62.5, t, 62.5 + w, b),                                                                                           # I
        box(67, t, 76, t + w), box(71.25 - w / 2, t, 71.25 + w / 2, b))                                                     # T
    return [(WHITE, plus(box(39, 333, 80, 348))), (exit_ground, plus(box(40, 334, 79, 347))), (WHITE, lines)]


# ---- the bolt in the yellow box: three slopes, a spur either side between them ----
@element(46, 353, 60, 373)
def bolt_sign(v):
    bolt = [(53.0, 355.0), (57.7, 355.0), (53.9, 360.3), (58.2, 360.3), (53.0, 365.3), (54.6, 365.3), (47.2, 372.0),
            (50.4, 366.8), (47.9, 366.8), (50.8, 362.7), (48.0, 362.7)]
    return [((255, 243, 0), plus(box(46, 353, 60, 373))), (BLACK, plus(free(v, bolt)))]


# ---- XBOX: grey strokes on green ----
S.asis('xbox_panel', 0, 282, 84, 332)       # the panel, its white frame and the four buttons under it, as they are


@element(3, 286, 73, 305)
def xbox(v):
    t, b, w = v('t', 289.7), v('b', 302.3), v('w', 2.5)
    m, r = v('m', 296.0), v('r', 1.2)

    def ring(l, rr):
        return plus(rounded([(l, t), (rr, t), (rr, b), (l, b)], r)) + minus(box(l + w, t + w, rr - w, b - w))
    x = lambda n, pts: [(v(f'{n}{i}', px), t if i < 2 else b) for i, px in enumerate(pts)]
    bl, br = v('bl', 22.7), v('br', 36.0)
    shapes = (plus(x('xa', (7.7, 10.7, 21.7, 18.6)), x('xb', (19.0, 22.2, 11.4, 8.3)))
              + ring(bl, br) + plus(box(bl - v('poke', 1.3), m - w / 2, br - v('waist', 1.0), m + w / 2))
              + ring(v('ol', 37.7), v('or', 52.6))
              + plus(x('xc', (53.6, 56.7, 69.4, 66.3)), x('xd', (64.7, 68.1, 57.4, 53.6))))
    return [((0, 221, 0), plus(box(3, 286, 73, 305))), ((99, 97, 99), shapes)]


# ---- the targets: discs and rings on flat squares ----
def disc(v, n, cx, cy, r):
    return ellipse(v(n + 'x', cx), v(n + 'y', cy), v(n + 'r', r), steps=96)


def target(name, bx, ground, draw):
    @element(*bx)
    def fn(v):
        return [(ground, plus(box(*bx)))] + draw(v)
    S.elements[name] = S.elements.pop('fn')


S.asis('targets', 70, 400, 198, 464)        # the squares and their seams as they are; the round things drawn over
LIME, OLIVE = (206, 255, 0), (148, 195, 0)


def rings(v):
    cx, cy = v('cx', 86.5), v('cy', 416.0)
    out = []
    for i, r in enumerate((12.6, 10.4, 7.6, 5.4)):
        out.append(((OLIVE, LIME)[i % 2], plus(ellipse(cx, cy, v(f'r{i}', r), steps=96))))
    return out


target('rings', (72, 402, 101, 431), LIME, rings)
target('green_disc', (104, 402, 133, 431), (0, 130, 156), lambda v: [((90, 235, 165), plus(disc(v, 'c', 118.0, 416.0, 11.3)))])
target('blue_dot', (135, 401, 165, 431), (24, 56, 140), lambda v: [
    ((0, 40, 107), plus(disc(v, 'o', 150.5, 416.5, 7.2))), ((90, 101, 198), plus(disc(v, 'c', 150.5, 416.5, 6.0)))])
target('blue_ring', (171, 405, 193, 427), (0, 40, 107), lambda v: [
    ((107, 105, 206), plus(disc(v, 'o', 181.5, 416.0, 9.4))), ((0, 40, 107), plus(disc(v, 'i', 181.5, 416.0, 4.8)))])


def pie(v):
    cx, cy, r = v('cx', 88.0), v('cy', 448.0), v('r', 10.0)
    q = lambda a0: [(cx, cy)] + [(cx + r * math.cos(math.radians(a)), cy + r * math.sin(math.radians(a)))
                                 for a in [a0 + 90 * i / 32 for i in range(33)]]
    return [((255, 235, 0), plus(q(180), q(0)))]


target('pie', (74, 434, 100, 462), BLACK, pie)
target('cyan_disc', (104, 434, 133, 463), (0, 130, 156), lambda v: [
    ((57, 255, 255), plus(disc(v, 'c', 118.0, 448.0, 11.3))), ((0, 130, 156), plus(disc(v, 'h', 116.5, 442.5, 4.0)))])


@element(72, 470, 172, 506)
def pool(v):
    return [((0, 97, 115), plus(ellipse(v('cx', 121.0), v('cy', 487.5), v('rx', 46.0), v('ry', 16.0), steps=160)))]


# ---- A and B: black leaning letters on green and red that darken to the lower right ----
def ground4(bx, c00, c10, c01, c11):
    x0, y0, x1, y1 = bx
    c = [np.array(k, np.float32) / 255 for k in (c00, c10, c01, c11)]

    def colour(x, y):
        tx, ty = ((x - x0) / (x1 - x0)).clip(0, 1)[..., None], ((y - y0) / (y1 - y0)).clip(0, 1)[..., None]
        return (c[0] * (1 - tx) + c[1] * tx) * (1 - ty) + (c[2] * (1 - tx) + c[3] * tx) * ty
    return colour


S.asis('ab_frame', 2, 458, 68, 494)


@element(4, 461, 33, 491)
def panel_a(v):
    out = [(18.6, 468.2), (23.2, 468.2), (25.5, 484), (21.6, 484), (21.2, 481.5), (16.8, 481.5), (15.6, 484), (11.6, 484)]
    hole = [(19.5, 472.5), (20.9, 472.5), (21.0, 478.2), (17.3, 478.2)]
    g = ground4((4, 461, 33, 491), (0, 219, 33), (0, 190, 28), (0, 190, 28), (0, 156, 24))
    return [(g, plus(box(4, 461, 33, 491))), (BLACK, plus(free(lambda n, q: v('o' + n, q), out)) + minus(free(lambda n, q: v('h' + n, q), hole)))]


@element(34, 461, 64, 491)
def panel_b(v):
    """Drawn upright, then leant: a stem and two bowls (the lower a little wider), a notch between them, two holes."""
    l, t, b, m = v('l', 42.0), v('t', 468.6), v('b', 484.0), v('m', 475.7)
    r1, r2, n = v('r1', 54.1), v('r2', 54.8), v('n', 53.3)
    hl = v('hl', 46.0)
    lean = lambda pts: sheared(pts, v('lean', 0.156), 484.0)
    out = fillet([(l, b), (l, t, True), (r1, t), (r1, m - v('nh', 1.1)), (n, m, True), (r2, m + v('nh', 1.1)), (r2, b), (l, b)], v('r', 0.8))
    h1 = box(hl, v('h1t', 471.4), v('h1r', 49.9), v('h1b', 474.4))
    h2 = box(hl, v('h2t', 476.9), v('h2r', 50.5), v('h2b', 480.7))
    g = ground4((34, 461, 64, 491), (255, 16, 16), (230, 8, 8), (220, 8, 8), (159, 0, 0))
    return [(g, plus(box(34, 461, 64, 491))), (BLACK, plus(lean(out)) + minus(lean(h1), lean(h2)))]


# ---- drawn on the grid, or noise: their pixels ----
S.asis('pad', 202, 280, 270, 380)           # the controller picture
S.asis('meter', 0, 332, 36, 404)
S.asis('tiles', 108, 352, 202, 398)
S.asis('cans', 202, 382, 240, 450)
S.asis('darksquare', 172, 466, 194, 488)


S.asis('noise_strip', 0, 110, 512, 152)
S.asis('noise_field', 272, 284, 512, 372)


# ---- the alien with headphones: one half drawn, the other its mirror ----
S.asis('alien_spike_l', 372, 202, 404, 220)     # the two aerials are blocks on the grid
S.asis('alien_spike_r', 479, 202, 512, 220)


@element(404, 178, 479, 260)
def alien(v):
    cx = v('cx', 441.5)
    half = lambda n, pts: [(cx + v(f'{n}x{i}', x), v(f'{n}y{i}', y)) + tuple(q) for i, (x, y, *q) in enumerate(pts)]
    both = lambda right: right + mirrored([q[:2] for q in right], cx)
    # the band: the outline's right half from the top's middle down to the foot, and the inside's
    top, ox, fx, fy = v('btop', 180.0), v('box', 22.5), v('bfx', 29.5), v('bfy', 203.0)
    it, ix, gx = v('bit', 187.0), v('bix', 18.5), v('bgx', 24.5)
    ro, ri = v('bro', 6.0), v('bri', 3.0)
    band = plus(rounded([(cx - fx, fy), (cx - ox, top), (cx + ox, top), (cx + fx, fy),
                         (cx + gx, fy), (cx + ix, it), (cx - ix, it), (cx - gx, fy)], [0, ro, ro, 0, 0, ri, ri, 0]))
    cups = ellipse(cx, v('cupy', 211.5), v('cuprx', 37.5), v('cupry', 12.0), steps=128)
    head = half('h', [(0, 196.0), (10.0, 196.6), (18.0, 201.0), (21.6, 209.0), (19.5, 218.0), (13.0, 225.5), (7.5, 231.0),
                      (4.5, 236.0), (3.3, 241.0), (3.3, 245.5), (4.6, 248.5, True), (11.5, 259.5, True)])
    left = [(2 * cx - x, y) + tuple(q) for x, y, *q in head[:0:-1]]
    head = smooth([head[0]] + head[1:] + left, 10)
    ex, ey = v('eyex', 13.0), v('eyey', 220.0)
    eye = lambda sgn: ellipse(cx + sgn * ex, ey, v('eyerx', 3.7), v('eyery', 6.4), steps=64, turn=sgn * v('eyeturn', 0.45))
    tx, ty, th = v('tx', 1.3), v('ty', 251.6), v('th', 3.2)
    tooth = [(cx + tx + 1.0, ty - th), (cx + tx + 1.0 + v('tw', 4.3), ty), (cx + tx + 1.0, ty + th)]
    bar = [(cx + tx, ty - th), (cx + tx + 1.0, ty - th), (cx + tx + 1.0, ty + th), (cx + tx, ty + th)]
    return [((0, 0, 0), band), ((148, 150, 148), plus(cups)), ((82, 85, 82), plus(head)),
            ((0, 0, 0), plus(eye(1), eye(-1))),
            ((192, 194, 192), plus(bar, mirrored(bar, cx))), ((239, 243, 239), plus(tooth, mirrored(tooth, cx)))]


S.asis('alien_nose', 434, 212, 449, 228)        # the nose's grille: light squares


# ---- the blue head in profile: a domed head, a nose, a neck that hooks round under the chin; a round eye ----
@element(163, 243, 193, 287)
def bluehead(v):
    outline = [(170.0, 254.0), (170.2, 245.2, 0), (176.0, 244.6), (184.3, 244.6), (190.1, 245.2, 0), (190.27, 254.0),
               (190.27, 275.0), (190.0, 284.5, 0), (180.0, 284.5), (172.0, 284.5, 0), (170.6, 278.5),
               (179.0, 278.5), (182.6, 278.0, 0), (182.5, 273.5), (182.6, 269.0, 0), (179.0, 268.27), (170.0, 268.27),
               (170.0, 266.0), (165.7, 266.0), (165.3, 263.6), (168.9, 256.9), (170.0, 256.9)]
    pts = [(v(f'x{i}', q[0]), v(f'y{i}', q[1])) + tuple(q[2:]) for i, q in enumerate(outline)]
    eye = ellipse(v('ex', 174.55), v('ey', 257.0), v('er', 1.6), steps=48)
    return [((0, 89, 148), plus(curve(pts, 16)) + minus(eye))]


if __name__ == '__main__':
    S.main()
