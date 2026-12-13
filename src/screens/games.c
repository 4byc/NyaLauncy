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
#include <psppower.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include "ui.h"
#include "player.h"
#include "lang.h"
#include "config.h"
#include "sctrl.h"
#include "isoinfo_core.h"
#include "fsutil.h"
#include "app.h"
#include "library_core.h"
#include "sound.h"

#define printf ui_printf

#define MAX_GAMES 256
#define MAX_CATS  32
#define LIST_TOP  6                     // first list row, inside the left frame
#define LIST_ROWS 20                    // rows 6..25; frames on rows 5 and 26
#define LIST_W    32                    // list text columns 1..32
#define PANEL_COL 37                    // right panel text, columns 37..65
#define PANEL_W   29
#define LIST_PIC_X 288                  // picture centred in the right frame
#define PAGE_TEXT_W 45                  // game page text, left of the pictures
#define LIST_PIC_Y (LIST_TOP * 8 + 4)

#include "games_int.h"
#include "work.h"
#include "icon.h"
#include "search.h"
#include "preview.h"

static Game games[MAX_GAMES];
static int game_count;

// ---------- categories ----------
// Fixed ones first, then one per folder found in ISO/ (on either storage).
enum { CAT_ALL, CAT_FAV, CAT_INT, CAT_MS, CAT_PS1, CAT_FIXED };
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
    case CAT_PS1: return "PS1";
    default:      return folders[c - CAT_FIXED];
    }
}

