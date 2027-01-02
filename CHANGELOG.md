# Changelog

## v0.11.4 (2027-01-02)

**New**

- Photo mode: press F9, or the left bumper, to freeze the game, hide the HUD and fly the camera. Y (E on the keyboard) unfreezes it. Online the game keeps running (#67).
- Button Icons, in the launcher and the pause settings: show Xbox or PlayStation buttons, whatever your controller (#40).
- Windows: you can choose DirectX 11 under Renderer, on the launcher's Display page. It's not recommended, as Vulkan is faster on every device.

**Changed**

- Cutscene Bars is on the launcher's Game page.

**Fixed**

- VS mode: choosing Graffiti with fewer than four players no longer crashes (#69).
- The title demo and the credits no longer stay out of sync with the music after a stutter (#66).

## v0.11.3 (2026-12-31)

**New**

- Online: the skyscraper district is flooded. You can wade through the park, but you drown in deep water. The graffiti spot under the water is gone for now and doesn't count for the gangs.

## v0.11.2 (2026-12-31)

**Changed**

- The launcher warns that Xbox DSP is very heavy: it can make the sound crackle on slow devices.

**Fixed**

- Slow phones and computers: sound and music no longer crackle. Sound now takes a fraction of the processor time it did (#38, #68).
- A player who has gone through a portal is no longer drawn once too often in another player's view.

## v0.11.1 (2026-12-30)

**Fixed**

- Android: Jet2 no longer crashes when you boost with Boost Effect on Smooth, or when you open the graffiti menu.
- Linux and Steam Deck: boosting no longer shows the picture of your first boost over the screen (#46).

## v0.11.0 (2026-12-30)

**New**

- Online: buy other stats for your characters at Roboy in the Garage. Pick a character, then flick through the stats: Speed, Tough, Grind, Cans, Graffiti and more, for $250 to $2000. A character's own stats are always free. Thanks to BSBussell (#65).
- City Rush on Highway Zero has the story's cans on the track. Thanks to BSBussell (#65).

**Changed**

- The speed number now matches the one the community uses. Thanks to BSBussell (#65).
- Online: the tower in the Rokkaku Expo Stadium site stands in the middle field, so you can get on all of its poles.

**Fixed**

- City Rush on Highway Zero no longer has an invisible building. Thanks to BSBussell (#65).
- Rokkaku Expo Stadium: you no longer jump through some of the fences and lane dividers, or hit an invisible wall above others.

## v0.10.8 (2026-12-30)

**New**

- Put your own fonts, menus and other pictures in `mods/textures`. The [modding guide](https://github.com/2Jet2Set/Jet2/blob/main/docs/MODDING.md) says how. Thanks to icehan2016 (#47).

**Fixed**

- The title screen no longer crashes with Snow on High (#63).

## v0.10.7 (2026-12-29)

**New**

- Races: pick a handicap once you are in, with K, D-pad right or HCAP on a phone. You start 5, 10 or 15 seconds a lap after the others, and a top three prize is worth 1.25, 1.75 or 2.25 times as much.

**Changed**

- Android: JOIN is in the top row, out of the way, and BACK is gone, since B does the same.

**Fixed**

- Tagger's Tag: if you were tagged out last time, you can play the next one from GO.

## v0.10.6 (2026-12-29)

**New**

- Report a Problem, at the bottom of the pause menu's settings. It saves a picture and a log and opens their folder, or the share screen on Android.
- Android: START, CHAT, BACK, SONG, HUD and FLY are in the top left corner, and the last three are gone from the menus.

**Fixed**

- Android: you can join races and Tagger's Tag with the touch controls again. Tap JOIN when one starts.
- The picture of an F12 report is what was on your screen.

## v0.10.5 (2026-12-29)

**New**

- Android: keep the game on an SD card, and share your log from the launcher.
- The title menu and the L and R buttons are in HD in French, German, Spanish and Italian.
- Windows: if your graphics card doesn't support Vulkan, Jet2 now falls back to DirectX 11, which works on DirectX 10 cards too, instead of not starting. Everyone else still gets Vulkan.
- Linux: Jet2 now works on older systems too, back to 2022.

**Fixed**

- Android: the HUD and the chat stay clear of the touch controls, and closing the keyboard no longer locks you out.
- Boosting no longer washes out the picture or hides the speed bar.
- The pause map, the Garage's speakers, Clutch's ear and the Jet Tech score look right again.
- Races: nobody creeps over the line, is hurt before the start or can be knocked out after finishing, and cans come back faster.
- Bombs and mines from very tall characters no longer start high up.
- Custom songs play in Tokyo Underground.
- Your own graffiti show in a new game and with Start In.
- Start In: the police, rivals and scenes come in missions entered from inside a stage.
- Handbrakes and pedals no longer move the menus.
- Messages wait for the voice before them.
- The settings and the online menu stay on screen on slow PCs.
- Jet2 tells you why it can't start.

## v0.10.4 (2026-12-26)

- Fixed: after the credits, the game went to a Flag match or a black screen. Now you see the last scene and can save your finished game.
- If this happened to you, load your last save and beat the last boss again.

## v0.10.3 (2026-12-24)

- Fixed: the game froze if a character's voice file was missing from your game folder, even when it was another player online who had that character. Now they just have no voice.

## v0.10.2 (2026-12-23)

- Fixed: online, your voice mods played for other players too. Now they're only for you.
- Fixed: online, you couldn't hear a player's voice if they had the same character as you and one of you had a mod.
- Fixed: if you were tagged out, you dropped dead when your next Tagger's Tag began.
- Fixed: bombs and mines did nothing to other players in Tagger's Tag and in Showa, Raden and Tsuzura Park.
- Fixed: in Tagger's Tag, you could fall forever out of a park's doorway.

## v0.10.1 (2026-12-23)

- Fixed: online, your own character mod could still show on other players, if it only repainted the character or changed the model a little. Now everyone shows in their own mod, or as the normal character.

## v0.10.0 (2026-12-23)

**Up to 2.5x faster**
- Up to 2.5x the frame rate on PC, and up to 2x on Mac and Android.
- Drawing has its own thread now, so older processors get a big boost too.
- Far less stutter: Jet2 gets its shaders ready the first time you open it, not while you play.
- Under 60 fps the game keeps its full speed. It used to go into slow motion.
- Render Scale goes down to 33%, for weak graphics cards and phones.
- Sound effects take a third less processor time.
- Android: no more frames than your screen can show, which saves battery.

**The best settings, picked for you**
- The first time you open it, Jet2 tests your computer or phone and picks the best graphics settings it can hold. It takes about a minute.
- This replaces your old display settings once. Change them back any time.
- Draw Distance is 10000 by default.

**All new HD font, HUD and menus**
- Every letter, icon and menu is redrawn in HD, and all of the Japanese text too.
- It's built into the game, so there is no hd folder any more.

**Real HDR**
- Neon signs, lamps and lights are far brighter than the rest of the picture, and they glow.
- Mac: HDR uses your screen's full brightness.
- Steam Deck: HDR works in Game Mode (#42).

**New options**
- HUD Width and HUD Height move the HUD where you want it.
- Speed Number turns off the digits by the speed gauge.
- Roboy's music page has Shuffle.

**Fixed**
- Custom songs didn't play on Windows (#41, #44).
- Starting a song could crash the game.
- Pausing in versus mode froze the game (#34).
- Beating the last boss sent you to chapter 2 instead of the credits, if you had used Start In.
- The camera didn't move in talks.
- The first boost flashed the screen black.
- Opening a menu made the game stutter.
- Spotlights shone through walls with HDR or a changed Render Scale.
- The Garage didn't always play the song you picked at Roboy, and adding custom songs changed your pick.
- The title had no Online in French, German, Spanish and Italian (#35).
- Online: your character mods changed how other players looked to you.
- Online: other players' models took too long to show up.
- Online: mods can't change a character's stats any more.
- Android: tapping Jet2's icon closed the running game.
- Android: sound goes first, so it should crackle less (#38).

**Good to know**
- Online needs 0.10.0. Open the launcher to update.
- Make Android App is gone from the launcher. Install the release's android.apk on your phone instead. Apps you already made still update.

## v0.9.28 (2026-12-23)

- Online: the Site of Tokyo Line is open. Go in from the Skyscraper District, or type /go tokyoline.
- Fixed: the online doors put you in the wrong place in the next stage.

## v0.9.27 (2026-12-23)

- Online: you hear the other players near you.
- New settings: Frame Rate Limit, Boost Effect (Smooth or Original) and Invert Stick Y.
- Quit to Desktop on the pause screen and the title.
- PlayStation controllers: the menus and the tutorial show their buttons.
- Launcher: keys and buttons can be unbound.
- Linux: there is an AppImage too.
- Mac: HDR works.
- Races: cans come back in half a second, and the speed number is hidden.
- Fixed: braking makes smoke again.
- Fixed: some accented letters were missing with European discs.
- Fixed: the Mac game crashed at start in French, German, Spanish and Italian.
- Fixed: Start In did nothing without the launcher.
- Fixed: a damaged shader file froze or crashed the game.

## v0.9.26 (2026-12-22)

- Fixed: a device you just linked could start online with an empty character. It now starts as the one with the most cash.
- Fixed: the game used more and more memory the more you changed stages.
- Mods: an archive with links in it is not unpacked.
- Online: fixes for pickups, mines and character mods.
- Online needs 0.9.26. Open the launcher to update.

## v0.9.25 (2026-12-21)

- Fixed: the speed meter did not show in online races and Tagger's Tag.

## v0.9.24 (2026-12-21)

- Speed counter: your speed in units a second, beside the speed meter.
- Online needs 0.9.24. Open the launcher to update.

## v0.9.23 (2026-12-21)

- Fixed: Discord did not show the game on Windows and Linux.
- Online: everyone has all three gangs from the start, each with its own cash and characters.

## v0.9.22 (2026-12-21)

- Other players' tricks, grinds and movement no longer stall, skip or jump about.
- Races and Tagger's Tag take up to 16 players. Everyone starts at the start line, also at Sky Dinosaurian Square.
- Android: the launcher has a Mods page. Add character mods, graffiti and songs from your phone, and paint skins.
- Apps made with Make Android App update themselves. Make the app once more with this version first.
- Fixed: custom music did not play on Android, Mac and Linux.
- Fixed: the Android launcher was black after coming back to it.

## v0.9.21 (2026-12-21)

- Online: everyone sees your character mod's model, not just its repaints. Up to 12 different models show at once.
- Fixed: some character mods could crash the game.
- Fixed: loading graffiti at startup could crash the game.

## v0.9.20 (2026-12-21)

- New netcode for the online world, races and Tagger's Tag. Your game runs your skater and predicts where everyone else is. No more waiting on the slowest player, freezing or rewinding.
- Nearby players are sent the moment they move, up to 120 times a second.
- Hits, sprays and items land at once, even when a packet is lost.
- Races start at the same moment for everyone, and your place updates as you race.
- Tagger's Tag: you can spray a back from as far away as in VS mode.
- Music: songs no longer change every few seconds in events, custom songs play to the end, Next song works on any song, and shuffle plays every custom song once before repeating. New Game and Load Game start with your custom music.
- Skins: Mods > Skins in the launcher lets you paint over your character's pictures. Everyone online sees your skin.
- Character mods: put them in `mods/characters`, zipped or not. Everyone online sees repaints. Only you see new models.
- Online needs 0.9.20. Update to play.

## v0.9.19 (2026-12-21)

- Fixed: Windows games froze at the start of online races at Kibogaoka Hill and Sky Dinosaurian Square, and in Tagger's Tag at Kibogaoka Hill, and everyone was dropped from the server.
- Online events on Windows take a third of the work and pause far less often.
- Fixed: sound effects restarted or cut off during online events.
- Your button presses reach other players sooner, and your turns are predicted better.
- A game that falls behind catches up smoothly.
- New logo for the game, the launcher and the app.
- Online needs 0.9.19. Update to play.

## v0.9.18 (2026-12-20)

- Fixed: online events went out of sync between Mac and Windows when a player was pushed through a wall.
- Online events are for up to four players at 60 ticks a second, without CPU racers. Several events can run at once.
- Lower input delay on good connections, and less waiting on slow ones.
- When a player leaves an event, the others play on at full speed. If everyone else leaves, you win.
- Tagger's Tag: the paint left on your tag is shown at the top right, above your health.
- Bets: `/bet MORE` raises the bet and sets the clock back to 10 seconds if it was nearly up. `/bet` matches it. If nobody matches a raise, the last matched bet counts.
- Online: players' cash is shown over their heads next to their reputation. In events only names are shown.
- Fixed: the game crashed at the start of an event on Mac, Linux and Android, and after one on Windows.
- Fixed: you could lose control of your player after an event.
- Online needs 0.9.18. Update to play.

## v0.9.17 (2026-12-20)

- Online races and Tagger's Tag run in sync on every screen, at 120 ticks a second with rollback. Up to ten can race, at any frame rate from 60 to 480.
- Races with fewer than four players are filled with CPU racers. You can bump them and hit them with items.
- Online Tagger's Tag has its own copy of the stage, with no walkers, cars or other players.
- Dogenzaka Hill and Kibogaoka Hill races are three laps. Kibogaoka Hill and Sky Dinosaurian Square have the story's cans.
- Controllers work the same on every system (SDL 3), including the Steam Controller.
- Online: scroll the chat with the mouse wheel, or with up and down while typing.
- DLSS and MetalFX are gone. The Mac version needs macOS 26.
- Online needs 0.9.17. Update to play.

## v0.9.16 (2026-12-20)

- Play on more than one device. Press Link in the launcher, then Get a Code on one device, and type it on the other. Your story saves and online player stay the same on both.
- Discord shows the stage you are in, what you are doing online and how many players are on. Friends can press Join to come to you or watch your event.
- Online: put pictures in `mods/graffiti`, one for each size, to spray them.
- Online: the Rokkaku Expo Stadium site no longer has the fence across its yard, and the final boss's tower stands there with its rails.
- Online: `/color RED GREEN BLUE` (0 to 255 each) or `/color random` sets the colour of your name.
- Online: the pause map shows where other players are now. Either trigger switches to the city map, with everyone listed under their stage.
- Fixed: a boost dash into another player did not knock them down on macOS, Linux and Android.
- Fixed: a backslash in the chat drew garbage across the screen.

## v0.9.15 (2026-12-19)

- Android: new touch controls. Your left thumb steers. Everything else is under your right thumb, around Jump: Boost, the two tricks, Spray, Shuffle and Cam (centre camera). The D-pad, free camera, next song, Back, Chat and Start are along the top.
- The right bumper hides the HUD, like H. Android has a HUD button. Change it under Hide HUD on the launcher's Controls page.
- The launcher calls Slide "Shuffle", like the game.

## v0.9.14 (2026-12-19)

- Online: the Garage only has players in it, not the gang.
- Online: `/who` lists players by stage, and `/help` lists the commands.

## v0.9.13 (2026-12-19)

- Online: `/go STAGE` takes you to a stage. `/go` lists them.
- Online: `/spectate` watches the current event. Click or press A for the next player, use the free camera to fly around, and type `/spectate` again to go back.
- Online: no more game over. Without health you respawn at the nearest start. In an event you are out.
- Online: you start events with full health, no item and a fresh tag.
- Online: races start from the track's own four places, shared if there are more racers. Nobody can bump anyone for the first five seconds, and never bots.
- Tagger's Tag shows what is left of your tag. All cans are there at the start and come back after 15 seconds. `/tag STAGE` picks the stage. A game lasts ten minutes.
- Online: the map shows the other players in your stage, with names.
- Online: an admin's `/goto` works for players in any stage. `/war` is gone, since the score is always shown.

## v0.9.12 (2026-12-19)

- Jet2 updates itself on macOS, Linux and Android, like on Windows. The launcher asks, installs the update and restarts. Your saves and settings are kept.
- Android: the first time, your phone asks you to let Jet2 install apps. Apps made with Make Android App only tell you about updates. Update Jet2 on your computer and make the app again.
- Online: cans in races come back after 2 seconds instead of two minutes.
- Online: finishing the same tag pays again after one minute instead of thirty.

## v0.9.11 (2026-12-19)

- Fixed: saves were not found again on macOS, Linux and Android. Saves from older versions are found and kept.
- One save folder on every system: `save/JSRFDATA.SAV`. Custom music is in `mods/music` and saved graffiti in `mods/graffiti`. Your old files are moved for you.
- Sound effects are louder compared to the music, like on an Xbox. The whole mix is quieter to avoid distortion, so turn your volume up a little.
- European discs: subtitles stay in time with scenes.
- New launcher setting: Cutscene Bars turns off the black bars.
- New launcher setting on Android: Touch Controls hides them while a gamepad is connected.
- New launcher setting: Xbox DSP plays 3D sound like the Xbox.
- The launcher explains each setting at the bottom.
- Render Scale above 100% is sharper, and is now 200%, 300% or 400%.
- DLAA is out of the settings for now.
- Windows: audio interfaces with many outputs get stereo instead of surround on outputs nobody hears.
- Online: characters have new prices, and only a gang's own members can play its starting character.

## v0.9.10 (2026-12-18)

- New setting: Sound Output, in the launcher and in Settings. Auto, Headphones, Stereo Speakers, 5.1 or 7.1.
- Headphones: sound effects come from all around you, including behind and above.
- 5.1 and 7.1: sound effects use the surround speakers.
- Italian, with a European disc.
- Fixed: a new game in French, German or Spanish crashed.

## v0.9.9 (2026-12-18)

- Online: a bot that stands still does its character's dance.

## v0.9.8 (2026-12-18)

- H hides the names over other players, then the HUD, then both, then shows everything again.
- Online: you no longer lock on to other players outside events.

## v0.9.7 (2026-12-18)

- Widescreen HUD: on screens from 16:10 to 32:9 the HUD sits at the edges of the screen, including the online chat, cash and gang lines.
- Fixed: race places past 4th showed scrambled icons.
- On the keyboard, every menu shows your keys for select, back and move.
- The resolution list has the common sizes that fit your screen, with their shape, and your desktop's size last.
- macOS: the download is now Jet2.app, and Game Mode works in full screen. Your game files, settings and saves stay in the folder next to it.
- Fixed on macOS: full screen was squashed on MacBooks with a notch.
- macOS: MetalFX is in the launcher's anti-aliasing list.
- Fixed on macOS: the game slowed down and stuttered with VSync off.
- Online races: the two short Jet Dash tracks are gone, since they were parts of Highway and Dogenzaka. Nine tracks are left.
- Online races: CPU racers no longer boost off the start line.
- Online events start after 30 seconds instead of 60.
- Bets: the game shows `/bet AMOUNT`, since you can bet any amount you have.
- Online no longer shows the server's address when it cannot connect.
- The X of the combo counter is sharp.

## v0.9.6 (2026-12-17)

- A new online world: no graffiti, no gangs, no players. Everything starts from zero.
- Cash: everyone online starts with $0. Winning an event pays $100, plus $20 for every other player, up to $300. CPU racers do not count. Second place pays half with three or more players, third about a quarter with four or more. Everyone else who finishes gets $20. Finishing a tag pays $1 per can, once every 30 minutes for the same tag. `/cash` shows what you have.
- Characters ($200 to $3500) and graffiti ($25 to $260) are bought, in character select and in the Garage. You start with your gang's own. What you buy works in every gang.
- Bets: while an event is gathering, `/bet 200` bets on yourself and `/bet` matches the open bet. The best-placed bettor takes the pot.
- Tagger's Tag: `/tag` starts one in a random stage, `/tag dogenzaka` in that one. Spray the tag on another player's back until it is full and they are out. The last one left wins. If you are tagged out you go back to the world and keep your place, prize and bet.
- Events use the VS mode's HUD, and City Rush is three laps on the six VS tracks.
- Reputation: the number over every player's name. +10 for winning an event, plus your gang's share of the world in percent, plus 10 for every stage your gang holds completely.
- Players and bots are solid, and a boost dash knocks them down.
- You can have up to three online characters, each with its own gang, cash, reputation and unlocks. A character's gang cannot be changed.
- The Immortals corner and accelerate best but are the easiest to tag out. Poison Jam are the hardest to tag out. The Noise Tanks have the most health and lose the least speed uphill.
- The Immortals' small graffiti is their gold horn.
- Walls nobody has sprayed online are bare.
- Save does nothing online, so your story saves are safe. The server keeps your online progress.
- Cans are shared: a can someone picks up is gone for everyone until it comes back.
- During an event you cannot spray the world's graffiti, and the gang war, cash and reputation are hidden.
- Lock-on with free look locks on to what you are looking at.
- Nobody spawns inside another player.
- Fixed: anyone in third place or lower got Invincibility from every item box in an online City Rush.
- Fixed: a crash a few seconds into an online race with about twenty or more skaters.
- Removed the experimental Draw Whole Stage setting.
- Crash logs name what wrote past its memory.

## v0.9.5 (2026-12-17)

- Fixed: online, your own graffiti showed as the default ones on your screen until you picked some in the Garage.
- Online races start with no cans.
- The gangs' scores show only colours, with an arrow at your own gang.
- Online: finishing a tag no longer shows the single-player tag count.

## v0.9.4 (2026-12-17)

- Fixed: changing character from the pause menu at a save point could crash the game.
- Eleven online races: the six City Rush tracks (expo, sewage, stadium, chuo, bottom, highway), the story's race down Dogenzaka Hill (dogenzaka) and the Test Runs' Jet Dashes (dogenzakadash, kibogaoka, dino, highwaydash). `/race` alone picks one at random.
- Races with fewer than four players are filled with the game's own CPU racers. `/race 20` or `/race chuo 20` makes it twenty racers, up to 29. They pick up items, throw bombs and go down when hit.
- Items work in online races. Items, cans, mines and bombs are the same for everyone.
- Other players and bots move more smoothly.
- You start with a random graffiti of your gang for each size. Your choices are kept for each gang.
- Online: other players can no longer spray over your save point.
- Fixed: the gangs' scores covered the health gauge and the cans.
- Fixed: you could fall out of the world past the fence to Tsuzura Park in the Garage.
- The `-crashed` log has everything needed to play a crash back, so one file is enough.

## v0.9.3 (2026-12-16)

- Fixed: going from one area to another could crash the game or load forever, mostly online.
- If you would be the only player in an online race, up to three bots race you. They make room when a player joins.

## v0.9.2 (2026-12-16)

- Graffiti Wars: three gangs, Poison Jam, the Immortals and the Noise Tanks, fight over the online world. Pick yours as you go online. Each has its own third of the graffiti. Spray over the others' marks to take their territory.
- The upper right corner shows how much of the world and of your stage each gang holds. Names are in the gang's colour, and `/war` gives the score.
- The server remembers your gang and graffiti.
- The arrows and WASD work in the graffiti menu.
- City Rush online: type `/race`, `/race expo` or `/race sewage` to start a race. The others get a minute to join with J or D-pad down. It is two laps, and then you are back where you were.
- Showa, Raden and Tsuzura Park are part of the online world, with ways in from the Garage.
- The pause screen counts players and bots separately.
- The online world starts again with empty walls.
- Older versions cannot connect. Update to play online.
- Android: the game and launcher as one app, for arm64 devices with Android 13 or newer and Vulkan 1.3, with touch controls and gamepads. Make Android App in the launcher makes it with your game inside.

## v0.9.1 (2026-12-16)

- Free camera: press F9 or the left bumper to fly around the stage, and again to come back. Change the button under Free Camera on the launcher's Controls page.
- Buildings the original left out while still in view are now drawn, on 12 stages.
- Draw Distance and Object Draw Distance start at the original's and go up to 10000. Draw Whole Stage is experimental and off by default.
- Fixed: the top of a turnaround combo fell from 16x to 7x.
- Fixed: Vulkan dropped to half the display's refresh rate when a frame was a little late.
- Windows only uses Vulkan now, and needs a graphics card with Vulkan 1.3. DirectX 11 and 12 and the Renderer setting are gone. DLAA works on Vulkan.
- HDR no longer has highlights brighter than normal white, so the HDR Peak setting is gone.
- Fixed: the first X or Y trick on a rail could be the wrong one, for 17 of the 24 characters.
- Fixed: hits by rivals, cops and cars ignored their speed, so the wrong knockback could play.
- Fixed: a rare crash when the music changed or stopped.
- Fixed: skate and ball trails, the throwing enemy's animations and a flickering light effect used the wrong data.
- Fixed: riding a wall or a half-pipe could rarely snap you to the wrong place or direction.

## v0.9.0 (2026-12-12)

- Native 64-bit game on Windows, and new macOS (Apple silicon, Metal) and Linux / Steam Deck builds.
- Fixed: distant doors, windows and signs flickered as you moved.
- Fixed on macOS: holding a key brought up the accent picker and stalled the game.
- The launcher has larger text, and its Game page has Music Volume, Effect Volume and Music Shuffle.
- F10 saves the next 90 frames to the `reports` folder, for problems that only show in motion. F12 reports list more about each texture.
- Exact maths instead of the Xbox CPU's rough reciprocals and square roots.
- The game is now `Jet2.exe` (`Jet2` on macOS and Linux) and the launcher is `launcher`. Updating on Windows removes the old `jsrf.exe`.
- Every build has Online.

## v0.8.7 (2026-12-09)

- Clearer sound effects: they're panned straight to your speakers or headphones, left to right, instead of going through the Xbox's filters that muffled everything. The HRTF setting is gone.
- Your character's voice and trick sounds move with you instead of staying behind.
- The echo in the sewers dies away as it should instead of ringing on for seconds.
- Classic mode is removed.

## v0.8.6 (2026-12-09)

- Custom music: fixed a buzz on songs that aren't 44.1 kHz, and songs are now converted without loss, so they sound like the original. The launcher converts new songs as soon as it opens, with the progress shown on the Play button.
- Custom music Only plays only your songs, with no game music in between, and plays nothing until you add one.
- Cleaner sound effects: less harsh hiss and fizz.
- Loud moments no longer distort.

## v0.8.5 (2026-12-09)

- Freelook choices are now Off, On (recenters, the default) and On (No Recentering).
- Fixed: with HDR on, lowering HDR HUD Brightness darkened the whole picture behind the pause menu.

## v0.8.4 (2026-12-09)

- Freelook is one setting: Off, On, or On w/ Recentering (the default). On keeps the camera where you point it, on rails and walls too. Recentering waits half a second, then swings back behind you in half a second. Camera Mode is gone.
- Stick Sensitivity and Stick Dead Zone settings. The dead zone is round and covers both sticks.
- The settings menu is grouped into Controls, Audio, Display and Graphics and uses the whole screen. Only Display and Graphics settings show the game behind the menu.
- HDR Brightness goes from 50 to 500 in steps of 10 (default 200). HDR Peak is Auto or 400 to 10000 nits in steps of 100. Its test square sits at the right edge and shows for 4 seconds after a change. HDR Highlights and HDR Colour are removed.
- Custom music sounds cleaner, and converting songs no longer slows the game. Your songs are converted again on the first start.
- Steadier sound when the PC is busy or the game is behind another window.
- Fixed: a light line over the black bars in cutscenes.
- Fixed: the game could stay frozen after alt-tabbing.
- Crash reports: a crash leaves a `-crashed` log and a crash dump in the `logs` folder, and no log is written over. Each run also records your input there (`.jsrfinput`), so a bug can be played back. If the game crashes, please send all three.

## v0.8.3 (2026-12-08)

- Logs are kept: each start moves the last `jsrf.log` into a `logs` folder (the newest 50 are kept).

## v0.8.2 (2026-12-08)

- HDR Peak setting with a calibration screen: lower it until the small square in the middle just shows, then raise it one step.
- HDR Highlights: 2x to 20x, or Off.
- HDR HUD Brightness: a separate brightness for the HUD and menus.
- HDR Colour: Vivid uses a wider colour range.
- Bright lights roll off smoothly instead of clipping, and dark gradients band less.

## v0.8.1 (2026-12-08)

- Names over players: online, each player's name floats over their head, seen through walls and fading with distance, so you can find each other.
- Everyone shows up in a crowd: the game has room for about 16 other skaters as full players. Everyone past that used to be invisible; now they are drawn skating, jumping and grinding as they do, and pass through you. The nearest players get the full, solid places first.
- Fixed: with a crowd online the game could crash, often when you went to another stage.

## v0.8.0 (2026-12-08)

- Custom music: put your own songs (`.mp3`, `.flac`, `.wav`) in a `custom/music` folder beside the game and they play on the radio. They are also listed on the Garage's music page. Custom Music in Settings and the launcher is Off, Mixed (the default, your songs join the game's) or Only (your songs alone). The first start converts them, and they are kept in `custom/music/.cache`.
- Next song: press N or click the right stick to skip to the next song on the radio.
- Every graffiti online: in the online world every graffiti is yours to choose in the Garage.
- Longer chat: a line of chat can be 160 characters.
- Fixed: the line you are typing no longer jumps between one row and two as its cursor blinks.
- Fixed: the graffiti menu's prompt sometimes showed an empty frame in place of the graffiti picked.
- Fixed: Windows Defender could take the launcher for a trojan. The launcher now downloads updates another way and carries a version, as other programs do.

## v0.7.2 (2026-12-08)

- Chat wraps: a long line of chat, and the line you are typing, wraps at its words instead of running across the screen.

## v0.7.1 (2026-12-08)

- Fixed: the game crashed in the graffiti menu when it loaded a graffiti's picture, online or off.
- Fixed: choosing Graffiti or another character in the Garage took you off the server. You now stay online through the Garage's menus.

## v0.7.0 (2026-12-08)

- Online is one world on a dedicated server: nobody hosts and there are no lobby codes. Choose Online on the title screen, type a name the first time, pick a character, and you are in with everyone else. Up to 64 players.
- You begin where the players are: the stage with the most players in it, or the Garage when nobody is on. You see the players of the stage you are in.
- Players are solid: you bump into each other, a boost knocks a player down, and a boost locks on to players, as in the game's versus mode. Nobody loses health.
- Graffiti lasts: what you spray is shown to everyone as the graffiti you chose, your own drawings included, and the server keeps it after you leave until someone sprays over it.
- It reconnects by itself: if the connection drops you keep skating and are put back when it returns.
- Two copies on one PC: the game ignores the controller while its window is not in front.
- Gone: Host, Join, lobby codes and the list of public games.
- Update to play online: older versions cannot connect. The launcher offers the update when you start it.

## v0.6.3 (2026-12-07)

- Online is one shared world: no more New Game or Load Game. Host, Start, and everyone plays in the same finished-story game with every stage and all 24 characters open. Your own saves are not used or touched.
- You join on the host's map: joining puts you at the entrance of the stage the host is in right now. If the host has not started yet, you start in the Garage straight away instead of waiting.
- No cutscenes online: story scenes are skipped while you host or are joined.
- Return to Title: press X on the pause screen in a story mission.
- Clear sound effects: effects sounded muffled, as they do on the Xbox, whose 3D sound filter (HRTF) dulls them. The filter is now off by default: effects are clear and still come from the right direction. HRTF in Settings or the launcher turns it back on; Classic mode always uses it.
- Fixed: the effect volume did nothing.
- Fixed: joining a host who had picked a character and gone to a stage put you in the Garage.
- Fixed: mystery tapes and graffiti souls showing as a black box.
- Fixed: a blank white wall across the Garage with the visibility list off.
- Fixed: Windows Defender removing the launcher. The launcher no longer writes the game's icon into the exes, so they keep a plain icon in Explorer; the windows still show the game's icon.
- Update to play online: multiplayer in this version only connects to other players on v0.6.3.

## v0.6.2 (2026-12-07)

- Fixed: joining a host who loaded a save sat at "Waiting for the host to start playing..." forever. You now land in the host's game.
- Fixed: joining while the host was still on the title screen could start you in the wrong place. You now wait until the host is in the game.
- Update to play online: multiplayer in this version only connects to other players on v0.6.2.

## v0.6.1 (2026-12-07)

- Fixed: joining a game refused with "The host's game files are another release's." Players now join whatever disc each of them has.
- Fixed: B on the Online menu went back to Host instead of the title menu.
- Update to play online: multiplayer in this version only connects to other players on v0.6.1.

## v0.6.0 (2026-12-07)

- Online, from inside the game: pick Online on the title screen, host, and start a New Game or Load Game. Your lobby code is three words (it is on the Online menu and on your pause screen); friends type or paste it and land in the mission you are in.
- No port forwarding: the host's game opens its port in the router by itself. The second "reply code" is gone.
- Keyboard and mouse: full keyboard and mouse controls in Modern, with every key, mouse button and controller button set on the launcher's Controls page. Button hints name your keys when you play on the keyboard.
- Mouse look: the mouse turns the camera, Free or Locked (the skater turns with it), with a sensitivity you can type in. Freelook works on the right stick too.
- Render scale from 50% to 400%, for the 3D scene alone: the HUD, text and menus stay at your window's resolution.
- Rails at 120, 240 and 480 Hz: leaving a rail's end by a fence no longer throws you back onto it, and two cables side by side no longer pass you between them forever. Both now end as they do at 60 Hz.
- Fixed: the sun's glare flickering above 60 Hz.
- Fixed: the game not starting at all on a PC without DirectX 12 (older Windows, Wine). It falls back to another renderer.
- Tighter launcher: the empty space around and inside the window is gone, and the window is as tall as the page it shows. When the game can't start, it says why.
- The title screen's strips reach the sides of a wide window.
- Update to play online: multiplayer in this version only connects to other players on v0.6.0.

## v0.5.2 (2026-12-07)

- Update to play online: multiplayer in this version only connects to other players on v0.5.2. The launcher offers the update when you start it.
- The Jet2 name everywhere: the last places that still said Jet2PC.

## v0.5.1 (2026-12-07)

- DLAA is much faster: busy views that dropped to 60 fps with DLAA on now hold 240.
- Object distance 5000 on a new install (draw distance stays at the full 22000). Your own setting is kept.
- A new name: the port is now Jet2 (it was Jet2PC), at github.com/2Jet2Set/Jet2. The launcher's updater follows it.

## v0.5.0 (2026-12-07)

- Online multiplayer: free roam for up to 8 players with text chat (T).
- 480 Hz: the whole 3D world runs at the update rate you choose, up to 480 ticks a second, with no interpolation. Skating, jumps and traffic behave the same at every rate.
- The Xbox's sound chip, emulated: the game's own effects program (its reverb and mixing) runs as it did on the console, with 3D sound for headphones.
- DirectX 12 and Vulkan renderers beside DirectX 11.
- DLAA (NVIDIA RTX cards, DirectX 12), MSAA up to 8x, render scale, VSync.
- HDR on displays that support it, on every renderer.
- HD font, HUD and menus, redrawn from the original pixels.
- More controllers: DualShock 4, DualSense, Switch Pro and other pads, with key and button remapping.
- Every disc: USA, Europe (all six languages), Japan, and the Sega GT 2002 double packs.
- New launcher: pages for the game, graphics and controls, a start at any story mission, the language choice, and an updater that fetches new releases for you.
- Better out of the box: a new install starts fullscreen at your desktop's resolution, DirectX 12, 240 Hz, full draw distance and 4x MSAA.
- Classic mode is the new name for Authentic: the original code as the Xbox ran it.
- Fixed: a red half-screen in 99th Street's opening scene.
- Fixed: the sun's glare showing through things that should hide it.

## v0.3.8 (2026-12-06)

- One settings menu, everywhere: press Y on the title screen or the pause screen, or pick Save > Settings in the garage. Besides vibration, volumes and music shuffle it has fullscreen, resolution, update rate, anisotropic filtering, draw distance, object draw distance, visibility list and fog. Changes apply at once and are saved for the launcher too.
- See what you're changing: while a display or graphics setting is highlighted, the game shows through behind the menu.
- Fixed: a black frame when a boost starts.
- Fixed: a thin line above some letters of the text.
- Fixed: character select in widescreen: grey to the edges, and no black wedge in the top-right camera view.
- Fixed: in Skyscraper District the searchlight beams no longer hide the chain-link floor and buildings behind them.
- Fixed: going through many resolutions in the settings could run the graphics card out of memory and crash the game.
- Fixed: music shuffle now shuffles the first song after loading too.
- Hold START to skip sits right beside its ring, in widescreen too.
- Object draw distance option 2000 is now 2500.

## v0.3.7 (2026-12-06)

- HD text font: the dialogue, subtitle and menu font redrawn by hand at 8x the original resolution.
- Boosting at full frame rate: on the Xbox, boosting dropped the game to 30 fps. Now it doesn't drop at all.
- 16x anisotropic filtering: ground and walls stay sharp at a distance.

## v0.3.6 (2026-12-06)

- Boosting looks right: no white wash over the screen, no black patch under bridges, and the smoke and sparks behind you as on the Xbox. In widescreen the effect covers the whole screen.
- Character select: no more black boxes beside the stage pictures.
- Sharp 2D removed: text and icons are drawn as the game draws them again.
- 120/240 Hz: you pick up speed skating and grinding as fast as on the Xbox.

## v0.3.5 (2026-12-06)

- Loading a save works again: Load Game on the title screen crashed at character select.

## v0.3.4 (2026-12-06)

- 120 Hz and 240 Hz: the player no longer drops through the floor for a moment at the start of a mission.

## v0.3.3 (2026-12-06)

- Built on the latest decompilation: more of the game's code reads the way the original was written. Nothing looks or plays differently.
- The fix for the damaged disc screen on multi-core PCs was redone for the new code.

## v0.3.2 (2026-12-06)

- Built on the latest decompilation, with the game's real data types in many places the port used to patch around.
- Fixed: a graffiti tag or versus save that was cut short being loaded as if it came from an Xbox.

## v0.3.1 (2026-12-06)

- New launcher settings: Draw distance, Object draw distance, No fog and Use visibility list, each doing one thing.
- Authentic in the launcher shows the settings it really runs with, greyed out.
- Same maths as the Xbox on any CPU: two estimate instructions that differ on AMD processors are computed exactly as the Xbox's Pentium III does.
- NT 3000 has his own voice again.
- Saves from an Xbox or xemu are accepted.
- Fixed: the first frame of a jump or an animation blend snapping somewhere wild.
- Fixed: a freeze where a background thread was stopped while holding the memory lock.
- Fixed: the damaged disc screen appearing during music streaming on multi-core PCs.
- Fixed: the fourth controller reading garbage input.

## v0.3.0 (2026-12-05)

- Authentic mode: the game exactly as the Xbox ran it, at 640x480, 4:3 and 60 Hz. Modern is the PC port with all its extras.
- Draw distance: from the original's up to everything on the map.
- Sharp text and icons at any resolution.
- Hold Start to skip cutscenes, seen or not.
- Start in: the intros, the title screen, or any stage.
- Fixed: the player glitching when grinding into the side of a rail at 120 and 240 Hz.
- Update rate is 60, 120 or 240 (180 is gone).

## v0.2.0 (2026-12-05)

- Much faster: 240 Hz holds a steady 240 fps on the final level (it dropped as low as 145 before).
- Fixed white glitches: car shadows drawn as white blobs, white skies, and screens that went fully white.
- Settings everywhere: vibration, volumes, music shuffle, resolution and fullscreen on the title screen, in the garage and on the pause screen (press Y).
- Music shuffle: the chapter's music or all of it.
- Fullscreen is borderless and switches instantly.
- Smooth motion is gone: pick an update rate instead. The game runs at the same speed at every rate.

## v0.1.4 (2026-11-30)

- Boosting looks sharp: the effect is drawn at your resolution and fills the widescreen view.
- Fixed the freeze in play that v0.1.3 still had.

## v0.1.3 (2026-11-30)

- The game keeps its normal speed when your frame rate is below the update rate.
- Widescreen: the score, health, cans and boost meter stay at the edges without flickering.
- Fixed a freeze in play, caused by the sound library's lock on multi-core CPUs.

## v0.1.2 (2026-11-30)

- Cutscene animations play at normal speed with the update rate above 60.
- Press F12 when something looks wrong: a screenshot and a report go to the `reports` folder.

## v0.1.1 (2026-11-30)

- VS mode no longer crashes on entering it.
- Unticking Widescreen no longer closes the launcher, and changing the resolution no longer starts the game.
- Widescreen keeps menus 4:3 with their backgrounds extended to the screen edges.
- The zip extracts to a single folder.

## v0.1.0 (2026-11-30)

- The first release: resolution, widescreen, fullscreen and a frame limit, set in the launcher.
- Update rate of 60, 120, 180 or 240 a second (experimental).
- Start straight into any stage as any character, or skip the intro.
