// Game page: save backup and restore, plus small helpers shared with
// transfer.c. A backup is PSP/SAVEDATA_BACKUP/<ID>_<date-time>/ on the
// same storage as the saves.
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
#include "lang.h"
#include "config.h"
#include "fsutil.h"
#include "app.h"
#include "games_int.h"
#include "work.h"

#define printf ui_printf

// KB below 1 MB, for save folders (size_str shows whole MB).
static void size_str_small(long long b, char *out, int cap) {
    if (b < 0) { snprintf(out, cap, "-"); return; }
    if (b < 1024 * 1024) snprintf(out, cap, "%u KB", (unsigned)((b + 1023) / 1024));
    else snprintf(out, cap, "%u.%u MB", (unsigned)(b >> 20), (unsigned)((b % (1024 * 1024)) * 10 >> 20));
}

int find_saves(const char *id, SaveInfo *out, int max, int *total) {
    *total = 0;
    if (!id[0]) return 0;
    int n = 0, idlen = strlen(id);
    const char *roots[2] = { "ef0:/PSP/SAVEDATA", "ms0:/PSP/SAVEDATA" };
    int roots_n = ms0_is_alias() ? 1 : 2;
    for (int r = 0; r < roots_n; r++) {
        SceUID d = sceIoDopen(roots[r]);
        if (d < 0) continue;
        SceIoDirent ent;
        memset(&ent, 0, sizeof(ent));
        while (sceIoDread(d, &ent) > 0) {
            if (FIO_S_ISDIR(ent.d_stat.st_mode) && !strncasecmp(ent.d_name, id, idlen)) {
                (*total)++;
                if (n < max) {
                    snprintf(out[n].name, sizeof(out[n].name), "%s", ent.d_name);
                    out[n].internal = r == 0;
                    const ScePspDateTime *t = &ent.d_stat.sce_st_mtime;
                    out[n].date = t->year * 10000 + t->month * 100 + t->day;
                    n++;
                }
            }
            memset(&ent, 0, sizeof(ent));
        }
        sceIoDclose(d);
    }
    for (int i = 0; i < n; i++) {                       // size of each save folder
        char path[PATH_LEN];
        snprintf(path, sizeof(path), "%s/%s", roots[out[i].internal ? 0 : 1], out[i].name);
        size_str_small(fs_tree_size(path), out[i].size, sizeof(out[i].size));
    }
    return n;
}

void size_str(unsigned long long b, char *out, int cap) {
    unsigned long long mb = b >> 20;
    if (mb >= 1024) snprintf(out, cap, "%u.%u GB", (unsigned)(mb / 1024), (unsigned)(mb % 1024 * 10 / 1024));
    else snprintf(out, cap, "%u MB", (unsigned)mb);
}

int ask(const char *title, const char *line1, const char *line2, const char *warn, const char *yes) {
    ui_header(title);
    ui_color(COL_TEXT, COL_BG);    printf(" %s\n\n", line1);
    ui_color(COL_ACCENT2, COL_BG); printf("   %.62s\n", line2);
    ui_note(NOTE(NOTE_WARN, warn));
    char foot[64];
    snprintf(foot, sizeof(foot), L("X %s   O cancel", "X %s   O batal"), yes);
    ui_footer(foot);
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & PSP_CTRL_CROSS) return 1;
        if (p & (PSP_CTRL_CIRCLE | PSP_CTRL_TRIANGLE)) return 0;
        sceDisplayWaitVblankStart();
    }
}

static void stamp_now(char *out, int cap) {
    ScePspDateTime t;
    memset(&t, 0, sizeof(t));
    sceRtcGetCurrentClockLocalTime(&t);
    snprintf(out, cap, "%04d%02d%02d-%02d%02d%02d", t.year, t.month, t.day, t.hour, t.minute, t.second);
}

// ---------- live progress for save copies and deletes ----------
// Shows which save folder is being handled (with a bar) and the file being
// copied right now, so a long backup never looks like a freeze.
static const char *prog_label = "";
static int prog_i, prog_n;

void save_progress_begin(const char *title, const char *label, int kind) {
    work_begin(title, "", kind, "SAV", "BAK");
    prog_label = label;
    prog_i = prog_n = 0;
}

static void prog_folder(int i, int n) {
    prog_i = i;
    prog_n = n;
    char s[24];
    snprintf(s, sizeof(s), "%d / %d", i + 1, n);
    work_bar(prog_label, n ? i * 100 / n : 0, s);
}

static void prog_file(const char *path) {
    work_file(path);
}

int ms_ok(void) {
    u32 t = 0, f = 0;
    return !ms0_is_alias() && storage_mb("ms0:", &t, &f) == 0 && t > 0;
}