static int in_cat(const Game *g, int c) {
    switch (c) {
    case CAT_ALL: return !g->dup;                   // a second copy shows under its storage only
    case CAT_FAV: return g->fav && !g->dup;
    case CAT_INT: return g->internal;
    case CAT_MS:  return !g->internal;
    case CAT_PS1: return g->ps1;
    default:      return !g->dup && !g->ps1 && !strcasecmp(g->folder, folders[c - CAT_FIXED]);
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
// A PS1 EBOOT.PBP gives its title from the PARAM.SFO inside.
static void load_title(Game *g) {
    SceUID fd = sceIoOpen(g->path, PSP_O_RDONLY, 0);
    if (fd < 0) return;
    if (g->ps1) {
        char title[128];
        if (pbp_get_info(psp_read, &fd, title, sizeof(title), NULL, 0) == 0) {
            text_ascii(title);
            if (strlen(title) >= 2) snprintf(g->name, sizeof(g->name), "%s", title);
        }
        sceIoClose(fd);
        return;
    }
    char title[128], id[16];
    if (iso_get_info(psp_read, &fd, title, sizeof(title), id, sizeof(id)) == 0) {
        text_ascii(title);
        if (strlen(title) >= 2) snprintf(g->name, sizeof(g->name), "%s", title);
        snprintf(g->id, sizeof(g->id), "%s", id);
    }
    sceIoClose(fd);
}

// Some titles are written in capitals only ("WARRIORS OROCHI 2"). For the
// list they become "Warriors Orochi 2"; roman numerals (II, IV) and words
// with only one or two letters and digits (3D, 2K) stay as they are. Titles with any small letter are kept.
static void tidy_caps(char *s) {
    for (const char *c = s; *c; c++) if (*c >= 'a' && *c <= 'z') return;
    // Short words are usually acronyms (GTA, SMT, DOA) and stay in capitals,
    // except these everyday ones; the small ones are lower case mid-title.
    static const char *const common[] = { "THE", "AND", "OF", "FOR", "TO", "IN", "ON", "AT", "BY", "OR",
        "A", "AN", "NO", "ACE", "APE", "GOD", "WAR", "DAY", "ONE", "TWO", "NEW", "ALL", "BIG", "RED", "OUT", "CAT" };
    char *w = s;
    int first = 1;
    while (*w) {
        while (*w && !((*w >= 'A' && *w <= 'Z') || (*w >= '0' && *w <= '9'))) w++;
        if (!*w) break;
        int after_apos = w > s && w[-1] == '\'';           // D'ARC -> D'Arc
        char *e = w;
        int letters = 0, digits = 0, roman = 1;
        while ((*e >= 'A' && *e <= 'Z') || (*e >= '0' && *e <= '9')) {
            if (*e >= 'A' && *e <= 'Z') letters++; else digits++;
            if (*e != 'I' && *e != 'V' && *e != 'X') roman = 0;
            e++;
        }
        int len = (int)(e - w), common_word = -1;
        for (unsigned k = 0; k < sizeof(common) / sizeof(common[0]); k++)
            if ((int)strlen(common[k]) == len && !strncmp(common[k], w, len)) common_word = (int)k;
        int lower_rest;
        if (roman) lower_rest = 0;                              // II, VII
        else if (digits) lower_rest = letters >= 2;             // 3RD -> 3rd, PERSONA3; 3D stays
        else if (after_apos || common_word >= 0) lower_rest = 1;
        else lower_rest = letters > 3;                          // GTA, SMT stay
        if (lower_rest) for (char *c = w + 1; c < e; c++) if (*c >= 'A' && *c <= 'Z') *c += 32;
        if (!first && !after_apos && common_word >= 0 && common_word <= 11) *w += 32;   // "God of War"
        first = 0;
        w = e;
    }
}

// ---------- title cache (NYALIB.TXT next to NYALAUNCY.CFG) ----------
static Library lib;
static int lib_loaded;

static void lib_file(char *out, int cap) {
    const char *base = app_install_path()[0] ? app_install_path() : app_self_path();
    snprintf(out, cap, "%s", base);
    char *slash = strrchr(out, '/');
    if (slash) snprintf(slash + 1, cap - (slash + 1 - out), "NYALIB.TXT");
    else out[0] = '\0';
}

static void lib_load(void) {
    if (lib_loaded) return;
    lib_loaded = 1;
    char path[PATH_LEN];
    lib_file(path, sizeof(path));
    // The text buffer is only needed while reading, so it is not kept in
    // memory, and it is sized to the file (the .BAK is never bigger than
    // a full cache).
    if (!path[0]) return;
    SceIoStat st;
    int cap = LIB_TEXT_MAX;
    if (sceIoGetstat(path, &st) >= 0 && st.st_size < LIB_TEXT_MAX) cap = (int)st.st_size + 1;
    char *text = malloc(cap);
    if (!text) return;
    int n = fs_read_or_backup(path, text, cap - 1);
    text[n > 0 ? n : 0] = '\0';
    lib_parse(&lib, text);
    free(text);
}

// Developer tools: forget every title, so the next scan reads each ISO again.
int games_forget_titles(void) {
    if (usb_is_on()) return -1;
    char path[PATH_LEN], bak[PATH_LEN];
    lib_file(path, sizeof(path));
    if (!path[0]) return -1;
    fs_with_ext(path, ".BAK", bak, sizeof(bak));
    sceIoRemove(path);
    sceIoRemove(bak);
    memset(&lib, 0, sizeof(lib));
    lib_loaded = 0;
    return 0;
}

// Saves the cache if it changed. Never while USB is on: the PC owns the storage then.
static void lib_save(void) {
    if (!lib.dirty || usb_is_on()) return;
    char path[PATH_LEN];
    lib_file(path, sizeof(path));
    int cap = lib.count * 400 + 64;                       // more than one full entry can take
    if (cap > LIB_TEXT_MAX) cap = LIB_TEXT_MAX;
    char *text = malloc(cap);
    if (!text) return;
    int len = lib_format(&lib, text, cap);
    if (path[0] && len > 0 && fs_write_safe(path, text, len) == 0) lib.dirty = 0;
    free(text);
}

// Title and disc ID from the cache, or read from the ISO (and remembered).
static void cached_title(Game *g, const SceIoStat *st) {
    const ScePspDateTime *t = &st->sce_st_mtime;
    unsigned int stamp = lib_stamp(t->year, t->month, t->day, t->hour, t->minute, t->second);
    unsigned long long size = (unsigned long long)st->st_size;
    const LibEntry *e = lib_find(&lib, g->path, size, stamp);
    if (e) {
        if (e->title[0]) snprintf(g->name, sizeof(g->name), "%s", e->title);
        snprintf(g->id, sizeof(g->id), "%s", e->id);
        return;
    }
    load_title(g);
    lib_put(&lib, g->path, g->id, g->name, size, stamp);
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
            g->size = (unsigned long long)ent.d_stat.st_size;
            const ScePspDateTime *c = &ent.d_stat.sce_st_ctime;
            g->added = lib_stamp(c->year, c->month, c->day, c->hour, c->minute, c->second);
            g->recent = recent_index(g->path);
            g->fav = fav_index(g->path) >= 0;
            if (with_titles) cached_title(g, &ent.d_stat);
        }
        memset(&ent, 0, sizeof(ent));
    }
    sceIoDclose(d);
}

