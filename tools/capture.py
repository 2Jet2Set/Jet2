"""capture.py: a slow-motion side by side of the same play at 60 Hz and at 240 Hz, as a GIF (for the README).

    python tools/capture.py                                   Shibuya Terminal as Gum, boosting
    python tools/capture.py 1,10,0 --input "up@p0+6,lookleft@p1+2" --from 1 --to 3

Each update rate runs once through tools/test.py with JSRF_FAST (every tick is drawn) and JSRF_CAPTURE (every frame
from --from to --to seconds after play begins, to capture.bin), with the same scripted presses. The GIF plays a frame
of the 240 Hz run every 0.02 s (the shortest delay browsers keep), about a fifth of the real speed; the 60 Hz side
holds each of its frames for four.
"""
import argparse, subprocess, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'build' / 'capture'


def frames(path):
    data = np.fromfile(path, dtype=np.uint8)
    w, h = data[:8].view(np.uint32)
    n = (len(data) - 8) // (w * h * 4)
    return data[8:8 + n * w * h * 4].reshape(n, h, w, 4)[..., 2::-1]   # BGRA to RGB


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('where', nargs='?', default='1,20,2')
    ap.add_argument('--input', default='up@p0+6,b@p1,lookleft@p1.5+1.5')
    ap.add_argument('--from', dest='start', type=float, default=1.2)
    ap.add_argument('--to', dest='end', type=float, default=3.2)
    ap.add_argument('--size', default='960x540', help='the window of each run')
    ap.add_argument('--scale', type=float, default=0.5, help='each side of the GIF, as a share of --size')
    ap.add_argument('--out', type=Path, default=OUT / 'compare.gif')
    a = ap.parse_args()

    runs = {}
    for logic in (60, 240):
        out = OUT / f'{logic}hz'
        cmd = [sys.executable, str(ROOT / 'tools' / 'test.py'), a.where, '--fast', '--logic', str(logic),
               '--size', a.size, '--for', f'{a.end + 0.5:g}', '--input', a.input, '--out', str(out),
               '--env', 'JSRF_CANS=20', '--env', f'JSRF_CAPTURE=p{a.start:g},p{a.end:g}', '--timeout', '120']
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode or not (out / 'capture.bin').exists():
            sys.exit(f'{logic} Hz run failed:\n{r.stdout}{r.stderr}')
        runs[logic] = frames(out / 'capture.bin')
        print(f'{logic} Hz: {len(runs[logic])} frames')

    slow, fast = runs[60], runs[240]
    count = min(len(fast), len(slow) * 4)
    h, w = fast.shape[1:3]
    sw, sh = int(w * a.scale), int(h * a.scale)
    gap = 8
    font = ImageFont.load_default(size=max(14, sh // 12))
    images = []
    for i in range(count):
        frame = Image.new('RGB', (sw * 2 + gap, sh), (0, 0, 0))
        for x, pic, label in ((0, slow[i // 4], '60 Hz'), (sw + gap, fast[i], '240 Hz')):
            frame.paste(Image.fromarray(np.ascontiguousarray(pic)).resize((sw, sh), Image.LANCZOS), (x, 0))
            ImageDraw.Draw(frame).text((x + 10, 8), label, font=font, fill='white', stroke_width=3, stroke_fill='black')
        images.append(frame.quantize(colors=256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE))
    a.out.parent.mkdir(parents=True, exist_ok=True)
    images[0].save(a.out, save_all=True, append_images=images[1:], duration=20, loop=0, optimize=False)
    print(f'{a.out}: {count} frames, {a.out.stat().st_size / 1e6:.1f} MB')


if __name__ == '__main__':
    main()
