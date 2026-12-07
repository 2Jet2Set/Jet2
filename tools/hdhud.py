"""hdhud.py: the HUD's sheet (59dbbffedf4c42fe: the score's digits, TRICKS, the cans, the icons) redrawn. See hdart.py."""
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from hdart import *  # noqa: E402,F401,F403

S = Sheet('59dbbffedf4c42fe', Path(__file__).with_suffix('.json'))
element = S.element

BLACK, WHITE = (0, 0, 0), (255, 255, 255)


def grid(v, points, group=None):
    """The points with each x and each y they use a variable, so that upright and level sides stay so; with a group,
    the y are shared by the group's elements (a row of letters' top, bottom and bars). What else a point has
    (a mark) is kept."""
    return [(v(f'x{p[0]}', p[0]), v(f'/{group}.y{p[1]}' if group else f'y{p[1]}', p[1])) + tuple(p[2:]) for p in points]


SLIT = 's'   # marks a corner at the mouth of a slit cut into a letter: it is not rounded like the letter's own corners


def lined(white, w):
    """The black line round white shapes: w wide all round, and where what it leaves of a hole would be a hair's
    width, the hole filled."""
    return shapes_of(geom(white).buffer(w + 0.2, quad_segs=8).buffer(-0.2, join_style='mitre'))


def outlined(v, group, outer, holes=(), r=1.0, w=1.1, style=None):
    """White letters with a black line round them: the corners that point out rounded, those that point in and the
    holes' sharp, the line the same width all round."""
    r, w = v(f'/{style or group}.r', r), v(f'/{style or group}.w', w)
    white = []
    for o in outer:
        pts = grid(v, o, group)
        if any(len(q) > 2 for q in pts):
            rs = v('rs', 0.6)
            radii = [rs if len(q) > 2 else r for q in pts]
            pts = [q[:2] for q in pts]
            area = sum(pts[i - 1][0] * pts[i][1] - pts[i][0] * pts[i - 1][1] for i in range(len(pts)))
            for i in range(len(pts)):
                a, b, c = pts[i - 1], pts[i], pts[(i + 1) % len(pts)]
                if ((b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0])) * area < 0:
                    radii[i] = 0
            white += plus(rounded(pts, radii))
            continue
        white += plus(rounded(pts, r, inner=0))
    for h in holes:
        white += minus(grid(v, h, group))
    return [(BLACK, lined(white, w)), (WHITE, white)]


# ---- the score's digits ----
T, B = 4.2, 23.8
BIG = {
    'big0': ((0, 2, 26, 26), [[(3.0, T), (14.5, T), (22.2, 12.5), (22.2, B), (3.0, B)]],
             [[(7.8, 9.0), (12.5, 9.0), (17.7, 15.0), (17.7, 19.0), (7.8, 19.0)]]),
    'big1': ((26, 2, 46, 26), [[(37.3, T), (40.9, T), (40.9, B), (36.2, B), (36.2, 12.4), (32.2, 16.4), (29.2, 16.4),
                                (28.6, 13.0)]], []),
    'big2': ((50, 2, 75, 26), [[(53.1, T), (72.5, T), (72.5, 8.0), (61.6, 19.0), (72.5, 19.0), (72.5, B), (53.1, B),
                                (53.1, 20.0), (64.0, 9.0), (53.1, 9.0)]], []),
    'big3': ((75, 2, 100, 26), [[(78.0, T), (97.3, T), (97.3, 7.6), (91.7, 14.0), (97.3, 20.4), (97.3, B),
                                 (78.0, B), (78.0, 19.0), (88.9, 19.0), (85.3, 15.0), (85.3, 13.2), (88.9, 9.0),
                                 (78.0, 9.0)]], []),
    'big4': ((100, 2, 125, 26), [[(116.0, T), (120.0, T), (120.0, 16.6), (122.2, 16.6), (122.2, 21.2), (120.0, 21.2),
                                  (120.0, B), (114.8, B), (114.8, 21.2), (103.0, 21.2), (103.0, 17.2)]],
             [[(115.0, 12.6), (115.0, 16.6), (111.6, 16.6)]]),
    'big5': ((125, 2, 150, 26), [[(136.4, T), (146.0, T), (146.0, 9.0), (138.8, 9.0), (135.8, 12.0), (147.2, 12.0),
                                  (147.2, B), (128.0, B), (128.0, 19.0), (142.2, 19.0), (142.2, 16.0), (128.0, 16.0),
                                  (128.0, 12.6)]], []),
    'big6': ((150, 2, 174, 26), [[(161.4, T), (164.8, T), (164.8, 8.2), (161.0, 12.0), (171.2, 12.0), (171.2, B),
                                  (152.9, B), (152.9, 12.7)]],
             [[(157.2, 16.0), (166.1, 16.0), (166.1, 19.0), (157.2, 19.0)]]),
    'big7': ((174, 2, 200, 26), [[(177.7, T), (196.9, T), (196.9, 7.6), (190.0, 15.6), (190.0, B), (184.9, B),
                                  (184.9, 14.0), (189.0, 9.0), (177.7, 9.0)]], []),
    'big8': ((200, 2, 225, 26), [[(202.7, T), (213.5, T), (221.8, 12.6), (221.8, B), (202.7, B)]],
             [[(207.2, 9.0), (211.4, 9.0), (213.2, 11.4), (207.2, 11.4)],
              [(207.2, 16.0), (216.9, 16.0), (216.9, 19.0), (207.2, 19.0)]]),
    'big9': ((225, 2, 250, 26), [[(227.2, T), (246.8, T), (246.8, 15.0), (238.4, B), (234.9, B), (234.9, 19.8),
                                  (237.9, 16.4), (227.2, 16.4)]],
             [[(232.0, 9.0), (241.8, 9.0), (241.8, 12.0), (232.0, 12.0)]]),
}
for _name, (_box, _outer, _holes) in BIG.items():
    S.elements[_name] = (_box, lambda v, o=_outer, h=_holes: outlined(v, 'big', o, h))


