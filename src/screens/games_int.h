// Shared by the game browser (games.c) and the game page's helpers:
// save backup/restore (saves.c) and copy/move to the other storage
// (transfer.c). Not used outside these three files.
#ifndef GAMES_INT_H
#define GAMES_INT_H

#include <psppower.h>
#include "ui.h"

#define PATH_LEN  256

typedef struct {
    char name[64];          // title from PARAM.SFO, or the file name
    char id[12];            // disc ID, e.g. ULUS10004 (empty if unknown)
    char path[PATH_LEN];
    char folder[32];        // category folder inside ISO/, or "" for ISO/ itself
    int  internal;          // 1 = ef0 (internal), 0 = ms0 (Memory Stick)
    int  recent;            // position in the recent list, or -1
    int  fav;               // pinned
    unsigned long long size;    // bytes
    unsigned int added;     // when the file was put on the storage (lib_stamp)
    int  dup;               // same disc ID and title as a game listed before it
    int  ps1;               // a PS1 game: PSP/GAME/<folder>/EBOOT.PBP, run by POPS
} Game;

// Low battery and not charging: a backup, restore or copy cut off by the
// PSP turning itself off can leave broken files behind.
#define BATTERY_LOW() (!scePowerIsPowerOnline() && scePowerGetBatteryLifePercent() < 20)
#define BATTERY_LOW_NOTE NOTE(NOTE_WARN, L("Battery under 20%: charge it first.", "Baterai di bawah 20%: cas dulu."))

#define USB_ON_NOTE NOTE(NOTE_WARN, L("USB is on: turn it off first (hold L+R).", "USB menyala: matikan dulu (tahan L+R)."))

// ---- saves.c ----
#define MAX_SAVES 8
typedef struct { char name[40]; int internal; int date; char size[12]; } SaveInfo;

// Save folders that start with the game's disc ID, on both storages.
int find_saves(const char *id, SaveInfo *out, int max, int *total);
// Backs up all saves of `id` on both storages. Returns folders copied, <0 on error.
int backup_saves(const char *id);
// Lists the game's backups and restores the chosen one. Returns a note.
UiNote restore_screen(const Game *g);

// Shared helpers (saves.c).
void size_str(unsigned long long bytes, char *out, int cap);
int ask(const char *title, const char *line1, const char *line2, const char *warn, const char *yes);
int ms_ok(void);            // the real Memory Stick is there (not ef0 redirected)
// Clears the screen for a backup, restore or delete with live progress
// (see work.h for kind).
void save_progress_begin(const char *title, const char *label, int kind);

// ---- transfer.c ----
// Copies (or moves, when `move`) the game to the other storage, into the
// same ISO sub-folder. Returns a note; *changed is set when the list must
// be rescanned.
UiNote transfer_game(const Game *g, int move, int *changed);

// ---- gameplug.c ----
// Turns plugins on or off for this game only (disc ID lines in PLUGINS.TXT).
UiNote game_plugins_screen(const Game *g);

#endif
