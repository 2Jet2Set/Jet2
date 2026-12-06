# Jet Set Radio Future for PC

### The real game, rebuilt from source, running natively on Windows.

**Not an emulator. Not a recompilation. A source port.**

Jet2PC takes [Jet2](https://github.com/2Jet2Set/Jet2), the complete source decompilation of Jet Set Radio Future, and
compiles that C++ into a native 64-bit Windows game with a DirectX 11 renderer. No Xbox is being emulated, and no
Xbox machine code is translated at runtime. It's the game's own code, built for your PC.

**[⬇ Download the latest release](https://github.com/2Jet2Set/Jet2PC/releases)** · bring your own ISO · press Play

---

## Why a source port matters

| | Emulator | Static recompilation | **Jet2PC (source port)** |
| --- | --- | --- | --- |
| What runs | The Xbox, simulated | Xbox machine code, translated | **The game's own source, compiled for x64** |
| Overhead | Heavy | Light | **None, it's a native PC game** |
| Can the game be changed? | Hacks and patches | Hard, it's still assembly | **Yes, it's readable code** |
| High refresh rate | Usually breaks the game | Usually breaks the game | **Real 120/240 Hz logic, same game speed** |
| Draw distance, fog, widescreen | Limited | Limited | **Rebuilt properly in the code** |

Because the port has the source, it can fix things the right way: the game's logic itself ticks at 120 or 240 Hz,
widescreen is real widescreen with the HUD moved to the edges, and draw distance goes past the edge of every stage.

---

## Features

- 🖥️ **Any resolution, real widescreen.** The picture keeps its proportions and the HUD moves to the screen edges.
- ⚡ **60, 120 or 240 Hz.** The game logic actually runs that fast, not frame interpolation, and the game plays at
  the same speed at every rate.
- 🔭 **Draw distance up to 22,000 units.** The original stops at 5,000. Objects, people and tags go from 500 to 22,000.
  See all of Tokyo-to at once.
- 🌫️ **Optional no fog.**
- 🎥 **Freelook camera** on the right stick.
- 🎵 **Music shuffle.** Random songs from the chapter or from the whole soundtrack.
- ⏭️ **Hold Start to skip any cutscene**, seen before or not.
- 🪟 **Borderless fullscreen** with instant switching.
- 🎮 **Xbox controller or keyboard**, with vibration.
- 🕹️ **Authentic mode.** One click plays the untouched original code, compiled exactly as on the Xbox, at 640x480,
  4:3 and 60 Hz. It's the reference every change is checked against.
- 🐛 **Press F12 for a bug report.** A screenshot plus a snapshot of the game's state, ready to attach.

Every story mission plays start to finish.

---

## Play it in 3 steps

1. **Download** the `Jet2PC-…zip` from [Releases](https://github.com/2Jet2Set/Jet2PC/releases) (under **Assets**,
   not "Source code") and unzip it anywhere.
2. **Drop your ISO** of Jet Set Radio Future (USA Xbox release) into that folder.
3. **Run `launcher.exe`** and press **Play**.

The first launch unpacks the ISO into a `game` folder (a minute or two). After that you can delete the ISO.

> **Needs:** Windows 10 or 11 and a DirectX 11 graphics card.
> **No game files are included.** You need your own copy of the game.
> If Windows SmartScreen appears, click **More info → Run anyway**.

Saves go in `save/`. Settings live in the launcher, plus in game on the title screen, in the garage
(**Save → Settings**), and on the pause screen with **Y**.

---

## Controls

| Pad | Keyboard |
| --- | --- |
| Left stick | W A S D |
| Right stick (camera) | Arrow keys |
| A / B / X / Y | Space / K / J / I |
| Black / White | 1 / 2 |
| Left / Right trigger | Q / E |
| D-pad | T / G / F / H |
| Start / Back | Enter / Backspace |

---

## Launcher settings

| Setting | What it does |
| --- | --- |
| **Mode** | Modern (the port) or Authentic (the original code, as on the Xbox) |
| **Resolution / Fullscreen** | Any resolution; fullscreen is borderless |
| **Update rate** | 60, 120 or 240 Hz game logic |
| **Draw distance** | 5,000 (original) up to 22,000 |
| **Object draw distance** | 500 (original) up to 22,000 |
| **No fog** | Removes distance fog |
| **Use visibility list** | The original's culling lists. They're wrong in places (some visible buildings vanish); turn it off to draw every building at some cost in speed |
| **Freelook** | Free camera on the right stick |
| **Start in** | Intros, title screen, or straight into any stage as any character |

---

## Building from source

*For developers. To play, just grab a release.*

The build needs two tools the repo can't legally include: Microsoft's **XDK 4361** (its VC7 compiles the game) and
**MASM 6.15.8803** (`ml.exe`, from the Visual C++ 6.0 Processor Pack). You also need the Visual Studio Build Tools
(x86) and Python.

```sh
git clone --recursive https://github.com/2Jet2Set/Jet2PC.git
python build.py --xdk "C:\Program Files\Microsoft Xbox SDK" --masm C:\ml\ml.exe   # first build, copies tools to .local
python build.py                                                                    # every build after
```

This produces the same layout as a release, in the repo root:

| Output | What it is |
| --- | --- |
| `jsrf.exe` | The x64 port: Jet2's game, MUSASHI and CRI source, with the port's versions from `src/` and the host layer in `host/` |
| `jsrf_x86.exe` | Authentic mode: Jet2's code compiled by VC7 as on the Xbox (`--no-x86` skips it) |
| `launcher.exe` | The launcher |

Put the ISO or a `game` folder beside them and run the launcher. The game reads its files from `JSRF_DATA` if set,
otherwise from `game/`. Xbox library functions not yet implemented link as stubs that log their first call to
`jsrf.log`.

### Testing

`tools/test.py` boots straight into a mission at real speed, muted, skips logos, cutscenes and text boxes, and reports
what the game logged. It exits 1 if the game crashed, hung or didn't exit.

```sh
python tools/test.py                              # Dogenzaka Hill as Beat, 5 s of play
python tools/test.py 1,0,6 --shots 1              # the Garage as Yoyo, a screenshot a second
python tools/test.py 1,10,0 --input "up@p0+4,a@p2"   # hold up for 4 s, press A at 2 s
python tools/test.py sweep                        # every story stage, 5 s each, 12 at a time
python tools/test.py sweep --authentic            # the same in Authentic mode
```

Tests use their own settings (640x480 window) and save folder in `build/test`. Flags: `--for` seconds of play,
`--exe` another build, `--authentic`, `--sound`, `--fast` (no clock, quicker, sound lags).

### Environment variables

| Variable | Effect |
| --- | --- |
| `JSRF_START=title` | Boot past the logos to the title screen |
| `JSRF_START=ch,mission,char` | Straight into a mission (`1,0,6` the Garage, `1,10,0` Dogenzaka Hill as Beat; see `host/start.cpp`) |
| `JSRF_FAST=1` | Don't wait for the clock |
| `JSRF_AUTO=1` | Skip event scenes and text boxes |
| `JSRF_EXIT=p8,60` | Exit 8 s after play begins or at 60 s, whichever first |
| `JSRF_SHOT=n` | Screenshot every n seconds |
| `JSRF_INPUT` | Scripted presses |
| `JSRF_CAPTURE=p1,p4` | Every frame drawn between those times to `capture.bin` (`tools/capture.py` makes a 60 vs 240 Hz GIF) |
| `JSRF_INI`, `JSRF_SAVE` | Settings file and save folder |
| `JSRF_DUMP=<frame>` | Log every draw in that frame, with its shaders |
| `JSRF_VIEW=t0\|t1\|v0\|v1` | Draw only one input of the texture stages |
| `JSRF_REPORT=s1,s2,...` | Save an F12 report at those seconds |
| `JSRF_PROFILE=1` | Sample where time goes into `profile.txt` every 5 s (after `JSRF_PROFILE_SKIP`, default 15); `python tools/profile.py profile.txt 40` names the busiest functions from `build/jsrf.map` |

---

*Jet Set Radio Future is © SEGA. This project includes no game assets and is not affiliated with SEGA.*