# ---- the small digits: the same ten, smaller and bolder ----
SMALL = {   # each started from the big digit, shrunk, then fitted on its own: the small ones are bolder
    0: ([[(1.79, 30.8), (9.37, 30.8), (14.02, 36.48), (14.02, 43.23), (1.79, 43.23)]],
        [[(4.79, 33.87), (7.8, 33.87), (10.92, 37.73), (10.92, 40.13), (4.79, 40.13)]]),
    1: ([[(25.06, 30.8), (27.31, 30.8), (27.31, 43.23), (24.23, 43.23), (24.23, 36.07), (21.87, 38.63), (20.19, 38.63), (19.32, 36.64)]],
        []),
    2: ([[(34.14, 30.8), (46.41, 30.8), (46.41, 33.11), (39.31, 40.13), (46.41, 40.13), (46.41, 43.23), (34.14, 43.23), (34.14, 40.95), (41.17, 33.87), (34.14, 33.87)]],
        []),
    3: ([[(49.85, 30.8), (62.14, 30.8), (62.14, 33.13), (58.21, 37.05), (62.14, 40.85), (62.14, 43.23), (49.85, 43.23), (49.85, 40.13), (56.89, 40.13), (54.5, 37.73), (54.5, 36.29), (56.89, 33.87), (49.85, 33.87)]],
        []),
    4: ([[(74.5, 30.8), (76.74, 30.8), (76.74, 38.72), (78.23, 38.72), (78.23, 41.64), (76.74, 41.64), (76.74, 43.23), (73.92, 43.23), (73.92, 41.64), (66.06, 41.64), (66.06, 39.38)]],
        [[(73.61, 36.32), (73.61, 38.72), (71.0, 38.72)]]),
    5: ([[(87.54, 30.8), (93.67, 30.8), (93.67, 33.87), (89.16, 33.87), (86.99, 35.73), (94.51, 35.73), (94.51, 43.23), (82.11, 43.23), (82.11, 40.13), (91.26, 40.13), (91.26, 38.38), (82.11, 38.38), (82.11, 36.32)]],
        []),
    6: ([[(103.58, 30.8), (105.75, 30.8), (105.75, 33.39), (103.12, 35.73), (109.97, 35.73), (109.97, 43.23), (98.1, 43.23), (98.1, 36.34)]],
        [[(100.94, 38.38), (106.72, 38.38), (106.72, 40.13), (100.94, 40.13)]]),
    7: ([[(114.11, 30.8), (126.37, 30.8), (126.37, 33.13), (121.79, 38.44), (121.79, 43.23), (118.69, 43.23), (118.69, 37.05), (121.66, 33.87), (114.11, 33.87)]],
        []),
    8: ([[(130.1, 30.8), (137.46, 30.8), (142.35, 36.32), (142.35, 43.23), (130.1, 43.23)]],
        [[(133.1, 33.87), (136.09, 33.87), (137.16, 35.34), (133.1, 35.34)], [(133.1, 38.38), (139.34, 38.38), (139.34, 40.13), (133.1, 40.13)]]),
    9: ([[(145.97, 30.8), (158.28, 30.8), (158.28, 37.73), (152.86, 43.23), (150.58, 43.23), (150.58, 40.9), (153.01, 38.63), (145.97, 38.63)]],
        [[(149.11, 33.87), (155.12, 33.87), (155.12, 35.73), (149.11, 35.73)]]),
}
_edges = [0, 17, 31, 48, 64, 80, 96, 112, 128, 144, 161]
for _n in range(10):
    S.elements[f'small{_n}'] = ((_edges[_n], 28, _edges[_n + 1], 46),
                                lambda v, n=_n: outlined(v, 'small', SMALL[n][0], SMALL[n][1]))


