# Jet Set Radio Future, decompiled

All of it, back in source. Smilebit's game, their MUSASHI engine, CRI's ADX audio and the Microsoft libraries it
shipped with, in C and C++. All 7,729 of its functions compile back to the exact bytes of the USA Xbox XBE.

Smilebit called it Jet2. The build path is still sitting in the header:
`D:\Jet2\Src\JetData\Jet2___Xbox_X_BOX_ReleasePresent\Jet2.exe`, 28 January 2002.

<!-- progress: written by tools/commit.py -->
|  | Now |
| --- | ---: |
| Objects finished | 953 of 953 (100.0%) |
| Functions matched | 7,729 of 7,729 (100.0%) |
| Fakematched functions | 56 |
| Other fake layout | 43 |
| Bytes matched | 1,750,261 of 1,750,261 (100.0%) |
<!-- /progress -->

The `fold_*` and `unwind_*` files are build scaffolding, not game code: they stand in for functions Smilebit compiled
but never called, which the linker dropped after they had decided which copy of each duplicated function it keeps.

## What's in here

- `src/JSRF/`: the game. Skaters, cops, missions, graffiti, menus.
- `src/MUSASHI/`: Smilebit's engine. Rendering, sound, files, input.
- `src/CRI/`: CRI's ADX audio.
- `src/XDK/`: Microsoft's side. Direct3D, DirectSound, the CRT, USB.

One file per original object file, as near as the XBE shows. Everything has a name; where the code doesn't settle
it, the best guess has `_MAYBE` on the end.

## Proof

Make an image of your own disc. You also need the XDK 4361 (its `bin/vc7`, `include` and `lib` go into
`.local/xdk/4361/`) and `ml.exe` of Macro Assembler 6.15.8803, from the Visual C++ 6.0 Processor Pack (into
`.local/tools/masm/`). Then:

```text
python tools/disc.py "JSRF - Jet Set Radio Future (USA).iso" --output .local/xbox/files --extract default.xbe
powershell -ExecutionPolicy Bypass -File tools/setup_windows.ps1
.local/venv-win/Scripts/python.exe tools/match.py --compose .local/build/verify/composed.xbe
.local/venv-win/Scripts/python.exe tools/truth.py
.local/venv-win/Scripts/python.exe tools/xbewrite.py --from .local/build/truth/t.exe --out .local/build/default.xbe
certutil -hashfile .local/build/default.xbe SHA256
```

`disc.py` copies `default.xbe` off the disc image. Setup checks your files against their hashes. `match.py` compiles everything, links it with the XDK 4361 linker and checks every function against the
retail XBE; `truth.py` measures the link against it; `xbewrite.py` writes the XBE, taking the signature, the title
images and the Dolby firmware from your own. The hash it ends on is your
disc's: `fd19055756719893c466302809b433b785ecf5732df0441286f3f605f0f3ef9c`.

## Shoutouts

- KeybadeBlox and co, for their JSRF videos and getting the decomp started. Their repo is
  [JSRF-Decompilation](https://codeberg.org/KeybadeBlox/JSRF-Decompilation), and they don't want AI slop in it.
- Smilebit, for making the dopest game of all time.
