// Game browser: ISO/CSO/ZSO files with their real titles, grouped into
// categories (All, Favorites, Internal, Memory Stick and one per folder in
// ISO/), favorites pinned on top, then recently played, then A-Z, with play
// statistics. Launching follows ARK-4 extras/menus/arkMenu/src/iso.cpp.
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <psprtc.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "ui.h"
#include "lang.h"
#include "config.h"
#include "sctrl.h"
#include "isoinfo_core.h"
#include "fsutil.h"

#define printf pspDebugScreenPrintf

#define MAX_GAMES 256
#define MAX_CATS  32
#define PATH_LEN  256
#define LIST_ROWS (UI_LIST_ROWS - 2)    // rows 7..26, under the category line

typedef struct {
    char name[64];          // title from PARAM.SFO, or the file name
    char id[12];            // disc ID, e.g. ULUS10004 (empty if unknown)
    char path[PATH_LEN];
    char folder[32];        // category folder inside ISO/, or "" for ISO/ itself
    int  internal;          // 1 = ef0 (internal), 0 = ms0 (Memory Stick)
    int  recent;            // position in the recent list, or -1
    int  fav;               // pinned
} Game;

static Game games[MAX_GAMES];
static int game_count;

// ---------- categories ----------
// Fixed ones first, then one per folder found in ISO/ (on either storage).
enum { CAT_ALL, CAT_FAV, CAT_INT, CAT_MS, CAT_FIXED };
static char folders[MAX_CATS][32];
static int folder_count;
static int cat = CAT_ALL;

static int cat_count(void) { return CAT_FIXED + folder_count; }

static const char *cat_name(int c) {
    switch (c) {
    case CAT_ALL: return L("All games", "Semua game");
    case CAT_FAV: return L("Favorites", "Favorit");
    case CAT_INT: return L("Internal storage", "Memori internal");
    case CAT_MS:  return "Memory Stick";
    default:      return folders[c - CAT_FIXED];
    }
}

static int in_cat(const Game *g, int c) {
    switch (c) {
    case CAT_ALL: return 1;
    case CAT_FAV: return g->fav;
    case CAT_INT: return g->internal;
    case CAT_MS:  return !g->internal;
    default:      return !strcasecmp(g->folder, folders[c - CAT_FIXED]);
    }
}

static void add_folder(const char *name) {
    for (int i = 0; i < folder_count; i++)
        if (!strcasecmp(folders[i], name)) return;
    if (folder_count < MAX_CATS) snprintf(folders[folder_count++], sizeof(folders[0]), "%s", name);
}

// ---------- scanning ----------
static int is_game_file(const char *name) {
    const char *dot = strrchr(name, '.');
    if (!dot) return 0;
    char ext[5] = {0};
    for (int i = 0; i < 4 && dot[1 + i]; i++) {
        char c = dot[1 + i];
        ext[i] = (c >= 'a' && c <= 'z') ? c - 32 : c;
    }
    return !strcmp(ext, "ISO") || !strcmp(ext, "CSO") || !strcmp(ext, "ZSO");
}

static int psp_read(void *ctx, unsigned int off, void *buf, unsigned int len) {
    SceUID fd = *(SceUID *)ctx;
    if (sceIoLseek32(fd, off, PSP_SEEK_SET) != (int)off) return -1;
    return sceIoRead(fd, buf, len);
}

// Plain ISOs only; CSO/ZSO are compressed and keep their file name for now.
static void load_title(Game *g) {
    SceUID fd = sceIoOpen(g->path, PSP_O_RDONLY, 0);
    if (fd < 0) return;
    char title[128], id[16];
    if (iso_get_info(psp_read, &fd, title, sizeof(title), id, sizeof(id)) == 0) {
        text_ascii(title);
        if (strlen(title) >= 2) snprintf(g->name, sizeof(g->name), "%s", title);
        snprintf(g->id, sizeof(g->id), "%s", id);
    }
    sceIoClose(fd);
}

