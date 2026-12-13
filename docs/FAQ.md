# FAQ

*Bahasa Indonesia: [FAQ.id.md](FAQ.id.md)*

## General

**What is NyaLauncy?**
A small text-based launcher for the PSP. It lists your games and homebrew by
their real titles. You can also turn plugins on and off, manage files and save
data, and check the battery and free space.

**Does it work on my PSP model?**
It is made and tested on a PSP Go (N1000, firmware 6.61, ARK-5). It should also
run on other models with ARK-4 or ARK-5, but those are not tested yet.

**Do I need custom firmware?**
Yes, ARK-4 or ARK-5. NyaLauncy does not install it for you.

**Is it free?**
Yes. It is open source under GPL-3.0.

**Does it include games?**
No. Play backups of games you own.

## Safety

**Can it brick my PSP?**
No. NyaLauncy never writes to the firmware (flash0). It only changes files on
your storage, such as `SEPLUGINS/PLUGINS.TXT` and ARK's `SETTINGS.TXT`, and it
keeps a `.BAK` copy before every change.

**The PSP shows a black screen or freezes after I changed plugins.**
Turn it off, then hold **START** while turning it on. That starts with all
plugins off, so you can open NyaLauncy → Plugins and turn the bad one off.

**NyaLauncy crashes when it starts.**
Hold **R** while opening it (safe start). It also starts in safe mode by itself
after a crash.

## Using it

**My game is not in the list.**
Put `.iso` / `.cso` files in the `ISO` folder at the root of the storage.
Folders inside `ISO` become categories. PS1 games go in `PSP/GAME/<name>/EBOOT.PBP`
and show up in the game list (tab **PS1**). PSN games and homebrew go in `PSP/GAME`
too and show up under **Homebrew**.

**How do I get back to the normal XMB?**
Power menu (**START**) → Exit / Restart to XMB. If you use *Boot into
NyaLauncy*, hold **SELECT** while turning the PSP on, or turn that setting off.

**How do I copy files from my PC?**
Hold **L+R** for about a second on any screen to turn USB mode on or off. A quick press does nothing, so plugin combos with L+R do not switch USB on by accident. On the USB Connection screen, Nya shows the state; the header shows how long the PC has been linked on every screen.

**The Memory Stick does not show up on my PSP Go.**
NyaLauncy restarts itself once to reach the real Memory Stick. If it still does
not show up, check that the M2 card is seated properly. On some damaged PSP Go
units the Memory Stick is only detected with the wireless switch in one
position.

**A button combo opened a strange menu in my game.**
That is a plugin, not NyaLauncy. Plugins add their own button combos (for
example a cheat or save-state menu). Check the plugin's readme, or turn it off
in NyaLauncy → Plugins. NyaLauncy does not ship any plugins.

**Plugin changes do nothing.**
Plugin changes only apply after turning the PSP fully off and on (hold the
power switch for a few seconds). A quick sleep is not enough.

**The date in stats is wrong / "Clock reset?" appears.**
The PSP's clock reset, usually after the battery ran flat. Set the date again
in the XMB settings.

**How do I back up or restore a game's saves?**
In **Game**, select the game and press **△**. Choose *Back up saves*: they are
copied to `PSP/SAVEDATA_BACKUP/<ID>_<date-time>/`. *Restore saves from a backup*
lists the backups, newest first; your current saves are backed up before they
are replaced. Games without a disc ID (some CSO/ZSO files) cannot be matched to
their saves.

**Can I move a game between internal storage and the Memory Stick?**
Yes: **△** on the game, then *Copy* or *Move*. NyaLauncy checks free space and
battery (at least 20% or charging) first, and you can cancel with **O**. The
copy is checked by size, and a move deletes the original only after that check.

**Can one game run at a different CPU speed?**
Yes: **△** on the game, then *CPU speed*. It is saved in ARK's `SETTINGS.TXT`
for that game only, so it also applies when you start the game from the XMB.

**Can I show the PSP screen on my PC?**
Yes, over USB with the RemoteJoyLite plugin. See [MIRRORING.md](MIRRORING.md).

**Who is the cat on the home screen?**
That's Nya, the mascot. Each theme gives her a character: Professor Nya
(Classic), Dreamer Nya (Midnight), Tea Nya (Sakura) and Hacker Nya (Matrix).
Leave the PSP alone for a while and she moves to Nerd Mode and falls asleep
next to the clock.

**Which music files can I play?**
MP3s in a `MUSIC` folder on internal storage or the Memory Stick (two folders
deep). For a picture on the spinning record in Nerd Mode, use MP3s with a cover
in their tags, or put a `cover.jpg` (or `folder.jpg`) in the song's folder.

**How do I watch a UMD Video ISO? / The internal storage is gone after a movie.**
Put UMD Video ISOs in `ISO/VIDEO` and open **Video** on Home. With *Boot into
NyaLauncy* on, the PSP restarts once into the XMB; open the movie from the
**Video** column. ARK then restarts the XMB with the movie in its virtual UMD
drive and plays it. While it is there, the XMB hides the internal storage, so
NyaLauncy cannot be opened. To come back: hold POWER up for a few seconds until
the PSP is off (not Shutdown in the SELECT menu, which can freeze with a
movie mounted), turn it on, then open **Game > System Storage > NyaLauncy**
once. That also turns *Boot into NyaLauncy* back on for the next start.

**How do I take a screenshot?**
In NyaLauncy: **L+R+SELECT** (saved to `PSP/SCREENSHOT/NyaLauncy/`). In games
and the XMB that needs a plugin such as PRXshot.

**The analog stick does nothing, even in games.**
Turn the PSP fully off (hold the power switch for 5 seconds, not sleep), wait
a minute, and turn it on again. A restart does not reset the chip that reads
the stick. *Settings → System → System Info* shows what the PSP reads from it.

## Language

**Can I change the language?**
Yes: **Settings → Appearance → Language** switches between English and Bahasa Indonesia.

## Help

**I found a bug or have an idea.**
Open an issue on the [GitHub page](https://github.com/4byc/NyaLauncy/issues).
Write your PSP model, firmware and ARK version, and what you did before it
happened.

**USB says "Failed to enable USB" (USB ERROR).**
Another plugin is probably using USB, most often RemoteJoyLite (screen
mirroring). Turn it off in NyaLauncy → Plugins, restart the PSP, and try again.
Turn it back on only when you want to mirror the screen.

**Where did "Reload NyaLauncy" go?**
It is for testing new builds, so it now shows only in Developer Mode:
Settings → System → Developer Mode.
