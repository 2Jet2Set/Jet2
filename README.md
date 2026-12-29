# Jet2: Jet Set Radio Future

![Online in 99th Street](docs/jet2.jpg)

Jet2 is a Jet Set Radio Future source port for Windows, macOS, Linux and Android, based on [Jet2Decomp](https://github.com/2Jet2Set/Jet2Decomp). It is not a recompilation.

[Download the latest release](https://github.com/2Jet2Set/Jet2/releases). You need your own ISO.

Jet2 is made with the assistance of AI coding tools.

https://github.com/user-attachments/assets/05224739-4bc6-4676-8ae0-cd2356d2ade7

*The original at 60 Hz (left), Jet2 at 480 Hz (right), 1/4 speed.*


## Features

- Game logic at up to 480 ticks a second, without interpolation or frame generation
- Online for 64 players: gang war, races, Tagger's Tag, cash and bets
- 8x MSAA, 400% supersampling
- Vulkan, Metal and DirectX 11
- 20x object draw distance, any resolution, widescreen
- HD font, HUD and menus
- Your own music on the radio
- Works with every disc: USA, Europe, Japan and both Sega GT 2002 double packs


## Play

1. Download your system's archive from [Releases](https://github.com/2Jet2Set/Jet2/releases) and unpack it.
2. Open **launcher** (**Jet2** on a Mac) and give it your Jet Set Radio Future ISO.
3. Press **Play**.

**macOS:** the first time, open **System Settings > Privacy & Security** and press **Open Anyway** beside Jet2.

**Linux:** the `.AppImage` is one file: make it executable and open it. The game goes in `~/.local/share/Jet2`.

**Steam Deck:** run the launcher in Desktop Mode.

**Android:** install the release's `android.apk` and pick an ISO that is on the phone.


## Custom music

Put `.mp3`, `.flac` or `.wav` files in `mods/music`. **N** or a click of the right stick skips a song.


## Skins

**Mods > Skins** in the launcher, then paint over your character's pictures. Everyone online sees your skin.


## Character mods

Put character mods (from GameBanana or anywhere, zipped or not) in `mods/characters`. **Mods > Custom Characters** opens it. Everyone online sees them.

**Android:** **Mods > Custom Characters** picks the mod's file.

The [modding guide](https://github.com/2Jet2Set/Jet2/blob/main/docs/MODDING.md) covers skins, character mods, graffiti and what shows online.


## More than one device

**Link** in the launcher: **Get a Code** on the device that has your progress, type it on the other. Your saves and your online player are then the same on both.


## Online

**Online** on the title screen. **T** opens the chat.

- **/race** or **/race highway**: a race. **/tag**: a Tagger's Tag where you stand. **J**, **D-pad down** or **JOIN** on a phone's screen joins.
- **K**, **D-pad right** or **HCAP** once you are in a race: a handicap. You start later than the others for a bigger prize.
- **/bet AMOUNT** before an event starts (any amount you have), **/bet** to match. Best bettor takes the pot.
- Cash buys characters and graffiti.
- **Discord** shows your friends the stage you are in. **Join** on your profile brings a friend who is online to you, or to watch the event you are in.


## Reporting a problem

Pause, open the settings and choose **Report a Problem** at the bottom. It saves a picture and a text file for you to send.

After a crash, send the `-crashed` log from the `logs` folder. On Android, press **Share Log** in the launcher.