// Scans `dir` for games; at the top level (folder == NULL) every sub-folder
// is scanned too and becomes a category.
static void scan_dir(const char *dir, const char *folder, int internal, int with_titles) {
    SceUID d = sceIoDopen(dir);
    if (d < 0) return;
    SceIoDirent ent;
    memset(&ent, 0, sizeof(ent));
    while (sceIoDread(d, &ent) > 0 && game_count < MAX_GAMES) {
        if (ent.d_name[0] == '.') { memset(&ent, 0, sizeof(ent)); continue; }
        if (FIO_S_ISDIR(ent.d_stat.st_mode)) {
            // ISO/VIDEO holds UMD Video ISOs (movies) for the XMB, not games.
            if (!folder && strcasecmp(ent.d_name, "VIDEO") != 0) {
                char sub[PATH_LEN];
                snprintf(sub, sizeof(sub), "%s/%s", dir, ent.d_name);
                char name[32];
                snprintf(name, sizeof(name), "%s", ent.d_name);
                int before = game_count;
                scan_dir(sub, name, internal, with_titles);
                if (game_count > before) add_folder(name);
            }
        } else if (is_game_file(ent.d_name)) {
            Game *g = &games[game_count++];
            memset(g, 0, sizeof(*g));
            snprintf(g->path, PATH_LEN, "%s/%s", dir, ent.d_name);
            snprintf(g->name, sizeof(g->name), "%s", ent.d_name);
            char *dot = strrchr(g->name, '.');
            if (dot) *dot = '\0';
            if (folder) snprintf(g->folder, sizeof(g->folder), "%s", folder);
            g->internal = internal;
            g->recent = recent_index(g->path);
            g->fav = fav_index(g->path) >= 0;
            if (with_titles) load_title(g);
        }
        memset(&ent, 0, sizeof(ent));
    }
    sceIoDclose(d);
}

// Favorites first (A-Z), then recently played (newest first), then A-Z.
static int game_cmp(const void *a, const void *b) {
    const Game *x = a, *y = b;
    if (x->fav != y->fav) return y->fav - x->fav;
    if (!x->fav && (x->recent >= 0 || y->recent >= 0)) {
        if (x->recent < 0) return 1;
        if (y->recent < 0) return -1;
        return x->recent - y->recent;
    }
    return strcasecmp(x->name, y->name);
}

static void scan_games(int with_titles) {
    game_count = folder_count = 0;
    scan_dir("ef0:/ISO", NULL, 1, with_titles);
    if (!ms0_is_alias()) scan_dir("ms0:/ISO", NULL, 0, with_titles);
    if (with_titles) qsort(games, game_count, sizeof(Game), game_cmp);
    if (cat >= cat_count()) cat = CAT_ALL;
}

void games_count(int *internal, int *ms) {
    scan_games(0);              // counting only: no need to open every ISO
    *internal = *ms = 0;
    for (int i = 0; i < game_count; i++) {
        if (games[i].internal) (*internal)++;
        else (*ms)++;
    }
}

// ---------- launching ----------
// Today's date for play statistics, or 0 ("unknown") if the clock was reset,
// so a wrong date is never recorded.
static int today(void) {
    return ui_clock_ok() ? ui_today() : 0;
}

static int launch_iso(Game *g) {
    usb_disable();          // never hand USB mode over to a game
    recent_add(g->path);
    stats_record(g->path, today());
    cfg_save();             // remember it before the game takes over

    LoadExecParam param;
    memset(&param, 0, sizeof(param));
    param.size = sizeof(param);
    param.key  = "umdemu";
    param.argp = (void *)UMD_EBOOT_BIN;
    param.args = strlen(UMD_EBOOT_BIN) + 1;

    sctrlSESetDiscType(DISC_TYPE_GAME);
    sctrlSESetBootConfFileIndex(MODE_INFERNO);
    sctrlSESetUmdFile(g->path);
    return sctrlKernelLoadExecVSHWithApitype(
        g->internal ? APITYPE_UMDEMU_EF1 : APITYPE_UMDEMU_MS1, g->path, &param);
}