@element(164, 27, 173, 47)
def dots(v):
    """The two dots beside the small digits, as the original's pixels have them and not fitted: each a white + of
    five pixels, a black line round it that follows the +: a pixel beyond the end of each arm, a quarter of one
    beside it."""
    black, white = [], []
    for y in (31.5, 42.5):
        x, a, h = 168.5, 0.77, 2.5
        black += plus(box(x - a, y - h, x + a, y + h), box(x - h, y - a, x + h, y + a), box(x - 1.5, y - 1.5, x + 1.5, y + 1.5))
        white += plus(box(x - 0.5, y - 1.5, x + 0.5, y + 1.5), box(x - 1.5, y - 0.5, x + 1.5, y + 0.5))
    return [(BLACK, black), (WHITE, white)]


# ---- 1ST 2ND 3RD 4TH, the / between the laps, LAP, pts, TRICKS, GET No. ----
def word(name, bx, style, outer, holes=()):
    S.elements[name] = (bx, lambda v: outlined(v, name, outer, holes, style=style))


word('st', (224, 28, 256, 46), 'ord', [
    [(232.4, 31), (239, 31), (239, 33.9, SLIT), (233.7, 33.9), (233.7, 35.1), (239, 35.1, SLIT), (239, 37.4),
     (234.6, 42), (227.1, 42), (227.1, 39.2, SLIT), (231.3, 39.2), (231.3, 37.9), (227.1, 37.9, SLIT), (227.1, 36.3)],
    [(240, 31), (252, 31), (252, 34), (248, 34), (248, 42), (244.2, 42), (244.2, 34), (240, 34)]])
word('nd', (224, 46, 256, 64), 'ord', [
    [(227, 50.2), (230.6, 50.2), (235, 54.6), (235, 50.2), (239, 50.2), (239, 61), (235.6, 61), (231, 56.2), (231, 61),
     (227, 61)],
    [(240, 50.2), (247.5, 50.2), (251.9, 54.6), (251.9, 61), (240, 61)]],
    [[(244, 53), (245.6, 53), (248, 55.4), (248, 58), (244, 58)]])
# the R: a stem and a bowl, a line between them that turns right at its top, and a slit under the bowl
word('rd', (224, 64, 256, 83), 'ord', [
    [(227.1, 68.2), (233.6, 68.2), (239, 73.6), (239, 75.9, SLIT), (235.2, 75.9), (235.2, 77.1), (239, 77.1, SLIT),
     (239, 80), (232.1, 80, SLIT), (232.1, 73.0), (233.7, 73.0), (233.7, 71.9), (230.9, 71.9), (230.9, 80, SLIT),
     (227.1, 80)],
    [(240, 68.2), (246.6, 68.2), (252, 73.6), (252, 80), (240, 80)]],
    [[(244, 72), (245.6, 72), (248, 74.4), (248, 77), (244, 77)]])
word('th', (224, 84, 256, 102), 'ord', [
    [(227.1, 87), (239, 87), (239, 90), (235, 90), (235, 99), (231.1, 99), (231.1, 90), (227.1, 90)],
    [(240.1, 87), (243.8, 87, SLIT), (243.8, 91), (245.0, 91), (245.0, 87, SLIT), (246.6, 87), (251.9, 92.4),
     (251.9, 99), (248.1, 99), (248.1, 95), (243.9, 95), (243.9, 99), (240.1, 99)]])
word('lap', (210, 127, 256, 145), 'ord', [
    [(214, 130), (218, 130), (218, 135.4), (220.6, 138), (226, 138), (226, 142), (219.4, 142), (214, 136.6)],
    [(232.4, 130), (239, 130), (239, 142), (235, 142), (235, 137.8), (231, 137.8), (231, 142), (227, 142), (227, 135.4)],
    [(240, 130), (247.5, 130), (252, 134.5), (252, 137.8), (243.9, 137.8), (243.9, 142), (240, 142)]],
    [[(233, 133), (236, 133), (236, 134), (233, 134)], [(243, 133), (246, 133), (246, 134), (243, 134)]])
word('pts', (0, 48, 48, 68), 'pts', [
    [(12.4, 55), (17, 55), (17, 62), (9, 62), (9, 66), (7, 66), (7, 60.4)],
    [(20.2, 52), (22.7, 52), (22.7, 55), (26.2, 55), (26.2, 57.3), (22.7, 57.3), (22.7, 59.4), (25.8, 60.6), (25.8, 62),
     (22.4, 62), (20.2, 59.6), (20.2, 57.3), (19.0, 57.3), (19.0, 55), (20.2, 55)],
    [(31.4, 55), (38.2, 55), (38.2, 56.8, SLIT), (33.4, 56.8), (33.4, 57.8), (38.0, 57.8, SLIT),
     (34.6, 62), (28, 62), (28, 60.2, SLIT), (31.2, 60.2), (31.2, 59.2), (28.2, 59.2, SLIT), (28.2, 58.2)]],
    [[(13.2, 57.4), (14.7, 57.4), (14.7, 59.8), (11.2, 59.8)]])
