"""icon.py: Jet2's icon, JET and a taller 2 on one line over a pink bar, drawn here and written for every system:

  art/jet2.ico                    Windows: built into Jet2.exe and launcher.exe (host/jet2.rc, launch/launcher.rc)
  art/jet2.icns                   macOS: Jet2.app's (tools/package.py)
  host/icon.h                     macOS and Linux: the PNGs the windows take theirs from
  android/res/drawable/icon.xml   Android

  python tools/icon.py            writes them all (needs Pillow); the build uses them as they are
"""
import io
import struct
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw

PORT = Path(__file__).resolve().parent.parent
GROUND, BLOCK, PINK, YELLOW, WHITE = '#1B1030', '#2A1746', '#FF4FC3', '#FFBE00', '#FFFFFF'
# the letters, 36 wide and 39 tall, as rectangles (x0, y0, x1, y1); they lean by SHEAR
GLYPHS = {
    'J': [(24, 0, 36, 39), (0, 29, 36, 39), (0, 20, 12, 39)],
    'E': [(0, 0, 12, 39), (0, 0, 36, 9), (0, 15, 30, 24), (0, 29, 36, 39)],
    'T': [(0, 0, 36, 10), (12, 0, 24, 39)],
    '2': [(0, 0, 36, 9), (24, 0, 36, 22), (0, 12, 36, 22), (0, 12, 12, 39), (0, 29, 36, 39)],
}
SHEAR, GAP = 0.20, 6