// For auto-start: launch a game straight from its path.
int games_launch_path(const char *path) {
    Game g;
    memset(&g, 0, sizeof(g));
    snprintf(g.path, sizeof(g.path), "%s", path);
    g.internal = !strncmp(path, "ef0", 3);
    return launch_iso(&g);
}

void games_title_of(const char *path, char *out, int cap) {
    Game g;
    memset(&g, 0, sizeof(g));
    snprintf(g.path, sizeof(g.path), "%s", path);
    const char *file = strrchr(path, '/');
    snprintf(g.name, sizeof(g.name), "%s", file ? file + 1 : path);
    load_title(&g);
    snprintf(out, cap, "%s", g.name);
}

// ---------- screen ----------
static int view[MAX_GAMES];         // indices into games[] for the category
static int view_count;

static void build_view(void) {
    view_count = 0;
    for (int i = 0; i < game_count; i++)
        if (in_cat(&games[i], cat)) view[view_count++] = i;
}

static void loading(void) {
    ui_header("Game");
    ui_color(COL_DIM, COL_BG);
    printf(L("Reading game titles...\n", "Membaca judul game...\n"));
    ui_color(COL_TEXT, COL_BG);
}

static void rescan(UiList *list) {
    loading();
    scan_games(1);
    build_view();
    list->sel = list->top = 0;
}

// Pins or unpins the selected game and keeps the cursor on it.
static UiNote toggle_fav(UiList *list) {
    Game *g = &games[view[list->sel]];
    char path[PATH_LEN];
    snprintf(path, sizeof(path), "%s", g->path);
    int r = fav_toggle(path);
    if (r < 0) return NOTE(NOTE_WARN, L("Favorites are full (32). Unpin one first.", "Favorit penuh (32). Lepas satu dulu."));

    for (int i = 0; i < game_count; i++) games[i].fav = fav_index(games[i].path) >= 0;
    qsort(games, game_count, sizeof(Game), game_cmp);
    build_view();
    for (int i = 0; i < view_count; i++)
        if (!strcmp(games[view[i]].path, path)) { list->sel = i; break; }

    if (usb_is_on()) return NOTE(NOTE_WARN, L("Pinned for now. Not saved: USB is on.", "Disematkan sementara. Belum disimpan: USB menyala."));
    if (cfg_save() < 0) return NOTE(NOTE_ERROR, L("Could not save favorites.", "Favorit gagal disimpan."));
    return NOTE(NOTE_OK, r ? L("Pinned to the top.", "Disematkan di atas.") : L("Unpinned.", "Dilepas dari atas."));
}

// Details of the selected game, and either a note or its play statistics.
static void draw_details(const Game *g, UiNote note) {
    const char *file = strrchr(g->path, '/');
    pspDebugScreenSetXY(1, UI_ROW_DETAIL);
    ui_color(COL_DIM, COL_BG);
    printf("%-9s [%s] %-50.50s", g->id[0] ? g->id : "---",
           g->internal ? "INT" : "MS ", file ? file + 1 : g->path);
    ui_color(COL_TEXT, COL_BG);

    if (note.kind != NOTE_NONE) { ui_note(note); return; }
    if (game_count >= MAX_GAMES) {      // the scan stops at the limit
        ui_note(NOTE(NOTE_INFO, L("List full: only the first 256 games are shown.",
                                  "Daftar penuh: hanya 256 game pertama yang tampil.")));
        return;
    }
    static char line[80];
    const PlayStat *s = stats_find(g->path);
    if (s && s->last > 0)
        snprintf(line, sizeof(line), L("Played %dx, last on %04d-%02d-%02d", "Dimainkan %dx, terakhir %04d-%02d-%02d"),
                 s->count, s->last / 10000, s->last / 100 % 100, s->last % 100);
    else if (s)
        snprintf(line, sizeof(line), L("Played %dx", "Dimainkan %dx"), s->count);
    else
        snprintf(line, sizeof(line), "%s", L("Not played yet", "Belum pernah dimainkan"));
    ui_note(NOTE(NOTE_INFO, line));
}

