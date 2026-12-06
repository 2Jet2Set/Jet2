# Jet Set Radio Future for PC

Jet Set Radio Future running natively on Windows. It is built from [Jet2](https://github.com/2Jet2Set/Jet2), the
complete source decompilation of the Xbox game. It is not an emulator.

You need your own copy of the game: a disc image (ISO) of the USA Xbox release. No game files are included.

## How to play

To play without building, get a release. A clone of this repository has to be built first (see
[Building from source](#building-from-source)).

1. Download the latest zip from [Releases](https://github.com/2Jet2Set/Jet2PC/releases) (the `Jet2PC-…zip` under
   **Assets**, not "Source code") and unzip it anywhere.
2. Put your Jet Set Radio Future ISO in that folder.
3. Double-click `launcher.exe` and press **Play**.

The first time, the launcher unpacks your ISO into a folder called `game`, which takes a minute or two. You can also
drop the ISO onto the launcher window, or pick it when it asks. When `game` is there, you can delete the ISO.

If Windows says it protected your PC, click **More info**, then **Run anyway**.

You need Windows 10 or 11 and a graphics card that supports DirectX 11. An Xbox controller works, and so does the
keyboard.

## Settings

The launcher sets the mode, the resolution, fullscreen, freelook, the update rate, the draw distances, fog, the visibility list and where to start. The game
keeps the picture's proportions at the selected resolution and moves the HUD to the screen edges. Fullscreen is
borderless: the monitor stays at its desktop resolution and the picture fills it, so switching is instant.
**Update rate** is how many times a second the game's logic ticks, a frame drawn for each (60, 120 or 240); the game
runs at the same speed at every one. **Draw distance** is how far away anything is drawn at all: 5000 units (the original's)
up to 22,000, past the edge of every stage. **Object draw distance** is how far away objects, people, pickups, effects
and tags are drawn: 500 (the original's) up to 22,000. **No fog** takes the fog away; otherwise it is the original's at
every distance. **Use visibility list** keeps the stage's lists of which buildings can be seen from where, as the
original; the lists are wrong in places (some buildings in sight are left out), and turned off, every building is drawn,
which costs some speed. **Start in** plays the intros as
the Xbox did, goes past them to the title screen, or goes straight into a stage as any character.

**Authentic** plays the game as the Xbox ran it: `jsrf_x86.exe`, Jet2's own code compiled as the original was, with
none of the port's changes to the game (the update rates above 60 Hz, the added settings, music shuffle, freelook,
widescreen, the draw distances, no fog, the visibility list, hold to skip), drawn at 640x480 and 4:3 at 60 Hz. Fullscreen scales the picture to the screen. It is
also the reference for telling whether the port changes how the game plays.

In game, the settings (vibration, music and effect volume, music shuffle, resolution and fullscreen) are on the title
screen's **Settings** entry, under **Save → Settings → Change Settings** in the garage, and on the pause screen with
**Y**. Music shuffle plays a random song from the chapter's music, or from all of it, and moves to the next song when
one ends.

Holding **Start** for a second skips a cutscene, seen before or not; a ring round START fills as it is held. A
press still skips one already seen, as on the Xbox.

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

Playing a release needs only your ISO. Building from source also needs two tools the repository can't legally
carry: Microsoft's XDK 4361 and MASM 6.15, which Jet2 compiles with. With those, a checkout builds the same
`jsrf.exe`, `jsrf_x86.exe` and `launcher.exe` as a release, into the same layout.

Clone with the Jet2 source, which this repository carries as the `jet2` submodule:

    git clone --recursive https://github.com/2Jet2Set/Jet2PC.git

You need the Visual Studio Build Tools (x86) and the two tools of your own that Jet2 builds with: the XDK 4361, whose
VC7 compiles the game, and `ml.exe` of Macro Assembler 6.15.8803 from the Visual C++ 6.0 Processor Pack. The first
build copies them to `.local`:

    python build.py --xdk "C:\Program Files\Microsoft Xbox SDK" --masm C:\ml\ml.exe

After that `python build.py` is enough. It compiles Jet2's game, MUSASHI and CRI source, with the port's own versions
of some of its files from `src/` laid over it, and the host layer in `host/`, and writes `jsrf.exe` (x64),
`jsrf_x86.exe` (the Authentic mode: Jet2's code compiled by VC7 as on the Xbox, `tools/build_x86.py`; `--no-x86` leaves
it out) and `launcher.exe` to the repository root, laid out like a release: put the ISO or a `game` folder beside them and run the launcher. An Xbox library function the port does not implement yet is linked as a stub that logs its first call to
`jsrf.log`.

The game reads its files from `JSRF_DATA` if set, else from `game` beside the executable.

For testing, `python tools/test.py` runs a short test straight into a mission, at the real speed and muted, and
reports what the game logged:

    python tools/test.py                              Dogenzaka Hill as Beat, 5 s of play
    python tools/test.py 1,0,6 --shots 1              the Garage as Yoyo, a screenshot a second
    python tools/test.py 1,10,0 --input "up@p0+4,a@p2"
    python tools/test.py sweep                        every stage of the story, 5 s of play each, 12 at a time
    python tools/test.py sweep --authentic            the same with jsrf_x86.exe in Authentic mode

It skips the logos, the event scenes and the text boxes that wait for a press, and the game exits by itself after
`--for` seconds of play. `a@p2` presses A two seconds after play begins, `up@p0+4` holds up for four. A test has its
own settings (a 640x480 window) and save folder in `build/test`, so `jsrf.ini` and `save` are left alone. `--exe` runs
another build against the same tests, `--authentic` the Authentic mode, `--sound` with sound, `--fast` as fast as the
machine goes (quicker, but the sound falls behind the game). It exits 1 when the game crashed, hung or did not exit.
The variables it sets can be used on their own too:

- `JSRF_FAST=1` runs without waiting for the clock; `JSRF_AUTO=1` skips the event scenes and text boxes;
  `JSRF_EXIT=p8,60` exits 8 s after play begins or at 60 s, whichever comes first; `JSRF_SHOT=n` saves a screenshot
  every n seconds; `JSRF_INPUT` the presses; `JSRF_INI` and `JSRF_SAVE` the settings file and save folder.
- `JSRF_START=title` boots past the logos to the title screen.
- `JSRF_START=chapter,mission,character` goes straight into a mission: `1,0,6` is the Garage, `1,10,0` Dogenzaka
  Hill as Beat (see `host/start.cpp`).
- `JSRF_DUMP=<frame>` logs every draw in that frame, with its shaders.
- `JSRF_VIEW=t0|t1|v0|v1` draws only one input of the texture stages.
- `JSRF_REPORT=s1,s2,...` saves an F12 report at those seconds after start.
- `JSRF_PROFILE=1` samples where the game spends its time and writes `profile.txt` every five seconds (past the first
  `JSRF_PROFILE_SKIP` seconds, 15 by default); `python tools/profile.py profile.txt 40` names the busiest functions
  from `build/jsrf.map`.
