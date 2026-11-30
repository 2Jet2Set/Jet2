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

The launcher sets the resolution, widescreen, fullscreen, smooth motion and a frame limit, and whether to skip the
intro. In widescreen the 3D fills the window and the HUD stays at its edges. **Logic update rate** is experimental: it changes how often the game updates each second, not how fast it
runs. **Start in** goes straight into a stage as any character.

Your saves are kept in the `save` folder.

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

Check this repository out as `port/` inside a Jet2 checkout where `python tools/truth.py` has run, then run
`python port/build.py`. It needs the Visual Studio Build Tools (x86), and it writes `jsrf.exe` and `launcher.exe` to
`port/build/`. An Xbox library function the port does not implement yet is linked as a stub that logs its first call
to `jsrf.log`.

The game reads its files from `JSRF_DATA` if set, then from `game` beside the executable, then from Jet2's
`.local/xbox/files`.

For testing, `sh port/run.sh SECONDS SHOT_EVERY "start@12,a@20"` runs the game with scripted button presses and saves
screenshots. These environment variables help too:

- `JSRF_NOINTRO=1` boots past the logos to the title.
- `JSRF_START=chapter,mission,character` goes straight into a mission: `1,0,6` is the Garage, `1,10,0` Dogenzaka
  Hill as Beat (see `host/start.cpp`).
- `JSRF_DUMP=<frame>` logs every draw in that frame, with its shaders.
- `JSRF_VIEW=t0|t1|v0|v1` draws only one input of the texture stages.