// ---------- save backup / restore ----------
// A backup is PSP/SAVEDATA_BACKUP/<ID>_<date-time>/ on the same storage as
// the saves, holding a copy of every save folder of that game.

// Copies every save of `id` on `root` into a new backup folder.
// Returns the number of save folders copied, or <0 on error.
static int backup_root(const char *root, const char *id, const char *stamp) {
    char dir[PATH_LEN], base[PATH_LEN];
    snprintf(dir, sizeof(dir), "%s/PSP/SAVEDATA", root);
    SceUID d = sceIoDopen(dir);
    if (d < 0) return 0;
    static char names[MAX_SAVES * 4][64];
    int n = 0, idlen = strlen(id);
    SceIoDirent ent;
    memset(&ent, 0, sizeof(ent));
    while (sceIoDread(d, &ent) > 0 && n < MAX_SAVES * 4) {
        if (FIO_S_ISDIR(ent.d_stat.st_mode) && !strncasecmp(ent.d_name, id, idlen))
            snprintf(names[n++], sizeof(names[0]), "%s", ent.d_name);
        memset(&ent, 0, sizeof(ent));
    }
    sceIoDclose(d);
    if (n == 0) return 0;
    snprintf(base, sizeof(base), "%s/PSP/SAVEDATA_BACKUP", root);
    sceIoMkdir(base, 0777);
    snprintf(base, sizeof(base), "%s/PSP/SAVEDATA_BACKUP/%s_%s", root, id, stamp);
    if (sceIoMkdir(base, 0777) < 0) return -1;
    for (int i = 0; i < n; i++) {
        char src[PATH_LEN], dst[PATH_LEN];
        snprintf(src, sizeof(src), "%s/%s", dir, names[i]);
        snprintf(dst, sizeof(dst), "%s/%s", base, names[i]);
        prog_folder(i, n);
        if (fs_copy_tree(src, dst, prog_file) < 0) return -2;
    }
    prog_folder(n - 1, n);
    return n;
}

int backup_saves(const char *id) {
    char stamp[24];
    stamp_now(stamp, sizeof(stamp));
    int a = backup_root("ef0:", id, stamp);
    if (a < 0) return a;
    int b = ms_ok() ? backup_root("ms0:", id, stamp) : 0;
    if (b < 0) return b;
    return a + b;
}

typedef struct { char name[48]; int internal; } BackupInfo;
#define MAX_BACKUPS 16

static int bk_cmp(const void *a, const void *b) {          // newest first
    return strcmp(((const BackupInfo *)b)->name, ((const BackupInfo *)a)->name);
}

static int find_backups(const char *id, BackupInfo *out, int max) {
    int n = 0;
    char prefix[16];
    snprintf(prefix, sizeof(prefix), "%s_", id);
    const char *roots[2] = { "ef0:", "ms0:" };
    int nroots = ms_ok() ? 2 : 1;
    for (int r = 0; r < nroots; r++) {
        char dir[PATH_LEN];
        snprintf(dir, sizeof(dir), "%s/PSP/SAVEDATA_BACKUP", roots[r]);
        SceUID d = sceIoDopen(dir);
        if (d < 0) continue;
        SceIoDirent ent;
        memset(&ent, 0, sizeof(ent));
        while (sceIoDread(d, &ent) > 0 && n < max) {
            if (FIO_S_ISDIR(ent.d_stat.st_mode) && !strncmp(ent.d_name, prefix, strlen(prefix))) {
                snprintf(out[n].name, sizeof(out[n].name), "%s", ent.d_name);
                out[n].internal = r == 0;
                n++;
            }
            memset(&ent, 0, sizeof(ent));
        }
        sceIoDclose(d);
    }
    qsort(out, n, sizeof(BackupInfo), bk_cmp);
    return n;
}

// Puts the saves in backup `b` back into SAVEDATA (same storage), replacing
// the current ones. Returns folders restored, <0 on error.
static int restore_backup(const BackupInfo *b) {
    const char *root = b->internal ? "ef0:" : "ms0:";
    char base[PATH_LEN];
    snprintf(base, sizeof(base), "%s/PSP/SAVEDATA_BACKUP/%s", root, b->name);
    SceUID d = sceIoDopen(base);
    if (d < 0) return -1;
    static char names[MAX_SAVES * 4][64];
    int n = 0;
    SceIoDirent ent;
    memset(&ent, 0, sizeof(ent));
    while (sceIoDread(d, &ent) > 0 && n < MAX_SAVES * 4) {
        if (FIO_S_ISDIR(ent.d_stat.st_mode) && ent.d_name[0] != '.')
            snprintf(names[n++], sizeof(names[0]), "%s", ent.d_name);
        memset(&ent, 0, sizeof(ent));
    }
    sceIoDclose(d);
    for (int i = 0; i < n; i++) {
        char src[PATH_LEN], dst[PATH_LEN];
        snprintf(src, sizeof(src), "%s/%s", base, names[i]);
        snprintf(dst, sizeof(dst), "%s/PSP/SAVEDATA/%s", root, names[i]);
        prog_folder(i, n);
        if (fs_is_dir(dst) && fs_delete_tree(dst, prog_file) < 0) return -2;
        if (fs_copy_tree(src, dst, prog_file) < 0) return -3;
    }
    return n;
}

