# NyaLauncy: design for "the best PSP Go launcher"

Status: proposal (2026-12-03, at v0.38). Scope: **PSP Go (N1000) only**, ARK-4/5.

## 1. Requirements

**What "best" means here** (in priority order):

1. **Never leaves you stuck.** Any failure (bad plugin, freeze, missing card)
   has a way back without a PC.
2. **Fast.** Cold start to a usable menu in under 1 s; any list opens in under 0.3 s.
3. **Knows the Go.** Internal storage + M2, no UMD, small battery, USB as the
   only cable, the wireless switch quirks.
4. **Everything for a game in one place:** launch, info, saves, plugins, CPU
   speed, where it is stored.
5. **Charming:** Nya, text UI, English + Indonesian.

**Non-goals:** other PSP models, Vita, media playback (music was tried twice
in v0.33-v0.37 and dropped: the XMB does it better), a graphics (GU) UI.

**Constraints:** one developer + Claude; PSPSDK in WSL; debug-screen text UI
(68x34); user-mode app with ARK's sctrl calls; every build is tested on the
user's own PSP Go.

## 2. Current architecture (v0.38, ~4,100 lines of C)

```
                        main.c  (callbacks, run marker, boot mode)
                           |
                        home.c  (menu + Library / Storage & Power panel)
   +---------+---------+---+-----+---------+---------+---------+
 games.c homebrew.c files.c  plugins.c settings.c power.c   usb.c
   |         |         |        |          |           |      nerd.c
 isoinfo_  (PBP)   fsutil.c plugins_    config.c    bootmode.c sysinfo.c
 core.c                       core.c    config_core.c arkset.c
   \__________________ ui.c / lang.c / sound.c _______________/
                      (header, footer, lists, bars, notes, L())
```

Good: pure logic is already split into `*_core.c` files with host tests
(config, plugins, isoinfo). Keep that rule for every new feature.

Gaps found:

| Area | Today | Problem |
|---|---|---|
| Game scan | Re-reads every ISO header on each visit | Slow with many games; no cache |
| Crash safety | `NYALAUNCY.RUN` marker exists | Not used to start in a safe mode |
| Per-game settings | None in the launcher | CPU speed / plugins are global or set in ARK menus |
| Saves | Files screen only | No "this game's saves" view or backup |
| Storage | Two bars + note | No moving games between ef0 and M2 |
| Library | Favourites (Square) and recent exist | No sort or search |

## 3. Design

### 3.1 Library cache (speed)

```
ef0:/PSP/GAME/NyaLauncy/library.txt
  v=1
  ef0:/ISO/Persona3.iso|ULUS10512|Persona 3 Portable|1612345678|1840
  (path | game ID | title | file mtime | size MB)
```

- Startup reads the cache and shows the list at once.
- A background pass (low-priority thread) compares the folder list with the cache
  and re-reads only new or changed files (by mtime and size); removed files are dropped.
- The cache is rebuilt from scratch with Triangle, or after USB was used (we
  already track `usb_take_pc_changes()`).
- Parser + diff logic in `library_core.c` with host tests.

Trade-off: one more file that can be stale. Mitigated by the mtime check,
and the cache is only a hint: a missing file is never launched.

### 3.2 Safe start (reliability)

The run marker already says "the last start did not finish". Use it:

```
start -> marker exists? --no--> normal start
              | yes
              v
     "Last start did not finish" screen:
        X  start normally
        [] start without the last-changed plugin   (from plugins.c history)
        O  go to the XMB
```

Also record which plugin was last turned on. A freeze right after that change
is the usual cause. Hold-START (no plugins) and R (ARK Recovery) stay as the
hardware escapes.

### 3.3 Game page (everything in one place)

Pressing Triangle on a game opens:

```
 Persona 3 Portable            ULUS10512
 Internal storage   1.8 GB     last played 2 days ago
 ---------------------------------------------------
 > Play
   CPU speed for this game     [default] 222 266 300 333
   Plugins for this game       missyhud: on
   Saves (3)                   back up / restore
   Move to Memory Stick        (needs 1.8 GB, 5.1 GB free)
   Favourite                   *
```

- Per-game CPU and plugins are written as ARK per-game lines
  (`ULUS10512, ...`) through the existing `plugins_core` / `arkset` code, so
  they work even when started from the XMB.
- Saves are found by game ID in `PSP/SAVEDATA/<ID>*`. A backup copies them to
  `PSP/SAVEDATA_BACKUP/<ID>-<date>/` on the other storage when it has room.

### 3.4 Storage manager (the Go's two storages)

- Move or copy a game between ef0 and the M2 card. The free space is checked
  first, and the copy is verified by size and a CRC before the source is deleted.
  (This is the safe copy workflow we use from the PC, inside the PSP.)
- Clear message when the M2 is missing (done in v0.38).
- Copying is chunked with a progress bar and can be cancelled. A cancelled copy
  leaves the source untouched and removes the partial file.

### 3.5 Library comfort

- Favourites (stored in config), sorting (name / recent / size / storage),
  search by first letter (L/R jumps letter groups).
- "Continue" row on Home: the last game, one press.

## 4. Reliability and limits

| Risk | Handling |
|---|---|
| Freeze on start | Safe start (3.2) + hardware escapes |
| Config corrupted | Write to `config.tmp`, then rename; keep `config.bak` |
| Copy interrupted (battery, USB) | Copy to `*.part`, rename at the end; resume = start over |
| Low battery during a move | Refuse to move under 20% unless charging |
| Many games (~200) | Cache + paged lists; memory budget below |

Memory budget: the cache costs ~200 B per game, so 200 games use ~40 KB. That is
fine within the user-mode heap. No lists grow without a limit (all
have `*_MAX` constants and "list full" notes).

Monitoring: Nerd Mode gains a "last start" line (normal / safe) and the
cache state (games, last refresh), so problems can be seen without a PC.

## 5. Trade-offs

| Decision | Chosen | Alternative | Why |
|---|---|---|---|
| UI | Debug-screen text | GU graphics like psp5 | Fast, small, readable; the identity of NyaLauncy. GU would be a rewrite |
| Per-game settings | ARK's own per-game config | Our own file | Works from the XMB too; one source of truth |
| Cache format | Text lines | Binary | Easy to inspect and test; size is small anyway |
| Moving games | In the launcher | PC only | The Go is often used without a PC |
| Scope | PSP Go only | All models | Every feature is tested on real hardware |

## 6. Roadmap

| Version | Feature | Size | Risk |
|---|---|---|---|
| v0.39 | Title cache (NYALIB.TXT): done. Folders are still listed every visit (cheap); only changed ISOs are opened. No background thread needed | M | low |
| v0.40 | Batch A: safe mode already existed; game page (Triangle), sort (START), letter jump, Last + Square on Home: done | S | low |
| v0.42 | Per-game CPU + plugins (ARK lines) | M | medium (ARK format) |
| v0.43 | Save backup / restore | M | medium (data safety) |
| v0.44 | Move/copy games ef0 <-> M2 | L | medium (data safety) |

Each step: host tests for the `*_core.c` part, build, test on the PSP Go,
then push.

## 7. To revisit later

- If the library passes ~300 games: an index sorted on disk instead of loading all of it.
- If ARK changes its per-game format: keep our own file as a fallback.
- The slide switch: only if a documented, reliable way to read it turns up.
- GU rendering only if the text UI becomes the limit (it is not today).