word('tricks', (48, 47, 124, 64), 'tricks', [
    [(52.3, 50.8), (62.9, 50.8), (62.9, 53.2), (59.2, 53.2), (59.2, 61), (56.2, 61), (56.2, 53.2), (52.3, 53.2)],
    [(63.8, 50.8), (69.6, 50.8), (74.2, 54.9), (74.2, 57.1, SLIT), (70.6, 57.1), (70.6, 57.9), (74.2, 57.9, SLIT),
     (74.2, 61), (67.9, 61, SLIT), (67.9, 54.4), (68.9, 54.4), (68.9, 53.4), (66.9, 53.4), (66.9, 61, SLIT), (63.8, 61)],
    [(76.8, 50.8), (84.2, 50.8), (84.2, 53.2), (82, 53.2), (82, 58.4), (84.2, 58.4), (84.2, 61), (76.8, 61),
     (76.8, 58.4), (79, 58.4), (79, 53.2), (76.8, 53.2)],
    [(86.8, 50.8), (97.2, 50.8), (97.2, 53.2), (89.9, 53.2), (89.9, 55.2), (92.6, 57.9), (97.2, 57.9), (97.2, 61),
     (91.4, 61), (86.8, 56.6)],
    [(98.1, 50.8), (101.2, 50.8), (101.2, 61), (98.1, 61)],
    [(106.4, 50.8), (108.8, 50.8), (108.8, 52.6), (105.8, 55.6), (108.8, 59.0), (108.8, 61), (106.6, 61), (101.6, 55.8)],
    [(113.4, 50.8), (119.6, 50.8), (119.6, 53.3, SLIT), (115.4, 53.3), (115.4, 54.0), (119.7, 54.0, SLIT), (119.7, 56.6),
     (115.6, 61), (110.2, 61), (110.2, 57.9, SLIT), (114.0, 57.9), (114.0, 57.2), (109.6, 57.2, SLIT), (109.6, 54.6)]])
word('getno', (124, 46, 224, 64), 'get', [
    [(143.4, 48.2), (149.8, 48.2), (149.8, 51.0), (144.6, 51.0), (141.0, 54.6), (141.0, 55.4), (144.6, 59.0),
     (147.4, 59.0), (147.4, 56.0), (144.2, 56.0), (144.2, 54.0), (150.0, 54.0), (150.0, 61.8), (143.4, 61.8),
     (136.8, 55.0)],
    [(158.4, 48.2), (164.3, 48.2), (164.3, 51.2), (159.8, 51.2), (157.0, 54.0), (168.3, 54.0), (168.3, 56.0),
     (157.0, 56.0), (160.0, 59.0), (164.2, 59.0), (164.2, 61.8), (158.4, 61.8), (151.6, 54.9)],
    [(166.3, 48.2), (179.3, 48.2), (179.3, 51.0), (174.2, 51.0), (174.2, 61.9), (171.0, 61.9), (171.0, 51.0),
     (166.3, 51.0)],
    [(186.0, 48.2), (188.6, 48.2), (196.6, 56.0), (196.6, 51.9), (199.8, 51.9), (199.8, 61.8), (197.4, 61.8),
     (189.0, 53.8), (189.0, 61.8), (186.0, 61.8)],
    [(207.6, 53.2), (212.9, 53.2), (212.9, 62), (201.0, 62), (201.0, 59.8)],
    [(214.2, 59.2), (217.1, 59.2), (217.1, 62), (214.2, 62)]],
    [[(209.2, 56.4), (210, 56.4), (210, 59), (206.6, 59)]])


@element(228, 102, 256, 126)
def slash(v):
    white = stroke([(v('ax', 234.8), v('ay', 122.2)), (v('bx', 250.3), v('by', 106.6))], v('t', 3.0))
    return [(BLACK, outset(white, v('/ord.w', 1.0))), (WHITE, white)]


# ---- the six tiles: a dark frame with round corners, teal inside, a picture in blue ----
FRAME, TEAL, BLUE, LINE = (0, 73, 115), (74, 178, 181), (0, 93, 140), (79, 136, 161)
S_ = SLIT


def tile(x0, y0, lines):
    """The frame and the teal of a 42 by 42 tile; lines: the greyer line along the teal's top and bottom rows that
    the upper three have."""
    def draw(v):
        ro, ri = v('/tile.ro', 3.5), v('/tile.ri', 2.5)
        inner = rbox(x0 + 2, y0 + 2, x0 + 40, y0 + 40, ri)
        layers = [(FRAME, plus(rbox(x0, y0, x0 + 42, y0 + 42, ro))), (TEAL, plus(inner))]
        if lines:
            rows = shapes_of(geom(plus(inner)).intersection(
                geom(plus(box(x0, y0 + 2, x0 + 42, y0 + 3), box(x0, y0 + 39, x0 + 42, y0 + 40)))))
            layers.append((LINE, rows))
        return layers
    return draw


def picture(name, x0, y0, lines, draw, over=None):
    """over: what is drawn in teal on the blue (the lines in a picture)."""
    frame = tile(x0, y0, lines)
    S.elements[name] = ((x0, y0, x0 + 42, y0 + 42),
                        lambda v: frame(v) + [(BLUE, draw(v))] + ([(TEAL, over(v))] if over else []))


