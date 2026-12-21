import io
from pathlib import Path
from PIL import Image, ImageDraw

PORT = Path(__file__).resolve().parent.parent
GROUND, PINK, YELLOW, WHITE = '#000033', '#FF66CC', '#FFCC00', '#FFFFFF'
GLYPHS = {
    'J': [(24, 0, 36, 39), (0, 29, 36, 39), (0, 20, 12, 39)],
    'E': [(0, 0, 12, 39), (0, 0, 36, 9), (0, 15, 30, 24), (0, 29, 36, 39)],
    'T': [(0, 0, 36, 10), (12, 0, 24, 39)],
    '2': [(0, 0, 36, 9), (24, 0, 36, 22), (0, 12, 36, 22), (0, 12, 12, 39), (0, 29, 36, 39)],
}


def word(text, x, y, scale, fill, grow=0):
    for i, c in enumerate(text):
        for x0, y0, x1, y1 in GLYPHS[c]:
            x0, y0, x1, y1 = x0 - grow, y0 - grow, x1 + grow, y1 + grow
            yield fill, [(x + (i * 42 + px + (39 - py) * 0.2) * scale, y + py * scale)
                         for px, py in ((x0, y0), (x1, y0), (x1, y1), (x0, y1))]


def shapes():
    s, s2 = 0.0043, 0.0075
    mark = [*word('JET', 0, 39 * (s2 - s), s, YELLOW),
            *word('2', 127 * s + 0.014, 0.014, s2, PINK, 1.6),
            *word('2', 127 * s, 0, s2, GROUND, 1.6),
            *word('2', 127 * s, 0, s2, WHITE)]
    top, bottom = 39 * s2 + 0.045, 39 * s2 + 0.115
    xs = [x for _, points in mark for x, _ in points]
    ys = [y for _, points in mark for _, y in points]
    dx, dy = (1 - min(xs) - max(xs)) / 2, (1 - min(ys) - bottom) / 2
    yield GROUND, [(0, 0), (1, 0), (1, 1), (0, 1)]
    yield PINK, [(0, top + dy), (1, top + dy), (1, bottom + dy), (0, bottom + dy)]
    for fill, points in mark:
        yield fill, [(x + dx, y + dy) for x, y in points]


def picture(size, margin=0.0, radius=0.16):
    n = 2048
    a, b = n * margin, n * (1 - margin)
    image = Image.new('RGBA', (n, n))
    draw = ImageDraw.Draw(image)
    for fill, points in shapes():
        draw.polygon([(a + x * (b - a), a + y * (b - a)) for x, y in points], fill=fill)
    mask = Image.new('L', (n, n))
    ImageDraw.Draw(mask).rounded_rectangle((a, a, b - 1, b - 1), (b - a) * radius, 255)
    image.putalpha(mask)
    return image.resize((size, size), Image.LANCZOS)


def mac(size):
    return picture(size, 100 / 1024, 0.225)


def array(image):
    out = io.BytesIO()
    image.save(out, 'PNG', optimize=True)
    data = out.getvalue()
    return '\n'.join('\t' + ' '.join(f'{b},' for b in data[i:i + 32]) for i in range(0, len(data), 32))


def header():
    return f'''// made by tools/icon.py
#pragma once
#include <SDL3/SDL.h>

static const unsigned char s_icon[] = {{
#ifdef __APPLE__
{array(mac(512))}
#else
{array(picture(256))}
#endif
}};

static void SetWindowIcon(SDL_Window * window) {{
	SDL_Surface * icon = SDL_LoadPNG_IO(SDL_IOFromConstMem(s_icon, sizeof s_icon), true);
	if (!icon) return;
	SDL_SetWindowIcon(window, icon);
	SDL_DestroySurface(icon);
}}
'''


def android():
    paths = ''.join(f'    <path android:fillColor="{fill}" android:pathData="M{" ".join(f"{x * 108:.2f},{y * 108:.2f}" for x, y in points)}z" />\n'
                    for fill, points in shapes())
    return f'''<?xml version="1.0" encoding="utf-8"?>
<!-- made by tools/icon.py -->
<vector xmlns:android="http://schemas.android.com/apk/res/android" android:width="108dp" android:height="108dp" android:viewportWidth="108" android:viewportHeight="108">
{paths}</vector>
'''


if __name__ == '__main__':
    (PORT / 'art').mkdir(exist_ok=True)
    picture(256).save(PORT / 'art/jet2.ico')
    mac(1024).save(PORT / 'art/jet2.icns')
    (PORT / 'host/icon.h').write_text(header(), newline='\n')
    (PORT / 'android/res/drawable/icon.xml').write_text(android(), newline='\n')