// PS1 games: every PSP/GAME/<folder>/EBOOT.PBP whose PARAM.SFO says
// CATEGORY "ME". Homebrew and PSN games stay in Homebrew.
static void scan_ps1(const char *root, int internal) {
    SceUID d = sceIoDopen(root);
    if (d < 0) return;
    SceIoDirent ent;
    memset(&ent, 0, sizeof(ent));
    while (sceIoDread(d, &ent) > 0 && game_count < MAX_GAMES) {
        if (FIO_S_ISDIR(ent.d_stat.st_mode) && ent.d_name[0] != '.' && strcmp(ent.d_name, app_self_dir()) != 0) {
            Game *g = &games[game_count];
            memset(g, 0, sizeof(*g));
            snprintf(g->path, PATH_LEN, "%s/%s/EBOOT.PBP", root, ent.d_name);
            SceIoStat st;
            SceUID fd = sceIoGetstat(g->path, &st) >= 0 ? sceIoOpen(g->path, PSP_O_RDONLY, 0) : -1;
            if (fd >= 0) {
                char title[128], kind[8];
                int ok = pbp_get_info(psp_read, &fd, title, sizeof(title), kind, sizeof(kind)) == 0 && !strcmp(kind, "ME");
                sceIoClose(fd);
                if (ok) {
                    text_ascii(title);
                    snprintf(g->name, sizeof(g->name), "%s", strlen(title) >= 2 ? title : ent.d_name);
                    g->ps1 = 1;
                    g->internal = internal;
                    // The disc ID (e.g. SCUS94163) lets the game page set a CPU
                    // speed and plugins for this game only.
                    SceUID f2 = sceIoOpen(g->path, PSP_O_RDONLY, 0);
                    if (f2 >= 0) {
                        char id[16];
                        if (pbp_get_string(psp_read, &f2, "DISC_ID", id, sizeof(id)) == 0)
                            snprintf(g->id, sizeof(g->id), "%s", id);
                        sceIoClose(f2);
                    }
                    g->size = (unsigned long long)st.st_size;
                    const ScePspDateTime *c = &st.sce_st_ctime;
                    g->added = lib_stamp(c->year, c->month, c->day, c->hour, c->minute, c->second);
                    g->recent = recent_index(g->path);
                    g->fav = fav_index(g->path) >= 0;
                    game_count++;
                }
            }
        }
        memset(&ent, 0, sizeof(ent));
    }
    sceIoDclose(d);
}

// Sort orders, changed with START. SORT_SMART: favorites first (A-Z), then
// recently played (newest first), then A-Z.
enum { SORT_SMART, SORT_NAME, SORT_SIZE, SORT_ADDED, SORT_COUNT };
static int sort_mode = SORT_SMART;

static const char *sort_name(void) {
    switch (sort_mode) {
    case SORT_NAME: return "A-Z";
    case SORT_SIZE: return L("size", "ukuran");
    case SORT_ADDED: return L("newest", "terbaru");
    default:        return L("pinned+recent", "pin+terakhir");
    }
}

static int game_cmp(const void *a, const void *b) {
    const Game *x = a, *y = b;
    if (sort_mode == SORT_NAME) return strcasecmp(x->name, y->name);
    if (sort_mode == SORT_ADDED) {
        if (x->added != y->added) return x->added < y->added ? 1 : -1;  // newest first
        return strcasecmp(x->name, y->name);
    }
    if (sort_mode == SORT_SIZE) {
        if (x->size != y->size) return x->size < y->size ? 1 : -1;     // biggest first
        return strcasecmp(x->name, y->name);
    }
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
    if (with_titles) lib_load();
    scan_dir("ef0:/ISO", NULL, 1, with_titles);
    if (!ms0_is_alias()) scan_dir("ms0:/ISO", NULL, 0, with_titles);
    int iso_count = game_count;
    scan_ps1("ef0:/PSP/GAME", 1);
    if (!ms0_is_alias()) scan_ps1("ms0:/PSP/GAME", 0);
    if (with_titles) {
        // Forget games that are gone, then save what changed
        static const char *found[MAX_GAMES];
        for (int i = 0; i < iso_count; i++) found[i] = games[i].path;     // PS1 titles are not cached
        if (game_count < MAX_GAMES) lib_prune(&lib, found, iso_count);
        lib_save();
    }
    // The same game twice (same disc ID and title, e.g. as ISO and CSO, or on
    // both storages) is listed once in All, Favorites and the folders; the
    // internal copy wins, since ef0 is scanned first.
    for (int i = 0; i < game_count; i++)
        for (int k = 0; k < i && !games[i].dup; k++)
            if (games[i].id[0] && !games[k].dup && !strcmp(games[i].id, games[k].id)
                && !strcmp(games[i].name, games[k].name))
                games[i].dup = 1;
    for (int i = 0; i < game_count; i++) tidy_caps(games[i].name);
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
    preview_stop();                     // the game needs the audio and memory
    player_stop();
    usb_disable();          // never hand USB mode over to a game
    recent_add(g->path);
    stats_record(g->path, today());
    cfg_save();             // remember it before the game takes over

    LoadExecParam param;
    memset(&param, 0, sizeof(param));
    param.size = sizeof(param);
    if (g->ps1) {           // as ARK's own menu does (eboot.cpp executePOPS)
        param.args = strlen(g->path) + 1;
        param.argp = (void *)g->path;
        param.key  = "pops";
        return sctrlKernelLoadExecVSHWithApitype(
            g->internal ? APITYPE_POPS_EF : APITYPE_POPS_MS, g->path, &param);
    }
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
    const char *dot = strrchr(path, '.');
    g.ps1 = dot && !strcasecmp(dot, ".PBP");
    return launch_iso(&g);
}

