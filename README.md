<p align="center">
  <img src="docs/promo/promo-en.png" alt="NyaLauncy: compact launcher for PSP Go" width="800">
</p>

<p align="center">
  <a href="../../releases/latest"><img src="https://img.shields.io/github/v/release/4byc/NyaLauncy?label=download&color=ff69b4" alt="Latest release"></a>
  <img src="https://img.shields.io/badge/PSP%20Go-ARK--4%20%2F%20ARK--5-60d0ff" alt="PSP Go, ARK-4 or ARK-5">
  <img src="https://img.shields.io/github/license/4byc/NyaLauncy?color=582870" alt="GPL-3.0">
</p>

<p align="center">
  <a href="../../releases/latest"><b>Download</b></a> ·
  <a href="#install-on-the-psp"><b>Install</b></a> ·
  <a href="docs/FAQ.md"><b>FAQ</b></a> ·
  <a href="docs/FAQ.id.md"><b>FAQ (Bahasa Indonesia)</b></a>
</p>

# NyaLauncy

A small launcher for the **PSP Go**, built for the **ARK** custom firmware.
Games, homebrew, music, plugins, files and save data in one place, with a
home screen of game cards, four themes that each give **Nya the NerdCat**
her own look and weather, little chiptune sounds, and a boot animation.

- A **home screen like a modern console**: your last games as cards, everything else as round icons
- Your ISOs listed by their **real titles**, with favorites, categories and play stats
- A **music player** for your MP3s that keeps playing while you browse, even with USB on
- **Plugin manager**, **file manager** (with locks) and **save data backup**, no PC needed
- Hold **L+R** for USB from any screen; the analog stick works everywhere
- Boots straight into NyaLauncy if you want it to
- **English and Bahasa Indonesia**
- Never touches the firmware, and backs up every settings file before changing it

> Tested on a PSP Go (N1000) running ARK-5 on firmware 6.61. Other models with ARK should work but are not tested yet.

## Screenshots

| Home | Games |
|:---:|:---:|
| <img src="docs/screenshots/home.png" alt="Home with game cards and icons" width="400"> | <img src="docs/screenshots/games.png" alt="Game list with the game's picture" width="400"> |
| **Nerd Mode** | **Nerd Mode with music** |
| <img src="docs/screenshots/nerd-mode.png" alt="Nerd Mode: analog clock and Professor Nya" width="400"> | <img src="docs/screenshots/nerd-music.png" alt="Nerd Mode playing a song on a spinning record" width="400"> |

<p align="center">
  <img src="docs/screenshots/xmb.png" alt="NyaLauncy's icon in the XMB"><br>
  <sub>Nya's icon in the XMB</sub>
</p>

## Features

