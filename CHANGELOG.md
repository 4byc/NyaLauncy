# Changelog

## v1.02 (2026-12-13)

- Screenshots (L+R+SELECT) work on the PSP 1000/2000/3000: they are saved to the Memory Stick when there is no internal storage.

## v1.01 (2026-12-13)

- New **Video** on Home: the UMD Video ISOs in `ISO/VIDEO` with their titles and pictures. X (twice) puts the movie in the virtual UMD drive and goes to the XMB, where Sony's player plays it, as ARK's own menu does. With *Boot into NyaLauncy* on, the PSP restarts once into the XMB instead and tells you where the movie is in the Video column (ARK lists ISO/VIDEO there).
- PS1 games are in the game list now: in *All games* (tagged `[PS1]`), in a new **PS1** tab, and under Internal / Memory Stick. Pin them, see them on Home, copy or move them between storages (the whole folder, memory cards included), and set a CPU speed or plugins for them by their disc ID. Homebrew lists only homebrew and PSN games.
- Nothing can be started while USB is on: games, homebrew, and Restart / Shut down / Exit in Power. A copy from the PC is never cut off.
- Save backup and restore, and pasting in Files, wait for the battery to be above 20% (or the charger).
- Game pictures keep their shape: square PS1 icons are no longer stretched.
- Titles written in capitals only are shown in normal case ("Warriors Orochi 2"); acronyms like GTA stay.
- Credits: stb_image by Sean Barrett; a note that NyaLauncy was built with an AI coding assistant.

## v1.00

The first big release. Everything since v0.44, in short:

**Look**
- New home screen: game cards (last played first, then *All games*) and round pixel icons for everything else.
- Boot animation: pixels stream in and form Nya's face, a flash and a ring of light, then the theme's own Nya scene. Any button skips it.
- Four themes, each with its own weather (stars, fireflies, sakura petals, green rain) and its own Nya character.
- Nerd Mode redrawn: a big digital or analog clock, Nya dreaming in a thought bubble, and a spinning record with the song's cover while music plays.
- New XMB icon and background: Nya's glowing face from the boot animation.

**New**
- Music player for MP3s: ID3 titles and covers, play modes, keeps playing while you browse, smooth resampling for 48 kHz songs.
- Music keeps going in USB mode: the next songs are read into memory before USB turns on (PSP Go/Slim 52 MB mode).
- Sound panel (triangle in Music): volume, bass and treble (remembered), favorite songs and a Favorites view that plays only those, and a sleep timer that fades out smoothly (also counted down in Nerd Mode).
- Game previews: each game's icon, picture and menu music, like the XMB.
- Locks in Files: lock anything you want to keep safe; protected system folders can be unlocked after a warning.
- Analog stick navigation everywhere; System Info shows what the stick reads.
- Screenshots with L+R+SELECT.
- USB hold bar while holding L+R.
- Developer tools (Settings > System, with Developer Mode on): replay the boot animation, music log, debug overlay, clear the game title cache, sound and theme effect tests.
- Power and Settings show more: battery, storage and music under Power, an About card in Settings.
- Hints in empty game tabs.
- [docs/PLUGINS.md](docs/PLUGINS.md): plugins that go well with NyaLauncy, their authors, and a button setup where nothing clashes.

**Safer**
- Starting a game from Home always asks for a second press.
- Leaving NyaLauncy (XMB, restart, shut down) shows what will happen with a short countdown; O stays. Music stops first.

**Under the hood**
- The version lives in one place (`src/version.h`).
- Unused code removed.
- Fixes: Settings sometimes hid options after changing category; a nonsense battery time on the charger; no move sound in Settings.
