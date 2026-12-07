"""hdcopy.py: the title screen's copyright text (texture f56173a73cbd7111, 128x128) for the hd folder.

Four lines of white text in a round cornered font of one stroke: "Original Game", "(c) SEGA", "(c) Smilebit/",
"SEGA, 2002". Each letter is the path its stroke follows (round where it turns, cut square where it ends), and all the
letters share the stroke's width, the capitals' height, the small letters' height and each letter's own width, so
every S, E, G and A is the same letter. Fitted to the original's pixels (hdart).

    python tools/hdcopy.py --fit line1 line2 line3 line4
    python tools/hdcopy.py --compare out.png line1
    python tools/hdcopy.py --build hd
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from hdart import Sheet, box, ellipse, fillet, plus, stroke  # noqa: E402

S = Sheet('f56173a73cbd7111', Path(__file__).with_suffix('.json'), scale=8)
WHITE = (255, 255, 255)
PITCH = 32.0        # from one line's top to the next


class Pen:
    """The font's numbers, shared by every line (names that start with / are one number for the whole sheet)."""

    def __init__(self, v, big=''):
        self.v = v
        # the capitals and figures are drawn with a heavier pen than the small letters (big = 'c')
        self.tw = v(f'/tw{big}', 3.47)       # an upright stroke's width
        self.th = v(f'/th{big}', 3.5)        # a level stroke's height
        self.r = v(f'/r{big}', 0.5)          # how round the stroke's path turns (the ink's corner is half a width more)
        self.cap = v('/cap', 16.53)          # a capital, top to bottom
        self.xh = v('/xh', 4.27)             # where the small letters' top is, below the capitals'
        self.desc = v('/desc', 20.74)        # the g's bottom
        self.hw, self.hh = self.tw / 2, self.th / 2
        self.T, self.B, self.X, self.D = self.hh, self.cap - self.hh, self.xh + self.hh, self.desc - self.hh
        self.M = v('/mid', 8.27)             # the middle bar's middle (E, S, 2)

    def w(self, glyph, start):
        return self.v(f'/w.{glyph}', start)

    def line(self, points):
        """A stroke along the points: the pen is tw wide and th high."""
        k = self.tw / self.th
        out = stroke(fillet([(x, y * k) for x, y in points], self.r), self.tw, join='round', cap='flat')
        return [(sign, [(x, y / k) for x, y in pts]) for sign, pts in out]

    def loop(self, l, t, r, b):
        m = (l + r) / 2
        return self.line([(m, t), (r, t), (r, b), (l, b), (l, t), (m, t)])


# Each letter: its shapes with the left of its ink at x = 0 and the capitals' top at y = 0.

def g_O(p, name='O', start=11.2):
    w = p.w(name, start)
    return p.loop(p.hw, p.T, w - p.hw, p.B)


def g_0(p):
    return g_O(p, '0', 11.4)


def g_r(p):
    return p.line([(p.hw, p.cap), (p.hw, p.X), (p.w('r', 4.94), p.X)])


def stem(p, top):
    return plus(box(0, top, p.tw, p.cap))


def g_l(p):
    return stem(p, 0)


def g_i(p):
    return stem(p, p.xh) + plus(ellipse(p.hw, p.v('/dot.y', 1.0), p.v('/dot.r', 1.9), steps=48))


def g_g(p):
    w = p.w('g', 10.0)
    return p.loop(p.hw, p.X, w - p.hw, p.B) + p.line([(w - p.hw, p.B), (w - p.hw, p.D), (0, p.D)])


def g_n(p):
    w = p.w('n', 9.74)
    return p.line([(p.hw, p.cap), (p.hw, p.X), (w - p.hw, p.X), (w - p.hw, p.cap)])


def g_m(p):
    w = p.w('m', 15.2)
    a, b, c = p.hw, w / 2, w - p.hw
    return p.line([(a, p.cap), (a, p.X), (b, p.X), (b, p.cap)]) + p.line([(b, p.cap), (b, p.X), (c, p.X), (c, p.cap)])


def g_a(p):
    w, m = p.w('a', 10.0), p.v('/a.mid', 10.0)
    return p.line([(0, p.X), (w - p.hw, p.X), (w - p.hw, p.B), (p.hw, p.B), (p.hw, m), (w - p.hw, m)])


def g_e(p):
    w = p.w('e', 10.0)
    return p.line([(w, p.B), (p.hw, p.B), (p.hw, p.X), (w - p.hw, p.X), (w - p.hw, p.v('/e.y1', 8.3)), (p.hw, p.v('/e.y2', 11.3))])


def g_b(p):
    w = p.w('b', 10.0)
    return p.line([(p.hw, 0), (p.hw, p.B), (w - p.hw, p.B), (w - p.hw, p.X), (p.hw, p.X)])


def g_t(p):
    return stem(p, 0) + plus(box(0, p.xh, p.w('t', 5.0), p.xh + p.th))


def g_G(p):
    w = p.w('G', 11.27)
    return p.line([(p.v('/G.end', 10.27), p.T), (p.hw, p.T), (p.hw, p.B), (w - p.hw, p.B), (w - p.hw, p.v('/G.top', 7.0))])


def g_S(p):
    w = p.w('S', 10.27)
    return p.line([(w, p.T), (p.hw, p.T), (p.hw, p.M), (w - p.hw, p.M), (w - p.hw, p.B), (0, p.B)])


def g_2(p):
    w = p.w('2', 10.4)
    return p.line([(0, p.T), (w - p.hw, p.T), (w - p.hw, p.M), (p.hw, p.M), (p.hw, p.B), (w, p.B)])