def arrow(v):
    y, t = v('y', 86.5), v('t', 8.0)
    tip, back, d, end = v('tip', 99.1), v('back', 111.0), v('d', 12.0), v('end', 125.0)
    return shapes_of(unary_union([
        LineString([(back, y - d), (tip, y), (back, y + d)]).buffer(t / 2, quad_segs=12),
        LineString([(tip, y), (end, y)]).buffer(t / 2, quad_segs=12)]))


def letters(v, group, outer, r=1.3):
    r = v('r', r)
    out = []
    for o in outer:
        pts = grid(v, o, group)
        rs = v('rs', 0.5)
        radii = [rs if len(q) > 2 else r for q in pts]
        pts = [q[:2] for q in pts]
        area = sum(pts[i - 1][0] * pts[i][1] - pts[i][0] * pts[i - 1][1] for i in range(len(pts)))
        for i in range(len(pts)):
            a, b, c = pts[i - 1], pts[i], pts[(i + 1) % len(pts)]
            if ((b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0])) * area < 0:
                radii[i] = 0
        out += plus(rounded(pts, radii))
    return out


def retry(v):
    return letters(v, 're', [
        [(138, 78), (147.5, 78), (155, 85.2), (155, 88.8, S_), (149.3, 88.8), (149.3, 89.9), (155, 89.9, S_), (155, 94.8),
         (143.9, 94.8, S_), (143.9, 84.0), (145.8, 84.0), (145.8, 82.8), (143.1, 82.8), (143.1, 94.8, S_), (138, 94.8)],
        [(164.5, 78), (174, 78), (174, 82.9, S_), (166.6, 82.9), (166.6, 83.9), (174, 83.9, S_), (174, 88.9, S_),
         (162.3, 88.9), (162.3, 89.9), (174, 89.9, S_), (174, 94.8), (157, 94.8), (157, 85.4)]])


def pad(v):
    """The controller: its left half, mirrored. Few points, placed by hand and left where they are: fitted, each on
    its own, they follow the original's noise and the outline wobbles."""
    cx = v('cx', 200.4)
    half = [(0, 74.8), (-3.2, 74.5), (-6.2, 73.7), (-9.6, 74.3), (-12.0, 76.2), (-14.4, 80.6), (-16.3, 86.5),
            (-17.3, 92.2), (-16.9, 96.0), (-14.6, 98.0), (-11.6, 96.9), (-9.6, 94.2), (-7.9, 90.9), (-5.2, 89.3),
            (0, 89.0)]
    pts = [(cx + x, y) for x, y in half]
    return plus(smooth(pts + [(2 * cx - x, y) for x, y in pts[-2:0:-1]]))


picture('tile_back', 91, 65, True, arrow)
picture('tile_retry', 135, 65, True, retry)
picture('tile_pad', 179, 65, True, pad)


C = True   # a corner in a smooth outline


def bent(a, c, b, steps=32):
    """The points of a curve from a to b, bent towards c."""
    return [((1 - t) ** 2 * a[0] + 2 * t * (1 - t) * c[0] + t * t * b[0],
             (1 - t) ** 2 * a[1] + 2 * t * (1 - t) * c[1] + t * t * b[1]) for t in (i / steps for i in range(steps + 1))]


def book(v):
    """An open book, placed by hand from the original's pixels. The left page: a straight outer side, a round top
    corner, a top that arches a little. The right page tilted up, its top curved, its other sides straight. The
    bottom rises to the middle of the left page's and comes down to the spine's foot."""
    return plus(curve([
        (65.0, 143.7), (58.5, 122.0), (58.6, 118.6, 0), (62.0, 118.2), (65.0, 117.7, 0), (68.0, 118.6),
        (70.7, 120.1),                                              # the spine's top, a notch
        (76.5, 113.5, 0), (82.6, 113.2),                            # the right page's top, to its far corner
        (93.2, 131.7), (85.4, 135.9), (81.6, 140.6), (80.8, 142.0),  # its side, the turn under it, the spine's foot
        (74.5, 141.0)]))


def book_lines(v):
    """The spine, straight; a line inside the left page's outer side; the bottom of the left page's sheets, a
    curve down to the spine; the right page's, level then down to the left."""
    w = 0.3
    under = bent((65.8, 137.5), (72.5, 134.5), (80.0, 139.5))
    return (stroke([(70.7, 120.1), (80.8, 140.6)], w, cap='flat')
            + stroke([(60.3, 120.6), (65.8, 137.5)], w, cap='flat')
            + stroke(under, w, cap='flat')
            + stroke([(93.0, 131.5), (87.0, 131.5), (82.4, 135.3)], w, join='mitre', cap='flat'))


