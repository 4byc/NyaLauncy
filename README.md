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

A small, text-based launcher for the **PSP Go**, built for the **ARK** custom
firmware. Games, homebrew, plugins, files and save data in one place, with a
colored ASCII theme, little chiptune sounds, and **Nya the NerdCat**, an
animated mascot with opinions.

- Your ISOs listed by their **real titles**, with favorites, categories and play stats
- **Plugin manager**, **file manager** and **save data backup**, no PC needed
- Hold **L+R** for USB from any screen
- Boots straight into NyaLauncy if you want it to
- **English and Bahasa Indonesia**
- Never touches the firmware, and backs up every settings file before changing it

> Tested on a PSP Go (N1000) running ARK-5 on firmware 6.61. Other models with ARK should work but are not tested yet.

## Screenshots

| English | Bahasa Indonesia |
|:---:|:---:|
| <img src="docs/screenshots/main-menu.png" alt="Main menu in English" width="400"> | <img src="docs/screenshots/main-menu-id.png" alt="Main menu in Indonesian" width="400"> |
| <img src="docs/screenshots/nerd-mode.png" alt="Nerd Mode in English" width="400"> | <img src="docs/screenshots/nerd-mode-id.png" alt="Nerd Mode in Indonesian" width="400"> |

<p align="center">
  <img src="docs/screenshots/xmb.png" alt="NyaLauncy's pixel-art icon in the XMB"><br>
  <sub>Nya's icon in the XMB</sub>
</p>

## Features