def g_E(p):
    w = p.w('E', 10.27)
    return p.line([(w, p.T), (p.hw, p.T), (p.hw, p.B), (w, p.B)]) + plus(box(p.hw, p.M - p.hh, w, p.M + p.hh))


def g_A(p):
    w, lw = p.w('A', 14.5), p.v('/A.leg', 3.7)
    bt, bb = p.v('/A.bart', 9.3), p.v('/A.barb', 12.5)
    l, r, top = lw / 2, w - lw / 2, p.v('/A.top', 1.3)
    at = lambda y: (y - top) / (p.cap - top) * (r - l) / 2      # how far a leg's middle is from the apex at y
    k = p.tw / p.th
    low = p.cap + 6        # the legs run on below the line and are cut level at it
    legs = stroke([(w / 2 - at(low), low * k), (w / 2, top * k), (w / 2 + at(low), low * k)], lw, join='round', cap='flat')
    legs = [(s, [(x, y / k) for x, y in pts]) for s, pts in legs] + [('-', box(-8, p.cap, w + 8, low + 8))]
    return legs + plus([(w / 2 - at(bt), bt), (w / 2 + at(bt), bt), (w / 2 + at(bb), bb), (w / 2 - at(bb), bb)])


def g_comma(p):
    """A round dot, and a tail from its right side that hooks down and left to a point."""
    v = p.v
    cx, cy, r = v('/comma.cx', 1.8), v('/comma.cy', 14.4), v('/comma.r', 1.85)
    tx, ty = v('/comma.tx', 0.3), v('/comma.ty', 18.8)          # the tail's tip
    bow = v('/comma.bow', 0.9)                                   # how far the tail's outside bows out
    outer = [(cx + r, cy)]
    for i in range(1, 13):                                       # the outside: a curve from the dot's right to the tip
        t = i / 12
        mx, my = cx + r + bow * 0.3, ty - bow
        outer.append(((1 - t) ** 2 * (cx + r) + 2 * t * (1 - t) * mx + t * t * tx,
                      (1 - t) ** 2 * cy + 2 * t * (1 - t) * my + t * t * ty))
    inner = (cx - v('/comma.in', 0.3), cy + r * 0.9)             # the inside: straight back up to under the dot
    return plus(ellipse(cx, cy, r, steps=48), outer + [inner, (cx, cy)])


def g_slash(p):
    lean, w = p.v('/slash.lean', 7.6), p.v('/slash.w', 3.9)
    return plus([(lean, 0), (lean + w, 0), (w, p.cap), (0, p.cap)])


def g_copy(p):
    """(c): a ring, and in it a C of a thinner stroke. x = 0 is the ring's left."""
    v = p.v
    r, rw = v('/c.r', 10.6), v('/c.ring', 2.6)
    cy = v('/c.y', 7.3)
    cw, ch, cs = v('/c.cw', 6.6), v('/c.ch', 10.4), v('/c.stroke', 2.5)
    l, t = r - v('/c.left', 3.2), cy - ch / 2
    out = plus(ellipse(r, cy, r, steps=128)) + [('-', ellipse(r, cy, r - rw, steps=128))]
    return out + stroke([(l + cw, t), (l, t), (l, t + ch), (l + cw, t + ch)], cs, join='round', cap='flat')


GLYPHS = {'O': g_O, 'r': g_r, 'i': g_i, 'g': g_g, 'n': g_n, 'a': g_a, 'l': g_l, 'G': g_G, 'm': g_m, 'e': g_e,
          'S': g_S, 'E': g_E, 'A': g_A, 'b': g_b, 't': g_t, '/': g_slash, ',': g_comma, '2': g_2, '0': g_0, '@': g_copy}


def line(name, row, bx, text):
    """text: (letter, the x of the left of its ink) for each letter of the line."""
    @S.element(*bx)
    def draw(v):
        pens = {False: Pen(v), True: Pen(v, 'c')}
        top = v('/top', 8.73) + row * PITCH
        out = []
        for i, (ch, x) in enumerate(text):
            x = v(f'x{i}', x)
            out += [(sign, [(px + x, py + top) for px, py in pts]) for sign, pts in GLYPHS[ch](pens[ch in 'OGSEA20'])]
        return [(WHITE, out)]
    S.elements[name] = S.elements.pop('draw')


line('line1', 0, (4, 4, 128, 32), [('O', 5.53), ('r', 18.53), ('i', 25.0), ('g', 30.0), ('i', 42.27), ('n', 47.53),
                                   ('a', 59.0), ('l', 70.53), ('G', 82.0), ('a', 95.27), ('m', 106.53), ('e', 123.73)])
S.asis('edge2', 0, 44, 7, 58)       # the end of something cut off at the texture's edge
line('line2', 1, (12, 34, 128, 62), [('@', 15.4), ('S', 44.73), ('E', 56.73), ('G', 69.0), ('A', 82.7)])
line('line3', 2, (12, 66, 128, 94), [('@', 16.4), ('S', 45.73), ('m', 57.27), ('i', 74.27), ('l', 79.27), ('e', 84.27),
                                     ('b', 95.73), ('i', 107.73), ('t', 113.0), ('/', 118.0)])
S.asis('edge4', 0, 103, 3, 108)
line('line4', 3, (3, 100, 128, 126), [('S', 3.53), ('E', 15.53), ('G', 27.73), ('A', 41.3), (',', 57.2), ('2', 69.5),
                                      ('0', 82.73), ('0', 96.5), ('2', 109.73)])


if __name__ == '__main__':
    S.main()
