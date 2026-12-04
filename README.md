**Looking for the PC source port? [Click here](https://github.com/2Jet2Set/Jet2PC).**

# Jet Set Radio Future, decompiled

All of it, back in source. Smilebit's game, their MUSASHI engine, the libraries it
shipped with, in C and C++.

**It builds the game.** Every one of its 7,735 functions compiles to the original bytes, and the whole thing links
back into the USA Xbox XBE byte for byte, down to the same SHA-256 as the retail disc.

Why Jet2: The build path is sitting in the header:
`D:\Jet2\Src\JetData\Jet2___Xbox_X_BOX_ReleasePresent\Jet2.exe`, 28 January 2002.

Shoutout KeybadeBlox and co, for their JSRF research and getting the decomp started. Their repo is [JSRF-Decompilation](https://codeberg.org/KeybadeBlox/JSRF-Decompilation), they don't want AI slop in it.

<!-- progress: written by tools/commit.py -->
|  | Now |
| --- | ---: |
| Objects finished | 822 of 822 (100.0%) |
| Functions matched | 7,735 of 7,735 (100.0%) |
| Fakematched functions | 1324 |
| Other fake layout | 809 |
| Linked XBE bytes matched | 1,750,261 of 1,750,261 (100.0%) |
<!-- /progress -->

The two fake rows count what isn't real source yet. A fakematched function gives the right bytes, but from code
nobody would have written, like a `volatile` that only forces a load. Fake layout is code or data that's only there to
put something at the right address. Every one is marked in the source and waiting for its real form.

The `fold_*` and `unwind_*` files are build scaffolding, not game code. The linker merges identical functions and keeps
one copy, and which copy it keeps depends on every function it sees, including ones Smilebit compiled but never
called. Those are gone from the XBE, so these files stand in for them.

## What's in here

- `src/JSRF/`: the game. Skaters, cops, missions, graffiti, menus.
- `src/MUSASHI/`: Smilebit's engine. Rendering, sound, files, input.
- `src/CRI/`: CRI's ADX audio.
- `src/XDK/`: Microsoft's side. Direct3D, DirectSound, the CRT, USB.

Everything has a name. Where the code doesn't settle it, the name is a best guess ending in `_MAYBE`.

## How it was done

Getting every byte back meant working out exactly how Visual C++ 7.0 and its linker make their decisions, partly by
stepping through them in a debugger and partly by measuring thousands of matched functions. That's all written down:

- [How the compiler decides the bytes](docs/compiler.md): the register allocator, stack frames, block layout,
  scheduling, loops and switches, by symptom.
- [Where bytes land](docs/layout.md): the order the compiler emits functions and data in, how the linker folds
  identical functions and picks the copy it keeps, and how data, `.bss` and commons are laid out.
- [How Smilebit wrote code](docs/smilebit.md): their habits, as the bytes show them.
- [Building and checking](docs/building.md): the toolchain, the flags, the link and how every function is verified.
- [What's open](docs/open.md): what is still fake and what is still a guess.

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
hashes, compiles all 822 objects, links them with the XDK linker and writes the XBE, taking the signature, title
images and Dolby firmware from your own. After the first run, `tools/build.ps1` alone rebuilds.
