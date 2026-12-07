"""hdlook.py TEXTURE X0 Y0 X1 Y1 OUT.png [--scale N] [--alpha] [--print]: a part of a dumped texture, enlarged with
its pixels kept square and a ruler in the texture's pixels, to draw it from. TEXTURE is the start of a name in
texdump. --alpha shows the alpha alone; --print writes the alpha (0..f) and the colours of the part as text."""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent


def load(name):
    path = next((ROOT / 'texdump').glob(f'{name}*.png'))
    return np.asarray(Image.open(path).convert('RGBA'))


def picture(pixels, x0, y0, scale, alpha_only=False, ground=(30, 90, 30)):
    """pixels (h, w, 4) enlarged, over the ground colour, a ruler along the top and left: a tick every pixel, a
    longer one and the number every 4."""
    h, w = pixels.shape[:2]
    a = pixels[..., 3:4].astype(np.float32) / 255
    rgb = np.broadcast_to(a * 255, (h, w, 3)) if alpha_only else pixels[..., :3] * a + np.array(ground) * (1 - a)
    body = Image.fromarray(rgb.astype(np.uint8)).resize((w * scale, h * scale), Image.NEAREST)
    m = 22
    out = Image.new('RGB', (w * scale + m, h * scale + m), (0, 0, 0))
    out.paste(body, (m, m))
    d = ImageDraw.Draw(out)
    for i in range(w + 1):
        x = m + i * scale
        big = (x0 + i) % 4 == 0
        d.line([(x, m - (8 if big else 3)), (x, m)], fill=(255, 255, 0))
        if big:
            d.text((x + 1, 0), str(x0 + i), fill=(255, 255, 0))
    for i in range(h + 1):
        y = m + i * scale
        big = (y0 + i) % 4 == 0
        d.line([(m - (8 if big else 3), y), (m, y)], fill=(255, 255, 0))
        if big:
            d.text((0, y + 1), str(y0 + i), fill=(255, 255, 0))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('texture')
    ap.add_argument('box', nargs=4, type=int)
    ap.add_argument('out', nargs='?')
    ap.add_argument('--scale', type=int, default=16)
    ap.add_argument('--alpha', action='store_true')
    ap.add_argument('--print', action='store_true')
    a = ap.parse_args()
    x0, y0, x1, y1 = a.box
    part = load(a.texture)[y0:y1, x0:x1]
    if a.out:
        picture(part, x0, y0, a.scale, a.alpha).save(a.out)
    if a.print:
        print('alpha, x from', x0)
        for y in range(y0, y1):
            print(f'{y:3d} ' + ''.join('.' if v == 0 else '%x' % (v // 17) for v in part[y - y0, :, 3]))
        print('brightness (0..f) where alpha > 0')
        for y in range(y0, y1):
            print(f'{y:3d} ' + ''.join(' ' if p[3] == 0 else '%x' % (int(p[:3].mean()) // 17) for p in part[y - y0]))


if __name__ == '__main__':
    main()
