# Plugins that go well with NyaLauncy

NyaLauncy does not include any plugins. These are the ones NyaLauncy was tested
with on a PSP Go (6.61, ARK-5), and the button combos chosen so that none of
them clash. Every plugin belongs to its own authors. Get it from them, read
their readme, and thank them: the PSP scene exists because of their work.

## Credits

| Plugin | What it does | Made by |
|---|---|---|
| [ARK](https://github.com/PSP-Archive/ARK-4) | The custom firmware NyaLauncy runs on | The PSP-Archive ARK team |
| [CWCheat](https://www.gamebrew.org/wiki/CWCheat_PSP) | Cheats and a cheat search in games | Weltall, with a patch for newer firmware by Takka |
| [PRXshot](https://github.com/codestation/prxshot) | Screenshots in games and the XMB | codestation; PNG mods by yuh0q223 and LMAN |
| [PSPStates Menu Pict Mod](https://gamebrew.org/wiki/PspStatesMenu_Pict_PSP) | Save states | LMAN, based on PspStatesMenu by plum, PspStatesMenu Pict by hiroi01 and PSPStates Kai by neur0ner |
| [missyhud](https://github.com/pebeto/missyhud.prx) | FPS, CPU, RAM and battery overlay | pebeto |
| [CXMB](https://gamebrew.org/wiki/CXMB_PSP) | Custom XMB themes | Poison (Poisonhzkj), later updates by others |
| [RemoteJoyLite](https://gamebrew.org/wiki/Remote_Joy_Lite_PSP) | Mirrors the PSP screen to a PC over USB ([guide](MIRRORING.md)) | Based on RemoteJoy by TyRaNiD |

If a name or link here is wrong or missing, please open an issue: credit should
go to the right people.

## Buttons (the setup NyaLauncy was tested with)

| Where | Buttons | Does |
|---|---|---|
| NyaLauncy | hold **L+R** | USB on / off |
| NyaLauncy | **L+R+SELECT** | Screenshot (NyaLauncy's own) |
| NyaLauncy | hold **SELECT** | Nerd Mode |
| XMB, games, PS1 | **L+R+START** | Screenshot (PRXshot) |
| Games, PS1 | **L+R+SELECT** | missyhud on / off |
| Games | **SELECT** | CWCheat menu |
| Games | **HOME**, then **L+R** | PSPStates menu |

Most of these are not the plugins' default buttons; they were changed in each
plugin's own settings file:

- **PRXshot:** `prxshot.ini`, `ScreenshotKey = 0x000308` (L+R+START) and
  `KeyTimeout = 1000`, so one press takes one screenshot.
- **missyhud:** a custom build that toggles on L+R+SELECT straight away. The
  stock plugin uses its own combo; see its readme.
- **CWCheat:** its own FPS and CPU display is turned off in `CWCHEAT.INI`
  (`FPS ENABLE 0`, `CPULOADENABLE 0`), so it does not show a second overlay on
  top of missyhud.

## PLUGINS.TXT used for testing

```
vsh,  ef0:/SEPLUGINS/cxmb/cxmb.prx, on
vsh,  ef0:/SEPLUGINS/prxshot/prxshot.prx, on
umd,  ef0:/SEPLUGINS/prxshot/prxshot.prx, on
pops, ef0:/SEPLUGINS/prxshot/prxshot.prx, on
game, ef0:/SEPLUGINS/cwcheat/cwcheat.prx, on
umd,  ef0:/SEPLUGINS/pspstates/states_menu_pict_mod.prx, on
umd,  ef0:/SEPLUGINS/missyhud.prx, on
pops, ef0:/SEPLUGINS/missyhud.prx, on
```

`ef0:` is the PSP Go's internal storage; use `ms0:` on other models. You can
turn each line on and off from NyaLauncy's Plugins screen.

If the PSP will not start after a change, hold **START** while turning it on
(no plugins), and turn the last plugin off again.

## If the analog stick stops working

If the stick reads a fixed 128 / 128 everywhere (*Settings > System > System
Info*), turn the PSP fully off (hold the power switch for 5 seconds), wait a
minute and turn it on again. A restart or sleep does not reset the chip that
reads the stick. Plugins were not the cause on the tested PSP.
