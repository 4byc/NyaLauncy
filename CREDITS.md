# Credits

NyaLauncy stands on the work of the PSP homebrew community. Thank you all.

## Code it is built on or adapted from

| Project | What NyaLauncy uses |
|---|---|
| [pspdev / PSPSDK](https://github.com/pspdev) | The whole toolchain, SDK headers and libraries NyaLauncy is built with. |
| [ARK-4](https://github.com/PSP-Archive/ARK-4) (PSP-Archive) | NyaLauncy is written for ARK. Adapted from its source: USB mass storage mode (`extras/menus/arkMenu/src/usb.cpp`), how ISOs, homebrew, PS1 and PSN games are launched (`iso.cpp`, `eboot.cpp`), `SystemCtrlForUser` NIDs (`libs/SystemCtrlForUser/SystemCtrlForUser.S`), apitype and driver constants (`common/include/pspinit.h`, `systemctrl_se.h`, `entry.h`), and the behaviour of `SETTINGS.TXT` / launcher mode (`core/systemctrl`). |
| [ARK-5](https://github.com/PSP-Arkfive/ARK-5) (PSP-Arkfive) | The firmware NyaLauncy is tested on; its wiki documents the `PLUGINS.TXT` format. |
| [stb_image](https://github.com/nothings/stb) by Sean Barrett | Decodes the PNG game pictures and the JPEG album covers. Built into NyaLauncy's `EBOOT.PBP` from the pspdev package. |

## Licenses of the projects above (checked 2026-12-02)

- **PSPSDK** is under a BSD-style 3-clause license. NyaLauncy's `EBOOT.PBP` links PSPSDK libraries, so binary releases must include PSPSDK's copyright notice and conditions ([pspsdk LICENSE](https://github.com/pspdev/pspsdk/blob/master/LICENSE)).
- **stb_image** is dual-licensed: public domain or MIT, at the user's choice ([LICENSE](https://github.com/nothings/stb/blob/master/LICENSE)). NyaLauncy uses it under the MIT license; its notice is in the release zip.
- **ARK-5** is GPL-3.0 ([LICENSE](https://github.com/PSP-Arkfive/ARK-5/blob/main/LICENSE)).
- **psp5** is GPL-3.0. Only ideas were taken from it, no code.
- **ARK-4**'s repository has no license file. The parts NyaLauncy adapts come from the ARK codebase that continues as GPL-3.0 in ARK-5, so NyaLauncy is released under **GPL-3.0** ([LICENSE](LICENSE)) to stay compatible.

## Ideas borrowed from other launchers

| Launcher | Idea |
|---|---|
| [psp5](https://github.com/08Weber/psp5) by 08Weber | Safe start after a crashed launch, booting into the launcher as ARK's `VBOOT.PBP` (keeping ARK's menu as `VBOOT_ARKMENU.PBP`), the PSP Go storage handling. |
| [PSP5 REMAKE](https://github.com/medhatk/PSP5-REMAKE) by medhatk (a psp5 fork) | Showing the same game only once when it is there twice, the game version and save folder sizes on the game page, and sorting by the newest added game. Only ideas were taken, no code. Thank you! |
| [iR Shell](https://www.gamebrew.org/wiki/IRShell_PSP) | A launcher that replaces the XMB, CPU speed choice. |
| [OneShell](https://www.gamebrew.org/wiki/OneShell_PSP) | A recovery mode entered by holding a button at start. |
| [MoonShell PSP](https://psp-archive.github.io/apps/MoonShell_PSP.html) | Proof that a PSP shell can have character. |

## Plugins mentioned (not included)

NyaLauncy only turns plugins on and off; it does not ship any. The plugins tested with it belong to their authors: CWCheat and the [CWCheat Database Plus](https://github.com/Saramagrean/CWCheat-Database-Plus-), PRXshot, PSPStates Menu Pict Mod, DayViewer, CXMB, Game Categories Lite and [missyhud](https://github.com/pebeto/missyhud.prx) by pebeto. The ARK-4 wiki's [Recommended Plugins](https://github.com/PSP-Archive/ARK-4/wiki/Recommended-Plugins) page lists their authors and downloads.

## Screen mirroring (not included)

[docs/MIRRORING.md](docs/MIRRORING.md) uses [RemoteJoyLite](https://github.com/Kethen/RemoteJoyLite) (maintained by Kethen, originally from the Japanese PSP homebrew scene), [Zadig](https://zadig.akeo.ie/) by Pete Batard / Akeo, and the driver steps from the [pspdev PSPLink](https://pspdev.github.io/psplink/windows.html) guide. Neither is shipped with NyaLauncy.

## Research

[GameBrew](https://www.gamebrew.org), [PSPunk](https://www.pspunk.com), [Wololo](https://wololo.net) and [GBAtemp](https://gbatemp.net) for documentation and history.

## NyaLauncy

Nya the NerdCat is original ASCII art made for this project.

NyaLauncy was built with help from an AI coding assistant (Claude by Anthropic). The design, every decision and the testing on a real PSP Go are the author's.
