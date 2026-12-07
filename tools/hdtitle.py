"""hdtitle.py: the title screen's menu text (texture 4a91a3a993ca8fd4, 256x256) for the hd folder.

PLEASE PRESS / START TO BEGIN, NEW GAME, LOAD GAME, VS MODE: white leaning letters made of level bars and upright
stems, a black line round them. Each letter is given upright, as boxes (and the odd slope), in the texture's pixels;
within a letter each x is one number, within a line each y is one number (so the bars of a line share their edges),
and the line leans by one number. Fitted to the original's pixels (hdart). The ground behind a line is the original's
colours from a row beside it that has no letters.

    python tools/hdtitle.py --fit new
    python tools/hdtitle.py --compare out.png new
    python tools/hdtitle.py --build hd
"""
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from hdart import Sheet, box, outset, plus, sheared  # noqa: E402

S = Sheet('4a91a3a993ca8fd4', Path(__file__).with_suffix('.json'), scale=8)
WHITE, BLACK = (255, 255, 255), (4, 16, 24)

S.asis('panel', 0, 0, 256, 256)     # the panel behind, its thin lines and its fade: the original's pixels; the text is drawn over


def row_of(row):
    """One row of the original as colours and alpha by x: what is behind a line of text (a row that has no
    letters), and how the panel fades out at its left and right ends (the letters fade with it)."""
    px = S.pixels[row].astype(np.float32) / 255
    xs = np.arange(px.shape[0]) + 0.5

    def ground(x, y):
        return np.stack([np.interp(x, xs, px[:, c]) for c in range(4)], -1)

    def solid(rgb):
        def colour(x, y):
            return np.stack([np.full(x.shape, c / 255, np.float32) for c in rgb] + [np.interp(x, xs, px[:, 3])], -1)
        return colour
    return ground, solid