void games_title_of(const char *path, char *out, int cap) {
    Game g;
    memset(&g, 0, sizeof(g));
    snprintf(g.path, sizeof(g.path), "%s", path);
    const char *ext = strrchr(path, '.');
    if (ext && !strcasecmp(ext, ".PBP")) {          // a PS1 game: title from its EBOOT
        g.ps1 = 1;
        snprintf(g.name, sizeof(g.name), "PS1");
        load_title(&g);
        snprintf(out, cap, "%s", g.name);
        return;
    }
    const char *file = strrchr(path, '/');
    snprintf(g.name, sizeof(g.name), "%s", file ? file + 1 : path);
    char *dot = strrchr(g.name, '.');
    if (dot) *dot = '\0';
    SceIoStat st;
    memset(&st, 0, sizeof(st));
    if (sceIoGetstat(path, &st) >= 0) {     // from the title cache when it is still valid
        lib_load();
        cached_title(&g, &st);
        lib_save();
    } else load_title(&g);
    tidy_caps(g.name);
    snprintf(out, cap, "%s", g.name);
}

// ---------- screen ----------
static int view[MAX_GAMES];         // indices into games[] for the category
static int view_count;
static char query[24];              // search text, "" = show all

static void build_view(void) {
    view_count = 0;
    for (int i = 0; i < game_count; i++)
        if (in_cat(&games[i], cat) && search_match(games[i].name, query)) view[view_count++] = i;
}

static void loading(void) {
    ui_header("Game");
    ui_color(COL_DIM, COL_BG);
    printf(L("Reading game titles...\n", "Membaca judul game...\n"));
    ui_color(COL_TEXT, COL_BG);
}

static void rescan(UiList *list, int fresh) {
    loading();
    if (fresh) { lib_load(); lib.count = 0; lib.dirty = 1; }     // read every ISO again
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

    if (usb_is_on()) { cfg_pending = 1; return NOTE(NOTE_WARN, L("Pinned. Saved when USB turns off.", "Disematkan. Disimpan saat USB dimatikan.")); }
    if (cfg_save() < 0) return NOTE(NOTE_ERROR, L("Could not save favorites.", "Favorit gagal disimpan."));
    return NOTE(NOTE_OK, r ? L("Pinned to the top.", "Disematkan di atas.") : L("Unpinned.", "Dilepas dari atas."));
}

// Re-sorts and keeps the cursor on the same game.
static void resort(UiList *list) {
    char path[PATH_LEN] = "";
    if (view_count > 0) snprintf(path, sizeof(path), "%s", games[view[list->sel]].path);
    qsort(games, game_count, sizeof(Game), game_cmp);
    build_view();
    list->sel = 0;
    for (int i = 0; i < view_count; i++)
        if (!strcmp(games[view[i]].path, path)) { list->sel = i; break; }
}

static char first_letter(const Game *g) {
    char c = g->name[0];
    if (c >= 'a' && c <= 'z') c -= 32;
    return (c >= 'A' && c <= 'Z') ? c : '#';
}

// A-Z order: jumps to the first game of the next (dir 1) or previous (-1)
// letter. Returns 1 if the cursor moved.
static int letter_jump(UiList *list, int dir) {
    if (view_count == 0) return 0;
    int i = list->sel;
    char now = first_letter(&games[view[i]]);
    if (dir > 0) {
        while (i < view_count && first_letter(&games[view[i]]) == now) i++;
        if (i >= view_count) return 0;
    } else {
        while (i > 0 && first_letter(&games[view[i - 1]]) == now) i--;     // start of this letter
        if (i == list->sel) {                                               // already there: previous letter
            if (i == 0) return 0;
            char prev = first_letter(&games[view[i - 1]]);
            while (i > 0 && first_letter(&games[view[i - 1]]) == prev) i--;
        }
    }
    list->sel = i;
    return 1;
}

// ---------- game page (Triangle) ----------
enum { PAGE_BACK, PAGE_PLAY, PAGE_PIN, PAGE_RESCAN, PAGE_CHANGED };
enum { IT_PLAY, IT_PIN, IT_CPU, IT_PLUGINS, IT_BACKUP, IT_RESTORE, IT_COPY, IT_MOVE, IT_RESCAN, IT_COUNT };

static const int cpu_steps[] = { 0, 222, 266, 300, 333 };