def box(x0, y0, x1, y1, fill):
    return fill, [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def word(text, x, y, scale, fill, grow=0.0):
    """The polygons of text with its top left at (x, y); grow fattens every stroke."""
    for i, c in enumerate(text):
        left = x + i * (36 + GAP) * scale
        for x0, y0, x1, y1 in GLYPHS[c]:
            corners = ((x0 - grow, y0 - grow), (x1 + grow, y0 - grow), (x1 + grow, y1 + grow), (x0 - grow, y1 + grow))
            yield fill, [(left + (px + (39 - py) * SHEAR) * scale, y + py * scale) for px, py in corners]


def two(x, y, scale, shadow):
    yield from word('2', x + shadow, y + shadow, scale, PINK, 1.6)
    yield from word('2', x, y, scale, GROUND, 1.6)
    yield from word('2', x, y, scale, WHITE)


def ground():
    yield box(0, 0, 1, 1, GROUND)
    yield box(0, 0, 92 / 108, 48 / 108, BLOCK)
    yield box(30 / 108, 48 / 108, 92 / 108, 1, BLOCK)


def line():
    """The icon, in a square of side 1."""
    yield from ground()
    s, base = 0.00368, 0.60
    s2 = s * 1.75
    jet = (3 * 36 + 2 * GAP) * s
    x = (1 - (jet + 7 * s + (36 + 39 * SHEAR) * s2)) / 2 - 0.008
    yield box(0, base + 0.045, 1, base + 0.115, PINK)
    yield from word('JET', x, base - 39 * s, s, YELLOW)
    yield from two(x + jet + 7 * s, base - 39 * s2, s2, 0.014)


def small():
    """At 24 pixels and below JET cannot be read: the 2 alone, over the bar."""
    yield from ground()
    s = 0.0172
    yield from two((1 - (36 + 39 * SHEAR) * s) / 2 - 0.02, 0.07, s, 0.05)
    yield box(0, 0.85, 1, 0.97, PINK)


def picture(size, margin=0.0, radius=0.16):
    """The icon at one size, its corners rounded, with an empty margin about it (both parts of its side)."""
    n = 2048
    if size <= 24:
        shapes, crop = small(), (0, 0, 1)
    elif size <= 48:
        shapes, crop = line(), (0.085, 0.085, 0.84)   # closer, so that the letters are larger
    else:
        shapes, crop = line(), (0, 0, 1)
    image = Image.new('RGBA', (n, n))
    draw = ImageDraw.Draw(image)
    side = n * (1 - 2 * margin)
    for fill, points in shapes:
        draw.polygon([tuple(n * margin + (p - c) / crop[2] * side for p, c in zip(point, crop)) for point in points], fill=fill)
    mask = Image.new('L', (n, n))
    ImageDraw.Draw(mask).rounded_rectangle((n * margin, n * margin, n * (1 - margin) - 1, n * (1 - margin) - 1), side * radius, 255)
    image.putalpha(ImageChops.multiply(image.getchannel('A'), mask))
    return image.resize((size, size), Image.LANCZOS)


def mac(size):
    return picture(size, 100 / 1024, 0.225)   # the shape and the margin of a Mac's icons


def png(image):
    out = io.BytesIO()
    image.save(out, 'PNG', optimize=True)
    return out.getvalue()


def ico():
    """The sizes Windows asks for from 100% to 400%: bitmaps, and the largest a PNG."""
    entries = []
    for size in (16, 20, 24, 32, 40, 48, 64, 96, 128, 256):
        image = picture(size)
        if size == 256:
            data = png(image)
        else:
            pixels = image.transpose(Image.FLIP_TOP_BOTTOM).tobytes('raw', 'BGRA')
            data = struct.pack('<IiiHHIIiiII', 40, size, size * 2, 1, 32, 0, len(pixels), 0, 0, 0, 0) + pixels + bytes((size + 31) // 32 * 4 * size)
        entries.append((size, data))
    head, at = struct.pack('<HHH', 0, 1, len(entries)), 6 + 16 * len(entries)
    for size, data in entries:
        head += struct.pack('<BBBBHHII', size % 256, size % 256, 0, 0, 1, 32, len(data), at)
        at += len(data)
    return head + b''.join(data for _, data in entries)


def header():
    def arrays(sizes, draw):
        text = ''
        for size in sizes:
            data = png(draw(size))
            rows = '\n'.join('\t' + ' '.join(f'{b},' for b in data[i:i + 32]) for i in range(0, len(data), 32))
            text += f'static const unsigned char s_icon{size}[] = {{\n{rows}\n}};\n'
        return text + 'static const struct { const unsigned char * png; size_t size; } s_icons[] = {\n' + ''.join(
            f'\t{{ s_icon{size}, sizeof s_icon{size} }},\n' for size in sizes) + '};\n'
    return f'''// Jet2's icon for the windows SDL makes, the game's and the launcher's. Made by tools/icon.py: change it there.
// (Windows' is art/jet2.ico, a resource of each executable.)
#pragma once
#include <SDL3/SDL.h>

#ifdef __APPLE__
{arrays((512,), mac)}#else
{arrays((256, 16, 24, 32, 48, 64, 128), picture)}#endif

// Gives the window the first, with the others for where a desktop shows it at their sizes.
static void SetWindowIcon(SDL_Window * window) {{
	SDL_Surface * icon = nullptr;
	for (const auto & each : s_icons) {{
		SDL_Surface * surface = SDL_LoadPNG_IO(SDL_IOFromConstMem(each.png, each.size), true);
		if (!surface) continue;
		if (!icon) {{
			icon = surface;
			continue;
		}}
		SDL_AddSurfaceAlternateImage(icon, surface);
		SDL_DestroySurface(surface);
	}}
	if (!icon) return;
	SDL_SetWindowIcon(window, icon);
	SDL_DestroySurface(icon);
}}
'''


def android():
    paths = ''.join(f'    <path android:fillColor="{fill}" android:pathData="M{" ".join(f"{x * 108:.2f},{y * 108:.2f}" for x, y in points)}z" />\n'
                    for fill, points in line())
    return f'''<?xml version="1.0" encoding="utf-8"?>
<!-- made by tools/icon.py -->
<vector xmlns:android="http://schemas.android.com/apk/res/android" android:width="108dp" android:height="108dp" android:viewportWidth="108" android:viewportHeight="108">
{paths}</vector>
'''


if __name__ == '__main__':
    (PORT / 'art').mkdir(exist_ok=True)
    (PORT / 'art/jet2.ico').write_bytes(ico())
    mac(1024).save(PORT / 'art/jet2.icns', append_images=[mac(size) for size in (32, 64, 128, 256, 512)])
    (PORT / 'host/icon.h').write_text(header(), newline='\n')
    (PORT / 'android/res/drawable/icon.xml').write_text(android(), newline='\n')