def folder(v):
    """An open folder: the front leaning right, filled; behind it the back with its tab, a line."""
    top, bottom, lean = v('top', 125.6), v('bottom', 139.0), v('lean', 6.0)
    left, right = v('left', 104.5), v('right', 130.0)
    front = [(left + lean, top), (right + lean, top), (right, bottom), (left, bottom)]
    x, y, w = v('bx', 104.6), v('by', 122.7), v('lw', 0.7)
    back = stroke([(x, bottom - 0.5), (x, y), (x + 2.4, y), (x + 3.7, y - 2.2), (x + 11.6, y - 2.2), (x + 12.6, y),
                   (x + 23.7, y), (x + 24.6, top)], w, join='mitre', cap='flat')
    return plus(front) + back


def head(v):
    """A head looking left: tall, round at the top and bottom, a nose, an eye."""
    l, r, t, b = v('l', 154.6), v('r', 171.4), v('t', 113.3), v('b', 145.9)
    skull = rounded(box(l, t, r, b), [v('r0', 5.0), v('r1', 4.0), v('r2', 5.5), v('r3', 5.5)], steps=24)
    nose = [(l + 0.3, v('ny', 122.4)), (v('nx', 150.4), v('nb', 130.6)), (l + 0.3, v('nb', 130.6))]
    return plus(skull, nose) + minus(ellipse(v('ex', 158.7), v('ey', 123.5), v('er', 1.5)))


picture('tile_book', 54, 108, False, book, book_lines)
picture('tile_folder', 98, 108, False, folder)
def head_lines(v):
    """The smile: one very fine line, level from the face, then a big curve up the cheek."""
    w = 0.3
    bend = bent((160.5, 141.5), (166.5, 141.5), (164.6, 135.5))
    return stroke([(155.3, 141.5)] + bend + [(163.2, 132.8)], w, cap='flat')


picture('tile_head', 142, 108, False, head, head_lines)


# ---- bars and boxes: level and upright edges, the original's pixels as they are ----
S.asis('gauge', 54, 65, 77, 101)       # the two grey squares
S.asis('dotted', 78, 65, 82, 85)       # the dotted line
S.asis('bar', 92, 189, 102, 223)       # the teal bar
S.asis('cells', 0, 190, 6, 210)        # the frame of four cells
S.asis('grid', 8, 189, 92, 224)        # the grid of cells, pale to bright: squares of four pixels, so as they are


@element(0, 150, 17, 172)
def frame(v):
    """A thin black frame with round corners."""
    ro, ri = v('ro', 2.0), v('ri', 1.5)
    return [((8, 12, 8), plus(rbox(2, 152, 15, 170, ro)) + minus(rbox(3, 153, 14, 169, ri)))]


@element(0, 118, 14, 148)
def bang(v):
    """The black !: a bar narrowing downwards, its four corners hard; a round dot."""
    t, b = v('t', 120.3), v('b', 139.7)
    bar = [(v('l', 4.5), t), (v('r', 10.0), t), (v('br', 9.0), b), (v('bl', 5.55), b)]
    return [(BLACK, plus(bar, ellipse(v('cx', 7.3), v('cy', 144.0), v('rx', 2.8), v('ry', 2.6))))]


@element(16, 150, 172, 172)
def wedge(v):
    """The white wedge: level along the bottom, rising to the right, its top cut level at the right end."""
    l, r, b, t = v('l', 19.8), v('r', 169.0), v('b', 170.0), v('t', 153.0)
    return [(WHITE, plus([(l, b), (r, b), (r, t), (v('cut', 161.0), t), (l, v('tip', 168.7))]))]


# ---- the spray can, the x beside it, the yellow square ----
YELLOW, INK = (255, 199, 0), (16, 12, 16)


def within(shapes, *boxes):
    """The part of the shapes inside the boxes."""
    return shapes_of(geom(shapes).intersection(geom(plus(*[box(*b) for b in boxes]))))


@element(173, 177, 196, 223)
def can(v):
    """The can as the original's pixels have it, its edges level and upright on the pixels and so not fitted: cap,
    stem, dome, collar, body, base, each yellow in a black line a pixel wide; the label's edge, a line that is
    level at the top and bottom and bends out to the left between."""
    lw = 1.0
    dome = [(177.0, 189.5)] + arc(184.0, 189.5, 6.5, 180, 360, 32)
    dome = [(x, 189.5 + (y - 189.5) * 4.5 / 6.5) for x, y in dome]        # 13 wide, 4.5 high
    inner = [(x, 189.5 + (y - 189.5) * 3.5 / 5.5) for x, y in [(178.0, 189.5)] + arc(184.0, 189.5, 5.5, 180, 360, 32)]
    label = stroke([(192.5, 195.5), (188.5, 195.5)] + arc(188.5, 205.5, 7.0, 270, 90, 40)[::1][::-1][::-1]
                   + [(192.5, 215.5)], lw, cap='flat')
    label = stroke([(192.5, 195.5)] + [(188.5 - 7.0 * math.sin(math.radians(a)), 205.5 - 10.0 * math.cos(math.radians(a)))
                                        for a in range(0, 181, 4)] + [(192.5, 215.5)], lw, cap='flat')
    return [
        (INK, plus(box(182, 179, 187, 184), box(184, 184, 185, 185), dome, box(175, 189, 194, 192),
                   box(176, 192, 193, 218), box(175, 218, 194, 221))),
        ((178, 176, 148), plus(box(183, 180, 184, 183))),                  # the cap: grey, then pale yellow
        ((255, 223, 99), plus(box(184, 180, 186, 183))),
        (YELLOW, plus(inner, box(176, 190, 193, 191), box(177, 192, 192, 218), box(176, 219, 193, 220))),
        ((255, 223, 99), within(plus(inner), (178, 185, 184, 188.2))),     # the dome's shine, paler to the left
        ((255, 215, 74), within(plus(inner), (184, 185, 188, 188.2))),
        ((255, 215, 74), plus(box(176, 190, 180, 191))),                   # the collar's shine and its grey end
        ((178, 176, 148), plus(box(192, 190, 193, 191), box(192, 219, 193, 220))),
        (INK, within(label, (177, 192, 192, 218))),
    ]


