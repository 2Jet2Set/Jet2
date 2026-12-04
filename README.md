**Looking for the PC source port? [Click here](https://github.com/2Jet2Set/Jet2PC).**

# Jet Set Radio Future, decompiled

All of it, back in source. Smilebit's game, their MUSASHI engine, the libraries it
shipped with, in C and C++.

**It builds the game.** Every one of its 7,729 functions compiles to the original bytes, and the whole thing links
back into the USA Xbox XBE byte for byte, down to the same SHA-256 as the retail disc.

Why Jet2: The build path is sitting in the header:
`D:\Jet2\Src\JetData\Jet2___Xbox_X_BOX_ReleasePresent\Jet2.exe`, 28 January 2002.

Shoutout KeybadeBlox and co, for their JSRF research and getting the decomp started. Their repo is [JSRF-Decompilation](https://codeberg.org/KeybadeBlox/JSRF-Decompilation), they don't want AI slop in it.

<!-- progress: written by tools/commit.py -->
|  | Now |
| --- | ---: |
| Objects finished | 822 of 822 (100.0%) |
| Functions matched | 7,735 of 7,735 (100.0%) |
| Fakematched functions | 1383 |
| Other fake layout | 813 |
| Linked XBE bytes matched | 1,750,261 of 1,750,261 (100.0%) |
<!-- /progress -->

## What's in here

- `src/JSRF/`: the game. Skaters, cops, missions, graffiti, menus.
- `src/MUSASHI/`: Smilebit's engine. Rendering, sound, files, input.
- `src/CRI/`: CRI's ADX audio.
- `src/XDK/`: Microsoft's side. Direct3D, DirectSound, the CRT, USB.

## Proof

You need Windows, Python 3, an image of your own disc, the XDK 4361 and `ml.exe` of Macro Assembler 6.15.8803 (from
the Visual C++ 6.0 Processor Pack). One command:

```text
powershell -ExecutionPolicy Bypass -File tools/build.ps1 -Iso "JSRF - Jet Set Radio Future (USA).iso" -Xdk "C:\Program Files\Microsoft Xbox SDK" -Masm C:\path\to\ml.exe
```

About a minute later:

```text
  .local\build\default.xbe
  SHA-256 fd19055756719893c466302809b433b785ecf5732df0441286f3f605f0f3ef9c
  Identical to the retail Jet Set Radio Future.
```

It copies `default.xbe` off your disc and the compiler and assembler into `.local`, checks all three against their
hashes, compiles all 953 objects, links them with the XDK linker and writes the XBE, taking the signature, title
images and Dolby firmware from your own. After the first run, `tools/build.ps1` alone rebuilds.
