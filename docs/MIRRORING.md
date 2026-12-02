# Screen mirroring with RemoteJoyLite

Show the PSP screen on a PC over the USB cable, for recording, streaming or
just a bigger screen. No Wi-Fi needed, so it also works on a PSP Go with a
dead Wi-Fi module. Tested with NyaLauncy on a PSP Go (N1000), ARK-5, Windows.

Mirroring is done by **[RemoteJoyLite](https://github.com/Kethen/RemoteJoyLite)**
(Kethen's maintained fork), a plugin that runs inside games. NyaLauncy does not
include it; it only switches the plugin on and off.

## What you need

- The latest [RemoteJoyLite release](https://github.com/Kethen/RemoteJoyLite/releases)
  (`psp/RemoteJoyLite.prx` for the PSP, `x64/RemoteJoyLite_EN_64.exe` for 64-bit Windows).
- [Zadig](https://zadig.akeo.ie/) for the USB driver (Windows, one time only).

## 1. Install the plugin on the PSP

1. Copy `RemoteJoyLite.prx` to `SEPLUGINS/` on the storage that holds your
   other plugins (on a PSP Go usually the internal storage, `ef0:`).
2. Add these lines to `SEPLUGINS/PLUGINS.TXT`, **off** for now:
   ```
   vsh, flash0:/kd/usb.prx, off
   vsh, ef0:/SEPLUGINS/RemoteJoyLite.prx, off
   game, ef0:/SEPLUGINS/RemoteJoyLite.prx, off
   pops, ef0:/SEPLUGINS/RemoteJoyLite.prx, off
   ```
   The `usb.prx` line loads the PSP's USB driver in the XMB before
   RemoteJoyLite, as RemoteJoyLite's older release notes advise; keep it right
   above the `vsh` RemoteJoyLite line.
   Use `ms0:/` instead of `ef0:/` if the plugin is on the Memory Stick.
3. In NyaLauncy open **Plugins**, turn the `usb.prx` and the three `RemoteJoyLite.prx` lines on
   with **X**, press **START** to save, then **Power > Restart PSP**.

## 2. Install the USB driver on Windows (once)

Steps from the [PSPLink Windows guide](https://pspdev.github.io/psplink/windows.html),
which RemoteJoyLite's release notes refer to:

1. Connect the PSP by USB with RemoteJoyLite turned on.
2. Start Zadig (it asks for administrator rights).
3. **Options > List All Devices**.
4. Select **`"PSP" type B`**.
5. Choose the **`libusb-win32`** driver and click **Install**.
6. When it finishes, unplug the cable.

## 3. Mirror

1. Start `RemoteJoyLite_EN_64.exe` on the PC.
2. Connect the PSP and start a game.

## Tips and known issues

- **The picture freezes when the PSP switches between the XMB, NyaLauncy and
  a game.** The PSP keeps working; it is the PC app that stops updating.
  Close RemoteJoyLite on the PC and start it again, and the picture is back.
- Changes to `PLUGINS.TXT` only apply after turning the PSP fully off and on.
- **Do not use NyaLauncy's L+R USB mode while RemoteJoyLite is on**: both use
  the same USB port. To copy files, turn RemoteJoyLite off in **Plugins**,
  restart, and use L+R as usual.
- RemoteJoyLite's release notes recommend turning off ARK's *extended/high
  memory*, *ISO/Inferno cache* and *memory stick speedup* on the
  PSP-2000/3000/Go/Street. Try without changing them first; change them only
  if the picture glitches or a game freezes while mirroring.
- On ARK, for GTA titles with CheatDevice Remastered, the release notes say to
  comment out the GTA `highmem` line in ARK's `SETTINGS.TXT`.
- Frame rate is limited by the PSP's USB speed: fine for recording and
  casual streaming, not as smooth as a video-out cable and capture card.

## Credits

RemoteJoyLite was originally made by the Japanese PSP homebrew scene and is
maintained by [Kethen](https://github.com/Kethen/RemoteJoyLite). Zadig is by
[Pete Batard / Akeo](https://zadig.akeo.ie/). The driver steps come from the
[pspdev PSPLink](https://pspdev.github.io/psplink/) documentation.