@element(196, 208, 209, 222)
def cross(v):
    """The white x: two thin lines."""
    cx, cy, h, w = v('cx', 202.5), v('cy', 214.5), v('h', 3.9), v('w', 1.3)
    return [(WHITE, stroke([(cx - h, cy - h), (cx + h, cy + h)], w, cap='flat')
             + stroke([(cx - h, cy + h), (cx + h, cy - h)], w, cap='flat'))]


# The yellow square is pixel art: every pixel one whole colour, no soft edges, its corners steps, its shine and
# shadows single pixels. So it is kept as its pixels.
S.asis('square', 214, 181, 256, 224)


@element(106, 188, 141, 222)
def bombs(v):
    """Two round bombs, each with its neck."""
    out = []
    for n, (cx, cy) in enumerate(((116.5, 203.5), (129.5, 213.0))):
        cx, cy, r = v(f'cx{n}', cx), v(f'cy{n}', cy), v(f'r{n}', 7.6)
        hw, top = v(f'hw{n}', 2.6), v(f'top{n}', cy - 12.4)
        out += plus(ellipse(cx, cy, r), box(cx - hw, top, cx + hw, cy))
    return [(BLACK, out)]


# ---- the black pictures along the bottom ----
def black(*bx):
    def add(fn):
        S.elements[fn.__name__] = (bx, lambda v: [(BLACK, fn(v))])
        return fn
    return add


def points(v, name, pts):
    """Points that are each fitted on their own."""
    return [(v(f'{name}{i}x', x), v(f'{name}{i}y', y)) for i, (x, y) in enumerate(pts)]


def runner_shapes(v, at=(0.0, 0.0), k=1.0):
    """The running figure: a round head, an upright body, an arm ahead at the top, one behind, a leg stretched
    back. at, k: where and how big (the small one in the first picture is the same figure)."""
    hx, hy = 198.3, 234.8
    def put(pts):
        return [(hx + at[0] + (x - hx) * k, hy + at[1] + (y - hy) * k) for x, y in pts]
    l, r, top, bottom = v('l', 202.4), v('r', 205.4), v('top', 231.0), v('bottom', 250.0)
    parts = [
        ellipse(v('hx', hx), v('hy', hy), v('hr', 3.5)),
        box(l, top, r, bottom),
        [(l, top), (v('ax', 209.6), top), (v('ax', 209.6) + v('as', 1.2), v('ab', 233.7)), (r, v('ab', 233.7))],
        [(r, v('ly', 235.3)), (v('fx', 219.3), bottom), (v('fx', 219.3) - v('fw', 3.9), bottom),
         (r, v('ly', 235.3) + v('lt', 5.1))],
        [(r, v('hip', 242.9)), (r + 2.8, v('hip', 242.9)), (r + 5.9, v('hipb', 245.8)), (r, v('hipb', 245.8))],
        [(v('bx', 196.9), v('by', 240.2)), (l, v('by', 240.2) - 0.2), (l, v('bb', 242.7)), (v('bx', 196.9) + 2.4, v('bb', 242.7))],
    ]
    return plus(*[put(q) for q in parts])


@black(193, 228, 223, 253)
def runner(v):
    return runner_shapes(v)


@black(0, 224, 33, 256)
def slip(v):
    """The small running figure, a ! over it, a streak either side."""
    figure = Vars(S.values, 'runner')       # the runner as fitted; not this picture's to move
    k = v('k', 0.513)
    bang_ = [(14.9, 227.2), (17.9, 227.2), (16.8, 235.3), (16.0, 235.3)]
    return (runner_shapes(figure, (v('x', 10.5) - 198.3, v('y', 239.4) - 234.8), k)
            + plus(points(v, 'b', bang_), points(v, 'l', [(9.9, 246.2), (2.3, 248.2), (3.6, 251.5)]),
                   points(v, 'r', [(22.4, 246.3), (30.2, 249.3), (28.6, 252.1)])))


