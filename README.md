# Jet Set Radio Future for PC

Jet Set Radio Future running natively on Windows. It is built from [Jet2](https://github.com/2Jet2Set/Jet2), the
complete source decompilation of the Xbox game. It is not an emulator.

You need your own copy of the game: a disc image (ISO) of the USA Xbox release. No game files are included.

## How to play

1. Download the latest zip from [Releases](https://github.com/2Jet2Set/Jet2PC/releases) and unzip it anywhere.
2. Put your Jet Set Radio Future ISO in that folder.
3. Double-click `launcher.exe` and press **Play**.

The first time, the launcher unpacks your ISO into a folder called `game`, which takes a minute or two. You can also
drop the ISO onto the launcher window, or pick it when it asks. When `game` is there, you can delete the ISO.

If Windows says it protected your PC, click **More info**, then **Run anyway**.

You need Windows 10 or 11 and a graphics card that supports DirectX 11. An Xbox controller works, and so does the
keyboard.

## Settings

The launcher sets the resolution, fullscreen, freelook and the update rate, and whether to skip the intro. The game
keeps the picture's proportions at the selected resolution and moves the HUD to the screen edges. Fullscreen is
borderless: the monitor stays at its desktop resolution and the picture fills it, so switching is instant.
**Update rate** is how often the game updates and draws each second (60, 120, 180 or 240); the game runs at the same
speed at every one. **Start in** goes straight into a stage as any character.

In game, the settings (vibration, music and effect volume, music shuffle, resolution and fullscreen) are on the title
screen's **Settings** entry, under **Save → Settings → Change Settings** in the garage, and on the pause screen with
**Y**. Music shuffle plays a random song from the chapter's music, or from all of it, and moves to the next song when
one ends.

Your saves are kept in the `save` folder.

If something looks wrong, press F12: it saves a screenshot and a report of that moment to the `reports` folder,
which you can attach to a bug report.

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

## Building from source

This section is for developers. If you just want to play, use a release.

Clone with the Jet2 source, which this repository carries as the `jet2` submodule:

    git clone --recursive https://github.com/2Jet2Set/Jet2PC.git

You need the Visual Studio Build Tools (x86) and the two tools of your own that Jet2 builds with: the XDK 4361, whose
VC7 compiles the game, and `ml.exe` of Macro Assembler 6.15.8803 from the Visual C++ 6.0 Processor Pack. The first
build copies them to `.local`:

    python build.py --xdk "C:\Program Files\Microsoft Xbox SDK" --masm C:\ml\ml.exe

After that `python build.py` is enough. It compiles Jet2's game, MUSASHI and CRI source, with the port's own versions
of some of its files from `src/` laid over it, and the host layer in `host/`, and writes `jsrf.exe` and `launcher.exe`
to the repository root, laid out like a release: put the ISO or a `game` folder beside them and run the launcher. An Xbox library function the port does not implement yet is linked as a stub that logs its first call to
`jsrf.log`.

The game reads its files from `JSRF_DATA` if set, else from `game` beside the executable.

For testing, `sh run.sh SECONDS SHOT_EVERY "start@12,a@20"` runs the game with scripted button presses and saves
screenshots. These environment variables help too:

- `JSRF_NOINTRO=1` boots past the logos to the title.
- `JSRF_START=chapter,mission,character` goes straight into a mission: `1,0,6` is the Garage, `1,10,0` Dogenzaka
  Hill as Beat (see `host/start.cpp`).
- `JSRF_DUMP=<frame>` logs every draw in that frame, with its shaders.
- `JSRF_VIEW=t0|t1|v0|v1` draws only one input of the texture stages.
- `JSRF_REPORT=s1,s2,...` saves an F12 report at those seconds after start.
- `JSRF_PROFILE=1` samples where the game spends its time and writes `profile.txt` every five seconds (past the first
  `JSRF_PROFILE_SKIP` seconds, 15 by default); `python tools/profile.py profile.txt 40` names the busiest functions
  from `build/jsrf.map`.