UiNote restore_screen(const Game *g) {
    BackupInfo bk[MAX_BACKUPS];
    int n = find_backups(g->id, bk, MAX_BACKUPS);
    if (n == 0) return NOTE(NOTE_INFO, L("No backups for this game yet.", "Belum ada backup untuk game ini."));
    UiList list = { 0, 0 };
    UiNote note = NO_NOTE;
    int dirty = 1;
    while (1) {
        unsigned int p = ui_read_pressed();
        if (p & UI_REDRAW) dirty = 1;
        if (p & PSP_CTRL_CIRCLE) return NO_NOTE;
        if (ui_list_input(&list, p, n, 0)) dirty = 1;
        if (p & PSP_CTRL_SQUARE) {                      // delete an old backup
            const BackupInfo *b = &bk[list.sel];
            dirty = 1;
            if (usb_is_on()) { note = USB_ON_NOTE; continue; }
            if (!ask(L("Delete backup", "Hapus backup"),
                     L("Delete this backup? It cannot be undone.", "Hapus backup ini? Tidak bisa dibatalkan."),
                     b->name, L("Your current saves are not touched.", "Save yang sekarang tidak disentuh."),
                     L("delete", "hapus")))
                continue;
            char dir[PATH_LEN];
            snprintf(dir, sizeof(dir), "%s/PSP/SAVEDATA_BACKUP/%s", b->internal ? "ef0:" : "ms0:", b->name);
            save_progress_begin(L("Delete backup", "Hapus backup"), L("Deleting", "Menghapus"), WORK_DELETE);
            prog_folder(0, 1);
            note = work_done(fs_delete_tree(dir, prog_file) < 0 ? NOTE(NOTE_ERROR, L("Could not delete the backup.", "Backup gagal dihapus."))
                                                           : NOTE(NOTE_OK, L("Backup deleted.", "Backup dihapus.")));
            n = find_backups(g->id, bk, MAX_BACKUPS);
            if (n == 0) return note;
            if (list.sel >= n) list.sel = n - 1;
            continue;
        }
        if ((p & PSP_CTRL_CROSS) && BATTERY_LOW()) { note = BATTERY_LOW_NOTE; p &= ~PSP_CTRL_CROSS; }
        if (p & PSP_CTRL_CROSS) {
            const BackupInfo *b = &bk[list.sel];
            if (!ask(L("Restore saves", "Pulihkan save"),
                     L("Replace this game's saves with this backup?", "Ganti save game ini dengan backup ini?"),
                     b->name, L("Your current saves are backed up first.", "Save sekarang di-backup dulu."),
                     L("restore", "pulihkan")))
                { dirty = 1; continue; }
            save_progress_begin(L("Restore saves", "Pulihkan save"), L("Backing up current", "Backup yang sekarang"), WORK_COPY);
            if (backup_saves(g->id) < 0)
                return work_done(NOTE(NOTE_ERROR, L("Backup of the current saves failed: nothing was restored.",
                                          "Backup save sekarang gagal: tidak ada yang dipulihkan.")));
            prog_label = L("Restoring", "Memulihkan");
            int r = restore_backup(b);
            if (r < 0) return work_done(NOTE(NOTE_ERROR, L("Restore failed. The backup made just now has your saves.",
                                                 "Gagal memulihkan. Backup barusan berisi save kamu.")));
            static char msg[80];
            snprintf(msg, sizeof(msg), r == 1 ? L("Restored 1 save folder.", "1 folder save dipulihkan.") : L("Restored %d save folders.", "%d folder save dipulihkan."), r);
            return work_done(NOTE(NOTE_OK, msg));
        }
        if (dirty) {
            dirty = 0;
            ui_header(L("Restore saves", "Pulihkan save"));
            ui_color(COL_DIM, COL_BG);
            printf(L(" Backups of %s, newest first:\n\n", " Backup %s, terbaru dulu:\n\n"), g->id);
            for (int i = 0; i < n && i < UI_LIST_ROWS - 2; i++)
                ui_item(i == list.sel, "%-40s %s", bk[i].name, bk[i].internal ? "INT" : "MS");
            ui_note(note);
            ui_footer(L("X restore   [] delete   O back", "X pulihkan   [] hapus   O kembali"));
        }
        sceDisplayWaitVblankStart();
    }
}