void games_screen(void) {
    UiList list = { 0, 0 };
    UiNote note = NO_NOTE;
    int dirty = 1;
    rescan(&list);

    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & PSP_CTRL_CIRCLE) return;
        if (p & (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER)) {      // L+R together is USB (handled by ui)
            int n = cat_count();
            cat = (p & PSP_CTRL_LTRIGGER) ? (cat + n - 1) % n : (cat + 1) % n;
            build_view();
            list.sel = list.top = 0;
            note = NO_NOTE;
            dirty = 1;
        }
        if (p & PSP_CTRL_TRIANGLE) { rescan(&list); note = NO_NOTE; dirty = 1; }
        if (ui_list_input(&list, p, view_count, LIST_ROWS)) { note = NO_NOTE; dirty = 1; }
        if (view_count > 0 && (p & PSP_CTRL_SQUARE)) { note = toggle_fav(&list); dirty = 1; }
        if (view_count > 0 && (p & PSP_CTRL_CROSS)) {
            Game *g = &games[view[list.sel]];
            ui_header(L("Launching", "Menjalankan"));
            printf("%s\n%s\n", g->name, g->path);
            int ret = launch_iso(g);
            // On success this point is never reached
            ui_color(COL_BAD, COL_BG);
            printf(L("\nLaunch failed (code 0x%08X).\n", "\nGagal menjalankan (kode 0x%08X).\n"), ret);
            ui_color(COL_TEXT, COL_BG);
            printf(L("Make sure ARK CFW is active.\n", "Pastikan CFW ARK aktif.\n"));
            ui_wait_button();
            dirty = 1;
        }

        if (dirty) {
            dirty = 0;
            ui_list_scroll(&list, view_count, LIST_ROWS);

            ui_header("Game");
            ui_color(COL_DIM, COL_BG);     printf("< L  ");
            ui_color(COL_ACCENT2, COL_BG); printf("%s", cat_name(cat));
            ui_color(COL_DIM, COL_BG);     printf(" (%d)  R >   %d/%d", view_count, cat + 1, cat_count());
            pspDebugScreenSetXY(UI_COLS - 22, UI_ROW_CONTENT);
            printf(L("* pinned  + recent\n\n", "* pin  + terakhir\n\n"));
            ui_color(COL_TEXT, COL_BG);
            if (view_count == 0) {
                if (cat == CAT_FAV)
                    printf(L("No favorites yet. Press [] on a game to pin it.\n",
                             "Belum ada favorit. Tekan [] pada game untuk menyematkan.\n"));
                else {
                    printf(L("No ISO/CSO/ZSO files found in:\n", "Tidak ada file ISO/CSO/ZSO di:\n"));
                    printf("  ef0:/ISO  (internal)\n  ms0:/ISO  (Memory Stick)\n");
                    printf(L("\nTip: folders inside ISO/ become categories.\n",
                             "\nTip: folder di dalam ISO/ menjadi kategori.\n"));
                }
            } else {
                for (int i = list.top; i < view_count && i < list.top + LIST_ROWS; i++) {
                    const Game *g = &games[view[i]];
                    ui_item(i == list.sel, "%s %s", g->fav ? "*" : g->recent >= 0 ? "+" : " ", g->name);
                }
                draw_details(&games[view[list.sel]], note);
            }
            ui_footer(L("X play   [] pin   L/R category   /\\ rescan   O back   L+R USB",
                        "X main   [] pin   L/R kategori   /\\ pindai   O kembali   L+R USB"));
        }
        sceDisplayWaitVblankStart();
    }
}