- **Game browser.** Lists ISO/CSO/ZSO files in `ISO/` with their **real titles** read from each ISO's `PARAM.SFO`. **Categories** (L/R): All, Favorites, Internal, Memory Stick, and one per folder inside `ISO/` (e.g. `ISO/RPG/`). Press □ to **pin a favorite** (marked `*`, always on top); **recently played** games come next (marked `+`), then the rest A-Z. START switches the **sort** between that order, A-Z (Left/Right jump by letter), size and newest added. The same game twice (same disc ID and title) is listed once; the second copy still shows under its storage category. Below the list: disc ID, file, and **play statistics** (times played, last played). Titles are kept in a small cache (`NYALIB.TXT`), so the list opens fast and only new or changed ISOs are read again. Games are launched through ARK's Inferno ISO driver, following ARK-4's own launcher code. (CSO/ZSO files are compressed, so they keep their file name.)
- **Game page.** Press △ on a game for its details and saves, plus: play, pin, **CPU speed for this game only** (a per-game line in ARK's `SETTINGS.TXT`, so it also works from the XMB), **back up its saves** (to `PSP/SAVEDATA_BACKUP/<ID>_<date-time>/`), **restore** a backup (the current saves are backed up first), and **copy or move** the game between internal storage and the Memory Stick. Copying checks free space and battery, can be cancelled with O, and is checked by size; a move deletes the original only after that check.
- **Homebrew & PS1.** Lists every `EBOOT.PBP` under `PSP/GAME/` with its real title, sorted A-Z and tagged `PS1` or `PSN` when it is one. Homebrew, PS1 (POPS) and PSN games are each launched the way ARK's own launcher does it.
- **Files.** A small file manager with three tabs (L/R): **Internal**, **Memory Stick** and **Save Data**. Copy, move (cut and paste) and delete files and folders; copy a save to the other storage as a backup, or delete it. Save data shows each game's real title and size. Deleting always asks again; nothing is ever overwritten; the `PSP` folder and its system folders, ARK's folder and NyaLauncy's own folder are protected; and nothing is changed while USB is on. Deliberately small: no rename, new folder or file viewer (the XMB does those).
- **Plugin Manager.** Turns ARK plugins on and off by editing `PLUGINS.TXT`. Only the lines you toggle are rewritten. Comments, unknown lines and line endings are kept, and the old file is backed up to `PLUGINS.BAK` before every save.
- **USB Connection.** Hold **L+R** for about a second on any screen to mount the PSP storage on your PC. USB stays on while you move around the launcher and is turned off automatically when you launch something or exit. Saving is blocked while USB is on, so the PC and the PSP never write to the storage at the same time. On the USB Connection screen, Nya shows the state: asleep when USB is off, looking around while waiting for the PC, and hauling boxes between the PSP and the PC once linked, with a timer. The PSP cannot see which files the PC copies, so this means "connected", not "copying now".
- **Dashboard.** The main menu shows game, homebrew and plugin counts, storage and battery bars (with time left, and a note when the M2 is not found), the **last played game** (press □ to start it), a description of the selected item, rotating tips, and Nya with remarks that scroll like a news ticker when they are long.
- **Nerd Mode.** A calm screen with a big ASCII clock, the date, battery and USB state, and Nya dozing over a book. Hold **SELECT** for a second on any screen, pick it in Settings, or let it start by itself after a chosen idle time. Tap any button **3 times** quickly to leave, so a stray touch does not close it.
- **System Info.** Live model, firmware, CPU and bus/GPU clocks, free RAM, storage, and battery charge, time left, voltage and temperature. The PSP has no CPU/GPU load counter, so clock speeds are shown instead.
- **Power.** Open ARK's own launcher (`VBOOT.PBP`, which has its file browser, FTP and Recovery), exit to the XMB, restart the PSP, sleep or shut down. Restart, sleep and shut down ask for a second X press. **Reload NyaLauncy** (restart the launcher after copying a new build) is listed only in Developer Mode.
- **Developer Mode.** Settings → System → Developer Mode. Off by default. When on, the header shows a yellow `DEV` tag and Power lists **Reload NyaLauncy**, for testing new builds without restarting the PSP.
- **Game CPU speed.** ARK default, 222, 266, 300 or 333 MHz, saved to the `cpuclock` line of ARK's `SETTINGS.TXT` (backed up to `SETTINGS.BAK` first).
- **Boot into NyaLauncy.** Like ARK's own launcher: the PSP turns on straight into NyaLauncy. NyaLauncy is installed as ARK's `VBOOT.PBP` (ARK's menu is kept as `VBOOT_ARKMENU.PBP`) and the `launcher` line of `SETTINGS.TXT` is turned on. *Restart to XMB* in Power gives one boot into the XMB, and an updated `PSP/GAME/NyaLauncy` copy is installed automatically.
- **Auto-start last game.** When enabled, NyaLauncy starts the last played game after a 3-second countdown; any button cancels.
- **Memory Stick on the PSP Go.** NyaLauncy is marked `EFAWARE`, so ARK starts it as a Memory Stick app and `ms0:` stays the real Memory Stick even when the launcher lives on internal storage. If it is opened in redirected mode anyway, it restarts itself once to fix that.
- **Clock reset warning.** A completely flat battery resets the PSP clock. NyaLauncy remembers the last plausible date; if the clock is suddenly before 2024 or earlier than that date, it shows a warning (set the time in XMB > Settings > Date & Time) and does not record wrong dates in the play statistics.
- **Languages.** English (default) and Bahasa Indonesia, switched in Settings.
- **XMB icon and background.** Pixel-art Nya with her glasses, drawn by `tools/make_art.py` (standard Python only). `tools/make_promo.py` turns the screenshots in `docs/screenshots` into the promo images in `docs/promo` (English and Indonesian, 1600x900).
- **Sound.** Small chiptune effects for moving, confirming, going back and warnings, and a meow from Nya when NyaLauncy opens or wakes up. All made in code, no audio files. Turn them off in Settings → Display & Sound.

Settings (language, sound, idle time, auto-start, recently played, favorites and play statistics) are saved in `NYALAUNCY.CFG` next to `EBOOT.PBP`.

## Extras

- **Screen mirroring to a PC over USB** with the RemoteJoyLite plugin: works on a PSP Go without Wi-Fi, switched on and off from NyaLauncy's Plugins screen. Step-by-step guide: **[docs/MIRRORING.md](docs/MIRRORING.md)**.

## Menu layout

```
Main menu            Settings (△)
  Game                 Display & Sound >
  Homebrew               Sound            On / Off
  Files                  Language         English / Bahasa Indonesia
  Plugins                Nap after        Off / 30 s / 1 min / 5 min
  Settings               Nerd Mode        (hold SELECT)
                       Games >
                         Game CPU speed   ARK default / 222-333 MHz
                         Auto-start last game
                       System >
                         Boot into NyaLauncy
                         USB Connection   (hold L+R)
                         System Info
                         Developer Mode   (shows Reload in Power)
                       Power              (START)
                         Open ARK launcher / Exit to XMB /
                         Restart / Sleep / Shut down
```

## Controls

| Screen | Button | Action |
|---|---|---|
| Everywhere | Up / Down | Move the cursor |
| Everywhere | hold L + R (1 s) | Toggle USB connection. The header shows `USB ON`, then `USB mm:ss` (time linked to the PC) on every screen. A quick press does nothing, so plugin combos like L+R+START do not switch USB on |
| Everywhere | hold SELECT | Nerd Mode |
| Main menu | X | Open the selected item |
| Main menu | △ / START | Shortcut to Settings / Power |
| Main menu | □ | Start the last played game |
| Game | X / □ / L R / △ / START / ← → / O | Play / Pin favorite / Previous, next category / Game page / Sort / Page up/down (A-Z: jump by letter) / Back |
| Game page | X / O | Choose (play, pin, CPU speed, back up, restore, copy, move, read all titles again) / Back |
| Homebrew | X / △ / O | Launch / Rescan / Back |
| Files | X / △ / L R / O | Open folder / Actions (copy, cut, paste, delete) / Switch tab / Up one folder, or back |
| Plugin Manager | X / START / O | Toggle on/off / Save / Back (asks if there are unsaved changes) |
| Settings | X / O or △ | Open or change / Back |
| USB Connection | X / O | Toggle USB / Back (USB stays as it is) |
| Power | X / O | Select (press X twice for restart, sleep and shut down) / Back |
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

The file-format code has no PSP dependencies and is tested on the host:

```sh
cd tests
F="-Wall -Wextra -fsanitize=address,undefined -I.."
gcc $F test_plugins_core.c ../plugins_core.c -o test_plugins && ./test_plugins
gcc $F test_config_core.c ../config_core.c -o test_config && ./test_config
gcc $F test_library_core.c ../library_core.c -o test_library && ./test_library
gcc $F test_crc32_core.c ../crc32_core.c -o test_crc32 && ./test_crc32
gcc $F test_isoinfo.c ../isoinfo_core.c -o test_isoinfo && ./test_isoinfo path/to/game.iso
```

## Robustness

- **Crash-safe writes.** `NYALAUNCY.CFG`, `PLUGINS.TXT` and ARK's `SETTINGS.TXT` are written to a `.TMP` file first; only a complete copy replaces the original, and the previous copy is kept as `.BAK`. A power loss mid-save never leaves a half-written file, and the config falls back to `.BAK` if the file is missing.
- **Safe start.** NyaLauncy writes `NYALAUNCY.RUN` when it starts and removes it once the main menu is up. If the file is still there next time (the last start froze or crashed), or **R is held** while it opens, it starts in safe mode: no auto-start and no Memory Stick reconnect.
- **Tolerant parsing.** Unknown keys, damaged lines and odd line endings in the settings files are skipped instead of failing, and lines NyaLauncy does not understand are written back untouched.
- **No writes while USB is on.** Saving is blocked while the PC owns the storage.

## Project layout

| File | Purpose |
|---|---|
| `main.c` | Startup: paths, settings, safe mode, Memory Stick reconnect, auto-start |
| `home.c` | Main menu, dashboard, tips, Nya the NerdCat, auto-start countdown |
| `games.c` | Game browser and game page: titles, sorting, title cache, launching ISOs |
| `saves.c` | Game page: save backup and restore |
| `transfer.c` | Game page: copy or move a game to the other storage, checked by CRC |
| `gameplug.c` | Game page: plugins for one game (disc ID lines in `PLUGINS.TXT`) |
| `crc32_core.c/.h` | CRC-32 for checking copies (host-testable) |
| `homebrew.c` | Homebrew, PS1 and PSN EBOOTs: titles, types, launching |
| `files.c` | File manager and save data manager |
| `settings.c` | Settings screen |
| `power.c` | Power screen; starting EBOOTs (reload, ARK launcher) |
| `bootmode.c` | Boot into NyaLauncy as ARK's launcher (install, restore, refresh) |
| `plugins.c` | Plugin Manager screen |
| `nerd.c` | Nerd Mode screen |
| `sysinfo.c` | System Info screen and storage helpers |
| `usb.c` | USB mass storage mode |
| `ui.c/.h` | Theme, layout tokens, header, footer, notes, list helper, bars, marquee, input and animation (see [docs/UI.md](docs/UI.md)) |
| `app.h` | Screens and launcher-wide helpers shared between files |
| `fsutil.c/.h` | File helpers and crash-safe writes |
| `lang.c/.h` | English / Indonesian text (`L("English", "Indonesia")`) |
| `config.c/.h` | Loading and saving `NYALAUNCY.CFG` |
| `config_core.c` | Settings and the `NYALAUNCY.CFG` format (host-testable) |
| `arkset.c` | Game CPU speed (global and per game) in ARK's `SETTINGS.TXT` |
| `library_core.c/.h` | Title cache `NYALIB.TXT` (host-testable) |
| `isoinfo_core.c/.h` | Title and disc ID from ISOs and EBOOT.PBPs (host-testable) |
| `plugins_core.c/.h` | `PLUGINS.TXT` parser/editor (host-testable) |
| `sctrl.h`, `sctrl_stub.S` | ARK `SystemCtrlForUser` prototypes, constants and import stub |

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
- Binary releases link the PSPSDK libraries and must include PSPSDK's BSD-style license notice.

## Credits

NyaLauncy builds on the PSP homebrew community's work: [pspdev](https://github.com/pspdev) for the toolchain, the [ARK-4](https://github.com/PSP-Archive/ARK-4) and [ARK-5](https://github.com/PSP-Arkfive/ARK-5) teams for the custom firmware and the code NyaLauncy adapts, and [psp5](https://github.com/08Weber/psp5) and its fork [PSP5 REMAKE](https://github.com/medhatk/PSP5-REMAKE), iR Shell, OneShell and MoonShell for ideas. See **[CREDITS.md](CREDITS.md)** for exactly what came from where.