// Everything about one game. Returns what the caller must do next.
// *changed is set when the game was copied or moved (the list needs a rescan).
static int game_page(const Game *g, UiNote *out_note, int *changed) {
    SaveInfo saves[MAX_SAVES];
    int total_saves = 0;
    int n_saves = find_saves(g->id, saves, MAX_SAVES, &total_saves);
    int has_id = g->id[0] != 0;
    if (g_preview) { icon_load(PIC_ICON0, g->path); icon_load(PIC_PIC1, g->path); }
    char version[16] = "";
    SceUID vfd = sceIoOpen(g->path, PSP_O_RDONLY, 0);
    if (vfd >= 0) {
        if (iso_get_string(psp_read, &vfd, "DISC_VERSION", version, sizeof(version)) < 0) version[0] = '\0';
        sceIoClose(vfd);
    }
    int cpu = has_id ? arkset_get_game_clock(g->id) : -1;
    UiList list = { 0, 0 };
    UiNote note = NO_NOTE;
    int dirty = 1;
    *changed = 0;
    *out_note = NO_NOTE;
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & PSP_CTRL_CIRCLE) return *changed ? PAGE_CHANGED : PAGE_BACK;
        if (ui_list_input(&list, p, IT_COUNT, 0)) { note = NO_NOTE; dirty = 1; }
        if (p & PSP_CTRL_CROSS) {
            dirty = 1;
            switch (list.sel) {
            case IT_PLAY:   return PAGE_PLAY;
            case IT_PIN:    return PAGE_PIN;
            case IT_RESCAN: return PAGE_RESCAN;
            case IT_CPU:
                if (!has_id || cpu < 0) { note = NOTE(NOTE_WARN, L("Needs a disc ID and ARK's SETTINGS.TXT.", "Perlu ID disk dan SETTINGS.TXT ARK.")); break; }
                if (usb_is_on()) { note = USB_ON_NOTE; break; }
                {
                    int i = 0, n = sizeof(cpu_steps) / sizeof(cpu_steps[0]);
                    while (i < n && cpu_steps[i] != cpu) i++;
                    int next = cpu_steps[(i + 1) % n];
                    if (arkset_set_game_clock(g->id, next) < 0) note = NOTE(NOTE_ERROR, L("Could not save SETTINGS.TXT.", "SETTINGS.TXT gagal disimpan."));
                    else { cpu = next; note = NOTE(NOTE_OK, L("Saved. Used the next time this game starts.", "Tersimpan. Dipakai saat game ini dimulai lagi.")); }
                }
                break;
            case IT_PLUGINS:
                note = game_plugins_screen(g);
                break;
            case IT_BACKUP:
                if (!has_id || total_saves == 0) { note = NOTE(NOTE_INFO, L("No saves to back up.", "Tidak ada save untuk di-backup.")); break; }
                if (usb_is_on()) { note = USB_ON_NOTE; break; }
                if (BATTERY_LOW()) { note = BATTERY_LOW_NOTE; break; }
                {
                    save_progress_begin(L("Back up saves", "Backup save"), L("Backing up", "Mem-backup"), WORK_COPY);
                    int r = backup_saves(g->id);
                    static char msg[80];
                    if (r < 0) note = NOTE(NOTE_ERROR, L("Backup failed.", "Backup gagal."));
                    else { snprintf(msg, sizeof(msg), r == 1 ? L("Backed up 1 save folder.", "1 folder save di-backup.") : L("Backed up %d save folders.", "%d folder save di-backup."), r); note = NOTE(NOTE_OK, msg); }
                    work_done(note);
                }
                break;
            case IT_RESTORE:
                if (!has_id) { note = NOTE(NOTE_INFO, L("This game has no disc ID, so its saves can't be backed up.", "Game ini tak punya ID disk, jadi save-nya tak bisa di-backup.")); break; }
                if (usb_is_on()) { note = USB_ON_NOTE; break; }
                note = restore_screen(g);
                n_saves = find_saves(g->id, saves, MAX_SAVES, &total_saves);
                break;
            case IT_COPY:
            case IT_MOVE: {
                int ch = 0;
                note = transfer_game(g, list.sel == IT_MOVE, &ch);
                if (ch) {
                    *changed = 1;
                    if (list.sel == IT_MOVE) { *out_note = note; return PAGE_CHANGED; }   // this game's path is gone
                }
                break;
            }
            }
        }
        if (dirty) {
            dirty = 0;
            // Left: name and facts, one saves line, then the actions.
            // Right: the game's icon on top and its XMB picture under it.
            ui_header("Game");
            int w = PAGE_TEXT_W;
            ui_color(COL_TITLE, COL_BG); printf(" %-*.*s\n", w, w, g->name);
            char size[16], line[64];
            size_str(g->size, size, sizeof(size));
            ui_color(COL_ACCENT2, COL_BG); printf(" %s", g->id[0] ? g->id : "---");
            ui_color(COL_DIM, COL_BG);
            if (version[0]) printf("  v%s", version);
            printf("\n");
            snprintf(line, sizeof(line), "%s%s%s  %s",
                     g->internal ? L("Internal", "Internal") : "Memory Stick",
                     g->folder[0] ? " / " : "", g->folder, size);
            printf(" %-*.*s\n", w, w, line);
            const PlayStat *s = stats_find(g->path);
            if (s && s->last > 0)
                snprintf(line, sizeof(line), L("Played %dx, last %04d-%02d-%02d", "Dimainkan %dx, terakhir %04d-%02d-%02d"),
                         s->count, s->last / 10000, s->last / 100 % 100, s->last % 100);
            else if (s) snprintf(line, sizeof(line), L("Played %dx", "Dimainkan %dx"), s->count);
            else        snprintf(line, sizeof(line), "%s", L("Not played yet", "Belum pernah dimainkan"));
            printf(" %-*.*s\n\n", w, w, line);

            // Saves in one line; the full list is under Restore
            ui_color(COL_TEXT, COL_BG);
            if (!has_id)
                snprintf(line, sizeof(line), "%s", L("Saves: unknown (CSO/ZSO has no ID)", "Save: tidak diketahui (CSO/ZSO tanpa ID)"));
            else if (total_saves == 0)
                snprintf(line, sizeof(line), "%s", L("Saves: none yet", "Save: belum ada"));
            else {
                int nw = 0;                     // the newest save
                for (int i = 1; i < n_saves; i++) if (saves[i].date > saves[nw].date) nw = i;
                snprintf(line, sizeof(line), L("Saves: %d  (newest %04d-%02d-%02d, %s)", "Save: %d  (terbaru %04d-%02d-%02d, %s)"),
                         total_saves, saves[nw].date / 10000, saves[nw].date / 100 % 100, saves[nw].date % 100, saves[nw].size);
            }
            printf(" %-*.*s\n\n", w, w, line);

            char cpu_label[24];
            if (cpu > 0) snprintf(cpu_label, sizeof(cpu_label), "%d MHz", cpu);
            else snprintf(cpu_label, sizeof(cpu_label), "%s", cpu == 0 ? L("default", "bawaan") : "-");
            const char *other = g->internal ? "Memory Stick" : L("internal", "internal");
            const char *labels[IT_COUNT];
            static char cpu_item[48], copy_item[40], move_item[40];
            snprintf(cpu_item, sizeof(cpu_item), L("CPU speed: %s", "Kecepatan CPU: %s"), cpu_label);
            snprintf(copy_item, sizeof(copy_item), L("Copy to %s", "Salin ke %s"), other);
            snprintf(move_item, sizeof(move_item), L("Move to %s", "Pindahkan ke %s"), other);
            labels[IT_PLAY]    = L("Play", "Main");
            labels[IT_PIN]     = g->fav ? L("Unpin from the top", "Lepas dari atas") : L("Pin to the top", "Sematkan di atas");
            labels[IT_CPU]     = cpu_item;
            labels[IT_PLUGINS] = L("Plugins for this game", "Plugin untuk game ini");
            labels[IT_BACKUP]  = L("Back up saves", "Backup save");
            labels[IT_RESTORE] = L("Restore saves", "Pulihkan save");
            labels[IT_COPY]    = copy_item;
            labels[IT_MOVE]    = move_item;
            labels[IT_RESCAN]  = L("Read all game titles again", "Baca ulang semua judul");
            int y0 = pspDebugScreenGetY();
            for (int i = 0; i < IT_COUNT; i++) ui_item_at(0, y0 + i, w + 1, list.sel == i, labels[i]);
            ui_note(note);
            ui_footer(L("X choose   O back", "X pilih   O kembali"));
            if (g_preview) {
                icon_draw(PIC_ICON0, 480 - 144 - 6, 8 * UI_ROW_CONTENT, 144, 80);
                icon_draw(PIC_PIC1, 480 - 144 - 6, 8 * (UI_ROW_CONTENT + 11), 144, 82);
            }
        }
        sceDisplayWaitVblankStart();
    }
}