def B(x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def text(name, bx, base, clean_row, letters, lean=0.33, more=()):
    """letters: for each, its polygons upright (as they stand at the line's foot, y = base). more: further lines in
    the same box, as (tag, base, letters)."""
    @S.element(*bx)
    def draw(v):
        white = []
        for tag, foot, group in (('', base, letters),) + tuple(more):
            k = v(tag + 'lean', lean)
            for i, polys in enumerate(group):
                for poly in polys:
                    pts = [(v(f'{tag}{i}x{x}', x), v(f'{tag}y{y}', y)) for x, y in poly]
                    white += plus(sheared(pts, k, foot))
        line = outset(white, v('line', 1.0), join='mitre')
        if clean_row is None:           # letters on nothing
            return [(BLACK, line), (WHITE, white)]
        ground, solid = row_of(clean_row)
        return [(ground, plus(box(*bx))), (BLACK, line), (WHITE, white)]      # the panel fades at its ends, the letters do not
    S.elements[name] = S.elements.pop('draw')


text('new', (44, 43, 232, 74), 71, 75, [
    [B(49, 54, 53, 71), B(60, 46, 64, 71), [(49, 54), (53, 54), (64, 71), (60, 71)]],                    # N
    [B(66, 55, 70, 71), B(66, 55, 87, 59.5), B(66, 61.5, 86, 65.5), B(66, 67.5, 88, 71)],                # E
    [B(89, 59.5, 95, 71), B(97, 59.5, 103, 71), B(105, 59.5, 110, 71), B(89, 67.5, 110, 71)],            # w
    [B(121, 55, 125, 71), B(121, 55, 141, 59.5), B(121, 67.5, 142, 71), B(137.5, 61, 142, 71), B(131, 61, 142, 65.5)],  # G
    [B(143, 59, 147, 71), B(160, 59, 164, 71), B(143, 59, 164, 63), B(143, 65, 164, 68.5)],              # a
    [B(165, 59, 186, 63), B(165, 59, 170, 71), B(173.5, 59, 178.5, 71), B(182, 59, 186, 71)],            # m
    [B(187, 55.5, 191.5, 71), B(187, 55.5, 220, 59.5), B(187, 61.5, 206, 65.5), B(187, 67.5, 208, 71)],  # E
])


text('load', (26, 90, 240, 114), 111, 115, [
    [B(31.5, 94, 35.5, 111), B(31.5, 107.5, 52, 111)],                                                           # L
    [B(53, 99.5, 73, 103.5), B(53, 107.5, 73, 111), B(53, 99.5, 57.5, 111), B(69, 99.5, 73, 111)],               # o
    [B(75, 99.5, 79.5, 111), B(91, 99.5, 95, 111), B(75, 99.5, 95, 103.5), B(75, 105.5, 95, 108.5)],             # a
    [B(97, 99.5, 101.5, 111), B(97, 99.5, 110, 103.5), B(97, 107.5, 115.5, 111),
     [(108, 99.5), (112, 99.5), (117.5, 111), (113.5, 111)]],                                                    # D
    [B(128, 95.5, 132.5, 111), B(128, 95.5, 150, 99.5), B(128, 107.5, 151, 111), B(147, 101.5, 151, 111),
     B(140.5, 101.5, 151, 105)],                                                                                 # G
    [B(152, 99.5, 156.5, 111), B(168, 99.5, 172, 111), B(152, 99.5, 172, 103.5), B(152, 105.5, 172, 108.5)],     # a
    [B(173, 99.5, 194, 103.5), B(173, 99.5, 178, 111), B(181.5, 99.5, 186.5, 111), B(190, 99.5, 194, 111)],      # m
    [B(195, 95.5, 199.5, 111), B(195, 95.5, 228, 99.5), B(195, 101.5, 214, 105.5), B(195, 107.5, 216, 111)],     # E
])

text('vs', (44, 130, 222, 154), 151, 155, [
    [B(52, 139, 56, 151), B(68, 138.5, 72, 147), [(52, 147), (72, 147), (68.01, 151), (52, 151)]],              # v: its foot cut on a slope
    [B(68, 134, 94, 138), B(68, 134, 72.5, 145), B(68, 141, 94, 145), B(89.5, 141, 94, 151), B(67, 147.5, 94, 151)],  # S
    [B(108, 139, 129, 143), B(108, 139, 112, 151), B(116, 139, 121, 151), B(125, 139, 129, 151)],                # m
    [B(130, 139, 152, 143), B(130, 147, 152, 151), B(130, 139, 135, 151), B(147, 139, 152, 151)],                # o
    [B(153, 139, 157.5, 151), B(153, 139, 169, 143), B(153, 147, 173, 151),
     [(166, 139), (170, 139), (174.5, 151), (170.5, 151)]],                                                      # D
    [B(175, 134, 180, 151), B(175, 134, 209, 138), B(175, 140.5, 196, 145), B(175, 147.5, 198, 151)],            # E
])

# port: ONLINE, the title's fourth entry (src/JSRF/Menu/CTitleScreen.cpp), in the sheet's empty fourth place: not Sega's,
# drawn here on the lines of the three above it (the first letter tall, the last an E with its long top bar)
text('online', (24, 166, 242, 196), 191, 195, [
    [B(70, 174, 74.5, 191), B(86.5, 174, 91, 191), B(70, 174, 91, 178), B(70, 187.5, 91, 191)],                 # O
    [B(92.5, 179.5, 112.5, 183.5), B(92.5, 179.5, 97, 191), B(108, 179.5, 112.5, 191)],                         # n
    [B(114, 179.5, 118.5, 191), B(114, 187.5, 131, 191)],                                                       # L
    [B(132.5, 179.5, 137, 191)],                                                                                # i
    [B(138.5, 179.5, 158.5, 183.5), B(138.5, 179.5, 143, 191), B(154, 179.5, 158.5, 191)],                      # n
    [B(160, 175.5, 164.5, 191), B(160, 175.5, 193, 179.5), B(160, 181.5, 179, 185.5), B(160, 187.5, 181, 191)], # E
])


# ---- PLEASE PRESS / START TO BEGIN: small letters, each 14 wide: three bars and the stems between them ----
def small(t):
    """The small letters for a line whose tall letters' top is at t (11 high; the short ones start 2.8 lower)."""
    T0, TA, TB, TC, TD, FB = t, t + 2.6, t + 3.7, t + 6.5, t + 7.7, t + 10.5      # tall: three bars
    ST, R1, R2, R3, PD = t + 2.8, t + 5.1, t + 7.1, t + 9.3, t + 11.9             # short: two bars, legs; a tail below
    w = 3.0

    def E(x):
        return [B(x, T0, x + w, FB), B(x, T0, x + 14, TA), B(x, TB, x + 12.5, TC), B(x, TD, x + 14, FB)]

    def S_(x):
        return [B(x, T0, x + 14, TA), B(x, T0, x + w, TC), B(x, TB, x + 14, TC), B(x + 11, TB, x + 14, FB), B(x, TD, x + 14, FB)]

    def Bb(x):
        return [B(x, T0, x + 13, TA), B(x, TB, x + 14, TC), B(x, TD, x + 14, FB), B(x, T0, x + w, FB),
                B(x + 10, T0, x + 13, TC), B(x + 11, TB, x + 14, FB)]

    def G(x):
        return [B(x, T0, x + 14, TA), B(x, T0, x + w, FB), B(x, TD, x + 14, FB), B(x + 7, TB, x + 14, TC), B(x + 11, TB, x + 14, FB)]

    def A(x):
        return [B(x, ST, x + 14, R1), B(x, R2, x + 14, R3), B(x, ST, x + w, FB), B(x + 11, ST, x + 14, FB)]

    def P(x):
        return [B(x, ST, x + 14, R1), B(x, R2, x + 14, R3), B(x, ST, x + w, PD), B(x + 11, ST, x + 14, R3)]

    def R(x):
        return [B(x, ST, x + 14, R1), B(x, R2, x + 14, R3), B(x, ST, x + w, FB), B(x + 11, ST, x + 14, R3), B(x + 8.5, R2, x + 11.5, PD)]

    def L(x):
        return [B(x, ST, x + w, FB), B(x, TD, x + 14, FB)]

    def T(x):
        return [B(x, ST, x + 14, R1), B(x + 5.7, ST, x + 8.9, FB)]

    def O(x):
        return [B(x, ST, x + 14, R1), B(x, TD, x + 14, FB), B(x, ST, x + w, FB), B(x + 11, ST, x + 14, FB)]

    def I(x):
        return [B(x, ST, x + 6.5, R1), B(x + 1.5, ST, x + 4.5, FB), B(x + 0.5, TD, x + 7, FB)]

    def N(x):
        return [B(x, ST, x + w, FB), B(x, ST, x + 8.5, R1), B(x + 5.5, ST, x + 8.5, FB), B(x + 5.5, TD, x + 14, FB), B(x + 10.5, ST, x + 13.5, FB)]
    return dict(E=E, S=S_, B=Bb, G=G, A=A, P=P, R=R, L=L, T=T, O=O, I=I, N=N)


def spell(t, word):
    f = small(t)
    return [f[ch](x) for ch, x in word]


text('prompt', (0, 3, 256, 34), 16, None,
     spell(5.9, [('P', 4.8), ('L', 19.8), ('E', 35), ('A', 50), ('S', 65), ('E', 80),
                 ('P', 103), ('R', 118), ('E', 133), ('S', 148), ('S', 163)]),
     more=[('b', 29, spell(18.9, [('S', 63), ('T', 78), ('A', 93), ('R', 108), ('T', 123), ('T', 146), ('O', 161),
                                  ('B', 184), ('E', 199), ('G', 214), ('I', 229), ('N', 237)]))])


if __name__ == '__main__':
    S.main()
