# Jet2PC

A Windows port of Jet Set Radio Future built from the [Jet2](https://github.com/2Jet2Set/Jet2) decompilation: the
game, MUSASHI and CRI objects of Jet2's real link, linked with a host layer (Direct3D 11, XAudio2, XInput, files) in
place of the Xbox libraries.

## Building

Check this repository out as `port/` inside a Jet2 checkout that has run `python tools/truth.py`, then:

```
python port/build.py
port/build/jsrf.exe
```

`port/build/launcher.exe` picks the resolution, widescreen, fullscreen, smooth motion and a frame limit, saves them
in `jsrf.ini` beside the game and starts it, at the title (optionally past the intro) or straight in a stage with a
chosen character. In widescreen the 3D fills the window and the HUD keeps to its edges.

`build.py` needs the Visual Studio Build Tools (x86). A library function the host does not define yet is linked as a
stub that logs its first call. The game reads its files from `JSRF_DATA`, else from Jet2's `.local/xbox/files`.

## Controls

An XInput pad, or the keyboard on the first port: WASD move, arrows camera, Enter start, Backspace back, Space/K/J/I
A/B/X/Y, 1/2 black/white, Q/E triggers, T/G/F/H d-pad.

## Testing

`sh port/run.sh SECONDS SHOT_EVERY "start@12,a@20"` runs with scripted presses and saves screenshots.
`JSRF_NOINTRO=1` boots past the logos to the title; `JSRF_START=chapter,mission,character` skips the logos and the
title into a mission (`1,0,6` the Garage, `1,10,0`
Dogenzaka Hill with Beat; see `host/start.cpp`).
`JSRF_DUMP=<frame>` logs every draw of a frame with its shaders; `JSRF_VIEW=t0|t1|v0|v1` draws one input of the
texture stages.