// Details of the selected game, and either a note or its play statistics.
// The panel right of the list: the selected game's picture (drawn by the
// caller) and, under it, its name, ID, storage, size and play count.
static void panel_line(int row, u32 col, const char *text) {
    pspDebugScreenSetXY(PANEL_COL, row);
    ui_color(col, COL_BG);
    printf("%-*.*s", PANEL_W, PANEL_W, text);
}

static void draw_details(const Game *g, UiNote note) {
    int top = LIST_TOP + (g_preview ? 12 : 0);
    int last = LIST_TOP + LIST_ROWS - 1;
    for (int r = top; r <= last; r++) panel_line(r, COL_TEXT, "");
    int row = top;
    // Name, up to three lines
    int len = strlen(g->name);
    for (int i = 0; i < 3 && i * PANEL_W < len; i++) {
        char part[PANEL_W + 1];
        snprintf(part, sizeof(part), "%.*s", PANEL_W, g->name + i * PANEL_W);
        panel_line(row++, COL_TITLE, part);
    }
    row++;
    char line[40], size[16];
    panel_line(row++, COL_ACCENT2, g->id[0] ? g->id : "---");
    size_str(g->size, size, sizeof(size));
    snprintf(line, sizeof(line), "%s%s  %s", g->ps1 ? "PS1 " : "", g->internal ? "INT" : "MS", size);
    panel_line(row++, COL_DIM, line);
    const PlayStat *s = stats_find(g->path);
    if (s && s->last > 0)
        snprintf(line, sizeof(line), L("Played %dx", "Main %dx"), s->count);
    else if (s)
        snprintf(line, sizeof(line), L("Played %dx", "Main %dx"), s->count);
    else
        snprintf(line, sizeof(line), "%s", L("New", "Baru"));
    panel_line(row++, COL_DIM, line);
    if (s && s->last > 0) {
        snprintf(line, sizeof(line), "%04d-%02d-%02d", s->last / 10000, s->last / 100 % 100, s->last % 100);
        panel_line(row++, COL_DIM, line);
    }
    ui_color(COL_TEXT, COL_BG);

    if (note.kind != NOTE_NONE) { ui_note(note); return; }
    if (game_count >= MAX_GAMES)        // the scan stops at the limit
        ui_note(NOTE(NOTE_INFO, L("List full: only the first 256 games are shown.",
                                  "Daftar penuh: hanya 256 game pertama yang tampil.")));
    else ui_note(NO_NOTE);
}

