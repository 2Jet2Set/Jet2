Jet Set Radio Future for PC
https://github.com/2Jet2Set/Jet2PC

## How to play

1. Unzip this folder anywhere.
2. Put your Jet Set Radio Future ISO in that folder.
3. Double-click `launcher.exe` and press Play.

The first time, the launcher unpacks your ISO into a folder called `game`, which takes a minute or two. You can also
drop the ISO onto the launcher window, or pick it when it asks. When `game` is there, you can delete the ISO.

If Windows says it protected your PC, click More info, then Run anyway.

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

Text and icons stay sharp at any resolution: where the game's small 2D pictures have an edge between two flat
colours (letters, buttons, icons, outlines), it is drawn crisp in the picture's own colours instead of blurred by the
stretch. Pictures such as the portraits, the static and gradients are drawn as before.

**Authentic** plays the game as the Xbox ran it: `jsrf_x86.exe`, Jet2's own code compiled as the original was, with
none of the port's changes to the game (the update rates above 60 Hz, the added settings, music shuffle, freelook,
widescreen, the draw distances, no fog, the visibility list, sharp 2D, hold to skip), drawn at 640x480 and 4:3 at 60 Hz. Fullscreen scales the picture to the screen. It is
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