- **Home.** A row of **game cards**: the games you played last, newest first, and an *All games* card at the end. The selected card is bigger and framed, with its title, play count and storage under it. Below, **round icons** for Homebrew, Music, Files, Plugins, Settings and Power. Left/Right move along a row, Up/Down switch rows. Starting a game always asks for a second press, so a stray button never launches one. Nya sits in the header and comments on things; tips rotate on the status line.
- **Boot animation.** A point of light grows, pixels stream in and settle into Nya's face, the logo flashes with a ring of light, then the theme's own Nya scene plays: Professor Nya closes her book, Dreamer Nya wakes up on the moon, Tea Nya sips her ocha, Hacker Nya types the boot command. About 4 seconds; any button skips it; off in Settings.
- **Themes.** Classic, Midnight, Sakura and Matrix. Each has its colors and its own weather around Nya: twinkling stars, fireflies, falling sakura petals or green rain. *Reduce motion* turns every animation off.
- **Game browser.** Lists ISO/CSO/ZSO files in `ISO/` and **PS1 games** (`EBOOT.PBP` in `PSP/GAME/`) with their **real titles** read from each game's `PARAM.SFO`. **Categories** (L/R): All, Favorites, Internal, Memory Stick, PS1, and one per folder inside `ISO/` (e.g. `ISO/RPG/`). Press □ to **pin a favorite** (marked `*`, always on top); **recently played** games come next (marked `+`), then the rest A-Z. START switches the **sort**. Each game shows its icon and XMB picture, plays its menu music quietly (like the XMB), and has **play statistics**. Titles are kept in a small cache (`NYALIB.TXT`), so the list opens fast. ISOs are launched through ARK's Inferno ISO driver, PS1 games through POPS, as ARK's own menu does. Nothing starts while USB is on, so a copy from the PC is never cut off.
- **Game page.** Press △ on a game for its details and saves, plus: play, pin, **CPU speed for this game only**, **back up** and **restore** its saves, and **copy or move** the game between internal storage and the Memory Stick (checked by size; a move deletes the original only after that check).
- **Homebrew.** Every homebrew and PSN `EBOOT.PBP` under `PSP/GAME/` with its real title and icon, tagged `PSN` where it is one, each launched the way ARK's own launcher does it. PS1 games are listed in the game browser instead.
- **Music.** Plays the MP3s in `MUSIC/` (internal storage and Memory Stick, two folders deep) with the PSP's hardware decoder. Title, artist and album from the ID3 tags, a visualizer, progress, play modes (play through, repeat all, repeat one, shuffle) and what comes next. The music keeps playing while you browse, pauses in the game list so game previews can be heard, and keeps playing with USB on (the song is held in memory; the next one waits for USB to go off). Songs at 48 kHz are resampled smoothly to the PSP's 44.1 kHz. △ opens the sound panel: **volume, bass and treble** (remembered), **favorite songs** (marked `+`) with a Favorites view that plays only them, and a **sleep timer** (15 to 90 minutes) that fades the music out and stops it.
- **Files.** A small file manager with three tabs (L/R): **Internal**, **Memory Stick** and **Save Data**. Copy, move and delete files and folders; copy a save to the other storage. **Lock** anything you want to keep safe (`[L]`, saved in `LOCKS.TXT`): it cannot be deleted or moved until you unlock it, and neither can a folder holding it. The `PSP` system folders, ARK's folder and NyaLauncy's own folder are protected; they can be unlocked after a warning, until you leave Files. Deleting always asks again, nothing is ever overwritten, and nothing is changed while USB is on.
- **Plugin Manager.** Turns ARK plugins on and off by editing `PLUGINS.TXT`. Only the lines you toggle are rewritten; the old file is backed up to `PLUGINS.BAK` before every save.
- **USB.** Hold **L+R** for about a second on any screen; a bar fills under the clock while you hold. USB stays on while you move around and is turned off when you launch something or exit.
- **Nerd Mode.** A calm standby screen: a big digital or analog clock, the date, battery and CPU, and the theme's Nya character (Professor, Dreamer, Tea or Hacker Nya) dreaming in a thought bubble. While music plays it shows a **spinning record** with the song's cover as its label (from the MP3's tag, `<song>.jpg`, or `cover.jpg`/`folder.jpg` in its folder), the song, a progress bar, and Nya with headphones. Hold **SELECT** for a second anywhere, or let it start after a chosen idle time. Tap any button **3 times** to leave.
- **Screenshots.** **L+R+SELECT** saves a BMP to `PSP/SCREENSHOT/NyaLauncy/` on internal storage.
- **System Info.** Model, firmware, the **analog stick as the PSP reads it**, CPU and bus clocks, free RAM, storage, and battery charge, time left, voltage and temperature.
- **Developer tools.** With Developer Mode on (Settings → System): replay the boot animation, read the music log, a debug overlay with RAM use, clear the game title cache, and sound and theme effect tests. Power also lists **Reload NyaLauncy**.
- **Power.** Open ARK's own launcher, exit (or restart) to the XMB, restart, sleep or shut down. Leaving shows what will happen with a short countdown, and O to stay; the music is stopped first.
- **Boot into NyaLauncy.** The PSP turns on straight into NyaLauncy (installed as ARK's `VBOOT.PBP`; ARK's menu is kept as `VBOOT_ARKMENU.PBP`). *Restart to XMB* gives one boot into the XMB, and an updated `PSP/GAME/NyaLauncy` copy is installed automatically.
- **Auto-start last game**, **game CPU speed**, **clock reset warning**, **Developer Mode** (Reload NyaLauncy in Power): see Settings.
- **Memory Stick on the PSP Go.** NyaLauncy is marked `EFAWARE`, so `ms0:` stays the real Memory Stick even when the launcher lives on internal storage.
- **XMB icon and background.** Nya's glowing face from the boot animation, with rings of light and petals, drawn by `tools/make_art.py` (standard Python only).
- **Sound.** Small chiptune effects and a meow from Nya, all made in code. Off in Settings.

Settings are saved in `NYALAUNCY.CFG` next to `EBOOT.PBP`.

## Extras

- **Recommended plugins, their authors, and a button setup where nothing clashes** (screenshots, cheats, save states, overlay): **[docs/PLUGINS.md](docs/PLUGINS.md)**.
- **Screen mirroring to a PC over USB** with the RemoteJoyLite plugin, switched on and off from NyaLauncy's Plugins screen. Guide: **[docs/MIRRORING.md](docs/MIRRORING.md)**.

## Menu layout

```
Home                         Settings (△)
  [game] [game] [All games]    Appearance   theme, language, intro, reduce motion
  Homebrew  Music  Files       Sound        sound effects
  Plugins   Settings  Power    Games        game CPU speed, auto-start, previews
                               Nya & sleep  Nerd Mode, nerd clock, nap time
                               System       boot into NyaLauncy, USB, System Info,
                                            Developer Mode
                               Power        (START)
```

## Controls

| Screen | Button | Action |
|---|---|---|
| Everywhere | D-pad / analog stick | Move (the stick moves faster the further you push it) |
| Everywhere | hold L + R (1 s) | USB on / off |
| Everywhere | L + R + SELECT | Screenshot |
| Everywhere | hold SELECT (1 s) | Nerd Mode |
| Home | ← → / ↑ ↓ | Move along a row / switch rows |
| Home | X (twice on a game) | Open, or start the game |
| Home | □ (twice) | Continue the last game |
| Home | △ / START | Settings / Power |
| Game | X / □ / L R / △ / START / O | Play / Pin / Category / Game page / Sort / Back |
| Homebrew | X / △ / O | Launch / Rescan / Back |
| Music | X / □ / L R / △ / START / O | Play / Pause / Previous, next / Sound panel (favorite, show, mode, volume, bass, treble, sleep) / Stop / Back (music keeps playing) |
| Files | X / △ / L R / O | Open folder / Actions (copy, cut, paste, delete, lock) / Tab / Up, or back |
| Plugin Manager | X / START / O | Toggle / Save / Back |
| Power | X / O | Select (twice for restart, sleep, shut down, restart to XMB) / Back |
| Nerd Mode | any button 3x | Wake Nya up |

Plugin changes take effect after you restart the PSP.

### Before you turn plugins on

NyaLauncy does not include any plugins. It only switches the ones already in
your `SEPLUGINS/PLUGINS.TXT` on and off.

- **Plugins have their own buttons.** Most add a menu or action you open with a
  button combo while a game runs, and some combos can clash with a game's
  controls. Check each plugin's readme before turning it on. On the PSP
  NyaLauncy was tested on, for example, PSPStates opens with L+R in a game and
  CWCheat with SELECT. Your setup may use other buttons.
- **Turn on only plugins you know.** If the PSP freezes or shows a black screen
  after a change, turn it off, then hold **START** while turning it on. That
  starts without plugins, so you can turn the bad one off again.
- In the Plugins screen, **X** only marks a change. Nothing is saved until you
  press **START**, and leaving with **O** asks first.

## Install on the PSP

No PC skills needed: you only copy files over USB.

### What you need

- A PSP (any model; tested on a PSP Go) running **ARK-4 or ARK-5** custom firmware.
  NyaLauncy does not install custom firmware. If your PSP does not have ARK yet,
  follow the [ARK-4 install guide](https://github.com/PSP-Archive/ARK-4/wiki) first.
- A USB cable and a PC.

### Steps

1. Download `NyaLauncy-vX.YY.zip` from the [Releases page](../../releases/latest)
   (under **Assets**) and unzip it.
2. Connect the PSP to the PC and turn on **USB Connection** in the XMB
   (Settings → USB Connection). The PSP shows up as a drive.
   On a PSP Go, pick the **internal storage** (the bigger drive).
3. Copy the `PSP` folder from the zip to the root of that drive. Windows asks to
   merge it with the existing `PSP` folder: say **yes**. You should now have
   `PSP/GAME/NyaLauncy/EBOOT.PBP`.
4. Optional: put your game backups (`.iso` / `.cso`) in an `ISO` folder at the
   root of the same drive. Only use games you own.
5. Eject the drive in Windows, then leave USB mode on the PSP.
6. On the PSP open **Game → System Storage** (or **Memory Stick**) **→ NyaLauncy**.

### Optional: start NyaLauncy instead of the XMB

In NyaLauncy open **Settings → System → Boot into NyaLauncy**. ARK will then start
NyaLauncy every time the PSP turns on.

- Hold **SELECT** while turning the PSP on to get the normal XMB once.
- Turn it off in the same setting to go back to the XMB for good.

### Update or remove

- **Update:** copy the new `EBOOT.PBP` over the old one, then turn the PSP fully
  off and on (hold the power switch for a few seconds).
- **Remove:** turn off *Boot into NyaLauncy* first (if you used it), then delete
  the `PSP/GAME/NyaLauncy` folder.

### If something goes wrong

- **Black screen or freeze at start:** turn the PSP off, then hold **START**
  while turning it on. This starts with all plugins off.
- **NyaLauncy itself acts up:** hold **R** while opening it from the XMB (safe start: skips auto-start and the start-up checks). It also turns on by itself if the last start crashed.
- **Need ARK's own menu:** hold **R** while turning the PSP on for ARK Recovery.
- NyaLauncy never touches the firmware (flash0), so it cannot brick the PSP.

More questions? See the [FAQ](docs/FAQ.md) ([Bahasa Indonesia](docs/FAQ.id.md)).

## Build

The pspdev toolchain runs on Linux. On Windows, use WSL with Ubuntu.

```sh
# 1. Host tools
sudo apt-get update && sudo apt-get install -y build-essential

# 2. pspdev toolchain into ~/pspdev (no sudo)
bash install-toolchain.sh

# 3. Build EBOOT.PBP
bash build.sh
```

From Windows PowerShell you can run the build directly:

```powershell
wsl -d Ubuntu -- bash build.sh
```

### Tests

The file-format code in `src/core/` has no PSP dependencies and is tested on the PC:

```sh
bash tests/run.sh
```

To read the title and disc ID of your own ISOs with the same code:

```sh
gcc -Isrc/core tests/test_isoinfo.c src/core/isoinfo_core.c -o test_isoinfo && ./test_isoinfo path/to/game.iso
```

## Robustness

- **Crash-safe writes.** `NYALAUNCY.CFG`, `PLUGINS.TXT` and ARK's `SETTINGS.TXT` are written to a `.TMP` file first; only a complete copy replaces the original, and the previous copy is kept as `.BAK`. After every save the storage is flushed, so a restart right after saving keeps the change. A power loss mid-save never leaves a half-written file, and the config falls back to `.BAK` if the file is missing.
- **Safe start.** NyaLauncy writes `NYALAUNCY.RUN` when it starts and removes it once the main menu is up. If the file is still there next time (the last start froze or crashed), or **R is held** while it opens, it starts in safe mode: no auto-start and no Memory Stick reconnect.
- **Tolerant parsing.** Unknown keys, damaged lines and odd line endings in the settings files are skipped instead of failing, and lines NyaLauncy does not understand are written back untouched.
- **No writes while USB is on.** Settings changed while the PC owns the storage are kept and saved as soon as USB is turned off.

## Project layout

```
src/
  main.c, app.h   startup and launcher-wide helpers
  version.h       the version number (one place)
  ui/             look and feel: theme, header, frames, lists, notes, animation,
                  game pictures, boot intro, theme effects, record, screenshots,
                  search keyboard, progress screens
  screens/        one file per screen: home, games (+ saves, transfer, gameplug),
                  homebrew, music, files, plugins, settings, power, sysinfo,
                  usb, nerd
  system/         settings file, ARK boot mode and SETTINGS.TXT, file helpers,
                  sound, game music preview, music player, languages, ARK stub
  core/           PSP-free code tested on the PC: NYALAUNCY.CFG, NYALIB.TXT,
                  PLUGINS.TXT, ISO/PBP reading, ID3 tags, CRC-32
tests/            PC tests for src/core (bash tests/run.sh)
assets/           ICON0 and PIC1 of NyaLauncy itself
docs/             FAQ, UI notes, screenshots, promo images
tools/            helper scripts (XMB art, promo images)
```

| File | Purpose |
|---|---|
| `ui/ui.c` | Theme colors, header with live battery, footer legend, pixel frames, tabs, list cursor, notes, animations (see [docs/UI.md](docs/UI.md)) |
| `ui/icon.c` | ICON0 / PIC1 of games, decoded with stb_image and drawn next to the text |
| `ui/intro.c` | Boot animation and each theme's Nya scene |
| `ui/fx.c` | Theme effects: stars, fireflies, petals, green rain |
| `ui/disc.c` | Spinning record with the song's cover (Nerd Mode) |
| `ui/work.c` | Progress screens with Nya animated, and the result screen |
| `screens/games.c` | Game list with tabs and side panel, game page, launching ISOs |
| `screens/settings.c` | Settings in two panes: categories and their settings |
| `system/player.c` | Music player: MP3 decoding, resampling, play modes |
| `system/preview.c` | Game music preview (SND0.AT3 through the PSP's ATRAC codec) |
| `system/bootmode.c` | Boot into NyaLauncy as ARK's launcher (install, restore, refresh) |
| `core/*_core.c` | File formats and checks, host-testable |

## Notes

- **Launching** homebrew and games uses ARK's SystemControl (`sctrlKernelLoadExecVSHWithApitype`), so ARK must be active.
- **USB mode** follows ARK-4's own launcher code (`extras/menus/arkMenu/src/usb.cpp`), including the PSP Go internal storage driver.
- **Plugin keywords on ARK-5:** `game` and `umd` both load plugins in ISO games, `always` loads everywhere, and a game ID (e.g. `ULUS10004`) limits a plugin to one game. Keep only one active `PLUGINS.TXT` (internal *or* Memory Stick) so plugins are not loaded twice.
- **PSP Go storage:** `ef0:` is the 16 GB internal storage and `ms0:` is the Memory Stick Micro (M2). When NyaLauncy runs from internal storage, the system redirects `ms0:` to `ef0:`, so the real Memory Stick is not visible from the launcher. NyaLauncy detects this and does not count the same files twice.
- The PSP Go slider cannot be detected from homebrew, so Nerd Mode is opened by hand or by the idle timer.

## Safety

- NyaLauncy **never writes to flash0** or any system file. It only writes its own files, `PLUGINS.TXT`, and ARK's `SETTINGS.TXT` / `VBOOT.PBP` (the last two only when you turn on *Game CPU speed* or *Boot into NyaLauncy*), always with a backup.
- **Boot into NyaLauncy** keeps ARK's own launcher as `VBOOT_ARKMENU.PBP` and can be turned off again in Settings. If NyaLauncy ever fails to start, **hold SELECT while turning the PSP on** to skip ARK's settings and reach the normal XMB, or **hold R** for ARK's Recovery.
- NyaLauncy has no network code.
- Custom firmware and homebrew are used at your own risk. NyaLauncy comes with no warranty.

## Legal

- NyaLauncy is an unofficial fan project. It is not affiliated with or endorsed by Sony Interactive Entertainment. "PlayStation", "PSP" and "PSP Go" are trademarks of Sony Interactive Entertainment.
- NyaLauncy does not include or link to any games, BIOS or firmware files. Play only games you own: back up your own UMDs and PSN purchases.
- Parts of NyaLauncy are adapted from the ARK custom firmware's source code (see [CREDITS.md](CREDITS.md)). ARK-5 is GPL-3.0, so NyaLauncy is released under the **GNU General Public License v3.0**; see [LICENSE](LICENSE).
- Binary releases link the PSPSDK libraries and must include PSPSDK's BSD-style license notice, and include stb_image's MIT notice.
- NyaLauncy was built with help from an AI coding assistant (Claude by Anthropic). It was designed, directed and tested on a real PSP Go by its author.

## Credits

NyaLauncy builds on the PSP homebrew community's work: [pspdev](https://github.com/pspdev) for the toolchain, the [ARK-4](https://github.com/PSP-Archive/ARK-4) and [ARK-5](https://github.com/PSP-Arkfive/ARK-5) teams for the custom firmware and the code NyaLauncy adapts, and [psp5](https://github.com/08Weber/psp5) and its fork [PSP5 REMAKE](https://github.com/medhatk/PSP5-REMAKE), iR Shell, OneShell and MoonShell for ideas. See **[CREDITS.md](CREDITS.md)** for exactly what came from where.