@black(34, 224, 64, 256)
def bolt(v):
    return plus(points(v, 'p', [(57.2, 226.6), (48.6, 238.5), (60.2, 238.5), (37.4, 254.0), (48.4, 242.0), (38.6, 242.0)]))


def bomb_at(v, n, cx, cy, r, hw, top):
    cx, cy, r = v(f'cx{n}', cx), v(f'cy{n}', cy), v(f'r{n}', r)
    hw = v(f'hw{n}', hw)
    return plus(ellipse(cx, cy, r), box(cx - hw, v(f'top{n}', top), cx + hw, cy))


@black(66, 224, 96, 256)
def bomb(v):
    return bomb_at(v, 0, 81.0, 243.5, 10.7, 3.6, 227.4)


@black(96, 224, 130, 256)
def bombs3(v):
    return (bomb_at(v, 0, 112.0, 234.5, 5.8, 1.9, 226.0) + bomb_at(v, 1, 104.0, 249.0, 5.8, 1.9, 240.4)
            + bomb_at(v, 2, 121.2, 249.0, 5.8, 1.9, 240.4))


@black(132, 226, 154, 254)
def skull(v):
    """A skull over crossed bones, from the original's pixel rows: round above, the cheeks coming in to hard corners
    and the upper teeth; two round eyes, a nose; under a gap that curves up at its ends (the smile), the jaw; each
    bone a bar with a knob on either side of its ends."""
    cx = 143.0
    half = [(0, 228.45), (2.0, 228.6), (3.4, 229.4), (4.5, 230.5), (5.0, 231.5), (5.3, 232.6), (5.25, 233.8),
            (4.75, 235.5), (4.25, 236.5), (3.95, 237.5), (3.5, 238.7, True), (2.2, 239.3, True), (1.8, 240.2, True)]
    head_ = smooth([(cx + x, y) + tuple(q) for x, y, *q in half] + [(cx - x, y) + tuple(q) for x, y, *q in half[:0:-1]])
    eyes = [ellipse(cx + sx * 2.0, 235.63, 1.27, 1.24) for sx in (-1, 1)]
    nose = [(cx, 236.9), (cx + 1.0, 238.8), (cx - 1.0, 238.8)]
    jaw = curve([(cx - 2.3, 240.7), (cx, 241.9, 0), (cx + 2.3, 240.7), (cx + 1.1, 243.2), (cx - 1.1, 243.2)])
    bx, by0, by1, bw, kr = v('bx', 5.9), v('by0', 244.3), v('by1', 250.3), v('bw', 1.8), v('kr', 1.05)
    bones = []
    for sign in (1, -1):
        a, b = (cx - sign * bx, by0), (cx + sign * bx, by1)
        bones += stroke([a, b], bw, cap='flat')
        d = (b[0] - a[0], b[1] - a[1])
        n = math.hypot(*d)
        ux, uy = d[0] / n, d[1] / n
        for e, sgn in ((a, -1), (b, 1)):
            for side in (1, -1):
                bones += plus(ellipse(e[0] + sgn * ux * 0.5 - side * uy * 0.95, e[1] + sgn * uy * 0.5 + side * ux * 0.95, kr))
    return plus(head_) + minus(*eyes, nose) + plus(jaw) + bones


@black(160, 224, 193, 256)
def tube(v):
    """A tube lying up to the right: round at the bottom end, filled to near the top, the top end an empty frame;
    the bubbles in it."""
    ox, oy = v('ox', 163.9), v('oy', 253.2)
    hw, l1, l2, t = v('hw', 3.35), v('l1', 25.5), v('l2', 34.4), v('t', 1.0)
    def place(pts):
        q = math.sqrt(0.5)
        return [(ox + (u + w) * q, oy + (-u + w) * q) for u, w in pts]
    body = rounded([(0, -hw), (l1, -hw), (l1, hw), (0, hw)], [v('r', 2.2), 0, 0, v('r', 2.2)])
    out = plus(place(body), place(box(l1 - 0.1, -hw, l2, hw)))
    out += minus(place(box(l1, -hw + t, l2 - t, hw - t)))
    # the bubbles in it, where the original's pixels have them
    for x, y, r in ((175.5, 239.6, 1.1), (173.0, 243.6, 1.3), (175.5, 242.5, 0.5), (170.3, 244.9, 0.65), (169.5, 246.9, 0.4)):
        out += minus(ellipse(x, y, r, steps=32))
    return out


@black(226, 226, 255, 255)
def ball(v):
    """A ball: a round shine and, under it, a longer one along the edge."""
    cx, cy, r = v('cx', 240.2), v('cy', 240.6), v('r', 12.0)
    shine = smooth([(247.9, 239.4), (249.5, 238.6), (250.2, 240.6), (249.8, 244.4), (248.5, 246.4), (247.9, 245.4),
                    (247.9, 242.5), (247.1, 240.5)])
    return plus(ellipse(cx, cy, r)) + minus(ellipse(v('sx', 246.1), v('sy', 235.5), v('srx', 1.9), v('sry', 1.7)), shine)


if __name__ == '__main__':
    S.main()