static void game_list(void) {
    UiList list = { 0, 0 };
    UiNote note = NO_NOTE;
    int dirty = 1;
    int sel_frames = -1;                // SELECT tapped: search (held: Nerd Mode)
    int rest = 0;                       // frames the cursor has rested on one game
    char resting[PATH_LEN] = "";
    rescan(&list, 0);

    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        // Game music preview: after resting ~1 s on a game; any action stops it
        {
            const char *cur = view_count > 0 ? games[view[list.sel]].path : "";
            if (strcmp(cur, resting) || (p & (PSP_CTRL_CROSS | PSP_CTRL_CIRCLE | PSP_CTRL_TRIANGLE | PSP_CTRL_SQUARE | PSP_CTRL_START | PSP_CTRL_SELECT))) {
                if (rest < 0 || strcmp(cur, resting)) preview_stop();
                snprintf(resting, sizeof(resting), "%s", cur);
                rest = 0;
            } else if (rest >= 0 && cur[0] && g_preview && rest == 15) {
                icon_load(PIC_ICON0, cur);           // picture first, then the music
                for (int a = g_motion ? 255 : 51; a <= 255; a += 51) {   // fades in
                    icon_set_alpha(a);
                    icon_draw(PIC_ICON0, LIST_PIC_X, LIST_PIC_Y, 144, 80);
                    if (a < 255) sceDisplayWaitVblankStart();
                }
                rest++;
            } else if (rest >= 0 && cur[0] && ++rest >= 60) {
                preview_play(cur);
                rest = -1;                          // playing
            }
            if (p & (PSP_CTRL_CROSS | PSP_CTRL_CIRCLE | PSP_CTRL_TRIANGLE | PSP_CTRL_SELECT)) { preview_stop(); rest = 0; }
        }
        if (p & PSP_CTRL_CIRCLE) {
            if (!query[0]) return;
            query[0] = 0;                  // first O clears the search
            build_view(); list.sel = list.top = 0; dirty = 1;
        }
        if (p & PSP_CTRL_SELECT) sel_frames = 0;
        if (sel_frames >= 0) {
            SceCtrlData pad;
            sceCtrlPeekBufferPositive(&pad, 1);
            if (pad.Buttons & (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER)) sel_frames = -1;   // L+R+SELECT is a screenshot
            else if (pad.Buttons & PSP_CTRL_SELECT) { if (++sel_frames > 40) sel_frames = -1; }
            else {
                sel_frames = -1;
                static const char *names[MAX_GAMES];
                int n = 0;
                for (int i = 0; i < game_count; i++) if (in_cat(&games[i], cat)) names[n++] = games[i].name;
                if (search_screen(query, sizeof(query), names, n)) { build_view(); list.sel = list.top = 0; }
                dirty = 1;
            }
        }
        if (p & (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER)) {      // L+R together is USB (handled by ui)
            int n = cat_count();
            cat = (p & PSP_CTRL_LTRIGGER) ? (cat + n - 1) % n : (cat + 1) % n;
            build_view();
            list.sel = list.top = 0;
            note = NO_NOTE;
            dirty = 1;
        }
        if (p & PSP_CTRL_START) {           // next sort order
            sort_mode = (sort_mode + 1) % SORT_COUNT;
            resort(&list);
            note = NOTE(NOTE_INFO, sort_mode == SORT_NAME
                ? L("Sorted A-Z. Left/Right jump by letter.", "Urut A-Z. Kiri/Kanan lompat per huruf.")
                : sort_mode == SORT_SIZE ? L("Sorted by size, biggest first.", "Urut ukuran, terbesar dulu.")
                : sort_mode == SORT_ADDED ? L("Newest added first.", "Yang terbaru ditambahkan dulu.")
                                         : L("Pinned, then recent, then A-Z.", "Pin, lalu terakhir, lalu A-Z."));
            dirty = 1;
        }
        // In A-Z order Left/Right jump by first letter instead of by page
        if (sort_mode == SORT_NAME && (p & (PSP_CTRL_LEFT | PSP_CTRL_RIGHT))) {
            if (letter_jump(&list, (p & PSP_CTRL_RIGHT) ? 1 : -1)) { sound_play(SND_MOVE); note = NO_NOTE; dirty = 1; }
            p &= ~(PSP_CTRL_LEFT | PSP_CTRL_RIGHT);
        }
        if (ui_list_input(&list, p, view_count, LIST_ROWS)) { note = NO_NOTE; dirty = 1; }
        if (view_count > 0 && (p & PSP_CTRL_SQUARE)) { note = toggle_fav(&list); dirty = 1; }
        int play = view_count > 0 && (p & PSP_CTRL_CROSS);
        if (view_count > 0 && (p & PSP_CTRL_TRIANGLE)) {
            UiNote page_note;
            int changed = 0;
            int pick = game_page(&games[view[list.sel]], &page_note, &changed);
            if (pick == PAGE_PLAY) play = 1;
            else if (pick == PAGE_PIN) note = toggle_fav(&list);
            else if (pick == PAGE_RESCAN) { rescan(&list, 1); note = NO_NOTE; }
            else if (pick == PAGE_CHANGED) { rescan(&list, 0); note = page_note; }   // a copy or move: only new files are read
            dirty = 1;
        } else if (view_count == 0 && (p & PSP_CTRL_TRIANGLE)) { rescan(&list, 1); dirty = 1; }
        // Never start a game while USB is on: the PC may still be copying
        // files, and the game would cut the connection mid-way.
        if (play && usb_is_on()) {
            play = 0;
            note = NOTE(NOTE_WARN, L("USB is on: wait for the PC to finish, then hold L+R.", "USB menyala: tunggu PC selesai, lalu tahan L+R."));
            dirty = 1;
        }
        if (play) {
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
            ui_no_frame();
            // Category tabs in the header, then two framed panels:
            // the list on the left, the selected game on the right.
            {
                static const char *tab_names[64];
                int n = cat_count();
                if (n > 64) n = 64;
                for (int i = 0; i < n; i++) tab_names[i] = cat_name(i);
                ui_tabs(tab_names, n, cat, view_count);
            }
            ui_color(COL_TEXT, COL_BG);
            if (view_count == 0) {
                pspDebugScreenSetXY(2, LIST_TOP);
                if (cat == CAT_FAV) {
                    printf(L("No favorites yet.", "Belum ada favorit."));
                    ui_color(COL_DIM, COL_BG);
                    pspDebugScreenSetXY(2, LIST_TOP + 2);
                    printf(L("Press [] on a game to pin it:", "Tekan [] di game untuk pin:"));
                    pspDebugScreenSetXY(2, LIST_TOP + 3);
                    printf(L("pinned games stay on top.", "game pin selalu di atas."));
                    pspDebugScreenSetXY(2, LIST_TOP + 5);
                    printf(L("L/R: other tabs", "L/R: tab lain"));
                } else if (game_count > 0) {        // games elsewhere, none here
                    printf(L("No games here.", "Tidak ada game di sini."));
                    ui_color(COL_DIM, COL_BG);
                    pspDebugScreenSetXY(2, LIST_TOP + 2);
                    printf(L("L/R: other tabs", "L/R: tab lain"));
                } else {
                    printf(L("No ISO/CSO/ZSO in:", "Tidak ada ISO/CSO/ZSO di:"));
                    pspDebugScreenSetXY(2, LIST_TOP + 1); printf("ef0:/ISO  (internal)");
                    pspDebugScreenSetXY(2, LIST_TOP + 2); printf("ms0:/ISO  (Memory Stick)");
                }
            } else {
                for (int i = list.top; i < view_count && i < list.top + LIST_ROWS; i++) {
                    const Game *g = &games[view[i]];
                    char row[UI_COLS + 1];
                    snprintf(row, sizeof(row), "%s%s%s", g->fav ? "* " : "", g->ps1 && cat != CAT_PS1 ? "[PS1] " : "", g->name);
                    ui_item_at(1, LIST_TOP + (i - list.top), LIST_W, i == list.sel, row);
                }
                draw_details(&games[view[list.sel]], note);
            }
            char ltitle[40];
            if (query[0]) snprintf(ltitle, sizeof(ltitle), "%s \"%.10s\"", sort_name(), query);
            else          snprintf(ltitle, sizeof(ltitle), "START: %s", sort_name());
            ui_frame(0, LIST_TOP - 1, LIST_W + 1, LIST_TOP + LIST_ROWS, ltitle);
            if (view_count > 0) {
                const Game *sg = &games[view[list.sel]];
                ui_frame(PANEL_COL - 2, LIST_TOP - 1, UI_COLS - 1, LIST_TOP + LIST_ROWS,
                         sg->internal ? L("Internal", "Internal") : "Memory Stick");
                if (g_preview) {                         // an old game's picture never shows
                    if (!icon_is(PIC_ICON0, sg->path)) icon_free(PIC_ICON0);
                    icon_draw(PIC_ICON0, LIST_PIC_X, LIST_PIC_Y, 144, 80);
                }
            }
            ui_footer(L("X play   /\\ details   [] pin   SELECT search   O back",
                        "X main   /\\ detail   [] pin   SELECT cari   O kembali"));
        }
        sceDisplayWaitVblankStart();
    }
}

// Music pauses while the game list is open, so the games' own music
// previews can play, and goes on when you leave.
void games_screen(void) {
    int resume = player_active() && !player_paused();
    if (resume) player_pause();
    game_list();
    if (resume && player_active() && player_paused()) player_pause();
}
